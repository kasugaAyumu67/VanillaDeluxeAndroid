#include "Nitro/Pxi.hpp"
#include "Nitro/SndDriver.hpp"

// The commands' way: free, then reserved (filled in, in a list), then with SND_FlushCommand the whole list goes to the other
// processor, and is free again when that has counted its tag. A tag is a number for each list.

#define WAITING_LIST_MAX 8
#define EMULATOR_REGISTER (*(volatile u32*)0x04FFF200)      // what the console doesn't have

extern "C" {
void PxiFifoCallback(s32 tag, u32 data, BOOL error);
BOOL SNDi_HasSoundProcessor();
SNDCommand* SNDi_TakeFreeCommand();
void SNDi_NotifyProcessor();
void SNDi_InitPXI();

SNDCommand* SNDi_FreeHead;
u32 SNDi_FinishedTag;
SNDCommand* SNDi_ReservedHead;
SNDCommand* SNDi_ReservedTail;
SNDCommand* SNDi_FreeTail;
s32 SNDi_WaitingFirst;
s32 SNDi_WaitingEnd;
s32 SNDi_WaitingCount;
u32 SNDi_CurrentTag;                    // for the list that is being filled in
SNDCommand* SNDi_WaitingLists[WAITING_LIST_MAX + 1];
SNDSharedWork SNDi_SharedWorkBuffer __attribute__((aligned(32)));
SNDCommand SNDi_Commands[SND_COMMAND_COUNT] __attribute__((aligned(32)));
SNDSharedWork* SNDi_SharedWork;
}

// An emulator may do without it.
BOOL SNDi_HasSoundProcessor()
{
    if (!OS_IsRunOnEmulator())
        return true;
    u32 state = OS_DisableInterrupts();
    EMULATOR_REGISTER = 0x10;
    BOOL hasIt = EMULATOR_REGISTER != 0;
    OS_RestoreInterrupts(state);
    return hasIt;
}

SNDCommand* SNDi_TakeFreeCommand()
{
    u32 state = OS_DisableInterrupts();
    SNDCommand* command = SNDi_FreeHead;
    if (command == NULL) {
        OS_RestoreInterrupts(state);
        return NULL;
    }
    SNDi_FreeHead = command->next;
    if (SNDi_FreeHead == NULL)
        SNDi_FreeTail = NULL;
    OS_RestoreInterrupts(state);
    return command;
}

// It should look for commands now and not only with its next turn.
void SNDi_NotifyProcessor()
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, 0, false) < 0) {
    }
}

void SNDi_InitPXI()
{
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_SOUND, PxiFifoCallback);
    if (!SNDi_HasSoundProcessor())
        return;
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_SOUND, MI_PROCESSOR_ARM7))
        OS_SpinWait(100);
}

s32 SND_CountWaitingCommand()
{
    s32 freeCount = SND_CountFreeCommand();
    return SND_COMMAND_COUNT - freeCount - SND_CountReservedCommand();
}

static inline s32 countCommands(SNDCommand* const& head)
{
    u32 state = OS_DisableInterrupts();
    s32 count = 0;
    for (const SNDCommand* command = head; command != NULL; command = command->next)
        count++;
    OS_RestoreInterrupts(state);
    return count;
}

s32 SND_CountReservedCommand()
{
    return countCommands(SNDi_ReservedHead);
}

s32 SND_CountFreeCommand()
{
    return countCommands(SNDi_FreeHead);
}

// The tags may run over.
BOOL SND_IsFinishedCommandTag(u32 tag)
{
    u32 state = OS_DisableInterrupts();
    BOOL isFinished;
    if (tag > SNDi_FinishedTag)
        isFinished = tag - SNDi_FinishedTag >= 0x80000000;
    else
        isFinished = SNDi_FinishedTag - tag < 0x80000000;
    OS_RestoreInterrupts(state);
    return isFinished;
}

