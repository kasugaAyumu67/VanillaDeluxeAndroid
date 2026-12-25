#include "Nitro/Cp15.hpp"
#include "Nitro/Os.hpp"

// What the program does before NitroMain.

#define DTCM_START 0x027E0000
#define IRQ_STACK_SIZE 0x600
#define SVC_STACK_BOTTOM 0x027E3FC0             // of the mode the BIOS uses
#define IRQ_STACK_BOTTOM 0x027E3F80

#define PALETTES 0x05000000                     // both engines' 0x400 bytes
#define SPRITES 0x07000000
#define SPRITE_OFF 0x200
#define OS_IRQ_HANDLER (*(volatile u32*)0x027E3FFC)
#define OS_DMA_CLEAR_WORK (*(volatile u32*)0x027FFF9C)

// The compressed program stands at the front of the place it unpacks to, with this at its end.
struct CompressedFooter {
    u32 sizes;                          // of what is compressed; 8 bits on top: of the part at its end that isn't data
    u32 growth;
};

struct AutoloadBlock {                  // what goes to the CPU's fast memories
    u32 address;
    u32 size;
    u32 bssSize;
};

struct ModuleParams {
    const AutoloadBlock* autoloadList;
    const AutoloadBlock* autoloadListEnd;
    const u32* autoloadData;
    u32* bssStart;
    u32* bssEnd;
    void* compressedEnd;                // NULL when it isn't compressed (any more)
    u32 sdkVersion;
    u32 mark[2];
};

extern "C" {
extern const ModuleParams INITi_ModuleParams;

void INITi_CpuClear32(u32 value, void* to, u32 size);
void MIi_UncompressBackward(void* end);
void INITi_DoAutoload();
void INITi_AutoloadDone();
void INITi_SetUpProtectionUnit();
void _fp_init();
void NitroStartUp();
void __call_static_initializers();
void NitroMain();
}

// Code was written there: neither cache may hold what was in its place.
static inline void flushCaches(u32 start, u32 end)
{
    u32 address = start & ~(CP15_CACHE_LINE_SIZE - 1);
    do {
        CP15_WaitWriteBufferEmpty();
        CP15_InvalidateInstructionLine(address);
        CP15_FlushDataLine(address);
        address += CP15_CACHE_LINE_SIZE;
    } while ((s32)address < (s32)end);
}

// The part of _start that has its stacks. NitroMain doesn't come back; it would to the BIOS.
static void __attribute__((used)) start()
{
    INITi_CpuClear32(0, (void*)DTCM_START, OS_DTCM_SIZE);
    INITi_CpuClear32(0, (void*)PALETTES, 0x400);
    INITi_CpuClear32(SPRITE_OFF, (void*)SPRITES, 0x400);
    MIi_UncompressBackward(INITi_ModuleParams.compressedEnd);
    INITi_DoAutoload();

    u32* bssStart = INITi_ModuleParams.bssStart;
    u32* bssEnd = INITi_ModuleParams.bssEnd;
    for (u32* word = bssStart; word < bssEnd; word++)
        *word = 0;
    flushCaches((u32)bssStart, (u32)bssEnd);

    OS_DMA_CLEAR_WORK = 0;
    OS_IRQ_HANDLER = (u32)OS_IrqHandler;
    _fp_init();
    NitroStartUp();
    __call_static_initializers();
}

// Three modes of the CPU have their own stack: the supervisor's, the interrupts' and the one everything else runs in.
extern "C" __attribute__((naked)) void _start()
{
    asm("mov r12, #0x04000000\n"
        "str r12, [r12, #0x208]\n"      // no interrupts
        "bl INITi_SetUpProtectionUnit\n"
        "msr cpsr_c, #0x13\n"
        "ldr sp, =%c0\n"
        "msr cpsr_c, #0x12\n"
        "ldr sp, =%c1\n"
        "msr cpsr_fsxc, #0x1F\n"
        "ldr sp, =%c2\n"
        "bl %c3\n"
        "ldr r1, =NitroMain\n"
        "ldr lr, =0xFFFF0000\n"
        "bx r1"
        : : "i"(SVC_STACK_BOTTOM), "i"(IRQ_STACK_BOTTOM - 4), "i"(IRQ_STACK_BOTTOM - IRQ_STACK_SIZE - 4), "i"(start));
}

void INITi_CpuClear32(u32 value, void* to, u32 size)
{
    s32 end = (s32)to + size;
    for (s32 address = (s32)to; address < end; address += 4)
        *(u32*)address = value;
}

// From the end to the front, so that the program can unpack over itself. A set bit: a length, and how far behind the bytes
// are that come again.
void MIi_UncompressBackward(void* end)
{
    if (end == NULL)
        return;
    const CompressedFooter* footer = (const CompressedFooter*)end - 1;
    u8* to = (u8*)end + footer->growth;
    const u8* from = (const u8*)end - (footer->sizes >> 24);
    const u8* start = (const u8*)end - (footer->sizes & 0xFFFFFF);
    u32 unpackedEnd = (u32)to;

    u32 bits = 0;
    for (s32 left = 0; from > start; left--, bits <<= 1) {
        if (left == 0) {
            bits = *--from;
            left = 8;
        }
        if (!(bits & 0x80)) {
            *--to = *--from;
            continue;
        }
        u32 high = *--from;
        u32 low = *--from;
        s32 count = (high >> 4) + 3;
        u32 distance = ((high << 8 | low) & 0xFFF) + 3;
        do {
            to--;
            *to = to[distance];
        } while (--count > 0);
    }
    flushCaches((u32)start, unpackedEnd);
}

