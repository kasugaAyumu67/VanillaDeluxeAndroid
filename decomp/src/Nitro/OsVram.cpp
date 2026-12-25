#include "Nitro/OsInternal.hpp"

// Who has the banks of the video memory, by the ids of OS_GetLockID. Nothing in the game takes one.

#define VRAM_BANK_COUNT 9

extern "C" {
u32 OsCountZeroBits(u32 value);
void OSi_UnlockVram(u16 banks, u16 lockID);

u32 OSi_LockedVramBanks;                // a bit for each
u16 OSi_VramBankOwners[VRAM_BANK_COUNT];
}

u32 OsCountZeroBits(u32 value)
{
#ifdef NSMB_PC
    return value != 0 ? __builtin_clz(value) : 32;
#else
    u32 count;
    asm("clz %0, %1" : "=r"(count) : "r"(value));       // __builtin_clz isn't defined for 0
    return count;
#endif
}

void OSi_UnlockVram(u16 banks, u16 lockID)
{
    u32 state = OS_DisableInterrupts();
    u32 rest = banks & OSi_LockedVramBanks & ((1 << VRAM_BANK_COUNT) - 1);
    s32 bank;
    while ((bank = 31 - OsCountZeroBits(rest)) >= 0) {
        rest &= ~(1 << bank);
        if (OSi_VramBankOwners[bank] == lockID) {
            OSi_VramBankOwners[bank] = 0;
            OSi_LockedVramBanks &= ~(1 << bank);
        }
    }
    OS_RestoreInterrupts(state);
}

void OSi_InitVramExclusive()
{
    OSi_LockedVramBanks = 0;
    for (s32 i = 0; i < VRAM_BANK_COUNT; i++)
        OSi_VramBankOwners[i] = 0;
}
