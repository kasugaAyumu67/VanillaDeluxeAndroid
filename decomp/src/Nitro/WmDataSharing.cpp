// Data sharing: the children send their part to the parent, who puts all parts in a set and sends it to everyone. The four
// sets of a WMDataSharingInfo are used in turns. In one that is being filled, "consoles" are those whose part is missing.
#include "Nitro/Math.hpp"
#include "Nitro/WmInternal.hpp"

#define DATA_SHARING_PRIORITY 1
#define DATA_SET_HEADER_SIZE 4
#define CHILD_PART_OFFSET 32            // in a set; whole cache lines
#define PARENT_BIT 1
#define SEQUENCE_NUMBER_NONE 0xFFFF
#define NEXT_SET(index) ((index) + 1 & WM_DATA_SET_COUNT - 1)
#define PREVIOUS_SET(index) ((index) + WM_DATA_SET_COUNT - 1 & WM_DATA_SET_COUNT - 1)

extern "C" {
void* WmGetSharedDataAddress(WMDataSharingInfo* info, u16 consoles, void* data, u16 aid);
void WmDataSharingSendDataSet(WMDataSharingInfo* info, BOOL isDelayed);
void WmDataSharingReceiveData(WMDataSharingInfo* info, u16 aid, const void* data);
void WmDataSharingReceiveCallback_Child(void* arg);
void WmDataSharingReceiveCallback_Parent(void* arg);
void WmDataSharingSetDataCallback(void* arg);
}

static inline BOOL isSent(s32 result)
{
    return result == WM_ERRCODE_SUCCESS || result == WM_ERRCODE_OPERATING;
}

// False: it failed for good.
static inline BOOL sendSet(WMDataSharingInfo* info, u16 index, u16 ready)
{
    s32 result = WM_SetMPDataToPortEx(WmDataSharingSetDataCallback, info, &info->sets[index], info->setSize,
                                      info->consoles & ready,
                                      info->port, DATA_SHARING_PRIORITY);
    if (result == WM_ERRCODE_NO_CHILD) {
        // No callback comes. Go on as if it had been sent.
        info->sequenceNumbers[index] = SEQUENCE_NUMBER_NONE;
        info->sendIndex = NEXT_SET(info->sendIndex);
    } else if (!isSent(result)) {
        info->state = WM_DATA_SHARING_STATE_ERROR;
        return false;
    }
    return true;
}

// The parts are in the order of the consoles' numbers, without gaps.
void* WmGetSharedDataAddress(WMDataSharingInfo* info, u16 consoles, void* data, u16 aid)
{
    return (u8*)data + info->dataSize * MATH_CountPopulation(consoles & (1 << aid) - 1);
}

void* WM_GetSharedDataAddress(WMDataSharingInfo* info, WMDataSet* data, u16 aid)
{
    u16 consoles = data->consoles;
    u16 received = data->received;
    if (info == NULL)
        return NULL;
    if (data == NULL)
        return NULL;
    if (!(consoles & 1 << aid))
        return NULL;
    if (!(received & 1 << aid))
        return NULL;
    return WmGetSharedDataAddress(info, consoles, data->data, aid);
}

// The parent's: when a set is complete it goes to the children, and the next one can be filled.
void WmDataSharingSendDataSet(WMDataSharingInfo* info, BOOL isDelayed)
{
    u32 irq = OS_DisableInterrupts();
    if (info->sets[info->writeIndex].consoles != 0) {
        OS_RestoreInterrupts(irq);
        return;
    }
    u16 index = info->writeIndex;
    u16 ready = WMi_GetMPReadyAIDs();
    u16 next = NEXT_SET(index);
    u16 cleared = info->isDouble == true ? NEXT_SET(next) : next;
    MI_CpuClear16(&info->sets[cleared], sizeof(WMDataSet));
    info->sets[cleared].consoles = info->consoles & (ready | PARENT_BIT);
    info->writeIndex = next;
    info->sets[index].consoles = info->consoles;
    if (isDelayed == true)
        info->sets[index].consoles &= ~PARENT_BIT;
    OS_RestoreInterrupts(irq);
    sendSet(info, index, ready);
}

void WmDataSharingReceiveData(WMDataSharingInfo* info, u16 aid, const void* data)
{
    u16 bit = 1 << aid;
    if (!(info->consoles & bit))
        return;
    u16 index = info->writeIndex;
    if (!(info->sets[index].consoles & bit)) {
        if (info->isDouble != true)
            return;
        index = NEXT_SET(index);
        if (!(info->sets[index].consoles & bit))
            return;
    }
    void* part = WmGetSharedDataAddress(info, info->consoles, info->sets[index].data, aid);
    if (data != NULL)
        MIi_CpuCopy16(data, part, info->dataSize);
    else
        MI_CpuClear16(part, info->dataSize);
    u32 irq = OS_DisableInterrupts();
    info->sets[index].consoles &= ~bit;
    info->sets[index].received |= bit;
    OS_RestoreInterrupts(irq);
}

