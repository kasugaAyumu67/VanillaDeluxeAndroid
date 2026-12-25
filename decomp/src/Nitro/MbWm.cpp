// Download play: how the parent, and a child that downloads, use the wireless device.
#include "Nitro/MbInternal.hpp"
#include "Nitro/Pxi.hpp"

#include <stddef.h>

u16 MBi_LifetimeFrame = 65535;
u16 MBi_LifetimeCam = 40;
u16 MBi_LifetimeMP = 40;
u16 MBi_LifetimeTable = 65535;
BOOL MBi_ParentPowerSave = true;
MBiScanUnlockCallback MBi_ScanUnlockCallback;
MBiScanLockCallback MBi_ScanLockCallback;
MBiBeaconReceiver* MBi_BeaconReceiver;
void (*MBi_BeaconSendCallback)(u32);
MBiBeaconSender MBi_BeaconSender;
u16 MBi_DmaChannel;
void* MBi_WmBuffer;
MBiWork* MBi_Work;
MBiParentWork* MBi_ParentWork;
WMScanParam MBi_ScanParam;
MBiTaskThread* MBi_TaskThreadWork;

#define SCAN_TIME 200                       // ms
#define SEND_TIMEOUT 1000                   // when there is one exchange each frame
#define BEACON_PERIOD 200                   // ms, and up to 19 more
#define DEFAULT_PARENT_PACKET_SIZE 0x100
#define CHILD_PACKET_SIZE 8
#define PROGRAM_NAME_LENGTH_MAX 16
#define TWO_CONSOLES_WAIT 13000             // cycles

// What WM adds to the packets in its buffers.
#define SEND_BUFFER_SIZE(packetSize) MB_ROUND_UP((packetSize) + 4)
#define RECEIVE_BUFFER_SIZE(packetSize, children) (MB_ROUND_UP(((packetSize) + 14) * (children) + 10) * 2)

// The time on the air for one exchange: each byte takes 4 microseconds.
#define PARENT_AIR_TIME(size) (((size) + 38) * 4 + 330)
#define CHILD_AIR_TIME(size) (((size) + 32) * 4 + 112)
#define AIR_TIME_MAX 5600

static inline void tell(s32 event, void* arg)
{
    MBi_Work->callback(event, arg);
}

static inline void setLifeTime(WMCallbackFunc callback)
{
    MBi_CheckWmErrcode(WM_APIID_SET_LIFETIME,
                       WM_SetLifeTime(callback, MBi_LifetimeTable, MBi_LifetimeCam, MBi_LifetimeFrame, MBi_LifetimeMP));
}

static inline void startMP(WMCallbackFunc callback)
{
    MBi_CheckWmErrcode(WM_APIID_START_MP,
                       WM_StartMPEx(callback, MBi_Work->receiveBuffer, MBi_Work->receiveBufferSize, MBi_Work->sendBuffer,
                                    MBi_Work->sendBufferSize, MBi_Work->isContinuous ? 0 : 1, 0, false, false, true, true));
}

