#include "Runtime/Stdio.hpp"
#include "Runtime/Stdlib.hpp"

// Calls to a debugger that watches the program (ARM's "semihosting"): the operation in r0, its argument in r1. Without a
// debugger they are calls of a BIOS function that doesn't exist.

// 3: writes the character at the address
__attribute__((naked)) void sys_writec(const char* character)
{
    asm("push {lr}\n"
        "mov r1, r0\n"
        "mov r0, #3\n"
        "swi 0x123456\n"
        "pop {pc}");
}

// 7: waits for a key
__attribute__((naked)) int sys_readc()
{
    asm("push {lr}\n"
        "mov r1, #0\n"
        "mov r0, #7\n"
        "swi 0x123456\n"
        "pop {pc}");
}

// 0x18: the program is over
__attribute__((naked)) void sys_exit()
{
    asm("mov r1, #0\n"
        "mov r0, #0x18\n"
        "swi 0x123456\n"
        "bx lr");
}

void _ExitProcess()
{
    sys_exit();
}

s32 __close_console(u32 handle)
{
    return 0;
}

s32 __write_console(u32 handle, char* buffer, u32* size, void* argument)
{
    u32 count = *size;
    for (u32 i = 0; i < count; i++)
        sys_writec(&buffer[i]);
    return 0;
}

// Up to the end of the line.
s32 __read_console(u32 handle, char* buffer, u32* size, void* argument)
{
    u32 count = *size;
    for (u32 i = 0; i < count; i++) {
        buffer[i] = sys_readc();
        if (buffer[i] == '\r' || buffer[i] == '\n') {
            *size = i + 1;
            break;
        }
    }
    return 0;
}