void WmDataSharingReceiveCallback_Child(void* arg)
{
    WMPortCallback* event = (WMPortCallback*)arg;
    WMDataSharingInfo* info = (WMDataSharingInfo*)event->arg;
    if (info == NULL)
        return;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        info->state = WM_DATA_SHARING_STATE_ERROR;
        return;
    }
    if (event->state != WM_STATECODE_PORT_RECV)
        return;
    const WMDataSet* set = (const WMDataSet*)event->data;
    u16 length = event->length;
    u16 consoles = set->consoles;
    u16 aid = WM_GetAID();
    if (length != info->setSize && length > sizeof(WMDataSet))
        length = sizeof(WMDataSet);
    if (length < DATA_SET_HEADER_SIZE)
        return;
    if (!(consoles & 1 << aid))
        return;
    MIi_CpuCopy16(set, &info->sets[info->writeIndex], length);
    info->sequenceNumbers[info->writeIndex] = event->sequenceNumber >> 1;
    info->writeIndex = NEXT_SET(info->writeIndex);
}

void WmDataSharingReceiveCallback_Parent(void* arg)
{
    WMPortCallback* event = (WMPortCallback*)arg;
    WMDataSharingInfo* info = (WMDataSharingInfo*)event->arg;
    if (info == NULL)
        return;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        info->state = WM_DATA_SHARING_STATE_ERROR;
        return;
    }
    switch (event->state) {
    case WM_STATECODE_PORT_RECV:
        WmDataSharingReceiveData(info, event->aid, event->data);
        WmDataSharingSendDataSet(info, false);
        break;
    case WM_STATECODE_CONNECTED:
        WmDataSharingSendDataSet(info, false);
        break;
    case WM_STATECODE_DISCONNECTED:
    case WM_STATECODE_DISCONNECTED_FROM_MYSELF: {
        // Nobody waits for its part any more.
        u16 aid = event->aid;
        u32 irq = OS_DisableInterrupts();
        u16 index = info->writeIndex;
        info->sets[index].consoles &= ~(1 << aid);
        if (info->isDouble == true)
            info->sets[NEXT_SET(index)].consoles &= ~(1 << aid);
        OS_RestoreInterrupts(irq);
        WmDataSharingSendDataSet(info, false);
        if (info->isDouble == true)
            WmDataSharingSendDataSet(info, false);
        break;
    }
    }
}

void WmDataSharingSetDataCallback(void* arg)
{
    WMSetMPDataCallback* event = (WMSetMPDataCallback*)arg;
    WMWork* work = WMi_GetSystemWork();
    WMCallbackFunc callback = work->portCallbacks[event->port];
    WMDataSharingInfo* info = (WMDataSharingInfo*)work->portCallbackArgs[event->port];
    // It may have ended by now.
    if (callback != WmDataSharingReceiveCallback_Parent && callback != WmDataSharingReceiveCallback_Child)
        return;
    if (info == NULL || info != event->arg)
        return;

    u16 aid = WM_GetAID();
    if (event->errcode == WM_ERRCODE_SUCCESS) {
        if (aid == 0) {
            info->sequenceNumbers[info->sendIndex] = event->sequenceNumber >> 1;
            info->sendIndex = NEXT_SET(info->sendIndex);
        }
    } else if (event->errcode == WM_ERRCODE_SEND_QUEUE_FULL) {
        if (aid != 0)
            info->sendIndex = PREVIOUS_SET(info->sendIndex);
        info->state = WM_DATA_SHARING_STATE_RETRY;
    } else {
        info->state = WM_DATA_SHARING_STATE_ERROR;
    }
}

static inline void readSet(WMDataSharingInfo* info, WMDataSet* to)
{
    MIi_CpuCopy16(&info->sets[info->readIndex], to, sizeof(WMDataSet));
    info->sequenceNumber = info->sequenceNumbers[info->readIndex];
    info->readIndex = NEXT_SET(info->readIndex);
}

static inline s32 stepParent(WMDataSharingInfo* info, const void* send, WMDataSet* receive, u16 ready)
{
    s32 result = WM_ERRCODE_NO_KEYSET;
    BOOL hasRead = false;
    BOOL isDelayed = false;
    if (info->state == WM_DATA_SHARING_STATE_RETRY) {
        info->state = WM_DATA_SHARING_STATE_START;
        if (!sendSet(info, PREVIOUS_SET(info->writeIndex), ready))
            return WM_ERRCODE_FAILED;
    }
    if (info->readIndex != info->sendIndex) {
        info->sets[info->readIndex].consoles |= PARENT_BIT;
        readSet(info, receive);
        hasRead = true;
        result = WM_ERRCODE_SUCCESS;
        // All children's parts are here already, so the next set goes out in this frame. This console reads it in the next
        // one, and so shall they.
        isDelayed = !info->isDouble && ready != 0 && info->sets[info->writeIndex].consoles == PARENT_BIT;
    }
    WmDataSharingSendDataSet(info, false);
    if (hasRead) {
        WmDataSharingReceiveData(info, 0, send);
        if (!info->isDouble)
            WmDataSharingSendDataSet(info, isDelayed);
    }
    return result;
}

