#pragma once

// The DS SDK's library for the Game Boy Advance slot.
#include "Types.hpp"

// The start of every cartridge.
struct CTRDGHeader {
    u32 startInstruction;
    u8 logo[0x9C];
    char title[12];
    u32 gameCode;
    u16 makerCode;
    u8 isRom;                       // CTRDG_IS_ROM, something else on other devices
    u8 machineCode;
    u8 deviceType;
    u8 exMakerCode[3];
    u8 reservedB8[4];
    u8 softVersion;
    u8 complement;
    u16 moduleID;
};
CHECK_SIZEOF(CTRDGHeader, 0xC0);
#define CTRDG_IS_ROM 0x96

// What was in the slot when the console was turned on. In shared memory.
struct CTRDGModuleInfo {
    u16 moduleID;                   // CTRDG_MODULE_NONE: nothing
    u8 exMakerCode[3];
    u8 isGameCartridge : 1;
    u8 isPulledOut : 1;
    u8 reserved : 6;
    u16 makerCode;
    u32 gameCode;
};
CHECK_SIZEOF(CTRDGModuleInfo, 0xC);
#define CTRDG_MODULE_NONE 0xFFFF
#define CTRDG_MODULE_INFO ((volatile CTRDGModuleInfo*)0x027FFC30)

typedef BOOL (*CTRDGPulledOutCallback)();      // false: the program goes on

extern "C" {
void CTRDG_Init();
BOOL CTRDG_IsExisting();                        // whether it is still the one from the start
void CTRDG_TerminateForPulledOut();
}
