#pragma once

// What the PC build (NSMB_PC) puts in the place of the DS's CPU. The game runs as x86-64 code with 32-bit pointers, in memory
// at the DS's own addresses; pc/host is the program around it, with the console's other hardware.
#include "Types.hpp"

// Bits of PC_status, the ARM's status register: what of it the SDK looks at.
#define PC_STATUS_IRQ_OFF 0x80

extern "C" {
struct PCSprite {               // what each of a screen's 128 sprites belongs to
    u32 owner;                  // PC_owner
    s16 x;                      // where its picture was drawn
    s16 y;
    u32 picture;                // the how many-eth its owner drew in the frame
};

struct PCShared {               // what both sides see; pc/host/game_host.cpp has the same
    u32 irq;                    // an interrupt waits that the game has switched on
    u32 spin;                   // reads of variables that others change, until the console gets some time
    u32 frame;
    u32 turnOver;               // it is the console's turn
    u32 values[60];             // PCValue: what the program tells the game's PC code (PC/Values.hpp)
    PCSprite sprites[2][128];   // of the main screen and the lower one, as they were loaded last
};
extern PCShared PC_shared;
extern u32 PC_status;

// The hardware, by address: registers, palettes, video memory, sprites, cartridge. tools/pc/xcc.py turns every volatile access
// of the game into one of these.
u8 PC_read8(u32 address);
u16 PC_read16(u32 address);
u32 PC_read32(u32 address);
u64 PC_read64(u32 address);
void PC_write8(u32 address, u8 value);
void PC_write16(u32 address, u16 value);
void PC_write32(u32 address, u32 value);
void PC_write64(u32 address, u64 value);

void PC_takeInterrupts();       // runs the handlers of those that wait
void PC_halt();                 // until an interrupt comes
void PC_wait(u32 cycles);       // of the ARM9
void PC_reset(u32 parameter);
void PC_stop(const char* why);  // the game can't go on
void PC_log(const char* text);
void PC_releaseStack(void* context);
}

inline bool PC_isHardware(u32 address) { return address - 0x04000000 < 0x06000000; }

inline void PC_poll()
{
    if (PC_shared.irq && !(PC_status & PC_STATUS_IRQ_OFF))
        PC_takeInterrupts();
}
