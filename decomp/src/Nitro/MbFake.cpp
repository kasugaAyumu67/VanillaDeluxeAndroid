// Download play's fake child: a game from a card finds a parent, asks it for a program and goes through all states up to
// the start, but nothing is stored. The parent can't tell the difference.
#include "Nitro/MbInternal.hpp"

#define LOCKED_SCAN_TIME 220                // ms: longer than the time between two beacons
#define SCAN_TIME 10
#define MESSAGE_SIZE 8

extern "C" {
u16 MBFi_IsInitialized;
MBFiWork* MBFi_Work;
const u8 MBi_BroadcastBssid[WM_SIZE_BSSID] = { 255, 255, 255, 255, 255, 255 };

void MBFi_CommChangeChildState(u16 state, void* arg);
void MBFi_EndComplete();
void MBFi_ScanCallback(u16 type, MBiReceivedGame* game, s32 index);
void MBFi_ScanErrorCallback(u16 api, u16 error);
void MBFi_StateInStartScan();
void MBFi_StateInEndScan();

BOOL MB_FakeGetParentBssDesc(u16 index, WMBssDesc* desc)
{
    if (index >= MB_PARENT_COUNT)
        return false;
    u32 state = OS_DisableInterrupts();
    const MBiReceivedGame* game = MB_GetGameInfoRecvList(index);
    if (game == NULL) {
        OS_RestoreInterrupts(state);
        return false;
    }
    MI_CpuCopy8(&game->desc, desc, sizeof(WMBssDesc));
    OS_RestoreInterrupts(state);
    return true;
}

BOOL MB_FakeGetParentGameInfo(u16 index, MBGameInfo* info)
{
    if (index >= MB_PARENT_COUNT)
        return false;
    u32 state = OS_DisableInterrupts();
    const MBiReceivedGame* game = MB_GetGameInfoRecvList(index);
    if (game == NULL) {
        OS_RestoreInterrupts(state);
        return false;
    }
    MI_CpuCopy8(&game->info, info, sizeof(MBGameInfo));
    OS_RestoreInterrupts(state);
    return true;
}

// ---- Messages

void MBFi_CommChildSendData()
{
    MBiChildMessage message;
    MBiRequest request;

    switch (MBFi_Work->state) {
    case MBF_STATE_REQUESTING:
        request.version = MB_REQUEST_VERSION;
        request.ggid = MBFi_Work->parentGgid;
        request.fileNo = MBFi_Work->fileNo;
        MI_CpuCopy8(&MBFi_Work->user, &request.user, sizeof(MBUserInfo));
        message.type = MB_MESSAGE_REQUEST;
        message.u.piece.index = MBi_SendRequestDataPiece(message.u.piece.data, &request);
        if (MBi_MakeChildSendBuffer(&message, MBFi_Work->message) == NULL)
            return;
        break;
    case MBF_STATE_GOT_FILE_INFO:
        message.type = MB_MESSAGE_GOT_FILE_INFO;
        MBi_MakeChildSendBuffer(&message, MBFi_Work->message);
        break;
    case MBF_STATE_RECEIVING:
        return;
    case MBF_STATE_RECEIVED:
        message.type = MB_MESSAGE_GOT_ALL;
        MBi_MakeChildSendBuffer(&message, MBFi_Work->message);
        break;
    case MBF_STATE_BOOTING:
        message.type = MB_MESSAGE_BOOTING;
        MBi_MakeChildSendBuffer(&message, MBFi_Work->message);
        break;
    default:
        message.type = MB_MESSAGE_NONE;
        MBi_MakeChildSendBuffer(&message, MBFi_Work->message);
        break;
    }
    MBi_MPSendToParent(MESSAGE_SIZE, WM_ALL_CONSOLES, MBFi_Work->message);
}

void MBFi_CommChildRecvData(const WMPortCallback* event)
{
    MBiParentMessage message;
    MBi_SetRecvBufferFromParent(&message, (const u8*)event->data);

    switch (message.type) {
    case MB_MESSAGE_WAIT_REQUEST:
        if (MBFi_Work->state == MBF_STATE_CONNECTED)
            MBFi_CommChangeChildState(MBF_STATE_REQUESTING, NULL);
        break;
    case MB_MESSAGE_REFUSED:
        if (MBFi_Work->state == MBF_STATE_REQUESTING)
            MBFi_CommChangeChildState(MBF_STATE_REFUSED, NULL);
        break;
    case MB_MESSAGE_MEMBER_FULL:
        if (MBFi_Work->state == MBF_STATE_REQUESTING)
            MBFi_CommChangeChildState(MBF_STATE_MEMBER_FULL, NULL);
        break;
    case MB_MESSAGE_FILE_INFO:
        if (MBFi_Work->state == MBF_STATE_REQUESTING)
            MBFi_CommChangeChildState(MBF_STATE_GOT_FILE_INFO, NULL);
        break;
    case MB_MESSAGE_BLOCK:                  // the first one is enough
        if (MBFi_Work->state == MBF_STATE_GOT_FILE_INFO)
            MBFi_CommChangeChildState(MBF_STATE_RECEIVING, NULL);
        if (MBFi_Work->state == MBF_STATE_RECEIVING)
            MBFi_CommChangeChildState(MBF_STATE_RECEIVED, NULL);
        break;
    case MB_MESSAGE_BOOT:
        if (MBFi_Work->state == MBF_STATE_RECEIVED)
            MBFi_CommChangeChildState(MBF_STATE_BOOTING, NULL);
        else if (MBFi_Work->state == MBF_STATE_BOOTING)
            MBi_WMDisconnect();
        break;
    }
}

static inline void tellError(u16 error)
{
    if (MBFi_Work->stateCallback != NULL)
        MBFi_Work->stateCallback(MBF_STATE_ERROR, &error);
}

void MBFi_WMCallback(s32 event, void* arg)
{
    switch (event) {
    case MB_EVENT_CONNECT_FAILED:
        MBFi_CommChangeChildState(MBF_STATE_CONNECT_FAILED, NULL);
        break;
    case MB_EVENT_CONNECTED:
        MBFi_CommChangeChildState(MBF_STATE_CONNECTED, arg);
        MBi_ChildStartMP(MBFi_Work->sendBuffer, MBFi_Work->receiveBuffer);
        break;
    case MB_EVENT_DISCONNECTED_BY_PARENT:
        MBFi_CommChangeChildState(MBF_STATE_DISCONNECTED_BY_PARENT, arg);
        break;
    case MB_EVENT_SEND_ENABLED:
        MBFi_CommChildSendData();
        break;
    case MB_EVENT_CHILD_RECEIVED:
        MBFi_CommChildRecvData((const WMPortCallback*)arg);
        break;
    case MB_EVENT_DISCONNECT_COMPLETE:
        if (MBFi_Work->state == MBF_STATE_BOOTING)
            MBFi_CommChangeChildState(MBF_STATE_BOOT_READY, NULL);
        else
            MBFi_CommChangeChildState(MBF_STATE_DISCONNECTED, NULL);
        if (MBFi_Work->isEnding)
            MBFi_EndComplete();
        break;
    case MB_EVENT_API_ERROR:
        tellError(MBi_GetErrorOfCode(((const WMCallback*)arg)->errcode));
        break;
    case MB_EVENT_CALLBACK_ERROR:
        tellError(MBi_GetErrorOfApi(((const WMCallback*)arg)->apiid));
        break;
    }
}

// The number is one from the scan callback.
BOOL MB_FakeEntryToParent(u32 index)
{
    const MBiReceivedGame* game = MB_GetGameInfoRecvList(index);
    if (game == NULL)
        return false;
    MBFi_Work->parentGgid = game->info.ggid;
    MBFi_Work->fileNo = game->info.fileNo;
    MBi_WMSetBuffer(&MBFi_Work->wm);
    MBi_WMSetCallback(MBFi_WMCallback);
    MBFi_CommChangeChildState(MBF_STATE_CONNECTING, NULL);
    MI_CpuCopy8(&game->desc, &MBFi_Work->desc, sizeof(WMBssDesc));
    MBi_WMStartConnect(&MBFi_Work->desc);
    return true;
}

// ---- The scan

void MBFi_StateOutEndScan(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        MBFi_ScanErrorCallback(WM_APIID_END_SCAN, event->errcode);
        return;
    }
    MBFi_Work->isEndingScan = false;
    if (MBFi_Work->isEnding)
        MBFi_EndComplete();
    else
        MBFi_ScanCallback(MB_FAKESCAN_ENDED, NULL, 0);
}