static inline s32 stepChild(WMDataSharingInfo* info, const void* send, WMDataSet* receive)
{
    s32 result = WM_ERRCODE_NO_KEYSET;
    BOOL canSend = false;
    if (info->state == WM_DATA_SHARING_STATE_RETRY) {
        canSend = true;
        info->state = WM_DATA_SHARING_STATE_START;
    } else if (info->readIndex != info->writeIndex) {
        WMDataSet* set = &info->sets[info->readIndex];
        if (!(set->consoles & PARENT_BIT)) {
            set->consoles |= PARENT_BIT;        // a delayed one: next time
        } else {
            readSet(info, receive);
            canSend = true;
            result = WM_ERRCODE_SUCCESS;
        }
    }
    if (canSend) {
        // What came is read already, so its memory holds what goes out.
        u8* part = (u8*)&info->sets[info->sendIndex] + CHILD_PART_OFFSET;
        MIi_CpuCopy16(send, part, info->dataSize);
        s32 sent = WM_SetMPDataToPortEx(WmDataSharingSetDataCallback, info, part, info->dataSize, info->consoles, info->port,
                                        DATA_SHARING_PRIORITY);
        info->sendIndex = NEXT_SET(info->sendIndex);
        if (!isSent(sent)) {
            info->state = WM_DATA_SHARING_STATE_ERROR;
            result = WM_ERRCODE_FAILED;
        }
    }
    return result;
}

// Once a frame. WM_ERRCODE_NO_KEYSET: nothing came, and what was to be sent has to be given again.
s32 WM_StepDataSharing(WMDataSharingInfo* info, const void* send, WMDataSet* receive)
{
    s32 result = WMi_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (info == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (send == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (receive == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    u16 aid = WM_GetAID();
    u16 ready = aid == 0 ? WMi_GetMPReadyAIDs() : 0;
    if (info->state == WM_DATA_SHARING_STATE_ERROR)
        return WM_ERRCODE_FAILED;
    if (info->state != WM_DATA_SHARING_STATE_START && info->state != WM_DATA_SHARING_STATE_RETRY)
        return WM_ERRCODE_ILLEGAL_STATE;
    return aid == 0 ? stepParent(info, send, receive, ready) : stepChild(info, send, receive);
}

s32 WM_EndDataSharing(WMDataSharingInfo* info)
{
    s32 result = WMi_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (info == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (info->consoles == 0)
        return WM_ERRCODE_ILLEGAL_STATE;
    WM_SetPortCallback(info->port, NULL, NULL);
    info->consoles = 0;
    info->state = WM_DATA_SHARING_STATE_READY;
    return WM_ERRCODE_SUCCESS;
}

s32 WM_StartDataSharing(WMDataSharingInfo* info, u16 port, u16 consoles, u16 size, BOOL doubleMode)
{
    u16 ready = 1;
    s32 result = WMi_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (info == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (port >= WM_PORT_COUNT)
        return WM_ERRCODE_INVALID_PARAM;
    if (consoles == 0)
        return WM_ERRCODE_INVALID_PARAM;
    u16 aid = WM_GetAID();
    if (aid == 0)
        ready = WMi_GetMPReadyAIDs();

    MIi_CpuClearFast(0, info, sizeof(*info));
    info->writeIndex = 0;
    info->sendIndex = 0;
    info->readIndex = 0;
    info->dataSize = size;
    info->port = port;
    info->consoles = 0;
    info->isDouble = doubleMode ? true : false;
    info->consoles = consoles | 1 << aid;
    info->consoleCount = MATH_CountPopulation(info->consoles);
    info->setSize = info->dataSize * info->consoleCount;
    if (info->setSize > WM_SHARED_DATA_SIZE) {
        info->consoles = 0;
        return WM_ERRCODE_INVALID_PARAM;
    }
    info->setSize += DATA_SET_HEADER_SIZE;
    info->state = WM_DATA_SHARING_STATE_START;

    if (aid != 0) {
        info->sendIndex = PREVIOUS_SET(0);
        WM_SetPortCallback(port, WmDataSharingReceiveCallback_Child, info);
        return WM_ERRCODE_SUCCESS;
    }
    for (s32 i = 0; i < WM_DATA_SET_COUNT; i++)
        info->sets[i].consoles = info->consoles & (ready | PARENT_BIT);
    WM_SetPortCallback(port, WmDataSharingReceiveCallback_Parent, info);
    // The first sets go out empty.
    for (s32 i = 0; i < (info->isDouble == true ? 2 : 1); i++) {
        info->writeIndex = NEXT_SET(info->writeIndex);
        if (!sendSet(info, i, ready))
            return WM_ERRCODE_FAILED;
    }
    return WM_ERRCODE_SUCCESS;
}

// Key sharing is data sharing of the buttons among all.
s32 WM_EndDataSharing_0(WMDataSharingInfo* info)
{
    return WM_EndDataSharing(info);
}

s32 WM_StartKeySharing(WMDataSharingInfo* info, u16 port)
{
    return WM_StartDataSharing(info, port, WM_ALL_CONSOLES, sizeof(u16), true);
}
