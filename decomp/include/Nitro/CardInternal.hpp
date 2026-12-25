#pragma once

// What the card library keeps. A request is either for the card's program and files, which this processor reads itself, or
// for the backup memory, which the other one does.
#include "Nitro/Card.hpp"

#define REG_CARD_CONTROL_H (*(volatile u8*)0x040001A1)
#define REG_CARD_CONTROL (*(volatile u32*)0x040001A4)
#define REG_CARD_COMMAND(index) (((volatile u8*)0x040001A8)[index])
#define REG_CARD_DATA_ADDRESS 0x04100010
#define REG_CARD_DATA (*(volatile u32*)REG_CARD_DATA_ADDRESS)

#define CARD_ENABLE 0x80                        // of REG_CARD_CONTROL_H
#define CARD_END_IRQ 0x40
#define CARD_BUSY 0x80000000                    // of REG_CARD_CONTROL
#define CARD_DATA_READY 0x00800000
#define CARD_START_READ_PAGE 0xA1000000
#define CARD_START_READ_ID 0xA7000000
#define CARD_SIZE_MASK 0x07000000
#define CARD_LATENCY_MASK 0x1FFF
#define CARD_COMMAND_READ 0xB7000000            // and the address after it
#define CARD_COMMAND_READ_ID 0xB8000000

#define CARD_ROM_CONTROL (*(volatile u32*)0x027FFE60)            // from the card's header: how fast it may go

#define CARD_PAGE_SIZE 0x200
#define CARD_BACKUP_PAGE_SIZE 0x100             // for one request
#define CARD_LOCK_ID_NONE (-3)

enum CARDResult {
    CARD_RESULT_SUCCESS,
    CARD_RESULT_FAILURE,
    CARD_RESULT_INVALID_PARAM,
    CARD_RESULT_UNSUPPORTED,
    CARD_RESULT_TIMEOUT,
    CARD_RESULT_ERROR,
    CARD_RESULT_NO_RESPONSE,
    CARD_RESULT_CANCELED
};

enum CARDDevice { CARD_DEVICE_EEPROM = 1, CARD_DEVICE_FLASH, CARD_DEVICE_FRAM };         // in CARDBackupType
#define CARD_BACKUP_DEVICE(type) ((type) & 0xFF)
#define CARD_BACKUP_SIZE(type) (1 << ((type) >> 8 & 0xFF))
#define CARD_STATUS_NONE 0xFF

enum CARDTarget { CARD_TARGET_NONE, CARD_TARGET_ROM, CARD_TARGET_BACKUP };

struct CARDBackupSpec {                         // times are in ms
    u32 totalSize;
    u32 sectorSize;
    u32 pageSize;
    u32 addressBytes;
    u32 programPageTime;
    u32 writePageTime;
    u32 writePageMaxTime;
    u32 unk1C;                                  // these two: of a sector, by its size and number of tries
    u32 unk20;
    u32 erasePageTime;
    u8 initialStatus;                           // or CARD_STATUS_NONE
    u8 padding[0x1F];
};
CHECK_SIZEOF(CARDBackupSpec, 0x48);

struct CARDCommand {                            // for the other processor
    s32 result;                                 // CARDResult
    s32 type;                                   // CARDBackupType
    u32 id;
    u32 from;
    u32 to;
    u32 size;
    CARDBackupSpec spec;
};
CHECK_SIZEOF(CARDCommand, 0x60);

#define CARD_FLAG_INITIALIZED 1
#define CARD_FLAG_PROCESSOR_READY 2             // it has got the address of the command
#define CARD_FLAG_BUSY 4
#define CARD_FLAG_TASK 8                        // the thread has something to do
#define CARD_FLAG_WAKE_THREAD 0x10              // when it is done
#define CARD_FLAG_WAITING 0x20                  // for the other processor
#define CARD_FLAG_CANCEL 0x40