void MBFi_StateInEndScan()
{
    s32 error = WM_EndScan(MBFi_StateOutEndScan);
    if (error != WM_ERRCODE_OPERATING)
        MBFi_ScanErrorCallback(WM_APIID_END_SCAN, error);
}

// It ends after the scan of the current channel.
void MB_FakeEndScan()
{
    MBFi_Work->isScanning = false;
    MBFi_Work->isEndingScan = true;
}

// False: there is none.
BOOL MBFi_SetNextScanChannel()
{
    u16 allowed = WM_GetAllowedChannel();
    if (allowed == WM_CHANNELS_UNKNOWN || allowed == 0)
        return false;
    MBFi_Work->scan.channel++;
    do {
        MBFi_Work->scan.channel++;
        if (MBFi_Work->scan.channel > WM_CHANNEL_COUNT)
            MBFi_Work->scan.channel = 1;
    } while (!(allowed & 1 << (MBFi_Work->scan.channel - 1)));
    return true;
}

void MBFi_CommBeaconRecvCallback(s32 event, MBiReceivedGame* game, s32 index)
{
    switch (event) {
    case MB_BEACON_EVENT_COMPLETE:
        MBFi_ScanCallback(MB_FAKESCAN_PARENT_FOUND, game, index);
        break;
    case MB_BEACON_EVENT_LOST:
        MBFi_ScanCallback(MB_FAKESCAN_PARENT_LOST, game, index);
        break;
    case MB_BEACON_EVENT_INCOMPLETE:
    case MB_BEACON_EVENT_LIST_FULL:
        break;
    }
}

