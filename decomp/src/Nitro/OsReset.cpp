#include "Nitro/Card.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Pxi.hpp"

#define REG_PXI_SYNC (*(volatile u16*)0x04000180)
#define PXI_SYNC_RECEIVED(value) ((value) & 0xF)
#define PXI_SYNC_SEND(value) ((value) << 8)

#define REG_CARD_CONTROL_H (*(volatile u8*)0x040001A1)
#define REG_CARD_CONTROL (*(volatile u32*)0x040001A4)
#define REG_CARD_COMMAND(index) (((volatile u8*)0x040001A8)[index])
#define REG_CARD_DATA (*(volatile u32*)0x04100010)
#define CARD_ENABLE 0x80
#define CARD_BUSY 0x80000000
#define CARD_DATA_READY 0x00800000
#define CARD_COMMAND_READ 0xB7
#define CARD_CONTROL_SIZE_MASK 0x07000000
#define CARD_CONTROL_READ_PAGE 0xA1000000       // start, without a reset, one page
#define CARD_PAGE_SIZE 0x200
#define CARD_SECURE_AREA_END 0x8000             // what lies before can't be read again

struct OSRomModule {
    u32 romOffset;
    void* entry;
    u8* address;
    u32 size;
};

struct OSRomHeader {
    u8 unk0[0x20];
    OSRomModule arm9;
    OSRomModule arm7;
    u8 unk40[0x20];
    u32 cardControl;
    u8 unk64[0xFC];
};
CHECK_SIZEOF(OSRomHeader, 0x160);

#define HARDWARE 0x04000000

// These places in main memory are the same for all programs.
#define OS_ROM_HEADER ((OSRomHeader*)0x027FFE00)
#define OS_PROGRAM_ROM_OFFSET (*(u32*)0x027FFC2C)           // not 0 when another program started this one
#define OS_IRQ_HANDLER (*(volatile u32*)0x027E3FFC)
#define OS_SYSTEM_WORK_1 0x027FFD80
#define OS_SYSTEM_WORK_1_KEPT (*(volatile u32*)0x027FFD9C)
#define OS_SYSTEM_WORK_2 0x027FFF80

extern "C" {
void CpuClear32(u32 value, void* to, u32 size);
void OSi_ReadCardRom32(u32 from, void* to, s32 size);
void OSi_ReloadRomData();
void OSi_DoBoot();
void DC_InvalidateAll();
void DC_WaitWriteBufferEmpty();
void IC_InvalidateAll();

void OSi_SendToPxi(u16 command);
void OSi_CommonCallback(s32 tag, u32 data, BOOL error);
void OS_InitReset();

volatile u16 OSi_IsResetRequested;
u16 OSi_IsResetInitialized;
}

#define OS_RESET_PARAMETER (*(volatile u32*)0x027FFC20)
#define OS_PXI_COMMAND(command) ((command) << 8)
#define OS_PXI_COMMAND_OF(data) (((data) & 0x7F00) >> 8)
#define OS_PXI_COMMAND_RESET 0x10
#define OS_IE_FIFO_RECEIVE 0x40000

// The other processor has loaded its part and waits. The jump leaves nothing in the registers.
void OSi_DoBoot()
{
    *(volatile u32*)&REG_IME = HARDWARE;            // the lowest bit counts: no interrupts
    OS_IRQ_HANDLER = 0;
    while (PXI_SYNC_RECEIVED(REG_PXI_SYNC) != 1) {
    }
    REG_PXI_SYNC = PXI_SYNC_SEND(1);
    u32 kept = OS_SYSTEM_WORK_1_KEPT;
    CpuClear32(0, (void*)OS_SYSTEM_WORK_1, 0x80);
    OS_SYSTEM_WORK_1_KEPT = kept;
    CpuClear32(0, (void*)OS_SYSTEM_WORK_2, 0x80);
    while (PXI_SYNC_RECEIVED(REG_PXI_SYNC) == 1) {
    }
    REG_PXI_SYNC = PXI_SYNC_SEND(0);
    asm volatile(
        "mov lr, %0\n"
        "ldm %1, {r0-r10}\n"
        "mov r11, #0\n"
        "bx lr"
        : : "r"(OS_ROM_HEADER->arm9.entry), "r"(OS_SYSTEM_WORK_2));
    __builtin_unreachable();
}

