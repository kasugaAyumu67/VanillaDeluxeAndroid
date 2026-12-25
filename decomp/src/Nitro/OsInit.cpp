#include "Nitro/Card.hpp"
#include "Nitro/Cp15.hpp"
#include "Nitro/OsInternal.hpp"
#include "Nitro/Pm.hpp"
#include "Nitro/Pxi.hpp"

#define MAIN_ARENA_START 0x021901E0             // after the largest overlay
#define MAIN_ARENA_END 0x023E0000               // from here on the other processor's
#define MAINEX_ARENA_START 0x023E0000
#define MAINEX_ARENA_END 0x02700000
#define ITCM_ARENA_START 0x01FFFFA0
#define ITCM_END 0x02000000
#define SHARED_ARENA_START 0x027FF000
#define SHARED_ARENA_END 0x027FF680
#define WRAM_ARENA 0x037F8000                   // nothing is left

#define OS_ARENA_LO (*(void* (*)[OS_ARENA_MAX])0x027FFDA0)
#define OS_ARENA_HI (*(void* (*)[OS_ARENA_MAX])0x027FFDC4)

extern "C" {
void MI_Init();
void CTRDG_Init();

BOOL OSi_IsArenaInitialized;
BOOL OSi_MainExArenaEnabled;
}

void OS_Init()
{
    OS_InitArena();
    PXI_Init();
    OS_InitLock();
    OS_InitArenaEx();
    OS_InitIrqTable();
    OS_SetIrqStackChecker();
    OS_InitException();
    MI_Init();
    OS_InitVAlarm();
    OSi_InitVramExclusive();
    OS_InitThread();
    OS_InitReset();
    CTRDG_Init();
    CARD_Init();
    PM_Init();
}

static inline u32 roundUp(u32 value, u32 alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

void* OS_AllocFromArenaLo(s32 id, u32 size, u32 align)
{
    void* free = OS_GetArenaLo(id);
    if (free == NULL)
        return NULL;
    u32 start = roundUp((u32)free, align);
    u32 end = roundUp(start + size, align);
    if (end > (u32)OS_GetArenaHi(id))
        return NULL;
    OS_SetArenaLo(id, (void*)end);
    return (void*)start;
}

void OS_SetArenaLo(s32 id, void* address)
{
    OS_ARENA_LO[id] = address;
}

void OS_SetArenaHi(s32 id, void* address)
{
    OS_ARENA_HI[id] = address;
}

void* OS_GetInitArenaLo(s32 id)
{
    switch (id) {
    case OS_ARENA_MAIN:
        return (void*)MAIN_ARENA_START;
    case OS_ARENA_MAINEX:
        return OSi_HasMainEx() ? (void*)MAINEX_ARENA_START : NULL;
    case OS_ARENA_ITCM:
        return (void*)ITCM_ARENA_START;
    case OS_ARENA_DTCM:
        return (void*)OS_DTCM_ARENA_START;
    case OS_ARENA_SHARED:
        return (void*)SHARED_ARENA_START;
    case OS_ARENA_WRAM_MAIN:
        return (void*)WRAM_ARENA;
    default:
        return NULL;
    }
}

void* OS_GetInitArenaHi(s32 id)
{
    switch (id) {
    case OS_ARENA_MAIN:
        return (void*)MAIN_ARENA_END;
    case OS_ARENA_MAINEX:
        return OSi_HasMainEx() ? (void*)MAINEX_ARENA_END : NULL;
    case OS_ARENA_ITCM:
        return (void*)ITCM_END;
    case OS_ARENA_DTCM:
        return (void*)OS_DTCM_ARENA_START;      // empty: the main thread's stack has the rest
    case OS_ARENA_SHARED:
        return (void*)SHARED_ARENA_END;
    case OS_ARENA_WRAM_MAIN:
        return (void*)WRAM_ARENA;
    default:
        return NULL;
    }
}

void* OS_GetArenaLo(s32 id)
{
    return OS_ARENA_LO[id];
}

void* OS_GetArenaHi(s32 id)
{
    return OS_ARENA_HI[id];
}

void OS_InitArenaEx()
{
    OS_SetArenaHi(OS_ARENA_MAINEX, OS_GetInitArenaHi(OS_ARENA_MAINEX));
    OS_SetArenaLo(OS_ARENA_MAINEX, OS_GetInitArenaLo(OS_ARENA_MAINEX));
    if (!OSi_HasMainEx()) {
        OS_SetProtectionRegion1(OS_PROTECTION_REGION(OS_MAIN_MEMORY, OS_PROTECTION_4MB));
        OS_SetProtectionRegion2(OS_PROTECTION_REGION(MAINEX_ARENA_START, OS_PROTECTION_128KB));
    }
}

static inline void initArena(s32 id)
{
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
}

void OS_InitArena()
{
    if (OSi_IsArenaInitialized)
        return;
    OSi_IsArenaInitialized = true;
    initArena(OS_ARENA_MAIN);
    OS_SetArenaLo(OS_ARENA_MAINEX, NULL);       // OS_InitArenaEx does it when the size of the memory is known
    OS_SetArenaHi(OS_ARENA_MAINEX, NULL);
    initArena(OS_ARENA_ITCM);
    initArena(OS_ARENA_DTCM);
    initArena(OS_ARENA_SHARED);
    initArena(OS_ARENA_WRAM_MAIN);
}
