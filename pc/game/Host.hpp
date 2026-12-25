#pragma once

// The program's functions that the game's side calls (pc/host/game_host.cpp fills PC_hostTable in; Context.S jumps there).
#include "PC/Port.hpp"

extern "C" {
u32 PCH_read8(u32 address);
u32 PCH_read16(u32 address);
u32 PCH_read32(u32 address);
void PCH_write8(u32 address, u32 value);
void PCH_write16(u32 address, u32 value);
void PCH_write32(u32 address, u32 value);
// These three stop when it is the console's turn, and return how many bytes are done.
u32 PCH_copySome(u32 from, u32 to, u32 size, u32 unit);     // units of 2 or 4 bytes; at least one side is hardware
u32 PCH_fillSome(u32 value, u32 to, u32 size, u32 unit);
u32 PCH_sendSome(u32 from, u32 to, u32 size);               // words, all to the same register
void PCH_halt();
void PCH_wait(u32 cycles);
void PCH_loadModule(u32 id);                                // its variables as they are at the start
u32 PCH_overlayInfo(u32 id, void* info);                    // 0: no such overlay
void PCH_reset(u32 parameter);
void PCH_stop(const char* why);
void PCH_log(const char* text);
u32 PCH_event(u32 what, u32 a, u32 b, u32 c);
}

inline void PCH_copy(u32 from, u32 to, u32 size, u32 unit)
{
    for (u32 done = 0; done < size;)
        done += PCH_copySome(from + done, to + done, size - done, unit);
}

inline void PCH_fill(u32 value, u32 to, u32 size, u32 unit)
{
    for (u32 done = 0; done < size;)
        done += PCH_fillSome(value, to + done, size - done, unit);
}

inline void PCH_send(u32 from, u32 to, u32 size)
{
    for (u32 done = 0; done < size;)
        done += PCH_sendSome(from + done, to, size - done);
}

// Outside of the DS's memory, for what is made in one go and then copied to video memory.
extern "C" u8 PC_scratch[0x80000];
