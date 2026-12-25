#include "Nitro/CardInternal.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pxi.hpp"

#define WAIT_CYCLES 100

static inline void send(u32 data)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_FS, data, true) < 0) {
    }
}

BOOL CARDi_Request(CARDWork* work, s32 request, s32 retries)
{
    if (!(work->flags & CARD_FLAG_PROCESSOR_READY)) {
        work->flags |= CARD_FLAG_PROCESSOR_READY;
        while (!PXI_IsCallbackReady(PXI_FIFO_TAG_FS, MI_PROCESSOR_ARM7))
            OS_SpinWait(WAIT_CYCLES);
        CARDi_Request(work, CARD_REQ_INIT, 1);
    }
    DC_FlushRange(work->command, sizeof(CARDCommand));
    DC_WaitWriteBufferEmpty();
    do {
        work->request = request;
        work->flags |= CARD_FLAG_WAITING;
        send(request);
        if (request == CARD_REQ_INIT)
            send((u32)work->command);
        u32 irq = OS_DisableInterrupts();
        while (work->flags & CARD_FLAG_WAITING)
            OS_SleepThread(NULL);
        OS_RestoreInterrupts(irq);
        DC_InvalidateRange(work->command, sizeof(CARDCommand));
    } while (work->command->result == CARD_RESULT_TIMEOUT && --retries > 0);
    return work->command->result == CARD_RESULT_SUCCESS;
}

void CARDi_TaskThread(void* arg)
{
    CARDWork* work = &CARDi_Work;
    for (;;) {
        u32 irq = OS_DisableInterrupts();
        while (!(work->flags & CARD_FLAG_TASK)) {
            work->waitingThread = &work->thread;
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(irq);
        work->task(work);
    }
}

void CARDi_OnFifoRecv(s32 tag, u32 data, BOOL error)
{
    if (tag == PXI_FIFO_TAG_FS && error) {
        CARDi_Work.flags &= ~CARD_FLAG_WAITING;
        OS_WakeupThreadDirect(CARDi_Work.waitingThread);
    }
}
