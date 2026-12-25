#include "Nitro/WmInternal.hpp"

#define WEP_MODE_MAX 3
#define WEP_KEYS_SIZE 80

struct MeasureCommand {
    u16 apiid;
    u16 mode;
    u16 threshold;
    u16 channel;
    u16 time;
};
CHECK_SIZEOF(MeasureCommand, 0xA);

extern "C" u32 WMi_GameInfo[32];
u32 WMi_GameInfo[32];

s32 WM_SetEntry(WMCallbackFunc callback, BOOL enabled)
{
    s32 result = WMi_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_MP_PARENT);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WMi_SetCallbackTable(WM_APIID_SET_ENTRY, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_ENTRY, 1, enabled));
}

s32 WM_MeasureChannel(WMCallbackFunc callback, u16 mode, u16 threshold, u16 channel, u16 time)
{
    WMi_GetSystemWork();
    s32 result = WMi_CheckStateEx(1, WM_STATE_IDLE);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WMi_SetCallbackTable(WM_APIID_MEASURE_CHANNEL, callback);
    MeasureCommand command;
    command.apiid = WM_APIID_MEASURE_CHANNEL;
    command.mode = mode;
    command.threshold = threshold;
    command.channel = channel;
    command.time = time;
    return WMi_GetSentResult(WMi_SendCommandDirect(&command, sizeof(command)));
}

s32 WM_SetLifeTime(WMCallbackFunc callback, u16 table, u16 cam, u16 frame, u16 mp)
{
    s32 result = WMi_CheckIdle();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WMi_SetCallbackTable(WM_APIID_SET_LIFETIME, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_LIFETIME, 4, (u32)table, (u32)cam, (u32)frame, (u32)mp));
}

s32 WM_SetBeaconIndication(WMCallbackFunc callback, u16 enabled)
{
    s32 result = WMi_CheckIdle();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (enabled != false && enabled != true)
        return WM_ERRCODE_INVALID_PARAM;
    WMi_SetCallbackTable(WM_APIID_SET_BEACON_IND, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_BEACON_IND, 1, (u32)enabled));
}

s32 WM_SetGameInfo(WMCallbackFunc callback, const void* gameInfo, u16 size, u32 ggid, u16 tgid, u8 attribute)
{
    s32 result = WMi_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_MP_PARENT);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (gameInfo == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (size > WM_SIZE_USER_GAMEINFO)
        return WM_ERRCODE_INVALID_PARAM;
    MIi_CpuCopy16(gameInfo, WMi_GameInfo, size);
    DC_StoreRange(WMi_GameInfo, size);
    WMi_SetCallbackTable(WM_APIID_SET_GAME_INFO, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_GAME_INFO, 5, WMi_GameInfo, (u32)size, ggid, (u32)tgid,
                                             (u32)attribute));
}

s32 WM_SetWEPKey(WMCallbackFunc callback, u16 mode, const void* key)
{
    s32 result = WMi_CheckIdle();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    if (mode > WEP_MODE_MAX)
        return WM_ERRCODE_INVALID_PARAM;
    if (mode != 0) {
        if (key == NULL)
            return WM_ERRCODE_INVALID_PARAM;
        DC_StoreRange(key, WEP_KEYS_SIZE);
    }
    WMi_SetCallbackTable(WM_APIID_SET_WEP_KEY, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_WEP_KEY, 2, (u32)mode, key));
}
