#include "Nitro/Pxi.hpp"

#define REG_PXI_SYNC (*(volatile u16*)0x04000180)
#define PXI_SYNC_RECEIVED(value) ((value) & 0xF)
#define PXI_SYNC_SEND(value) ((value) << 8)
#define PXI_FIFO_SEND_CLEAR 8
#define PXI_FIFO_RECEIVE_IRQ 0x400
#define OS_IE_FIFO_RECEIVE 0x40000

#define PXI_CALLBACKS_READY ((volatile u32*)0x027FFF88)     // for each processor, a bit for each tag

extern "C" {
void PXI_InitFifo();

u16 PXIi_IsInitialized;
}

void PXI_Init()
{
    PXI_InitFifo();
}

s32 PXI_SendWordByFifo(s32 tag, u32 data, BOOL error)
{
    return PXIi_SendWord(PXI_WORD(tag, error, data));
}

BOOL PXI_IsCallbackReady(s32 tag, MIProcessor processor)
{
    return (PXI_CALLBACKS_READY[processor] & (1 << tag)) != 0;
}

void PXI_SetFifoRecvCallback(s32 tag, PXIFifoCallback callback)
{
    u32 state = OS_DisableInterrupts();
    PXIi_FifoCallbacks[tag] = callback;
    if (callback != NULL)
        PXI_CALLBACKS_READY[MI_PROCESSOR_ARM9] |= 1 << tag;
    else
        PXI_CALLBACKS_READY[MI_PROCESSOR_ARM9] &= ~(1 << tag);
    OS_RestoreInterrupts(state);
}

void PXI_InitFifo()
{
    u32 state = OS_DisableInterrupts();
    if (!PXIi_IsInitialized) {
        PXIi_IsInitialized = true;
        PXI_CALLBACKS_READY[MI_PROCESSOR_ARM9] = 0;
        for (s32 i = 0; i < PXI_FIFO_TAG_COUNT; i++)
            PXIi_FifoCallbacks[i] = NULL;
        REG_PXI_FIFO_CONTROL = PXI_FIFO_ENABLE | PXI_FIFO_ERROR | PXI_FIFO_RECEIVE_IRQ | PXI_FIFO_SEND_CLEAR;
        OS_ResetRequestIrqMask(OS_IE_FIFO_RECEIVE);
        OS_SetIrqFunction(OS_IE_FIFO_RECEIVE, PXIi_HandlerRecvFifoNotEmpty);
        OS_EnableIrqMask(OS_IE_FIFO_RECEIVE);

        // Both processors are there when each has seen the other's number change often enough: it sends back what comes.
        for (s32 changes = 0;; changes++) {
            u16 received = PXI_SYNC_RECEIVED(REG_PXI_SYNC);
            REG_PXI_SYNC = PXI_SYNC_SEND(received);
            if (received == 0 && changes > 4)
                break;
            for (s32 wait = 1000; PXI_SYNC_RECEIVED(REG_PXI_SYNC) == received; wait--) {
                if (wait <= 0) {
                    changes = 0;
                    break;
                }
            }
        }
    }
    OS_RestoreInterrupts(state);
}
