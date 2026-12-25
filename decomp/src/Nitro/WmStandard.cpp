#include "Nitro/WmInternal.hpp"

#define KEY_SHARING_PARENT_SIZE 42      // what key sharing adds to the packets
#define KEY_SHARING_CHILD_SIZE 6
#define BEACON_PERIOD_MIN 10            // ms
#define BEACON_PERIOD_MAX 1000

struct ScanCommand {
    u16 apiid;
    u16 channel;
    WMBssDesc* to;
    u16 duration;
    u8 bssid[WM_SIZE_BSSID];
};
CHECK_SIZEOF(ScanCommand, 0x10);

struct ConnectCommand {
    u16 apiid;
    u16 reserved;
    const WMBssDesc* parent;
    u8 ssid[WM_SIZE_CHILD_SSID];
    BOOL powerSave;
    u16 reserved24;
    u16 authMode;
};
CHECK_SIZEOF(ConnectCommand, 0x28);

extern "C" BOOL WMi_CheckParentParameter(const WMParentParam* param);

// Requests without parameters.
static inline s32 request(u16 apiid, WMCallbackFunc callback)
{
    WMi_SetCallbackTable(apiid, callback);
    return WMi_GetSentResult(WMi_SendCommand(apiid, 0));
}

static inline s32 requestInState(u16 apiid, WMCallbackFunc callback, s32 state)
{
    s32 result = WMi_CheckStateEx(1, state);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return request(apiid, callback);
}

// The other processor learns where the shared memory is.
static inline s32 requestWithMemory(u16 apiid, WMCallbackFunc callback)
{
    WMi_SetCallbackTable(apiid, callback);
    WMWork* work = WMi_GetSystemWork();
    return WMi_GetSentResult(WMi_SendCommand(apiid, 3, work->arm7Work, work->status, work->receiveBuffer));
}

s32 WM_Disconnect(WMCallbackFunc callback, u16 aid)
{
    WMWork* work = WMi_GetSystemWork();
    s32 result = WMi_CheckStateEx(5, WM_STATE_PARENT, WM_STATE_MP_PARENT, WM_STATE_CHILD, WM_STATE_MP_CHILD,
                                  WM_STATE_DCF_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (work->status->state == WM_STATE_PARENT || work->status->state == WM_STATE_MP_PARENT) {
        if (!WM_AID_IS_CHILD(aid))
            return WM_ERRCODE_INVALID_PARAM;
        WM_REFRESH(work->status->children);
        if (!(work->status->children & 1 << aid))
            return WM_ERRCODE_NO_CHILD;
    } else if (aid != 0) {
        return WM_ERRCODE_INVALID_PARAM;
    }
    WMi_SetCallbackTable(WM_APIID_DISCONNECT, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_DISCONNECT, 1, 1 << aid));
}

