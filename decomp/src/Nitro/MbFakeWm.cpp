// Download play: how the fake child uses the wireless device.
#include "Nitro/MbInternal.hpp"

#define FLUSH_SIZE 4                        // for any message
#define MP_FREQUENCY 1                      // exchanges each frame

// What WM adds to the packets in its buffers.
#define SEND_BUFFER_SIZE(packetSize) MB_ROUND_UP((packetSize) + 2)
#define RECEIVE_BUFFER_SIZE(packetSize) (MB_ROUND_UP((packetSize) + 54) * 2)

extern "C" {
MBFiWm* MBFi_Wm;

BOOL MBi_WMIsSendEnabled();
void MBi_WMStateInDisconnect();
}

static inline void tell(s32 event, void* arg)
{
    if (MBFi_Wm->callback != NULL)
        MBFi_Wm->callback(event, arg);
}

static inline void tellError(s32 event, u16 api, u16 error)
{
    if (MBFi_Wm->callback == NULL)
        return;
    WMCallback arg;
    arg.apiid = api;
    arg.errcode = error;
    MBFi_Wm->callback(event, &arg);
}

extern "C" {

void MBi_WMClearCallback()
{
    WM_SetPortCallback(MB_PORT, NULL, NULL);
}

// ---- Packets

void MBi_WMSendCallback(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;
    MBFi_Wm->isSending = false;
    if (event->errcode == WM_ERRCODE_SUCCESS)
        tell(MB_EVENT_CHILD_SENT, arg);
    else if (event->errcode == WM_ERRCODE_TIMEOUT)
        tell(MB_EVENT_CHILD_SEND_TIMEOUT, arg);
    else
        tell(MB_EVENT_CHILD_SEND_FAILED, arg);
    tell(MB_EVENT_SEND_ENABLED, NULL);
}

s32 MBi_MPSendToParent(u32 size, u16 to, const void* data)
{
    DC_FlushRange(data, FLUSH_SIZE);
    DC_WaitWriteBufferEmpty();
    if (!MBi_WMIsSendEnabled())
        return WM_ERRCODE_FAILED;
    s32 error = WM_SetMPDataToPortEx(MBi_WMSendCallback, NULL, data, size, to, MB_PORT, MB_PRIORITY);
    if (error == WM_ERRCODE_OPERATING)
        MBFi_Wm->isSending = true;
    return error;
}

void MBi_WMPortCallback(void* arg)
{
    const WMPortCallback* event = (const WMPortCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS)
        return;
    switch (event->state) {
    case WM_STATECODE_PORT_RECV:
        tell(MB_EVENT_CHILD_RECEIVED, arg);
        break;
    case WM_STATECODE_CONNECTED:
    case WM_STATECODE_DISCONNECTED:
    case WM_STATECODE_PORT_INIT:
    case WM_STATECODE_DISCONNECTED_FROM_MYSELF:
        break;
    }
}

BOOL MBi_WMIsSendEnabled()
{
    return MBFi_Wm->isMPStarted == true && !MBFi_Wm->isSending && !MBFi_Wm->isEnding;
}

// ---- The end: no more packets, disconnected. StateIn begins a step, StateOut is its callback.

void MBi_WMStateOutReset(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS)
        tellError(MB_EVENT_CALLBACK_ERROR, event->apiid, event->errcode);
    else
        tell(MB_EVENT_DISCONNECT_COMPLETE, NULL);
}

void MBi_WMReset()
{
    s32 error = WM_Reset(MBi_WMStateOutReset);
    if (error != WM_ERRCODE_OPERATING)
        tellError(MB_EVENT_API_ERROR, WM_APIID_RESET, error);
}

void MBi_WMStateOutDisconnect(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;
    MBFi_Wm->isEnding = false;
    if (event->errcode != WM_ERRCODE_SUCCESS)
        tellError(MB_EVENT_CALLBACK_ERROR, event->apiid, event->errcode);
    else
        tell(MB_EVENT_DISCONNECT_COMPLETE, NULL);
}

void MBi_WMStateInDisconnect()
{
    s32 error = WM_Disconnect(MBi_WMStateOutDisconnect, 0);
    if (error != WM_ERRCODE_OPERATING) {
        MBFi_Wm->isEnding = false;
        tellError(MB_EVENT_API_ERROR, WM_APIID_DISCONNECT, error);
    }
}

void MBi_WMStateOutEndMP(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        MBFi_Wm->isEnding = false;
        tellError(MB_EVENT_CALLBACK_ERROR, event->apiid, event->errcode);
        return;
    }
    MBFi_Wm->isMPStarted = false;
    MBi_WMStateInDisconnect();
}

