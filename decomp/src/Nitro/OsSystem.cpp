#include "Nitro/Os.hpp"

// The CPU's status register: its mode, and the bits that keep interrupts out.
#define PSR_IRQ_OFF 0x80
#define PSR_FIQ_OFF 0x40
#define PSR_MODE_MASK 0x1F

static inline u32 getStatus()
{
    u32 status;
    asm volatile("mrs %0, cpsr" : "=r"(status));
    return status;
}

static inline void setStatus(u32 status)
{
    asm volatile("msr cpsr_c, %0" : : "r"(status) : "memory");
}

// The bits of mask as they were before.
static inline u32 setInterruptBits(u32 mask, u32 bits)
{
    u32 status = getStatus();
    setStatus((status & ~mask) | bits);
    return status & mask;
}

u32 OS_DisableInterrupts()
{
    return setInterruptBits(PSR_IRQ_OFF, PSR_IRQ_OFF);
}

u32 OS_DisableInterrupts_IrqAndFiq()
{
    return setInterruptBits(PSR_IRQ_OFF | PSR_FIQ_OFF, PSR_IRQ_OFF | PSR_FIQ_OFF);
}

u32 OS_EnableInterrupts()
{
    return setInterruptBits(PSR_IRQ_OFF, 0);
}

u32 OS_EnableInterrupts_IrqAndFiq()
{
    return setInterruptBits(PSR_IRQ_OFF | PSR_FIQ_OFF, 0);
}

u32 OS_GetProcMode()
{
    return getStatus() & PSR_MODE_MASK;
}

// Until an interrupt comes.
void OS_Halt()
{
    asm volatile("mcr p15, 0, %0, c7, c0, 4" : : "r"(0));
}

BOOL OS_IsRunOnEmulator()
{
    return false;
}

u32 OS_RestoreInterrupts(u32 state)
{
    return setInterruptBits(PSR_IRQ_OFF, state);
}

u32 OS_RestoreInterrupts_IrqAndFiq(u32 state)
{
    return setInterruptBits(PSR_IRQ_OFF | PSR_FIQ_OFF, state);
}

// Four cycles each time around.
void OS_SpinWait(u32 cycles)
{
    while (cycles >= 4) {
        cycles -= 4;
        asm volatile("");
    }
}
