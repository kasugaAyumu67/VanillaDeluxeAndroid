#include "Nitro/Os.hpp"

static inline bool isFull(const OSMessageQueue* queue)
{
    return queue->capacity <= queue->count;
}

BOOL OS_JamMessage(OSMessageQueue* queue, OSMessage message, s32 flags)
{
    u32 state = OS_DisableInterrupts();
    while (isFull(queue)) {
        if (!(flags & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(state);
            return false;
        }
        OS_SleepThread(&queue->senders);
    }
    queue->first = (queue->first + queue->capacity - 1) % queue->capacity;
    queue->messages[queue->first] = message;
    queue->count++;
    OS_WakeupThread(&queue->receivers);
    OS_RestoreInterrupts(state);
    return true;
}

BOOL OS_ReceiveMessage(OSMessageQueue* queue, OSMessage* message, s32 flags)
{
    u32 state = OS_DisableInterrupts();
    while (queue->count == 0) {
        if (!(flags & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(state);
            return false;
        }
        OS_SleepThread(&queue->receivers);
    }
    if (message != NULL)
        *message = queue->messages[queue->first];
    queue->first = (queue->first + 1) % queue->capacity;
    queue->count--;
    OS_WakeupThread(&queue->senders);
    OS_RestoreInterrupts(state);
    return true;
}

BOOL OS_SendMessage(OSMessageQueue* queue, OSMessage message, s32 flags)
{
    u32 state = OS_DisableInterrupts();
    while (isFull(queue)) {
        if (!(flags & OS_MESSAGE_BLOCK)) {
            OS_RestoreInterrupts(state);
            return false;
        }
        OS_SleepThread(&queue->senders);
    }
    queue->messages[(queue->first + queue->count) % queue->capacity] = message;
    queue->count++;
    OS_WakeupThread(&queue->receivers);
    OS_RestoreInterrupts(state);
    return true;
}

void OS_InitMessageQueue(OSMessageQueue* queue, OSMessage* messages, s32 count)
{
    OS_InitThreadQueue(&queue->senders);
    OS_InitThreadQueue(&queue->receivers);
    queue->messages = messages;
    queue->capacity = count;
    queue->first = 0;
    queue->count = 0;
}