void INITi_DoAutoload()
{
    const u32* from = INITi_ModuleParams.autoloadData;
    const AutoloadBlock* block = INITi_ModuleParams.autoloadList;
    for (; block != INITi_ModuleParams.autoloadListEnd; block++) {
        u32 start = block->address;             // the last part goes where this list is: no going back to it
        u32 at = start;
        u32 end = start + block->size;
        for (; (s32)(at - end) < 0; at += 4)
            *(u32*)at = *from++;
        end = at + block->bssSize;
        for (; at < end; at += 4)
            *(u32*)at = 0;
        flushCaches(start, end);
    }
    INITi_AutoloadDone();
}

void INITi_AutoloadDone()
{
}

// ---------------------------------------------------------------- the protection unit

// Up to eight regions, where a later one goes over an earlier one. The size is a power of 2.
#define REGION(base, sizeLog2) ((base) | ((sizeLog2) - 1) << 1 | 1)

#define BIT_FOR_REGION(n) (1 << (n))
#define ACCESS(n, what) ((u32)(what) << (n) * 4)
#define ACCESS_FULL 1                           // for the program; the other values are for code that has fewer rights
#define ACCESS_READ_ONLY 5

#define CONTROL_PROTECTION 1
#define CONTROL_DATA_CACHE 4
#define CONTROL_ALWAYS_SET 0x78
#define CONTROL_INSTRUCTION_CACHE 0x1000
#define CONTROL_HIGH_VECTORS 0x2000             // the BIOS is at the end of memory
#define CONTROL_ROUND_ROBIN 0x4000
#define CONTROL_THUMB_LOAD_OFF 0x8000
#define CONTROL_DTCM 0x10000
#define CONTROL_DTCM_LOAD_MODE 0x20000
#define CONTROL_ITCM 0x40000
#define CONTROL_ITCM_LOAD_MODE 0x80000

// Main memory and the BIOS go through the caches, and what is written to main memory through the write buffer.
void INITi_SetUpProtectionUnit()
{
    u32 control;
    CP15_READ(1, 0, 0, control);
    control &= ~(CONTROL_PROTECTION | CONTROL_DATA_CACHE | CONTROL_INSTRUCTION_CACHE | CONTROL_THUMB_LOAD_OFF | CONTROL_DTCM
                 | CONTROL_DTCM_LOAD_MODE | CONTROL_ITCM | CONTROL_ITCM_LOAD_MODE);
    CP15_WRITE(1, 0, 0, control);
    CP15_InvalidateInstructionCache();
    CP15_InvalidateDataCache();
    CP15_WaitWriteBufferEmpty();

    CP15_WRITE(6, 0, 0, REGION(0x04000000, 26));    // the hardware's registers and video memory
    CP15_WRITE(6, 1, 0, REGION(0x02000000, 23));    // main memory
    CP15_WRITE(6, 2, 0, REGION(0x027E0000, 17));    // its part shared with the other processor
    CP15_WRITE(6, 3, 0, REGION(0x08000000, 27));    // the cartridge
    CP15_WRITE(6, 4, 0, REGION(DTCM_START, 14));
    CP15_WRITE(6, 5, 0, REGION(0x01000000, 24));    // ITCM
    CP15_WRITE(6, 6, 0, REGION(0xFFFF0000, 15));    // the BIOS
    CP15_WRITE(6, 7, 0, REGION(0x027FF000, 12));    // what both processors know of each other
    CP15_WRITE(9, 1, 1, 0x20);                      // ITCM is seen again and again in 32 MB
    CP15_WRITE(9, 1, 0, DTCM_START | 0x0A);         // 16 KB
    CP15_WRITE(2, 0, 1, BIT_FOR_REGION(1) | BIT_FOR_REGION(6));
    CP15_WRITE(2, 0, 0, BIT_FOR_REGION(1) | BIT_FOR_REGION(6));
    CP15_WRITE(3, 0, 0, BIT_FOR_REGION(1));
    // For code, then for data.
    CP15_WRITE(5, 0, 3, ACCESS(0, ACCESS_FULL) | ACCESS(1, ACCESS_FULL) | ACCESS(5, ACCESS_FULL)
               | ACCESS(6, ACCESS_READ_ONLY));
    CP15_WRITE(5, 0, 2, ACCESS(0, ACCESS_FULL) | ACCESS(1, ACCESS_FULL) | ACCESS(3, ACCESS_FULL) | ACCESS(4, ACCESS_FULL)
               | ACCESS(5, ACCESS_FULL) | ACCESS(6, ACCESS_READ_ONLY) | ACCESS(7, ACCESS_FULL));

    CP15_READ(1, 0, 0, control);
    control |= CONTROL_PROTECTION | CONTROL_DATA_CACHE | CONTROL_ALWAYS_SET | CONTROL_INSTRUCTION_CACHE
               | CONTROL_HIGH_VECTORS | CONTROL_ROUND_ROBIN | CONTROL_DTCM | CONTROL_ITCM;
    CP15_WRITE(1, 0, 0, control);
}

void OSi_KeepSymbol(const void*)
{
}
