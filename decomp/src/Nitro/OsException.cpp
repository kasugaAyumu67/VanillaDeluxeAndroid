#include "Nitro/OsInternal.hpp"

// What happens when the program does something that the CPU can't: the BIOS jumps to the handler here.
//
// OSi_ExceptionHandler and OSi_SetExContext are only assembly. The handler goes to the debugger's when there is one, and
// takes the end of the memory before the program as its stack. After an undefined instruction or a forbidden access it calls
// OSi_GetAndDisplayContext; then it stays in a loop for good, or goes back to the debugger. OSi_SetExContext fills
// OSi_ExContext in: the registers as they are, those that the BIOS has put on its stack, and, in the mode the program was in,
// the stack pointer and return address.

#define OS_EXCEPTION_HANDLER (*(volatile u32*)0x027FFD9C)       // where the BIOS jumps to
#define OS_EXCEPTION_HANDLER_DTCM (*(volatile u32*)0x027E3FDC)
#define DEBUGGER_HANDLER_START 0x02600000
#define DEBUGGER_HANDLER_END 0x02800000

#define PSR_IRQ_OFF 0x80

struct OSiExContext {
    OSContext context;
    u32 cp15Control;
    u32 unk68;
    u32 isFrameOdd;                         // the low bit of the BIOS's stack pointer
    u32 frame;
    u32 cpsr;
    u32 unk78;
    u32 spsr;
};
CHECK_SIZEOF(OSiExContext, 0x80);

extern "C" {
void OSi_ExceptionHandler();
void OSi_GetAndDisplayContext();
void OSi_SetExContext();
void OSi_DisplayExContext();

OSExceptionHandler OSi_UserExceptionHandler;
void* OSi_UserExceptionHandlerArg;
u32 OSi_DebuggerHandler;
OSiExContext OSi_ExContext;
}

void OSi_GetAndDisplayContext()
{
    OSi_SetExContext();
    OSi_DisplayExContext();
}

// The mode's stack pointer becomes this one's.
static inline void switchToSystemMode()
{
    asm volatile(
        "mov r0, sp\n"
        "msr cpsr_fsxc, %0\n"
        "mov sp, r0"
        : : "r"(PSR_IRQ_OFF | OS_PROCMODE_SYS) : "r0", "memory");
}

void OSi_DisplayExContext()
{
    if (OSi_UserExceptionHandler == NULL)
        return;
    switchToSystemMode();
    OS_EnableProtectionUnit();
    ((void (*)(void*, void*))OSi_UserExceptionHandler)(&OSi_ExContext, OSi_UserExceptionHandlerArg);
    OS_DisableProtectionUnit();
}

void OS_SetUserExceptionHandler(OSExceptionHandler handler, void* arg)
{
    OSi_UserExceptionHandler = handler;
    OSi_UserExceptionHandlerArg = arg;
}

void OS_InitException()
{
    u32 handler = OS_EXCEPTION_HANDLER;
    OSi_DebuggerHandler = handler >= DEBUGGER_HANDLER_START && handler < DEBUGGER_HANDLER_END ? handler : 0;
    if (OSi_DebuggerHandler == 0 || !(OS_GetConsoleType() & OS_CONSOLE_DEBUGGER)) {
        OS_EXCEPTION_HANDLER = (u32)OSi_ExceptionHandler;
        OS_EXCEPTION_HANDLER_DTCM = (u32)OSi_ExceptionHandler;
    }
    OSi_UserExceptionHandler = NULL;
}
