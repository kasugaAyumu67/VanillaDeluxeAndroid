// The Game Boy Advance slot: which cartridge was in it at the start, and whether it still is.
#include "Nitro/Ctrdg.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Pxi.hpp"

#define CARTRIDGE ((const volatile CTRDGHeader*)0x08000000)
#define CARTRIDGE_DEVICE_ID (*(const volatile u16*)0x0801FFFE)     // of what isn't a ROM
#define BIOS_LOGO ((const void*)0xFFFF0020)
#define DMA_CHANNEL 1

// How the slot and the main memory are used.
#define REG_EXMEMCNT (*(volatile u16*)0x04000204)
#define EXMEMCNT_FIRST_CYCLE_SHIFT 2
#define EXMEMCNT_FIRST_CYCLE_MASK (3 << EXMEMCNT_FIRST_CYCLE_SHIFT)
#define EXMEMCNT_SECOND_CYCLE_SHIFT 4
#define EXMEMCNT_SECOND_CYCLE_MASK (1 << EXMEMCNT_SECOND_CYCLE_SHIFT)
#define EXMEMCNT_ARM7_FIRST_SHIFT 15                                // in the main memory
#define EXMEMCNT_ARM7_FIRST_MASK (1 << EXMEMCNT_ARM7_FIRST_SHIFT)
#define FIRST_CYCLE_18 3                                            // the slowest
#define SECOND_CYCLE_6 0

#define REG_POSTFLG (*(volatile u16*)0x04000300)                    // bit 0: the console has started

#define ARM9_LOCK_ID 0x40                                           // the numbers of its locks have this bit
#define SVC_CPU_CLEAR_WORDS(size) (0x05000000 | (size) / 4)

// Messages to and from the other processor.
#define COMMAND_MASK 0x3F
#define COMMAND_INIT_MODULE_INFO 1
#define COMMAND_TERMINATE 2
#define COMMAND_PULLED_OUT 17
#define COMMAND_PARAMETER(address) ((((u32)(address) - OS_MAIN_MEMORY) >> 5) << 6)

struct CTRDGWork {
    u16 isModuleInfoReady;
    u16 lockID;
};

struct CTRDGLockInfo {
    BOOL isLockedBefore;            // this processor had the slot already
    u32 interrupts;
};

struct CTRDGRomCycle {
    u32 first;
    u32 second;
};

extern "C" {
volatile CTRDGWork CTRDGi_Work;
BOOL CTRDGi_IsModuleInfoRequested;
BOOL CTRDGi_IsInitialized;
CTRDGPulledOutCallback CTRDGi_UserPulledOutCallback;
CTRDGHeader CTRDGi_Header;

void CTRDGi_SendtoPxi(u32 data)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG, data, false) != PXI_FIFO_SUCCESS)
        SVC_WaitByLoop(1);
}

void CTRDGi_UnlockByProcessor(u16 lockID, CTRDGLockInfo* info)
{
    if (!info->isLockedBefore)
        OS_UnLockCartridge(lockID);
    OS_RestoreInterrupts(info->interrupts);
}

// Interrupts stay off until it is unlocked.
void CTRDGi_LockByProcessor(u16 lockID, CTRDGLockInfo* info)
{
    for (;;) {
        info->interrupts = OS_DisableInterrupts();
        info->isLockedBefore = OS_ReadOwnerOfLockWord(OS_CARTRIDGE_LOCK_WORD) & ARM9_LOCK_ID;
        if (info->isLockedBefore)
            break;
        if (OS_TryLockCartridge(lockID) == 0)
            break;
        OS_RestoreInterrupts(info->interrupts);
        SVC_WaitByLoop(1);
    }
}

void CTRDGi_RestoreAccessCycle(const CTRDGRomCycle* cycle)
{
    REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_FIRST_CYCLE_MASK) | cycle->first << EXMEMCNT_FIRST_CYCLE_SHIFT;
    REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_SECOND_CYCLE_MASK) | cycle->second << EXMEMCNT_SECOND_CYCLE_SHIFT;
}

// So slow that any cartridge can be read. Gives how it was before.
void CTRDGi_ChangeLatestAccessCycle(CTRDGRomCycle* before)
{
    before->first = (REG_EXMEMCNT & EXMEMCNT_FIRST_CYCLE_MASK) >> EXMEMCNT_FIRST_CYCLE_SHIFT;
    before->second = (REG_EXMEMCNT & EXMEMCNT_SECOND_CYCLE_MASK) >> EXMEMCNT_SECOND_CYCLE_SHIFT;
    REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_FIRST_CYCLE_MASK) | FIRST_CYCLE_18 << EXMEMCNT_FIRST_CYCLE_SHIFT;
    REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_SECOND_CYCLE_MASK) | SECOND_CYCLE_6 << EXMEMCNT_SECOND_CYCLE_SHIFT;
}