extern "C" {

void MBi_CheckWmErrcode(u16 api, s32 error)
{
    if (error == WM_ERRCODE_OPERATING || error == WM_ERRCODE_SUCCESS)
        return;
    WMCallback arg;
    arg.apiid = api;
    arg.errcode = error;
    tell(MB_EVENT_API_ERROR, &arg);
}

BOOL MBi_IsStarted()
{
    return MBi_Work->isStarted == true;
}

u8 MBi_GetAttribute()
{
    const WMParentParam* param = &MBi_Work->param;
    return (param->isEntryAllowed ? WM_ATTRIBUTE_ENTRY : 0) | (param->isMultiBoot ? WM_ATTRIBUTE_MULTI_BOOT : 0)
         | (param->isKeySharing ? WM_ATTRIBUTE_KEY_SHARING : 0) | (param->isContinuous ? WM_ATTRIBUTE_CONTINUOUS : 0);
}

u16 MBi_GetTgid()
{
    return MBi_Work->param.tgid;
}

u32 MBi_GetGgid()
{
    return MBi_Work->param.ggid;
}

s32 MBi_SendMP(const void* data, s32 size, s32 receivers)
{
    s32 error;
    if (!MBi_Work->isMPStarted || MBi_Work->isEnding == true)
        return WM_ERRCODE_FAILED;

    switch (MBi_Work->mode) {
    case MB_MODE_PARENT:
        error = MBi_SetMPData(MBi_Work->wmCallback, data, size, MBi_Work->isContinuous ? 0 : SEND_TIMEOUT, receivers);
        break;
    case MB_MODE_CHILD:
        error = MBi_SetMPData(MBi_ChildCallback, data, size, 0, receivers);
        break;
    default:
        return WM_ERRCODE_FAILED;
    }
    if (error == WM_ERRCODE_OPERATING) {
        MBi_Work->isSending = true;
        error = WM_ERRCODE_SUCCESS;
    }
    return error;
}

s32 MBi_SetMPData(WMCallbackFunc callback, const void* data, u16 size, u16 timeout, u16 receivers)
{
    s32 error = WM_SetMPDataToPortEx(callback, NULL, data, size, receivers, MB_PORT, MB_PRIORITY);
    MBi_CheckWmErrcode(WM_APIID_SET_MP_DATA, error);
    return error;
}

void MBi_SetMaxScanTime(u16 time)
{
    MBi_ScanParam.duration = time;
}

void MB_DisconnectChild(u16 aid)
{
    WM_Disconnect(MBi_ParentCallback, aid);
    if (aid == 0 || aid >= MB_CHILD_COUNT + 1)
        return;
    MBi_ForgetChild(aid);
    MBi_ParentWork->childStates[aid - 1] = MB_COMM_PSTATE_NONE;
}

void MB_End()
{
    u32 state = OS_DisableInterrupts();
    if (MBi_ParentWork->isWMReady)
        OS_Terminate();
    MBi_CommEnd();
    OS_RestoreInterrupts(state);
}

s32 MBi_CommEnd()
{
    s32 error = WM_ERRCODE_FAILED;
    u32 state = OS_DisableInterrupts();
    if (!MBi_Work->isEnding) {
        MBi_Work->isScanning = false;
        MBi_Work->isEnding = true;
        if (MBi_IsTaskAvailable()) {
            MBi_EndTaskThread(MBi_CallReset_0);
            error = WM_ERRCODE_SUCCESS;
        } else {
            error = MBi_CallReset();
        }
    }
    OS_RestoreInterrupts(state);
    return error;
}

// For the task thread, when it ends.
void MBi_CallReset_0(MBiTask* task)
{
    MBi_CallReset();
}

s32 MBi_CallReset()
{
    s32 error = WM_Reset(MBi_Work->wmCallback);
    MBi_CheckWmErrcode(WM_APIID_RESET, error);
    if (error == WM_ERRCODE_OPERATING)
        error = WM_ERRCODE_SUCCESS;
    return error;
}

s32 MB_StartParent(u32 channel)
{
    MBi_ParentWork->isWMReady = false;
    return MBi_StartParentCore(channel);
}

s32 MBi_StartParentCore(u32 channel)
{
    u32 state = OS_DisableInterrupts();
    MBi_Work->param.channel = channel;
    MBi_WmBuffer = (void*)MB_ROUND_UP((u32)(MBi_ParentWork + 1));

    MBCommPStateCallback callback = MBi_ParentWork->stateCallback;      // all but this one starts at 0
    MI_CpuClear16(MBi_ParentWork->childUsers, sizeof(MBiParentWork) - offsetof(MBiParentWork, childUsers));
    MB_CommSetParentStateCallback(callback);

    MBi_ParentWork->blockSize = MBi_Work->parentPacketSize - MB_PARENT_MESSAGE_SIZE;
    MBi_SetChildMPMaxSize(MBi_Work->childPacketSize);
    MBi_SetParentPieceBuffer(&MBi_ParentWork->pieces);
    for (s32 i = 0; i < MB_CHILD_COUNT; i++) {
        MBi_ParentWork->childStates[i] = MB_COMM_PSTATE_NONE;
        MBi_ParentWork->childGames[i] = MB_NO_GAME;
    }
    MBi_ParentWork->gameCount = 0;
    MI_CpuClear16(MBi_ParentWork->games, sizeof(MBi_ParentWork->games));
    MI_CpuClear8(MBi_ParentWork->childResponses, sizeof(MBi_ParentWork->childResponses));

    MBi_Work->mode = MB_MODE_PARENT;
    MBi_Work->callback = MBi_CommParentCallback;
    MBi_Work->wmCallback = MBi_ParentCallback;
    MBi_Work->param.parentMaxSize = MBi_Work->parentPacketSize;
    MBi_Work->sendBufferSize = SEND_BUFFER_SIZE(MBi_Work->param.parentMaxSize);
    MBi_Work->param.childMaxSize = MBi_Work->childPacketSize;
    MBi_Work->receiveBufferSize = RECEIVE_BUFFER_SIZE(MBi_Work->param.childMaxSize, MB_CHILD_COUNT);
    MB_InitSendGameInfoStatus();
    s32 error = MBi_StartCommon();
    OS_RestoreInterrupts(state);

    MBi_ParentWork->hasVramHandler = PXI_IsCallbackReady(PXI_FIFO_TAG_WVR, MI_PROCESSOR_ARM7);
    return error;
}

s32 MBi_StartCommon()
{
    MBi_Work->isMPStarted = false;
    MBi_Work->connected = 0;
    MBi_Work->isEnding = false;
    MBi_Work->unk548[0] = 0;
    MBi_SetMaxScanTime(10);

    if (!MBi_ParentWork->isWMReady) {
        s32 error;
        do
            error = WM_Initialize(MBi_WmBuffer, MBi_Work->wmCallback, MBi_DmaChannel);
        while (error == WM_ERRCODE_WM_DISABLE);
        if (error != WM_ERRCODE_OPERATING)
            return MB_ERRCODE_WM_FAILURE;
        WM_SetIndCallback(MBi_Work->wmCallback);
        MBi_Work->isStarted = true;
    } else {
        WM_SetIndCallback(MBi_Work->wmCallback);
        MBi_Work->isStarted = true;
        MBi_OnInitializeDone();
    }
    return MB_ERRCODE_SUCCESS;
}

BOOL MB_SetParentCommParam(u16 sendSize, u16 maxChildren)
{
    u32 state = OS_DisableInterrupts();
    if (MBi_Work->isStarted) {
        OS_RestoreInterrupts(state);
        return false;
    }
    if (!MBi_IsCommSizeValid(sendSize, CHILD_PACKET_SIZE, maxChildren)) {
        OS_RestoreInterrupts(state);
        return false;
    }
    MBi_Work->param.maxChildren = maxChildren;
    MBi_Work->parentPacketSize = sendSize;
    MBi_Work->childPacketSize = CHILD_PACKET_SIZE;
    OS_RestoreInterrupts(state);
    return true;
}

// Whether the sizes are allowed and an exchange with that many children doesn't take too long.
BOOL MBi_IsCommSizeValid(u16 parentPacketSize, u16 childPacketSize, u16 maxChildren)
{
    if (parentPacketSize > 510 || parentPacketSize < 228)
        return false;
    if (childPacketSize > 16 || childPacketSize < CHILD_PACKET_SIZE)
        return false;
    return PARENT_AIR_TIME(parentPacketSize) + CHILD_AIR_TIME(childPacketSize) * maxChildren < AIR_TIME_MAX;
}

s32 MB_Init(void* workBuffer, const MBUserInfo* user, u32 ggid, u32 tgid, u32 dmaChannel)
{
    if (MBi_ParentWork != NULL && MBi_ParentWork->isInitialized)
        return MB_ERRCODE_INVALID_STATE;

    MBiWork* work = (MBiWork*)MB_ROUND_UP((u32)workBuffer);
    MBiParentWork* parentWork = (MBiParentWork*)MB_ROUND_UP((u32)(work + 1));
    if (tgid == MB_TGID_AUTO)
        tgid = WM_GetNextTgid();

    u32 state = OS_DisableInterrupts();
    MBi_DmaChannel = dmaChannel;
    MBi_Work = work;
    MBi_ParentWork = parentWork;
    MI_CpuClear32(work, sizeof(MBiWork));
    MI_CpuClear16(parentWork, offsetof(MBiParentWork, childUsers));

    u16* to = work->name;
    for (s32 i = 0; i < user->nameLength; i++)
        *to++ = user->name[i];
    to = work->programName;
    for (s32 i = 0; i < PROGRAM_NAME_LENGTH_MAX && *MBi_ProgramName != 0; i++)
        *to++ = *MBi_ProgramName++;         // never set back: a second MB_Init copies nothing

    MI_CpuCopy8(user, &parentWork->user, sizeof(MBUserInfo));
    if (user->nameLength < MB_USER_NAME_LENGTH)
        parentWork->user.name[user->nameLength] = 0;

    work->parentPacketSize = DEFAULT_PARENT_PACKET_SIZE;
    work->childPacketSize = CHILD_PACKET_SIZE;
    work->sendBufferSize = 0;
    work->receiveBufferSize = 0;
    work->isContinuous = true;
    work->receiveBuffer = parentWork->receiveBuffer;

    work->param.isEntryAllowed = false;
    work->param.isMultiBoot = false;
    work->param.isContinuous = true;
    work->param.isKeySharing = false;
    work->param.ggid = ggid;
    work->param.tgid = tgid;
    work->param.beaconPeriod = BEACON_PERIOD + MBi_GetBeaconPeriodDispersion();
    work->param.maxChildren = MB_CHILD_COUNT;

    work->isSending = false;
    work->isStarted = false;
    parentWork->isInitialized = true;
    parentWork->isMPStarting = false;
    OS_RestoreInterrupts(state);
    return MB_ERRCODE_SUCCESS;
}

// 0 to 19 ms, so that consoles near each other don't send at the same time.
u16 MBi_GetBeaconPeriodDispersion()
{
    u8 address[WM_SIZE_BSSID];
    OS_GetMacAddress(address);
    u32 sum = 0;
    for (s32 i = 0; i < WM_SIZE_BSSID; i++)
        sum += address[i];
    return (sum + OS_GetVBlankCount()) * 7 % 20;
}

// ---- A child. The fake one has its own functions (MbFakeWm.cpp).

static inline void continueScan()
{
    if (!MBi_Work->isScanning)
        return;
    if (MBi_Work->isScanningAllChannels && !MBi_SetNextScanChannel(&MBi_ScanParam))
        MBi_CommEnd();
    MBi_CheckWmErrcode(WM_APIID_START_SCAN, WM_StartScan(MBi_ChildCallback, &MBi_ScanParam));
}

static inline BOOL isSameAddress(const u8* a, const u8* b)
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3] && a[4] == b[4] && a[5] == b[5];
}