void MBi_WMDisconnect()
{
    MBFi_Wm->isEnding = true;
    s32 error = WM_EndMP(MBi_WMStateOutEndMP);
    if (error != WM_ERRCODE_OPERATING) {
        MBFi_Wm->isEnding = false;
        tellError(MB_EVENT_API_ERROR, WM_APIID_END_MP, error);
    }
}

// ---- The start: connected, then packets

void MBi_WMStateOutStartMP(void* arg)
{
    const WMStartMPCallback* event = (const WMStartMPCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        if (event->errcode == WM_ERRCODE_SEND_FAILED || event->errcode == WM_ERRCODE_TIMEOUT
            || event->errcode == WM_ERRCODE_INVALID_POLLBITMAP)
            return;
        tellError(MB_EVENT_CALLBACK_ERROR, event->apiid, event->errcode);
        return;
    }
    switch (event->state) {
    case WM_STATECODE_MP_START:
        MBFi_Wm->isMPStarted = true;
        MBFi_Wm->isSending = false;
        MBFi_Wm->unk1E = 0;
        tell(MB_EVENT_MP_STARTED, NULL);
        tell(MB_EVENT_SEND_ENABLED, NULL);
        break;
    case WM_STATECODE_MP_IND:
    case WM_STATECODE_MPACK_IND:
        break;
    default:
        tellError(MB_EVENT_CALLBACK_ERROR, event->apiid, WM_ERRCODE_FAILED);
        break;
    }
}

void MBi_ChildStartMP(void* sendBuffer, void* receiveBuffer)
{
    MBFi_Wm->sendBuffer = sendBuffer;
    MBFi_Wm->receiveBuffer = receiveBuffer;
    s32 error = WM_SetPortCallback(MB_PORT, MBi_WMPortCallback, NULL);
    if (error != WM_ERRCODE_SUCCESS) {
        tellError(MB_EVENT_API_ERROR, WM_APIID_START_MP, error);
        return;
    }
    error = WM_StartMPEx(MBi_WMStateOutStartMP, receiveBuffer, MBFi_Wm->receiveBufferSize, sendBuffer, MBFi_Wm->sendBufferSize,
                         MP_FREQUENCY, 0, false, false, true, true);
    if (error != WM_ERRCODE_OPERATING)
        tellError(MB_EVENT_API_ERROR, WM_APIID_START_MP, error);
}

void MBi_WMStateOutStartConnect(void* arg)
{
    const WMStartConnectCallback* event = (const WMStartConnectCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        tell(MB_EVENT_CONNECT_FAILED, arg);
        return;
    }
    switch (event->state) {
    case WM_STATECODE_CONNECT_START:
    case WM_STATECODE_BEACON_LOST:
    case WM_STATECODE_DISCONNECTED_FROM_MYSELF:
        break;
    case WM_STATECODE_CONNECTED:
        tell(MB_EVENT_CONNECTED, arg);
        break;
    case WM_STATECODE_DISCONNECTED:
        tell(MB_EVENT_DISCONNECTED_BY_PARENT, NULL);
        break;
    }
}

void MBi_WMStartConnect(WMBssDesc* parent)
{
    MBFi_Wm->isMPStarted = false;
    MBFi_Wm->isEnding = false;
    MBFi_Wm->sendBufferSize = SEND_BUFFER_SIZE(parent->gameInfo.childMaxSize);
    MBFi_Wm->receiveBufferSize = RECEIVE_BUFFER_SIZE(parent->gameInfo.parentMaxSize);
    MBFi_Wm->parentPacketSize = parent->gameInfo.parentMaxSize;
    MBFi_Wm->childPacketSize = parent->gameInfo.childMaxSize;
    MBFi_Wm->blockSize = MBFi_Wm->parentPacketSize - MB_PARENT_MESSAGE_SIZE;
    MBi_SetChildMPMaxSize(MBFi_Wm->childPacketSize);
    if (WM_StartConnectEx(MBi_WMStateOutStartConnect, parent, NULL, true, 0) != WM_ERRCODE_OPERATING)
        tell(MB_EVENT_CONNECT_FAILED, NULL);
}

void MBi_WMSetCallback(MBiEventCallback callback)
{
    u32 state = OS_DisableInterrupts();
    MBFi_Wm->callback = callback;
    OS_RestoreInterrupts(state);
}

void MBi_WMSetBuffer(MBFiWm* wm)
{
    MBFi_Wm = wm;
    MBFi_Wm->unkC = 0;
    MBFi_Wm->isMPStarted = false;
    MBFi_Wm->unk1E = 0;
    MBFi_Wm->isSending = false;
    MBFi_Wm->isEnding = false;
    MBFi_Wm->sendBuffer = NULL;
    MBFi_Wm->receiveBuffer = NULL;
    MBFi_Wm->callback = NULL;
}

}