BOOL CTRDG_IsExisting()
{
    volatile CTRDGModuleInfo* info = CTRDG_MODULE_INFO;
    BOOL isExisting = true;
    if (info->moduleID == CTRDG_MODULE_NONE)
        return false;
    if (info->isPulledOut == true)
        return false;

    CTRDGLockInfo lock;
    CTRDGRomCycle cycle;
    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, &lock);
    CTRDGi_ChangeLatestAccessCycle(&cycle);
    BOOL isRom = CARTRIDGE->isRom == CTRDG_IS_ROM;
    if ((isRom && info->moduleID != CARTRIDGE->moduleID) || (!isRom && info->moduleID != CARTRIDGE_DEVICE_ID)
        || (info->gameCode != CARTRIDGE->gameCode && info->isGameCartridge)) {
        isExisting = false;
        info->isPulledOut = true;
    }
    CTRDGi_RestoreAccessCycle(&cycle);
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, &lock);
    return isExisting;
}

void CTRDGi_InitCommon()
{
    u32 zero = 0;
    SVC_CpuClear(&zero, (void*)&CTRDGi_Work, SVC_CPU_CLEAR_WORDS(sizeof(CTRDGi_Work)));
    CTRDGi_Work.lockID = OS_GetLockID();
}

void CTRDG_TerminateForPulledOut()
{
    CTRDGi_SendtoPxi(COMMAND_TERMINATE);
    OS_Terminate();
}

void CTRDGi_PulledOutCallback(s32 tag, u32 data, BOOL error)
{
    if ((data & COMMAND_MASK) == COMMAND_PULLED_OUT) {
        BOOL isTerminated = false;
        if (CTRDGi_UserPulledOutCallback != NULL)
            isTerminated = CTRDGi_UserPulledOutCallback();
        if (isTerminated)
            CTRDG_TerminateForPulledOut();
    } else {
        OS_Terminate();
    }
}

void CTRDGi_CallbackForInitModuleInfo(s32 tag, u32 data, BOOL error)
{
    if ((data & COMMAND_MASK) == COMMAND_INIT_MODULE_INFO)
        CTRDGi_Work.isModuleInfoReady = true;
    else
        OS_Terminate();
}

void CTRDGi_InitModuleInfo()
{
    if (CTRDGi_IsModuleInfoRequested)
        return;
    CTRDGi_IsModuleInfoRequested = true;
    if (!(REG_POSTFLG & 1))
        return;

    u32 mask = OS_SetIrqMask(OS_IE_FIFO_RECV);
    u16 isIrqEnabled = REG_IME;
    REG_IME = 1;

    CTRDGLockInfo lock;
    CTRDGRomCycle cycle;
    CTRDGi_LockByProcessor(CTRDGi_Work.lockID, &lock);
    s32 isArm7First = (REG_EXMEMCNT & EXMEMCNT_ARM7_FIRST_MASK) >> EXMEMCNT_ARM7_FIRST_SHIFT;
    CTRDGi_ChangeLatestAccessCycle(&cycle);
    REG_EXMEMCNT &= ~EXMEMCNT_ARM7_FIRST_MASK;
    DC_InvalidateRange((u8*)&CTRDGi_Header + 0x80, 0x40);
    MI_DmaCopy16(DMA_CHANNEL, (const u8*)CARTRIDGE + 0x80, (u8*)&CTRDGi_Header + 0x80, 0x40);
    REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_ARM7_FIRST_MASK) | isArm7First << EXMEMCNT_ARM7_FIRST_SHIFT;
    CTRDGi_RestoreAccessCycle(&cycle);
    CTRDGi_UnlockByProcessor(CTRDGi_Work.lockID, &lock);

    volatile CTRDGModuleInfo* info = CTRDG_MODULE_INFO;
    info->moduleID = CTRDGi_Header.moduleID;
    for (s32 i = 0; i < 3; i++)
        info->exMakerCode[i] = CTRDGi_Header.exMakerCode[i];
    info->makerCode = CTRDGi_Header.makerCode;
    info->gameCode = CTRDGi_Header.gameCode;

    // The other processor compares the cartridge with it: only a game has the logo.
    MIi_CpuCopy32(BIOS_LOGO, CTRDGi_Header.logo, sizeof(CTRDGi_Header.logo));
    DC_FlushAll();
    CTRDGi_SendtoPxi(COMMAND_PARAMETER(&CTRDGi_Header) | COMMAND_INIT_MODULE_INFO);
    while (CTRDGi_Work.isModuleInfoReady != true)
        SVC_WaitByLoop(1);

    REG_IME = isIrqEnabled;
    OS_SetIrqMask(mask);
}

void CTRDG_Init()
{
    if (CTRDGi_IsInitialized)
        return;
    CTRDGi_IsInitialized = true;
    CTRDGi_InitCommon();
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_CTRDG, MI_PROCESSOR_ARM7))
        ;
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, CTRDGi_CallbackForInitModuleInfo);
    CTRDGi_InitModuleInfo();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, NULL);
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CTRDG, CTRDGi_PulledOutCallback);
    CTRDGi_UserPulledOutCallback = NULL;
}

}