void MBFi_ScanUnlock()
{
    MBFi_Work->isScanLocked = false;
}

void MBFi_ScanLock(const u8* bssid)
{
    MBFi_Work->isScanLocked = true;
    for (s32 i = 0; i < WM_SIZE_BSSID; i++)
        MBFi_Work->scan.bssid[i] = bssid[i];
}

void MBFi_ScanErrorCallback(u16 api, u16 error)
{
    if (MBFi_Work->scanCallback == NULL)
        return;
    WMCallback arg;
    arg.apiid = api;
    arg.errcode = error;
    MBFi_Work->scanCallback(MB_FAKESCAN_ERROR, &arg);
}

void MBFi_ScanCallback(u16 type, MBiReceivedGame* game, s32 index)
{
    if (MBFi_Work->scanCallback == NULL)
        return;
    MBFakeScanArg arg;
    arg.index = index;
    if (game != NULL) {
        arg.info = &game->info;
        arg.desc = &game->desc;
    } else {
        arg.info = NULL;
        arg.desc = NULL;
    }
    MBFi_Work->scanCallback(type, &arg);
}

void MBFi_StateOutStartScanParent(void* arg)
{
    const WMStartScanCallback* event = (const WMStartScanCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        MBFi_ScanErrorCallback(WM_APIID_START_SCAN, event->errcode);
        return;
    }
    switch (event->state) {
    case WM_STATECODE_SCAN_START:
        break;
    case WM_STATECODE_PARENT_FOUND:
        if (event->gameInfo.ggid == MBFi_Work->ggid) {
            DC_InvalidateRange(&MBFi_Work->desc, sizeof(WMBssDesc));
            MB_RecvGameInfoBeacon(MBFi_CommBeaconRecvCallback, event->linkLevel, &MBFi_Work->desc);
            MB_CountGameInfoLifetime(MBFi_CommBeaconRecvCallback, true);
        }
        // fall through
    case WM_STATECODE_PARENT_NOT_FOUND:
        MB_CountGameInfoLifetime(MBFi_CommBeaconRecvCallback, false);
        if (MBFi_Work->isScanning)
            MBFi_StateInStartScan();
        else
            MBFi_StateInEndScan();
        break;
    default:
        MBFi_ScanErrorCallback(WM_APIID_START_SCAN, WM_ERRCODE_FAILED);
        break;
    }
}