static inline void copyScanned(s32 index)
{
    WMBssDesc* desc = &MBi_Work->found[index].desc;
    DC_InvalidateRange(desc, sizeof(WMBssDesc));
    MI_DmaCopy16(MBi_DmaChannel, &MBi_Work->scanned, desc, sizeof(WMBssDesc));
    MBi_Work->lastFound = index;
}

static inline void rememberParent(const WMStartScanCallback* event)
{
    s32 i;
    for (i = 0; i < MBi_Work->foundCount; i++) {
        if (isSameAddress(event->macAddress, MBi_Work->found[i].found.macAddress)) {
            MBi_Work->found[i].found.gameInfoLength = event->gameInfoLength;
            MBi_Work->found[i].found.gameInfo = event->gameInfo;
            copyScanned(i);
            return;
        }
    }
    if (i < MB_PARENT_COUNT) {
        MBi_Work->foundCount = i + 1;
        MIi_CpuCopy16(event, &MBi_Work->found[i].found, sizeof(WMStartScanCallback));
        copyScanned(i);
    }
}

void MBi_ChildCallback(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;

    switch (event->apiid) {
    case WM_APIID_INITIALIZE:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        tell(MB_EVENT_INIT_COMPLETE, arg);
        setLifeTime(MBi_ChildCallback);
        return;

    case WM_APIID_SET_LIFETIME:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        MBi_ScanParam.to = &MBi_Work->scanned;
        if (MBi_ScanParam.channel == 0)
            MBi_ScanParam.channel = 1;
        if (MBi_ScanParam.duration == 0)
            MBi_ScanParam.duration = SCAN_TIME;
        for (s32 i = 0; i < WM_SIZE_BSSID; i++)
            MBi_ScanParam.bssid[i] = 0xFF;
        MBi_Work->isScanning = true;
        MBi_Work->isScanningAllChannels = true;
        MBi_CheckWmErrcode(WM_APIID_START_SCAN, WM_StartScan(MBi_ChildCallback, &MBi_ScanParam));
        return;

    case WM_APIID_START_SCAN:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        switch (((const WMStartScanCallback*)arg)->state) {
        case WM_STATECODE_SCAN_START:
            break;
        case WM_STATECODE_PARENT_FOUND:
            rememberParent((const WMStartScanCallback*)arg);
            tell(MB_EVENT_PARENT_FOUND, arg);
            continueScan();
            break;
        case WM_STATECODE_PARENT_NOT_FOUND:
            tell(MB_EVENT_PARENT_NOT_FOUND, arg);
            continueScan();
            break;
        default:
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            break;
        }
        return;

    case WM_APIID_END_SCAN:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        MBi_CheckWmErrcode(WM_APIID_START_CONNECT, WM_StartConnectEx(MBi_ChildCallback, MBi_Work->parent, NULL, true, 0));
        return;

    case WM_APIID_START_CONNECT:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            MBi_Work->foundCount = 0;
            tell(MB_EVENT_CONNECT_FAILED, arg);
            return;
        }
        switch (((const WMStartConnectCallback*)arg)->state) {
        case WM_STATECODE_CONNECT_START:
            MBi_Work->connected = 0;
            MBi_Work->isMPStarted = true;
            break;
        case WM_STATECODE_CONNECTED:
            MBi_Work->aid = ((const WMStartConnectCallback*)arg)->aid;
            tell(MB_EVENT_CONNECTED, arg);
            MBi_Work->connected = 1;
            if (WM_SetPortCallback(MB_PORT, MBi_ChildPortCallback, NULL) == WM_ERRCODE_SUCCESS)
                startMP(MBi_ChildCallback);
            break;
        case WM_STATECODE_DISCONNECTED:
            tell(MB_EVENT_DISCONNECTED_BY_PARENT, arg);
            MBi_Work->connected = 0;
            MBi_Work->isMPStarted = false;
            break;
        case WM_STATECODE_DISCONNECTED_FROM_MYSELF:
            break;
        default:
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            break;
        }
        return;

    case WM_APIID_START_MP:
        switch (((const WMStartMPCallback*)arg)->state) {
        case WM_STATECODE_MP_START:
            MBi_Work->isMPStarted = true;
            if (MBi_IsSendEnabled())
                tell(MB_EVENT_SEND_ENABLED, NULL);
            break;
        case WM_STATECODE_MP_IND:
        case WM_STATECODE_MPACK_IND:
            break;
        default:
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            break;
        }
        return;

    case WM_APIID_SET_MP_DATA:
        MBi_Work->isSending = false;
        if (event->errcode == WM_ERRCODE_SUCCESS)
            tell(MB_EVENT_CHILD_SENT, arg);
        else if (event->errcode == WM_ERRCODE_TIMEOUT)
            tell(MB_EVENT_CHILD_SEND_TIMEOUT, arg);
        else
            tell(MB_EVENT_CHILD_SEND_FAILED, arg);
        tell(MB_EVENT_SEND_ENABLED, NULL);
        return;

    case WM_APIID_RESET:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            MBi_Work->isEnding = false;
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        MBi_Work->connected = 0;
        MBi_Work->isMPStarted = false;
        MBi_CheckWmErrcode(WM_APIID_END, WM_End(MBi_ChildCallback));
        return;

    case WM_APIID_END:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            MBi_Work->isEnding = false;
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        MBi_Work->isStarted = false;
        MBi_ParentWork->isInitialized = false;
        tell(MB_EVENT_END_COMPLETE, arg);
        return;

    case WM_APIID_START_KEY_SHARING:
        if (MBi_IsSendEnabled())
            tell(MB_EVENT_SEND_ENABLED, NULL);
        return;

    case WM_APIID_INDICATION:
        if (((const WMIndCallback*)arg)->state == WM_STATECODE_FIFO_ERROR)
            OS_Terminate();
        return;

    default:
        tell(MB_EVENT_CALLBACK_ERROR, arg);
        return;
    }
}