u32 SND_GetCurrentCommandTag()
{
    u32 state = OS_DisableInterrupts();
    u32 tag = SNDi_ReservedHead == NULL ? SNDi_FinishedTag : SNDi_CurrentTag;
    OS_RestoreInterrupts(state);
    return tag;
}

void SND_WaitForCommandProc(u32 tag)
{
    if (SND_IsFinishedCommandTag(tag))
        return;
    while (SND_RecvCommandReply(0) != NULL) {
    }
    if (SND_IsFinishedCommandTag(tag))
        return;
    SNDi_NotifyProcessor();
    while (!SND_IsFinishedCommandTag(tag))
        SND_RecvCommandReply(SND_COMMAND_BLOCK);
}

BOOL SND_FlushCommand(u32 flags)
{
    u32 state = OS_DisableInterrupts();
    if (SNDi_ReservedHead == NULL) {
        OS_RestoreInterrupts(state);
        return true;
    }
    if (SNDi_WaitingCount >= WAITING_LIST_MAX) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(state);
            return false;
        }
        do
            SND_RecvCommandReply(SND_COMMAND_BLOCK);
        while (SNDi_WaitingCount >= WAITING_LIST_MAX);
    }

    DC_FlushRange(SNDi_Commands, sizeof(SNDi_Commands));
    if (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, (u32)SNDi_ReservedHead, false) < 0) {
        if (!(flags & SND_COMMAND_BLOCK)) {
            OS_RestoreInterrupts(state);
            return false;
        }
        while (PXI_SendWordByFifo(PXI_FIFO_TAG_SOUND, (u32)SNDi_ReservedHead, false) < 0) {
            OS_RestoreInterrupts(state);
            OS_SpinWait(100);
            state = OS_DisableInterrupts();
        }
    }
    if (flags & SND_COMMAND_IMMEDIATE)
        SNDi_NotifyProcessor();

    SNDi_WaitingLists[SNDi_WaitingEnd++] = SNDi_ReservedHead;
    if (SNDi_WaitingEnd > WAITING_LIST_MAX)
        SNDi_WaitingEnd = 0;
    SNDi_ReservedHead = NULL;
    SNDi_ReservedTail = NULL;
    SNDi_WaitingCount++;
    SNDi_CurrentTag++;
    OS_RestoreInterrupts(state);
    return true;
}

void SND_PushCommand(SNDCommand* command)
{
    u32 state = OS_DisableInterrupts();
    if (SNDi_ReservedTail == NULL)
        SNDi_ReservedHead = command;
    else
        SNDi_ReservedTail->next = command;
    SNDi_ReservedTail = command;
    command->next = NULL;
    OS_RestoreInterrupts(state);
}

SNDCommand* SND_AllocCommand(u32 flags)
{
    if (!SNDi_HasSoundProcessor())
        return NULL;
    SNDCommand* command = SNDi_TakeFreeCommand();
    if (command != NULL)
        return command;
    if (!(flags & SND_COMMAND_BLOCK))
        return NULL;
    if (SND_CountWaitingCommand() > 0) {
        while (SND_RecvCommandReply(0) != NULL) {
        }
        command = SNDi_TakeFreeCommand();
        if (command != NULL)
            return command;
    } else {
        SND_FlushCommand(SND_COMMAND_BLOCK);
    }
    SNDi_NotifyProcessor();
    do {
        SND_RecvCommandReply(SND_COMMAND_BLOCK);
        command = SNDi_TakeFreeCommand();
    } while (command == NULL);
    return command;
}

