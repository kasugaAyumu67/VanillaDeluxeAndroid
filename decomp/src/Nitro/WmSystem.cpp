#include "Nitro/Pxi.hpp"
#include "Nitro/WmInternal.hpp"

#define STATUS_AREA_SIZE 0x800

// The other processor sets a bit when it has sent something, and waits until it is gone.
#define FIFO_FLAGS (*(volatile u16*)0x027FFF96)
#define FIFO_FLAG_SENT 1

u16 wmInitialized;
WMWork* wm9buf;
OSMessageQueue bufMsgQ;

extern "C" {
OSMessage WMi_CommandQueueMessages[WM_COMMAND_COUNT];
WMPortCallback WMi_PortEvent;
WMCommand WMi_Commands[WM_COMMAND_COUNT];
}

// The children that can take packets now.
u16 WMi_GetMPReadyAIDs()
{
    u32 irq = OS_DisableInterrupts();
    u16 consoles;
    if (wm9buf != NULL) {
        WMStatus* status = wm9buf->status;
        WM_REFRESH(status->mpReadyConsoles);
        consoles = status->mpReadyConsoles;
    } else {
        consoles = 0;
    }
    OS_RestoreInterrupts(irq);
    return consoles;
}

u16 WM_GetConnectedAIDs()
{
    u32 irq = OS_DisableInterrupts();
    u32 consoles = wm9buf != NULL ? wm9buf->connected : 0;
    OS_RestoreInterrupts(irq);
    return consoles;
}

u16 WM_GetAID()
{
    u32 irq = OS_DisableInterrupts();
    u16 aid = wm9buf != NULL ? wm9buf->aid : 0;
    OS_RestoreInterrupts(irq);
    return aid;
}

void WmClearFifoRecvFlag()
{
    if (FIFO_FLAGS & FIFO_FLAG_SENT)
        FIFO_FLAGS &= ~FIFO_FLAG_SENT;
}

// All ports hear who came and who went.
static inline void tellPorts(WMWork* work, const WMCommand* event)
{
    u16 state = 0;
    u16 aid = 0;
    u16 ownAid = 0;
    u16 reason = 0;
    const u8* macAddress = NULL;
    const u8* ssid = NULL;
    u16 parentSize = 0;
    u16 childSize = 0;
    if (event->apiid == WM_APIID_START_PARENT) {
        const WMStartParentCallback* started = (const WMStartParentCallback*)event;
        state = started->state;
        aid = started->aid;
        ownAid = 0;
        macAddress = started->macAddress;
        ssid = started->ssid;
        reason = started->reason;
        parentSize = started->parentSize;
        childSize = started->childSize;
    } else if (event->apiid == WM_APIID_START_CONNECT) {
        const WMStartConnectCallback* connected = (const WMStartConnectCallback*)event;
        state = connected->state;
        aid = 0;
        ownAid = connected->aid;
        macAddress = connected->macAddress;
        ssid = NULL;
        reason = connected->reason;
        parentSize = connected->parentSize;
        childSize = connected->childSize;
    }
    if (state != WM_STATECODE_CONNECTED && state != WM_STATECODE_DISCONNECTED
        && state != WM_STATECODE_DISCONNECTED_FROM_MYSELF)
        return;

    if (state == WM_STATECODE_CONNECTED)
        work->connected |= 1 << aid;
    else
        work->connected &= ~(1 << aid);
    work->aid = ownAid;

    MI_CpuClear8(&WMi_PortEvent, sizeof(WMi_PortEvent));
    WMi_PortEvent.apiid = WM_APIID_PORT_RECV;
    WMi_PortEvent.errcode = WM_ERRCODE_SUCCESS;
    WMi_PortEvent.state = state;
    WMi_PortEvent.buffer = NULL;
    WMi_PortEvent.data = NULL;
    WMi_PortEvent.length = 0;
    WMi_PortEvent.aid = aid;
    WMi_PortEvent.ownAid = ownAid;
    WMi_PortEvent.connected = work->connected;
    WMi_PortEvent.sequenceNumber = 0xFFFF;
    WMi_PortEvent.reason = reason;
    MI_CpuCopy8(macAddress, WMi_PortEvent.macAddress, sizeof(WMi_PortEvent.macAddress));
    if (ssid != NULL)
        MIi_CpuCopy16(ssid, WMi_PortEvent.ssid, sizeof(WMi_PortEvent.ssid));
    else
        MI_CpuClear16(WMi_PortEvent.ssid, sizeof(WMi_PortEvent.ssid));
    WMi_PortEvent.sendSize = ownAid == 0 ? parentSize : childSize;
    WMi_PortEvent.receiveSize = ownAid == 0 ? childSize : parentSize;
    for (u16 port = 0; port < WM_PORT_COUNT; port++) {
        WMi_PortEvent.port = port;
        if (work->portCallbacks[port] != NULL) {
            WMi_PortEvent.arg = work->portCallbackArgs[port];
            work->portCallbacks[port](&WMi_PortEvent);
        }
    }
}

