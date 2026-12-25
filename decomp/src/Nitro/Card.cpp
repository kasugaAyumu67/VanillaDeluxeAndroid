#include "Nitro/CardInternal.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pxi.hpp"

#define ROM_HEADER ((const void*)0x027FFE00)
#define ROM_HEADER_OF_CARD ((void*)0x027FFA80)          // another program may change the first one
#define ROM_HEADER_SIZE 0x160
#define THREAD_PRIORITY 4

BOOL CARDi_IsEnabled;
CARDCommand CARDi_Command;
CARDWork CARDi_Work;

void CARD_UnlockBackup(u16 lockID)
{
    CARDi_UnlockResource(lockID, CARD_TARGET_BACKUP);
}

void CARD_LockBackup(u16 lockID)
{
    CARDi_LockResource(lockID, CARD_TARGET_BACKUP);
}

void CARD_UnlockRom(u16 lockID)
{
    OS_UnlockCard(lockID);
    CARDi_UnlockResource(lockID, CARD_TARGET_ROM);
}

void CARD_LockRom(u16 lockID)
{
    CARDi_LockResource(lockID, CARD_TARGET_ROM);
    OS_LockCard(lockID);
}

BOOL CARDi_WaitAsync()
{
    CARDWork* work = &CARDi_Work;
    u32 irq = OS_DisableInterrupts();
    CARDi_WaitUntilIdle(work);
    OS_RestoreInterrupts(irq);
    return work->command->result == CARD_RESULT_SUCCESS;
}

void CARD_Enable(BOOL enabled)
{
    CARDi_IsEnabled = enabled;
}

void CARD_CheckEnabled()
{
    if (!CARD_IsEnabled())
        OS_Terminate();
}

BOOL CARD_IsEnabled()
{
    return CARDi_IsEnabled;
}

void CARDi_InitCommon()
{
    CARDWork* work = &CARDi_Work;
    work->lockOwner = CARD_LOCK_ID_NONE;
    work->lockCount = 0;
    work->lockTarget = CARD_TARGET_NONE;
    work->command = &CARDi_Command;
    MIi_CpuClearFast(0, &CARDi_Command, sizeof(CARDi_Command));
    DC_FlushRange(&CARDi_Command, sizeof(CARDi_Command));
    if (OS_GetBootType() != OS_BOOT_TYPE_MULTIBOOT)
        MI_CpuCopy8(ROM_HEADER, ROM_HEADER_OF_CARD, ROM_HEADER_SIZE);

    OS_InitThreadQueue(&work->lockQueue);
    OS_InitThreadQueue(&work->busyQueue);
    work->priority = THREAD_PRIORITY;
    OS_CreateThread(&work->thread, CARDi_TaskThread, NULL, work->threadStack + sizeof(work->threadStack),
                    sizeof(work->threadStack), work->priority);
    OS_WakeupThreadDirect(&work->thread);
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_FS, CARDi_OnFifoRecv);
    if (OS_GetBootType() != OS_BOOT_TYPE_MULTIBOOT)
        CARD_Enable(true);
}

void CARDi_UnlockResource(u16 lockID, s32 target)
{
    CARDWork* work = &CARDi_Work;
    u32 irq = OS_DisableInterrupts();
    if (work->lockOwner != lockID || work->lockCount == 0) {
        OS_Terminate();
    } else {
        if (work->lockTarget != target)
            OS_Terminate();
        work->lockCount--;
        if (work->lockCount == 0) {
            work->lockOwner = CARD_LOCK_ID_NONE;
            work->lockTarget = CARD_TARGET_NONE;
            OS_WakeupThread(&work->lockQueue);
        }
    }
    work->command->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(irq);
}

// The same owner can lock it several times.
void CARDi_LockResource(u16 lockID, s32 target)
{
    CARDWork* work = &CARDi_Work;
    u32 irq = OS_DisableInterrupts();
    if (work->lockOwner == lockID) {
        if (work->lockTarget != target)
            OS_Terminate();
    } else {
        while (work->lockOwner != CARD_LOCK_ID_NONE)
            OS_SleepThread(&work->lockQueue);
        work->lockOwner = lockID;
        work->lockTarget = target;
    }
    work->lockCount++;
    work->command->result = CARD_RESULT_SUCCESS;
    OS_RestoreInterrupts(irq);
}

void CARDi_SetTask(void (*task)(CARDWork* work))
{
    CARDWork* work = &CARDi_Work;
    OS_SetThreadPriority(&work->thread, work->priority);
    work->waitingThread = &work->thread;
    work->task = task;
    work->flags |= CARD_FLAG_TASK;
    OS_WakeupThreadDirect(&work->thread);
}