void MBi_ChildPortCallback(void* arg)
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

// ---- The parent

static inline void onChildEvent(WMStartParentCallback* event)
{
    switch (event->state) {
    case WM_STATECODE_PARENT_START:
        MBi_Work->connected = 0;
        MBi_Work->isMPStarted = false;
        break;
    case WM_STATECODE_CONNECTED:
        if (MBi_Work->isEnding == true)
            break;
        MBi_Work->connected |= 1 << event->aid;
        tell(MB_EVENT_CHILD_CONNECTED, event);
        if (!MBi_Work->isMPStarted && !MBi_ParentWork->isMPStarting) {
            MBi_ParentWork->isMPStarting = true;
            startMP(MBi_ParentCallback);
        } else if (MBi_IsSendEnabled()) {
            tell(MB_EVENT_SEND_ENABLED, NULL);
        }
        break;
    case WM_STATECODE_DISCONNECTED:
        MBi_Work->connected &= ~(1 << event->aid);
        tell(MB_EVENT_CHILD_DISCONNECTED, event);
        break;
    case WM_STATECODE_BEACON_SENT:
        if (MBi_Work->isEnding != true)
            tell(MB_EVENT_BEACON_SENT, event);
        break;
    case WM_STATECODE_DISCONNECTED_FROM_MYSELF:
        break;
    default:
        tell(MB_EVENT_CALLBACK_ERROR, event);
        break;
    }
}

