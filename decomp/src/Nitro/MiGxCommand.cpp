#include "Nitro/GxInternal.hpp"
#include "Nitro/MiInternal.hpp"

#define GXSTAT_FIFO_LESS_THAN_HALF 0x02000000
#define GXSTAT_FIFO_IRQ_LESS_THAN_HALF 0x40000000
#define GXSTAT_FIFO_IRQ_SHIFT 30

// This much fits in when the FIFO is less than half full.
#define MAX_BYTES_AT_ONCE (118 * 4)

// In the CPU's own data memory.
MIGXCommandDma MIi_GXCommandDma;

// Sends as much as there is room for each time the FIFO is less than half full.
void MI_SendGXCommandAsync(u32 channel, const void* from, u32 size, MIDmaCallback callback, void* arg)
{
    if (size == 0) {
        if (callback != NULL)
            callback(arg);
        return;
    }
    while (MIi_GXCommandDma.isBusy) {
    }
    while (!(REG_GXSTAT & GXSTAT_FIFO_LESS_THAN_HALF)) {
    }
    MIi_GXCommandDma.isBusy = true;
    MIi_GXCommandDma.channel = channel;
    MIi_GXCommandDma.from = (const u8*)from;
    MIi_GXCommandDma.size = size;
    MIi_GXCommandDma.callback = callback;
    MIi_GXCommandDma.arg = arg;
    MIi_CheckDma0SourceAddress(channel, from, size, 0);
    MI_WaitDma(channel);

    u32 state = OS_DisableInterrupts();
    MIi_GXCommandDma.fifoIrqCondition = (REG_GXSTAT & GXSTAT_FIFO_IRQ_MASK) >> GXSTAT_FIFO_IRQ_SHIFT;
    MIi_GXCommandDma.fifoIrqFunction = OS_GetIrqFunction(OS_IE_GXFIFO);
    REG_GXSTAT = (REG_GXSTAT & ~GXSTAT_FIFO_IRQ_MASK) | GXSTAT_FIFO_IRQ_LESS_THAN_HALF;
    OS_SetIrqFunction(OS_IE_GXFIFO, MIi_FIFOCallback);
    OS_EnableIrqMask(OS_IE_GXFIFO);
    MIi_FIFOCallback();
    OS_RestoreInterrupts(state);
}

void MIi_DMACallback(void*)
{
    OS_DisableIrqMask(OS_IE_GXFIFO);
    REG_GXSTAT = (REG_GXSTAT & ~GXSTAT_FIFO_IRQ_MASK) | MIi_GXCommandDma.fifoIrqCondition << GXSTAT_FIFO_IRQ_SHIFT;
    OS_SetIrqFunction(OS_IE_GXFIFO, MIi_GXCommandDma.fifoIrqFunction);
    MIi_GXCommandDma.isBusy = false;
    if (MIi_GXCommandDma.callback != NULL)
        MIi_GXCommandDma.callback(MIi_GXCommandDma.arg);
}

void MIi_FIFOCallback()
{
    if (MIi_GXCommandDma.size == 0)
        return;
    u32 size = MIi_GXCommandDma.size;
    if (size >= MAX_BYTES_AT_ONCE)
        size = MAX_BYTES_AT_ONCE;
    const u8* from = MIi_GXCommandDma.from;
    MIi_GXCommandDma.size -= size;
    MIi_GXCommandDma.from += size;
    u32 control = MI_DMA_ENABLE | MI_DMA_32BIT | MI_DMA_TO_FIXED | MI_DMA_COUNT_32(size);
    if (MIi_GXCommandDma.size == 0) {
        OSi_EnterDmaCallback(MIi_GXCommandDma.channel, MIi_DMACallback, NULL);
        control |= MI_DMA_IRQ;
    }
    MIi_DmaSetParams(MIi_GXCommandDma.channel, from, &REG_GXFIFO, control);
    OS_ResetRequestIrqMask(OS_IE_GXFIFO);
}