// One list, or NULL when none is done.
SNDCommand* SND_RecvCommandReply(u32 flags)
{
    u32 state = OS_DisableInterrupts();
    if (flags & SND_COMMAND_BLOCK) {
        while (SNDi_FinishedTag == SNDi_GetFinishedCommandTag()) {
            OS_RestoreInterrupts(state);
            OS_SpinWait(100);
            state = OS_DisableInterrupts();
        }
    } else if (SNDi_FinishedTag == SNDi_GetFinishedCommandTag()) {
        OS_RestoreInterrupts(state);
        return NULL;
    }

    SNDCommand* list = SNDi_WaitingLists[SNDi_WaitingFirst++];
    if (SNDi_WaitingFirst > WAITING_LIST_MAX)
        SNDi_WaitingFirst = 0;
    SNDCommand* last = list;
    while (last->next != NULL)
        last = last->next;
    if (SNDi_FreeTail != NULL)
        SNDi_FreeTail->next = list;
    else
        SNDi_FreeHead = list;
    SNDi_FreeTail = last;
    SNDi_WaitingCount--;
    SNDi_FinishedTag++;
    OS_RestoreInterrupts(state);
    return list;
}

void SND_CommandInit()
{
    SNDi_InitPXI();
    SNDi_FreeHead = SNDi_Commands;
    for (s32 i = 0; i < SND_COMMAND_COUNT - 1; i++)
        SNDi_Commands[i].next = &SNDi_Commands[i + 1];
    SNDi_FreeTail = &SNDi_Commands[SND_COMMAND_COUNT - 1];
    SNDi_FreeTail->next = NULL;
    SNDi_ReservedHead = NULL;
    SNDi_ReservedTail = NULL;
    SNDi_WaitingCount = 0;
    SNDi_WaitingFirst = 0;
    SNDi_WaitingEnd = 0;
    SNDi_CurrentTag = 1;
    SNDi_FinishedTag = 0;
    SNDi_SharedWork = &SNDi_SharedWorkBuffer;
    SNDi_InitSharedWork(&SNDi_SharedWorkBuffer);
    SNDCommand* command = SND_AllocCommand(SND_COMMAND_BLOCK);
    if (command == NULL)
        return;
    command->id = SND_COMMAND_SHARED_WORK;
    command->args[0] = (u32)SNDi_SharedWork;
    SND_PushCommand(command);
    SND_FlushCommand(SND_COMMAND_BLOCK);
}

u8 SNDi_SetAlarmHandler(s32 alarm, void (*function)(void* arg), void* arg)
{
    SNDAlarmHandler& handler = SNDi_AlarmHandlers[alarm];
    handler.function = function;
    handler.arg = arg;
    return ++handler.id;
}

void SNDi_IncAlarmId(s32 alarm)
{
    SNDi_AlarmHandlers[alarm].id++;
}

void SND_AlarmInit()
{
    for (s32 i = 0; i < SND_ALARM_COUNT; i++) {
        SNDi_AlarmHandlers[i].function = NULL;
        SNDi_AlarmHandlers[i].arg = NULL;
        SNDi_AlarmHandlers[i].id = 0;
    }
}

void SNDi_InitSharedWork(SNDSharedWork* work)
{
    work->playerStatus = 0;
    work->channelStatus = 0;
    work->captureStatus = 0;
    work->finishedCommandTag = 0;
    for (s32 i = 0; i < SND_PLAYER_COUNT; i++) {
        work->players[i].tickCounter = 0;
        for (s32 j = 0; j < SND_VARIABLE_COUNT; j++)
            work->players[i].variables[j] = -1;
    }
    for (s32 i = 0; i < SND_VARIABLE_COUNT; i++)
        work->globalVariables[i] = -1;
    DC_FlushRange(work, sizeof(*work));
}

u32 SNDi_GetFinishedCommandTag()
{
    DC_InvalidateRange(&SNDi_SharedWork->finishedCommandTag, sizeof(SNDi_SharedWork->finishedCommandTag));
    return SNDi_SharedWork->finishedCommandTag;
}

s16 SND_GetPlayerLocalVariable(s32 player, s32 number)
{
    DC_InvalidateRange(&SNDi_SharedWork->players[player].variables[number], sizeof(s16));
    return SNDi_SharedWork->players[player].variables[number];
}

u32 SND_GetPlayerStatus()
{
    DC_InvalidateRange(&SNDi_SharedWork->playerStatus, sizeof(SNDi_SharedWork->playerStatus));
    return SNDi_SharedWork->playerStatus;
}
