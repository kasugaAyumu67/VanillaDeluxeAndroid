#include "Nitro/Mi.hpp"
#include "Nitro/OsInternal.hpp"

#define REG_EXMEMCNT (*(volatile u16*)0x04000204)
#define EXMEMCNT_CARD_ARM7 0x800                // which processor has the bus
#define EXMEMCNT_CARTRIDGE_ARM7 0x80

// A bit for each id that is free, the highest for the first.
#define LOCK_ID_BITS ((volatile u32*)0x027FFFB0)
#define LOCK_ID_FIRST 0x40
#define LOCK_ID_SECOND_WORD 0x60

#define WAIT_LOOPS 0x400

#define LOCK_ID_PROGRAM 0x7E                    // the two that are never given out
#define LOCK_ID_MAIN 0x7F
#define FIRST_LOCK_WORDS ((OSLockWord*)0x027FFFC0)          // others, and the card's
#define FIRST_LOCK_WORD_COUNT 5

extern "C" {
s32 OSi_DoLockByWord(u16 id, OSLockWord* word, void (*allocate)(), BOOL withFiq);
s32 OSi_DoTryLockByWord(u16 id, OSLockWord* word, void (*allocate)(), BOOL withFiq);
s32 OSi_DoUnlockByWord(u16 id, OSLockWord* word, void (*free)(), BOOL withFiq);
void OSi_AllocateCartridgeBus();
void OSi_FreeCartridgeBus();
void OSi_AllocateCardBus();
void OSi_FreeCardBus();

BOOL OSi_IsLockInitialized;
}

static inline u32 disableInterrupts(BOOL withFiq)
{
    return withFiq ? OS_DisableInterrupts_IrqAndFiq() : OS_DisableInterrupts();
}

static inline void restoreInterrupts(u32 state, BOOL withFiq)
{
    if (withFiq)
        OS_RestoreInterrupts_IrqAndFiq(state);
    else
        OS_RestoreInterrupts(state);
}

s32 OS_UnLockCartridge(u16 id)
{
    return OS_UnlockCartridge(id);
}

s32 OS_GetLockID()
{
    volatile u32* bits = LOCK_ID_BITS;
    s32 first = LOCK_ID_FIRST;
    s32 bit = __builtin_clz(*bits);
    if (*bits == 0) {
        bits++;
        first = LOCK_ID_SECOND_WORD;
        if (*bits == 0)
            return OS_LOCK_ID_ERROR;
        bit = __builtin_clz(*bits);
    }
    *bits &= ~(0x80000000 >> bit);
    return first + bit;
}

void OS_ReleaseLockID(u16 id)
{
    if (id >= LOCK_ID_SECOND_WORD)
        LOCK_ID_BITS[1] |= 0x80000000 >> (id - LOCK_ID_SECOND_WORD);
    else
        LOCK_ID_BITS[0] |= 0x80000000 >> (id - LOCK_ID_FIRST);
}

u16 OS_ReadOwnerOfLockWord(const OSLockWord* word)
{
    return word->ownerID;
}

void OSi_FreeCardBus()
{
    REG_EXMEMCNT |= EXMEMCNT_CARD_ARM7;
}

void OSi_AllocateCardBus()
{
    REG_EXMEMCNT &= ~EXMEMCNT_CARD_ARM7;
}

s32 OS_UnlockCard(u16 id)
{
    return OS_UnlockByWord(id, OS_CARD_LOCK_WORD, OSi_FreeCardBus);
}

s32 OS_LockCard(u16 id)
{
    return OS_LockByWord(id, OS_CARD_LOCK_WORD, OSi_AllocateCardBus);
}

void OSi_FreeCartridgeBus()
{
    REG_EXMEMCNT |= EXMEMCNT_CARTRIDGE_ARM7;
}

void OSi_AllocateCartridgeBus()
{
    REG_EXMEMCNT &= ~EXMEMCNT_CARTRIDGE_ARM7;
}

s32 OS_TryLockCartridge(u16 id)
{
    return OSi_DoTryLockByWord(id, OS_CARTRIDGE_LOCK_WORD, OSi_AllocateCartridgeBus, true);
}

s32 OS_UnlockCartridge(u16 id)
{
    return OSi_DoUnlockByWord(id, OS_CARTRIDGE_LOCK_WORD, OSi_FreeCartridgeBus, true);
}

s32 OSi_DoTryLockByWord(u16 id, OSLockWord* word, void (*allocate)(), BOOL withFiq)
{
    u32 state = disableInterrupts(withFiq);
    s32 before = MI_SwapWord(id, &word->lockFlag);
    if (before == 0) {
        if (allocate != NULL)
            allocate();
        word->ownerID = id;
    }
    restoreInterrupts(state, withFiq);
    return before;
}

s32 OS_UnlockByWord(u16 id, OSLockWord* word, void (*free)())
{
    return OSi_DoUnlockByWord(id, word, free, false);
}

s32 OSi_DoUnlockByWord(u16 id, OSLockWord* word, void (*free)(), BOOL withFiq)
{
    if (id != word->ownerID)
        return OS_UNLOCK_NOT_OWNER;
    u32 state = disableInterrupts(withFiq);
    word->ownerID = 0;
    if (free != NULL)
        free();
    word->lockFlag = 0;
    restoreInterrupts(state, withFiq);
    return 0;
}

s32 OS_LockByWord(u16 id, OSLockWord* word, void (*allocate)())
{
    return OSi_DoLockByWord(id, word, allocate, false);
}

s32 OSi_DoLockByWord(u16 id, OSLockWord* word, void (*allocate)(), BOOL withFiq)
{
    s32 owner;
    while ((owner = OSi_DoTryLockByWord(id, word, allocate, withFiq)) > 0)
        SVC_WaitByLoop(WAIT_LOOPS);
    return owner;
}

// The cartridges are the other processor's until somebody locks them here.
void OS_InitLock()
{
    if (OSi_IsLockInitialized)
        return;
    OSi_IsLockInitialized = true;
    volatile OSLockWord* word = OS_INIT_LOCK_WORD;
    word->lockFlag = 0;
    OS_LockByWord(LOCK_ID_PROGRAM, OS_INIT_LOCK_WORD, NULL);
    while (word->extension != 0)          // the other processor's
        SVC_WaitByLoop(WAIT_LOOPS);
    LOCK_ID_BITS[0] = 0xFFFFFFFF;
    LOCK_ID_BITS[1] = 0xFFFF0000;
    MI_CpuClear32(FIRST_LOCK_WORDS, FIRST_LOCK_WORD_COUNT * sizeof(OSLockWord));
    REG_EXMEMCNT |= EXMEMCNT_CARD_ARM7;
    REG_EXMEMCNT |= EXMEMCNT_CARTRIDGE_ARM7;
    OS_UnlockByWord(LOCK_ID_PROGRAM, OS_INIT_LOCK_WORD, NULL);
    OS_LockByWord(LOCK_ID_MAIN, OS_INIT_LOCK_WORD, NULL);
}
