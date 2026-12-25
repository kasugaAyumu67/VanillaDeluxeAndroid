#include "Nitro/Os.hpp"

// Calls of the BIOS. The start of the program has more of them that nothing here calls (0x04, 0x0D, 0x10, 0x12, 0x14 and
// 0x15), with random bytes between them: a part of the card that is encrypted.

// Fills or copies; the control word has the size and bits for how, 0x05000000 for fills in 32 bits.
__attribute__((naked)) void SVC_CpuClear(const void* from, void* to, u32 control)
{
    asm("swi 0x0B0000\n"
        "bx lr");
}

__attribute__((naked)) void SVC_WaitByLoop(u32 count)
{
    asm("swi 0x030000\n"
        "bx lr");
}
