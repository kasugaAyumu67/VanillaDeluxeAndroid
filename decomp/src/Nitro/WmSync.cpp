#include "Nitro/Rtc.hpp"
#include "Nitro/WmInternal.hpp"

#define TGID_NONE 0x10000
#define ALLOWED_CHANNELS (*(volatile u16*)0x027FFCFA)           // in the console's settings

extern "C" u32 WMi_LastTgid;
u32 WMi_LastTgid = TGID_NONE;

// The clock gives the first.
u16 WM_GetNextTgid()
{
    if (WMi_LastTgid == TGID_NONE) {
        RTCTime time;
        RTC_Init();
        if (RTC_GetTime(&time) == RTC_RESULT_SUCCESS)
            WMi_LastTgid = (u16)(time.second + (time.minute << 8));
    }
    WMi_LastTgid = (u16)(WMi_LastTgid + 1);
    return WMi_LastTgid;
}

// Consoles that do the same at the same time would never find each other.
static inline u16 getConsoleNumber()
{
    u8 macAddress[6];
    OS_GetMacAddress(macAddress);
    u16 sum = 0;
    for (s32 i = 0; i < 6; i++)
        sum += macAddress[i];
    return sum + OS_GetVBlankCount();
}

u16 WM_GetDispersionScanPeriod()
{
    return 30 + (u16)(getConsoleNumber() * 13) % 10;
}

u16 WM_GetDispersionBeaconPeriod()
{
    return 200 + (u16)(getConsoleNumber() * 7) % 20;
}

// 0 to 3.
u32 WM_GetLinkLevel()
{
    WMWork* work = WMi_GetSystemWork();
    if (WMi_CheckInitialized() != WM_ERRCODE_SUCCESS)
        return 0;
    WM_REFRESH(work->status->state);
    switch (work->status->state) {
    case WM_STATE_MP_PARENT:
        WM_REFRESH(work->status->children);
        if (work->status->children == 0)
            return 0;
        // fallthrough
    case WM_STATE_MP_CHILD:
    case WM_STATE_DCF_CHILD:
        WM_REFRESH(work->status->linkLevel);
        return work->status->linkLevel;
    }
    return 0;
}

u16 WM_GetAllowedChannel()
{
    return WMi_CheckInitialized() == WM_ERRCODE_SUCCESS ? ALLOWED_CHANNELS : WM_CHANNELS_UNKNOWN;
}

WMMPReceived* WM_ReadMPData(const WMMPReceivedHeader* header, u16 aid)
{
    WMWork* work = WMi_GetSystemWork();
    if (WMi_CheckInitialized() != WM_ERRCODE_SUCCESS)
        return NULL;
    if (!WM_AID_IS_CHILD(aid))
        return NULL;
    WM_REFRESH(work->status->children);
    if (!(work->status->children & 1 << aid))
        return NULL;
    if (header->count == 0)
        return NULL;
    WMMPReceived* received = (WMMPReceived*)header->received;
    s32 i = 0;
    do {
        if (received->aid == aid)
            return received;
        i++;
        received = (WMMPReceived*)((u8*)received + header->length);
    } while (i < header->count);
    return NULL;
}

#define PARENT_HEADERS_SIZE 10              // before all that the children sent
#define PARENT_RECEIVED_HEADER_SIZE 12      // and with each
#define CHILD_HEADERS_SIZE 50

// Two buffers: one is filled while the other is read.
s32 WM_GetMPReceiveBufferSize()
{
    WMWork* work = WMi_GetSystemWork();
    if (WMi_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD) != WM_ERRCODE_SUCCESS)
        return 0;
    WM_REFRESH(work->status->isMPOn);
    if (work->status->isMPOn == true)
        return 0;
    WM_REFRESH(work->status->aid);
    BOOL isParent = work->status->aid == 0;
    WM_REFRESH(work->status->mpReceiveSize);
    s32 size = work->status->mpReceiveSize;
    if (isParent != true)
        return WM_CACHE_ALIGNED(size + CHILD_HEADERS_SIZE) * 2;
    WM_REFRESH(work->status->parentParam.maxChildren);
    size = (size + PARENT_RECEIVED_HEADER_SIZE) * work->status->parentParam.maxChildren + PARENT_HEADERS_SIZE;
    return WM_CACHE_ALIGNED(size) * 2;
}

s32 WM_GetMPSendBufferSize()
{
    WMWork* work = WMi_GetSystemWork();
    if (WMi_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD) != WM_ERRCODE_SUCCESS)
        return 0;
    WM_REFRESH(work->status->isMPOn);
    if (work->status->isMPOn == true)
        return 0;
    DC_InvalidateRange(&work->status->mpSendSize, 4);
    return WM_CACHE_ALIGNED(work->status->mpSendSize);
}

s32 WM_ReadStatus(WMStatus* to)
{
    WMWork* work = WMi_GetSystemWork();
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (to == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    DC_InvalidateRange(work->status, sizeof(WMStatus));
    MIi_CpuCopyFast(work->status, to, sizeof(WMStatus));
    return WM_ERRCODE_SUCCESS;
}

// The callback is told at once who is there already.
s32 WM_SetPortCallback(u16 port, WMCallbackFunc callback, void* arg)
{
    WMPortCallback event;
    if (callback != NULL) {
        MI_CpuClear8(&event, sizeof(event));
        event.apiid = WM_APIID_PORT_RECV;
        event.errcode = WM_ERRCODE_SUCCESS;
        event.state = WM_STATECODE_PORT_INIT;
        event.port = port;
        event.buffer = NULL;
        event.data = NULL;
        event.length = 0;
        event.sequenceNumber = 0xFFFF;
        event.arg = arg;
        event.aid = 0;
        OS_GetMacAddress(event.macAddress);
    }

    u32 irq = OS_DisableInterrupts();
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS) {
        OS_RestoreInterrupts(irq);
        return result;
    }
    WMWork* work = WMi_GetSystemWork();
    work->portCallbacks[port] = callback;
    work->portCallbackArgs[port] = arg;
    if (callback != NULL) {
        event.connected = WM_GetConnectedAIDs();
        event.ownAid = WM_GetAID();
        callback(&event);
    }
    OS_RestoreInterrupts(irq);
    return WM_ERRCODE_SUCCESS;
}

s32 WM_SetIndCallback(WMCallbackFunc callback)
{
    u32 irq = OS_DisableInterrupts();
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS) {
        OS_RestoreInterrupts(irq);
        return result;
    }
    WMi_GetSystemWork()->indicationCallback = callback;
    OS_RestoreInterrupts(irq);
    return WM_ERRCODE_SUCCESS;
}