s32 WM_StartConnectEx(WMCallbackFunc callback, const WMBssDesc* parent, const u8* ssid, BOOL powerSave, u16 authMode)
{
    s32 result = WMi_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (parent == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange(parent, parent->length * 2);
    WMWork* work = WMi_GetSystemWork();
    work->aid = 0;
    work->connected = 0;
    WMi_SetCallbackTable(WM_APIID_START_CONNECT, callback);

    ConnectCommand command;
    command.apiid = WM_APIID_START_CONNECT;
    command.parent = parent;
    if (ssid != NULL)
        MI_CpuCopy8(ssid, command.ssid, sizeof(command.ssid));
    else
        MI_CpuClear8(command.ssid, sizeof(command.ssid));
    command.powerSave = powerSave;
    command.authMode = authMode;
    return WMi_GetSentResult(WMi_SendCommandDirect(&command, sizeof(command)));
}

s32 WM_EndScan(WMCallbackFunc callback)
{
    return requestInState(WM_APIID_END_SCAN, callback, WM_STATE_SCAN);
}

s32 WM_StartScan(WMCallbackFunc callback, const WMScanParam* param)
{
    s32 result = WMi_CheckStateEx(3, WM_STATE_IDLE, WM_STATE_CLASS1, WM_STATE_SCAN);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (param == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (param->to == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (param->channel < 1 || param->channel > WM_CHANNEL_MAX)
        return WM_ERRCODE_INVALID_PARAM;
    WMi_SetCallbackTable(WM_APIID_START_SCAN, callback);

    ScanCommand command;
    command.apiid = WM_APIID_START_SCAN;
    command.channel = param->channel;
    command.to = param->to;
    command.duration = param->duration;
    command.bssid[0] = param->bssid[0];
    command.bssid[1] = param->bssid[1];
    command.bssid[2] = param->bssid[2];
    command.bssid[3] = param->bssid[3];
    command.bssid[4] = param->bssid[4];
    command.bssid[5] = param->bssid[5];
    return WMi_GetSentResult(WMi_SendCommandDirect(&command, sizeof(command)));
}

s32 WM_EndParent(WMCallbackFunc callback)
{
    return requestInState(WM_APIID_END_PARENT, callback, WM_STATE_PARENT);
}

s32 WM_StartParent(WMCallbackFunc callback)
{
    return WMi_StartParentEx(callback, true);
}

s32 WMi_StartParentEx(WMCallbackFunc callback, BOOL powerSave)
{
    s32 result = WMi_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WMWork* work = WMi_GetSystemWork();
    work->aid = 0;
    work->connected = 0;
    WMi_SetCallbackTable(WM_APIID_START_PARENT, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_START_PARENT, 1, powerSave));
}

BOOL WMi_CheckParentParameter(const WMParentParam* param)
{
    if (param->userGameInfoLength > WM_SIZE_USER_GAMEINFO)
        return false;
    if (param->beaconPeriod < BEACON_PERIOD_MIN || param->beaconPeriod > BEACON_PERIOD_MAX)
        return false;
    if (param->channel < 1 || param->channel > WM_CHANNEL_MAX)
        return false;
    return true;
}

s32 WM_SetParentParameter(WMCallbackFunc callback, const WMParentParam* param)
{
    s32 result = WMi_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (param == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (param->userGameInfoLength != 0 && param->userGameInfo == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (param->parentMaxSize + (param->isKeySharing ? KEY_SHARING_PARENT_SIZE : 0) > WM_PACKET_SIZE_MAX
        || param->childMaxSize + (param->isKeySharing ? KEY_SHARING_CHILD_SIZE : 0) > WM_PACKET_SIZE_MAX)
        return WM_ERRCODE_INVALID_PARAM;
    // Only the SDK's debug version uses the answer.
    WMi_CheckParentParameter(param);
    WMi_SetCallbackTable(WM_APIID_SET_PARENT_PARAM, callback);
    DC_StoreRange(param, sizeof(*param));
    if (param->userGameInfoLength != 0)
        DC_StoreRange(param->userGameInfo, param->userGameInfoLength);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_PARENT_PARAM, 1, param));
}

s32 WM_End(WMCallbackFunc callback)
{
    return requestInState(WM_APIID_END, callback, WM_STATE_IDLE);
}

s32 WM_Reset(WMCallbackFunc callback)
{
    s32 result = WMi_CheckIdle();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return request(WM_APIID_RESET, callback);
}

// WM_Init, WM_Enable and WM_PowerOn in one.
s32 WM_Initialize(void* work, WMCallbackFunc callback, u16 dmaChannel)
{
    s32 result = WM_Init(work, dmaChannel);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return requestWithMemory(WM_APIID_INITIALIZE, callback);
}

s32 WM_Disable(WMCallbackFunc callback)
{
    return requestInState(WM_APIID_DISABLE, callback, WM_STATE_STOP);
}

s32 WM_Enable(WMCallbackFunc callback)
{
    s32 result = WMi_CheckStateEx(1, WM_STATE_READY);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    return requestWithMemory(WM_APIID_ENABLE, callback);
}
