#include "Nitro/OsInternal.hpp"

// On what the program runs.

#define OS_BOOT_CHECK (*(volatile u16*)0x027FFC10)          // where the start of the system left its data
#define OS_BOOT_DEBUGGER_1 (*(volatile u16*)0x027FF814)
#define OS_BOOT_DEBUGGER_2 (*(volatile u16*)0x027FFC14)
#define OS_CHIP_TYPE (*(volatile u16*)0x027FFFFA)           // has the size of the memory

#define CARTRIDGE_WORD(index) (((volatile u32*)0x08000000)[index])
#define LOCK_ID_ARM9 0x40                       // in all ids of this processor

extern "C" {
BOOL OSi_IsRunOnDebugger();
u32 OSi_GetDeviceType();

s32 OSi_ConsoleType = -1;                       // not looked yet
}

BOOL OSi_IsRunOnDebugger()
{
    u16 debugger = OS_BOOT_CHECK == 0 ? OS_BOOT_DEBUGGER_1 : OS_BOOT_DEBUGGER_2;
    return debugger == 1;
}

// Development cards that start from the cartridge's place begin with the company's name.
u32 OSi_GetDeviceType()
{
    u16 id = OS_GetLockID();
    u32 type = 0;
    bool isDone = false;
    do {
        s32 owner = -1;
        u32 state = OS_DisableInterrupts();
        if ((OS_ReadOwnerOfLockWord(OS_CARTRIDGE_LOCK_WORD) & LOCK_ID_ARM9)
            || (owner = OS_TryLockCartridge(id)) == 0) {
            bool isDevCard = CARTRIDGE_WORD(0) == ('N' | 'I' << 8 | 'N' << 16 | 'T' << 24)
                          && CARTRIDGE_WORD(1) == ('E' | 'N' << 8 | 'D' << 16 | 'O' << 24);
            type = isDevCard ? OS_CONSOLE_DEV_CARD : OS_CONSOLE_CARD;
            if (owner == 0) {
                OS_UnlockCartridge(id);
                isDone = true;
            }
        }
        OS_RestoreInterrupts(state);
    } while (!isDone);
    return type;
}

u32 OS_GetConsoleType()
{
    if (OSi_ConsoleType == -1) {
        u32 type = OSi_GetDeviceType();
        if (OS_IsRunOnEmulator())
            type |= OS_CONSOLE_EMULATOR;
        else if (OSi_IsRunOnDebugger())
            type |= OS_CONSOLE_DEBUGGER;
        else if (type & OS_CONSOLE_DEV_CARD)
            type |= OS_CONSOLE_DEV_KIT;
        else
            type |= OS_CONSOLE_RETAIL;
        OSi_ConsoleType = type | OS_CHIP_TYPE;
    }
    return OSi_ConsoleType;
}