struct CARDWork {
    CARDCommand* command;
    s32 request;                                // the last one
    s32 lockOwner;                              // OS_GetLockID, or CARD_LOCK_ID_NONE
    s32 lockCount;
    OSThreadQueue lockQueue;
    s32 lockTarget;                             // CARDTarget
    u32 from;                                   // these three go on with the transfer
    u32 to;
    u32 size;
    u32 dmaChannel;
    s32 requestType;                            // CARDRequest
    s32 retries;
    s32 mode;                                   // CARDRequestMode
    MIDmaCallback callback;
    void* callbackArg;
    void (*task)(CARDWork* work);
    OSThread thread;                            // does the tasks
    OSThread* waitingThread;                    // for the other processor
    u32 priority;
    OSThreadQueue busyQueue;
    volatile u32 flags;
    u8 padding118[8];
    u8 page[CARD_BACKUP_PAGE_SIZE];             // on its way to or from the backup memory
    u8 threadStack[0x400];
};
CHECK_SIZEOF(CARDWork, 0x620);

struct CARDRomReader {
    void (*read)(CARDRomReader* reader);        // all of CARDWork's request
    u32 control;                                // starts a page
    u32 cachedPage;                             // its address on the card
    u32 unkC[5];
    u8 cache[CARD_PAGE_SIZE];
};
CHECK_SIZEOF(CARDRomReader, 0x220);

typedef void (*CARDReadFunction)(CARDRomReader* reader);

extern "C" {
extern BOOL CARDi_IsEnabled;
extern CARDCommand CARDi_Command;
extern CARDWork CARDi_Work;
extern u32 CARDi_RomBase;                       // where the program's part of the card starts
extern CARDRomReader CARDi_RomReader;
extern BOOL CARDi_IsPulledOutFlag;
extern CARDPulledOutCallback CARD_UserCallback;

void MIi_CardDmaCopy32(u32 channel, const void* from, void* to, u32 size);

BOOL CARDi_WaitAsync();
void CARDi_InitCommon();
void CARDi_LockResource(u16 lockID, s32 target);
void CARDi_UnlockResource(u16 lockID, s32 target);
void CARDi_SetTask(void (*task)(CARDWork* work));
void CARDi_IdentifyBackupCore(CARDBackupType type);
void CARDi_RequestStreamCommandCore(CARDWork* work);
BOOL CARDi_Request(CARDWork* work, s32 request, s32 retries);           // false: the command has the reason
void CARDi_TaskThread(void* arg);
void CARDi_OnFifoRecv(s32 tag, u32 data, BOOL error);

CARDReadFunction CARDi_GetRomAccessor();
void CARDi_ReadRomSyncCore(CARDWork* work);
u32 CARDi_ReadRomIDCore();
void CARDi_ReadCard(CARDRomReader* reader);
BOOL CARDi_TryReadCardDma(CARDRomReader* reader);       // false: it can't, the CPU has to
void CARDi_OnReadCard();
void CARDi_SetCardDma();
void CARDi_SetRomOp(u32 commandHigh, u32 commandLow);
BOOL CARDi_ReadFromCache(CARDRomReader* reader);        // whether something is left to read

void CARDi_SendtoPxi(u32 data, u32 waitLoops);
void CARDi_CheckPulledOutCore(u32 id);
void CARDi_PulledOutCallback(s32 tag, u32 data, BOOL error);
void CARD_InitPulledOutCallback();
}

// One transfer at a time: the callers wait here for each other.
inline void CARDi_WaitUntilIdle(CARDWork* work)
{
    while (work->flags & CARD_FLAG_BUSY)
        OS_SleepThread(&work->busyQueue);
}

inline void CARDi_BeginTask(CARDWork* work, MIDmaCallback callback, void* arg)
{
    u32 irq = OS_DisableInterrupts();
    CARDi_WaitUntilIdle(work);
    work->flags |= CARD_FLAG_BUSY;
    work->callback = callback;
    work->callbackArg = arg;
    OS_RestoreInterrupts(irq);
}

inline void CARDi_EndTask(CARDWork* work)
{
    MIDmaCallback callback = work->callback;
    void* arg = work->callbackArg;
    u32 irq = OS_DisableInterrupts();
    work->flags &= ~(CARD_FLAG_BUSY | CARD_FLAG_TASK | CARD_FLAG_CANCEL);
    OS_WakeupThread(&work->busyQueue);
    if (work->flags & CARD_FLAG_WAKE_THREAD)
        OS_WakeupThreadDirect(&work->thread);
    OS_RestoreInterrupts(irq);
    if (callback != NULL)
        callback(arg);
}