void WmReceiveFifo(s32 tag, u32 data, BOOL error)
{
    WMWork* work = wm9buf;
    WMCommand* event = (WMCommand*)data;
    if (error)
        return;
    DC_InvalidateRange(work->receiveBuffer, WM_COMMAND_SIZE);
    if (!work->hasNoStatus)
        DC_InvalidateRange(work->status, STATUS_AREA_SIZE);
    if (event != work->receiveBuffer)
        DC_InvalidateRange(event, WM_COMMAND_SIZE);

    switch (event->apiid) {
    case WM_APIID_INDICATION:
        if (((WMIndCallback*)event)->errcode == WM_ERRCODE_FLASH_ERROR)
            OS_Terminate();
        if (work->indicationCallback != NULL)
            work->indicationCallback(event);
        break;
    case WM_APIID_PORT_RECV: {
        WMPortCallback* received = (WMPortCallback*)event;
        if (work->portCallbacks[received->port] != NULL) {
            received->arg = work->portCallbackArgs[received->port];
            received->connected = work->connected;
            DC_InvalidateRange(received->buffer, work->status->mpReceiveBufferSize);
            work->portCallbacks[received->port](received);
        }
        break;
    }
    case WM_APIID_PORT_SEND: {
        WMSetMPDataCallback* sent = (WMSetMPDataCallback*)event;
        sent->apiid = WM_APIID_SET_MP_DATA;
        if (sent->callback != NULL)
            sent->callback(sent);
        break;
    }
    default:
        if (event->apiid >= WM_APIID_COUNT)
            break;
        if (event->apiid == WM_APIID_START_MP) {
            WMStartMPCallback* started = (WMStartMPCallback*)event;
            if ((started->state == WM_STATECODE_MPEND_IND || started->state == WM_STATECODE_MP_IND)
                && started->errcode == WM_ERRCODE_SUCCESS)
                DC_InvalidateRange(started->received, work->status->mpReceiveBufferSize);
        }
        if (event->apiid == WM_APIID_END && ((WMCallback*)event)->errcode == WM_ERRCODE_SUCCESS) {
            WMCallbackFunc callback = work->callbacks[event->apiid];
            WM_Finish();
            if (callback != NULL)
                callback(event);
            return;
        }
        if (work->callbacks[event->apiid] != NULL) {
            work->callbacks[event->apiid](event);
            if (!wmInitialized)
                return;
        }
        if (event->apiid == WM_APIID_START_PARENT || event->apiid == WM_APIID_START_CONNECT)
            tellPorts(work, event);
        break;
    }

    DC_InvalidateRange(work->receiveBuffer, WM_COMMAND_SIZE);
    WmClearFifoRecvFlag();
    if (event != work->receiveBuffer) {
        event->apiid |= WM_COMMAND_FREE;
        DC_StoreRange(event, WM_COMMAND_SIZE);
    }
}

s32 WMi_CheckStateEx(s32 count, ...)
{
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_REFRESH(wm9buf->status->state);
    u16 state = wm9buf->status->state;
    result = WM_ERRCODE_ILLEGAL_STATE;
    va_list states;
    va_start(states, count);
    for (; count != 0; count--) {
        if (va_arg(states, u32) == state)
            result = WM_ERRCODE_SUCCESS;
    }
    va_end(states);
    return result;
}

s32 WMi_CheckIdle()
{
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_REFRESH(wm9buf->status->state);
    return wm9buf->status->state <= WM_STATE_STOP ? WM_ERRCODE_ILLEGAL_STATE : WM_ERRCODE_SUCCESS;
}

s32 WMi_CheckInitialized()
{
    return wmInitialized ? WM_ERRCODE_SUCCESS : WM_ERRCODE_ILLEGAL_STATE;
}

WMWork* WMi_GetSystemWork()
{
    return wm9buf;
}

static inline s32 send(WMCommand* command, u32 size)
{
    DC_StoreRange(command, size);
    s32 result = PXI_SendWordByFifo(PXI_FIFO_TAG_WM, (u32)command, false);
    OS_SendMessage(&bufMsgQ, command, OS_MESSAGE_BLOCK);
    return result < 0 ? WM_ERRCODE_FIFO_ERROR : WM_ERRCODE_OPERATING;
}