void MBFi_StateInStartScan()
{
    if (MBFi_Work->isScanLocked) {
        MBFi_Work->scan.duration = LOCKED_SCAN_TIME;
    } else {
        for (s32 i = 0; i < WM_SIZE_BSSID; i++)
            MBFi_Work->scan.bssid[i] = MBi_BroadcastBssid[i];
        MBFi_Work->scan.duration = SCAN_TIME;
        if (!MBFi_SetNextScanChannel()) {
            MBFi_ScanErrorCallback(WM_APIID_MEASURE_CHANNEL, WM_ERRCODE_SUCCESS);
            return;
        }
    }
    if (MBFi_Work->scan.channel == 0)
        MBFi_Work->scan.channel = 1;
    s32 error = WM_StartScan(MBFi_StateOutStartScanParent, &MBFi_Work->scan);
    if (error != WM_ERRCODE_OPERATING)
        MBFi_ScanErrorCallback(WM_APIID_START_SCAN, error);
}

void MB_FakeStartScanParent(MBFakeScanCallback callback, u32 ggid)
{
    MBFi_Work->scanCallback = callback;
    MBFi_Work->ggid = ggid;
    MBFi_Work->scan.channel = 0;
    MBFi_Work->scan.to = &MBFi_Work->desc;
    MBFi_Work->isScanning = true;
    MBFi_Work->isScanLocked = false;
    MBFi_Work->beacons.locked = 0;
    MBFi_StateInStartScan();
}

// ----

void MBFi_CommChangeChildState(u16 state, void* arg)
{
    u32 interrupts = OS_DisableInterrupts();
    MBFi_Work->state = state;
    OS_RestoreInterrupts(interrupts);
    if (MBFi_Work->stateCallback != NULL)
        MBFi_Work->stateCallback(state, arg);
}

void MB_FakeSetCStateCallback(MBCommCStateCallback callback)
{
    u32 state = OS_DisableInterrupts();
    MBFi_Work->stateCallback = callback;
    OS_RestoreInterrupts(state);
}

u32 MB_FakeGetWorkSize()
{
    return sizeof(MBFiWork);
}

void MBFi_EndComplete()
{
    MBFi_IsInitialized = false;
    MBFi_Work->isEnding = false;
    MBi_WMClearCallback();
    MBFi_CommChangeChildState(MBF_STATE_END, NULL);
}

// The state callback hears of the end later on.
void MB_FakeEnd()
{
    if (MBFi_Work->isEnding)
        return;
    MBFi_Work->isEnding = true;

    switch (MBFi_Work->state) {
    case MBF_STATE_NONE:
        if (MBFi_Work->isScanning)
            MBFi_Work->isScanning = false;
        else if (!MBFi_Work->isEndingScan)
            MBFi_EndComplete();
        break;
    case MBF_STATE_CONNECTING:
    case MBF_STATE_CONNECTED:
    case MBF_STATE_CONNECT_FAILED:
    case MBF_STATE_DISCONNECTED_BY_PARENT:
    case MBF_STATE_REFUSED:
    case MBF_STATE_MEMBER_FULL:
    case MBF_STATE_ERROR:
        MBi_WMReset();
        break;
    case MBF_STATE_REQUESTING:
    case MBF_STATE_GOT_FILE_INFO:
    case MBF_STATE_RECEIVING:
    case MBF_STATE_RECEIVED:
        MBi_WMDisconnect();
        break;
    case MBF_STATE_BOOTING:                 // it ends by itself
        break;
    case MBF_STATE_BOOT_READY:
    case MBF_STATE_DISCONNECTED:
        MBFi_EndComplete();
        break;
    default:
        OS_Terminate();
        break;
    }
}

void MB_FakeInit(void* work, const MBUserInfo* user)
{
    if (MBFi_IsInitialized)
        return;
    MBFi_IsInitialized = true;
    MI_CpuClear8(work, sizeof(MBFiWork));
    MBFi_Work = (MBFiWork*)work;
    MBFi_Work->state = MBF_STATE_NONE;
    MI_CpuCopy8(user, &MBFi_Work->user, sizeof(MBUserInfo));
    MBi_SetBeaconRecvStatusBuffer(&MBFi_Work->beacons);
    MB_InitRecvGameInfoStatus();
    MBi_SetScanLockFunc(MBFi_ScanLock, MBFi_ScanUnlock);
}

}