void CpuClear32(u32 value, void* to, u32 size)
{
    s32 end = (s32)to + size;
    for (s32 address = (s32)to; address < end; address += 4)
        *(u32*)address = value;
}

// Whole pages come from the card; what isn't asked for is left out.
void OSi_ReadCardRom32(u32 from, void* to, s32 size)
{
    u32 control = (OS_ROM_HEADER->cardControl & ~CARD_CONTROL_SIZE_MASK) | CARD_CONTROL_READ_PAGE;
    s32 offset = -(s32)(from % CARD_PAGE_SIZE);
    while (REG_CARD_CONTROL & CARD_BUSY) {
    }
    REG_CARD_CONTROL_H = CARD_ENABLE;
    for (u32 page = from + offset; offset < size; page += CARD_PAGE_SIZE) {
        REG_CARD_COMMAND(0) = CARD_COMMAND_READ;
        REG_CARD_COMMAND(1) = page >> 24;
        REG_CARD_COMMAND(2) = page >> 16;
        REG_CARD_COMMAND(3) = page >> 8;
        REG_CARD_COMMAND(4) = page;
        REG_CARD_COMMAND(5) = 0;
        REG_CARD_COMMAND(6) = 0;
        REG_CARD_COMMAND(7) = 0;
        REG_CARD_CONTROL = control;
        u32 status;
        do {
            status = REG_CARD_CONTROL;
            if (status & CARD_DATA_READY) {
                u32 data = REG_CARD_DATA;
                if (offset >= 0 && offset < size)
                    *(u32*)((u8*)to + offset) = data;
                offset += 4;
            }
        } while (status & CARD_BUSY);
    }
}

// The program as it was at the start, for both processors.
void OSi_ReloadRomData()
{
    u32 base = OS_PROGRAM_ROM_OFFSET;
    if (base >= CARD_SECURE_AREA_END)
        OSi_ReadCardRom32(base, OS_ROM_HEADER, sizeof(OSRomHeader));
    OSRomModule arm9 = OS_ROM_HEADER->arm9;
    OSRomModule arm7 = OS_ROM_HEADER->arm7;

    u32 state = OS_DisableInterrupts();
    DC_StoreAll();
    DC_InvalidateAll();
    OS_RestoreInterrupts(state);
    IC_InvalidateAll();
    DC_WaitWriteBufferEmpty();

    arm9.romOffset += base;
    if (arm9.romOffset < CARD_SECURE_AREA_END) {
        u32 skipped = CARD_SECURE_AREA_END - arm9.romOffset;
        arm9.address += skipped;
        arm9.size -= skipped;
        arm9.romOffset = CARD_SECURE_AREA_END;
    }
    OSi_ReadCardRom32(arm9.romOffset, arm9.address, arm9.size);
    OSi_ReadCardRom32(arm7.romOffset + base, arm7.address, arm7.size);
}

void OSi_DoResetSystem()
{
    while (!OSi_IsResetRequested) {
    }
    REG_IME = 0;
    OSi_ReloadRomData();
    OSi_DoBoot();
}

// Starts the program from the beginning, which gets the parameter.
void OS_ResetSystem(u32 parameter)
{
    if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT)
        OS_Terminate();                 // there is no card to load it from
    CARD_LockRom(OS_GetLockID());
    MI_StopDma(0);
    MI_StopDma(1);
    MI_StopDma(2);
    MI_StopDma(3);
    OS_SetIrqMask(OS_IE_FIFO_RECEIVE);
    OS_ResetRequestIrqMask(0xFFFFFFFF);
    OS_RESET_PARAMETER = parameter;
    OSi_SendToPxi(OS_PXI_COMMAND_RESET);
    OSi_DoResetSystem();
}

void OSi_SendToPxi(u16 command)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_OS, OS_PXI_COMMAND(command), false) != PXI_FIFO_SUCCESS) {
    }
}

void OSi_CommonCallback(s32, u32 data, BOOL)
{
    if (OS_PXI_COMMAND_OF(data) == OS_PXI_COMMAND_RESET)
        OSi_IsResetRequested = true;
    else
        OS_Terminate();
}

void OS_InitReset()
{
    if (OSi_IsResetInitialized)
        return;
    OSi_IsResetInitialized = true;
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_OS, MI_PROCESSOR_ARM7)) {
    }
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_OS, OSi_CommonCallback);
}