s32 WMi_SendCommandDirect(const void* command, u32 size)
{
    WMCommand* buffer = WmGetCommandBuffer4Arm7();
    if (buffer == NULL)
        return WM_ERRCODE_FIFO_ERROR;
    MI_CpuCopy8(command, buffer, size);
    return send(buffer, size);
}

s32 WMi_SendCommand(u16 apiid, u16 count, ...)
{
    WMCommand* buffer = WmGetCommandBuffer4Arm7();
    if (buffer == NULL)
        return WM_ERRCODE_FIFO_ERROR;
    buffer->apiid = apiid;
    va_list params;
    va_start(params, count);
    for (s32 i = 0; i < count; i++)
        buffer->params[i] = va_arg(params, u32);
    va_end(params);
    return send(buffer, sizeof(WMCommand));
}

// The one that was used first is the first to be free again.
WMCommand* WmGetCommandBuffer4Arm7()
{
    OSMessage message;
    if (!OS_ReceiveMessage(&bufMsgQ, &message, OS_MESSAGE_NOBLOCK))
        return NULL;
    WMCommand* buffer = (WMCommand*)message;
    WM_REFRESH(buffer->apiid);
    if (buffer->apiid & WM_COMMAND_FREE)
        return buffer;
    OS_JamMessage(&bufMsgQ, buffer, OS_MESSAGE_BLOCK);
    return NULL;
}

void WMi_SetCallbackTable(u16 apiid, WMCallbackFunc callback)
{
    wm9buf->callbacks[apiid] = callback;
}

s32 WM_Finish()
{
    if (WMi_CheckInitialized() != WM_ERRCODE_SUCCESS)
        return WM_ERRCODE_ILLEGAL_STATE;
    s32 result = WMi_CheckStateEx(1, WM_STATE_READY);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WmClearFifoRecvFlag();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, NULL);
    wm9buf = NULL;
    wmInitialized = false;
    return WM_ERRCODE_SUCCESS;
}

s32 WMi_InitCore(void* work, u16 dmaChannel, u32 size)
{
    if (wmInitialized)
        return WM_ERRCODE_ILLEGAL_STATE;
    wmInitialized = true;
    if (work == NULL) {
        wmInitialized = false;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if (dmaChannel > WM_DMA_CHANNEL_MAX) {
        wmInitialized = false;
        return WM_ERRCODE_INVALID_PARAM;
    }
    if ((u32)work & 31) {
        wmInitialized = false;
        return WM_ERRCODE_INVALID_PARAM;
    }
    PXI_Init();
    if (!PXI_IsCallbackReady(PXI_FIFO_TAG_WM, MI_PROCESSOR_ARM7)) {
        wmInitialized = false;
        return WM_ERRCODE_WM_DISABLE;
    }

    DC_InvalidateRange(work, size);
    MI_DmaFill32(dmaChannel, work, 0, size);
    WMMemory* memory = (WMMemory*)work;
    wm9buf = &memory->work;
    wm9buf->arm7Work = memory->arm7Work;
    wm9buf->status = (WMStatus*)memory->status;
    wm9buf->indicationBuffer = memory->indicationBuffer;
    wm9buf->receiveBuffer = &memory->receiveBuffer;
    WmClearFifoRecvFlag();
    wm9buf->dmaChannel = dmaChannel;
    wm9buf->connected = 0;
    wm9buf->aid = 0;
    for (s32 port = 0; port < WM_PORT_COUNT; port++)
        WM_SetPortCallback(port, NULL, NULL);

    OS_InitMessageQueue(&bufMsgQ, WMi_CommandQueueMessages, WM_COMMAND_COUNT);
    for (s32 i = 0; i < WM_COMMAND_COUNT; i++) {
        WMi_Commands[i].apiid = WM_COMMAND_FREE;
        DC_StoreRange(&WMi_Commands[i].apiid, sizeof(u16));
        OS_SendMessage(&bufMsgQ, &WMi_Commands[i], OS_MESSAGE_BLOCK);
    }
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_WM, WmReceiveFifo);
    return WM_ERRCODE_SUCCESS;
}

s32 WM_Init(void* work, u16 dmaChannel)
{
    s32 result = WMi_InitCore(work, dmaChannel, sizeof(WMMemory));
    if (result == WM_ERRCODE_SUCCESS)
        wm9buf->hasNoStatus = false;
    return result;
}