void MBi_ParentCallback(void* arg)
{
    const WMCallback* event = (const WMCallback*)arg;

    switch (event->apiid) {
    case WM_APIID_INITIALIZE:
        if (event->errcode != WM_ERRCODE_SUCCESS)
            tell(MB_EVENT_CALLBACK_ERROR, arg);
        else
            MBi_OnInitializeDone();
        return;

    case WM_APIID_SET_LIFETIME:
        if (event->errcode != WM_ERRCODE_SUCCESS)
            tell(MB_EVENT_CALLBACK_ERROR, arg);
        else
            MBi_CheckWmErrcode(WM_APIID_SET_PARENT_PARAM, WM_SetParentParameter(MBi_ParentCallback, &MBi_Work->param));
        return;

    case WM_APIID_SET_PARENT_PARAM:
        tell(MB_EVENT_INIT_COMPLETE, arg);
        MBi_CheckWmErrcode(WM_APIID_SET_BEACON_IND, WM_SetBeaconIndication(MBi_ParentCallback, true));
        return;

    case WM_APIID_SET_BEACON_IND:
        if (event->errcode != WM_ERRCODE_SUCCESS)
            tell(MB_EVENT_CALLBACK_ERROR, arg);
        else
            MBi_CheckWmErrcode(WM_APIID_START_PARENT, WMi_StartParentEx(MBi_ParentCallback, MBi_ParentPowerSave));
        return;

    case WM_APIID_START_PARENT:
        if (event->errcode != WM_ERRCODE_SUCCESS)
            tell(MB_EVENT_CALLBACK_ERROR, arg);
        else
            onChildEvent((WMStartParentCallback*)arg);
        return;

    case WM_APIID_START_MP:
        MBi_ParentWork->isMPStarting = false;
        switch (((const WMStartMPCallback*)arg)->state) {
        case WM_STATECODE_MP_START:
            MBi_Work->isMPStarted = true;
            tell(MB_EVENT_SEND_ENABLED, NULL);
            break;
        case WM_STATECODE_MPEND_IND:
            tell(MB_EVENT_PARENT_RECEIVED, ((const WMStartMPCallback*)arg)->received);
            break;
        default:
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            break;
        }
        return;

    case WM_APIID_SET_MP_DATA:
        if (MBi_ParentWork->hasVramHandler) {
            s32 count = 0;
            for (u32 i = 0; i < MB_CHILD_COUNT; i++) {
                if (MBi_ParentWork->childStates[i] != MB_COMM_PSTATE_NONE && ++count >= 2)
                    break;
            }
            if (count == 1)
                OS_SpinWait(TWO_CONSOLES_WAIT);
        }
        MBi_Work->isSending = false;
        if (event->errcode == WM_ERRCODE_SUCCESS) {
            tell(MB_EVENT_PARENT_SENT, arg);
            tell(MB_EVENT_SEND_ENABLED, NULL);
        } else if (event->errcode == WM_ERRCODE_SEND_QUEUE_FULL) {
            tell(MB_EVENT_PARENT_SEND_QUEUE_FULL, arg);
        } else {
            tell(MB_EVENT_PARENT_SEND_FAILED, arg);
            tell(MB_EVENT_SEND_ENABLED, NULL);
        }
        return;

    case WM_APIID_RESET:
        if (!MBi_ParentWork->isWMReady) {
            if (event->errcode != WM_ERRCODE_SUCCESS) {
                MBi_Work->isEnding = false;
                tell(MB_EVENT_CALLBACK_ERROR, arg);
                return;
            }
            MBi_Work->connected = 0;
            MBi_Work->isMPStarted = false;
            MBi_CheckWmErrcode(WM_APIID_END, WM_End(MBi_ParentCallback));
            return;
        }
        // The device stays on for the program.
        WM_SetPortCallback(MB_PORT, NULL, NULL);
        WM_SetIndCallback(NULL);
        // fall through
    case WM_APIID_END:
        if (event->errcode != WM_ERRCODE_SUCCESS) {
            MBi_Work->isEnding = false;
            tell(MB_EVENT_CALLBACK_ERROR, arg);
            return;
        }
        MBi_Work->isStarted = false;
        MBi_ParentWork->isInitialized = false;
        tell(MB_EVENT_END_COMPLETE, arg);
        return;

    case WM_APIID_DISCONNECT:
        if (event->errcode == WM_ERRCODE_SUCCESS)
            MBi_Work->connected &= ~((const WMDisconnectCallback*)arg)->disconnected;
        return;

    case WM_APIID_INDICATION:
        switch (((const WMIndCallback*)arg)->state) {
        case WM_STATECODE_BEACON_RECV:
            tell(MB_EVENT_BEACON_RECEIVED, arg);
            break;
        case WM_STATECODE_DISASSOCIATE:
            tell(MB_EVENT_DISASSOCIATE, arg);
            break;
        case WM_STATECODE_REASSOCIATE:
            tell(MB_EVENT_REASSOCIATE, arg);
            break;
        case WM_STATECODE_AUTHENTICATE:
            tell(MB_EVENT_AUTHENTICATE, arg);
            break;
        case WM_STATECODE_FIFO_ERROR:
            OS_Terminate();
            break;
        }
        return;

    default:
        tell(MB_EVENT_CALLBACK_ERROR, arg);
        return;
    }
}

void MBi_OnInitializeDone()
{
    MBi_CheckWmErrcode(WM_APIID_INDICATION, WM_SetIndCallback(MBi_ParentCallback));
    setLifeTime(MBi_ParentCallback);
}

// ----

BOOL MBi_IsSendEnabled()
{
    return MBi_Work->isMPStarted == true && !MBi_Work->isSending && !MBi_Work->isEnding && MBi_Work->connected != 0;
}

BOOL MBi_SetNextScanChannel(WMScanParam* param)
{
    u32 allowed = WM_GetAllowedChannel();
    if (allowed == 0)
        return false;

    u16 channel = param->channel;
    for (u16 i = 0; i < WM_CHANNEL_COUNT; i++) {
        if (allowed & 1 << (channel - 1) && channel != param->channel) {
            param->channel = channel;
            break;
        }
        channel = channel == WM_CHANNEL_COUNT ? 1 : channel + 1;
    }
    return true;
}

}
