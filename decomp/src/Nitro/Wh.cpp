#include "Net/Wifi.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Wm.hpp"

// Brings the wireless device from one state to the next. Each step has a function that begins it, WH_StateIn..., and a
// callback for its end, WH_StateOut..., that usually begins the next one.

#define PORT_SHARING 13
#define MP_FREQUENCY 1                      // exchanges in each frame
#define PARENT_RECEIVE_SIZE 0x200
#define PARENT_SEND_SIZE 0x100
#define CHILD_RECEIVE_SIZE 0x280
#define CHILD_SEND_SIZE 0x40
#define PARENT_MAX_SIZE 252
#define CHILD_MAX_SIZE WIFI_SHARED_DATA_SIZE
#define SHARING_CONSOLES ((1 << WIFI_CONSOLE_COUNT) - 1)
#define OWN_BIT 1
#define WEP_KEY_SIZE 32
#define GAME_INFO_MIN_SIZE 8                // the ggid is in it

#define MEASURE_MODE 3
#define MEASURE_THRESHOLD 17
#define MEASURE_TIME 30                     // ms
#define BUSY_RATIO_NONE 101                 // more than any: percent

#define FRAME_COUNT_AT_START (*(volatile u32*)0x027FFC3C)

typedef u16 (*WHParentWEPKeyGenerator)(u8* key, const WMParentParam* param);     // both return the key's kind
typedef u16 (*WHChildWEPKeyGenerator)(u8* key, const WMBssDesc* parent);

namespace Wifi {
extern u8 wmWork[];
}

extern "C" {
u16 WHi_OwnAid;
u16 WHi_LeastBusyRatio;
u16 WHi_ConnectsToFirst;                    // to the first parent that a scan finds. Never set
u16 WHi_LeastBusyChannels;                  // a bit for each
u16 WHi_ScanChannel;                        // 0: all in turn
u16 WHi_Channel;
u16 WHi_Bitmap;                             // the consoles that are connected
BOOL WHi_FindsPictoChat;
s32 WHi_SendSize;
s32 WHi_ConnectMode;
WHJudgeAcceptFunc WHi_JudgeAcceptFunc;
WHChildWEPKeyGenerator WHi_ChildWEPKeyGenerator;    // for encryption. The game sets neither
WHStartScanCallbackFunc WHi_ScanCallback;
WHParentWEPKeyGenerator WHi_ParentWEPKeyGenerator;
s32 WHi_SysState;
u32 WHi_Random;
u32 WHi_Unused814;
s32 WHi_ErrorCode;
s32 WHi_ReceiveSize;
u8 WHi_WEPKey[WEP_KEY_SIZE];
WMScanParam WHi_ScanParam;
WMParentParam WHi_ParentParam;
WMBssDesc WHi_BssDesc;
u8 WHi_SendBuffer[PARENT_SEND_SIZE];
WMDataSet WHi_DataSet;
u8 WHi_ReceiveBuffer[0x580];
WMDataSharingInfo WHi_DataSharingInfo;
WMDataSharingInfo WHi_KeySharingInfo;

void WH_StateOutInitialize(void* arg);
BOOL WH_StateInInitialize();
void WH_IndicateHandler(void* arg);
s16 SelectChannel(u16 channels);
s32 WHi_MeasureChannel(WMCallbackFunc callback, u16 channel);
void WH_StateOutMeasureChannel(void* arg);
u16 WH_StateInMeasureChannel(u16 channel);
void WH_StateOutEnd(void* arg);
void WH_StateOutReset(void* arg);
BOOL WH_StateInReset();
void WH_StateOutEndChild(void* arg);
BOOL WH_StateInEndChild();
void WH_StateOutEndChildMP(void* arg);
BOOL WH_StateInEndChildMP();
BOOL WH_StateInEndChildKeyShare();
BOOL WH_StateInStartChildKeyShare();
void WH_StateOutStartChildMP(void* arg);
BOOL WH_StateInStartChildMP();
void WH_StateOutStartChild(void* arg);
BOOL WH_StateInStartChild();
void WH_StateOutSetChildWEPKey(void* arg);
BOOL WH_StateInSetChildWEPKey();
void WH_StateOutEndScan(void* arg);
BOOL WH_StateInEndScan();
void WH_StateOutStartScan(void* arg);
BOOL WH_StateInStartScan();
void WH_StateOutEndParent(void* arg);
BOOL WH_StateInEndParent();
void WH_StateOutEndParentMP(void* arg);
BOOL WH_StateInEndParentMP();
BOOL WH_StateInEndParentKeyShare();
BOOL WH_StateInStartParentKeyShare();
void WH_StateOutStartParentMP(void* arg);
BOOL WH_StateInStartParentMP();
void WH_StateOutStartParent(void* arg);
BOOL WH_StateInStartParent();
void WH_StateOutSetParentWEPKey(void* arg);
BOOL WH_StateInSetParentWEPKey();
void WH_StateOutSetParentParam(void* arg);
BOOL WH_StateInSetParentParam();
void WH_SetError(s32 code);
void WH_ChangeSysState(s32 state);
}

static inline u16 errorOf(const void* arg)
{
    return ((const WMCallback*)arg)->errcode;
}

static inline bool isConnected()
{
    return WHi_SysState == WH_SYSSTATE_CONNECTED || WHi_SysState == WH_SYSSTATE_DATASHARING ||
           WHi_SysState == WH_SYSSTATE_KEYSHARING;
}

static inline void stepRandom()
{
    WHi_Random = WHi_Random * 69069 + 12345;
}

extern "C" {
u16 WH_GetCurrentAid()
{
    return WHi_OwnAid;
}

// ---------------------------------------------------------------- for the game

BOOL WH_End()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    if (WM_End(WH_StateOutEnd) != WM_ERRCODE_OPERATING) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

// Ends what goes on, down to WH_SYSSTATE_IDLE.
void WH_Finalize()
{
    if (WHi_SysState == WH_SYSSTATE_IDLE)
        return;
    if (!isConnected()) {
        WH_ChangeSysState(WH_SYSSTATE_BUSY);
        WH_Reset();
        return;
    }

    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    switch (WHi_ConnectMode) {
    case WH_CONNECTMODE_KS_CHILD:
        if (!WH_StateInEndChildKeyShare())
            WH_Reset();
        break;
    case WH_CONNECTMODE_MP_CHILD:
    case WH_CONNECTMODE_DS_CHILD:
        if (!WH_StateInEndChildMP())
            WH_Reset();
        break;
    case WH_CONNECTMODE_KS_PARENT:
        if (!WH_StateInEndParentKeyShare())
            WH_Reset();
        break;
    case WH_CONNECTMODE_MP_PARENT:
    case WH_CONNECTMODE_DS_PARENT:
        if (!WH_StateInEndParentMP())
            WH_Reset();
        break;
    }
}

void WH_Reset()
{
    if (!WH_StateInReset())
        WH_ChangeSysState(WH_SYSSTATE_FATAL);
}

// Gives the others this frame's data and takes theirs.
BOOL WH_StepDS(const void* data)
{
    s32 result = WM_StepDataSharing(&WHi_DataSharingInfo, data, &WHi_DataSet);
    if (result == WM_ERRCODE_NO_CHILD)
        return true;
    if (result == WM_ERRCODE_NO_KEYSET) {
        WH_SetError(result);
        return false;
    }
    if (result == WM_ERRCODE_SUCCESS)
        return true;
    WH_SetError(result);
    return false;
}

void* WH_GetSharedDataAdr(u16 aid)
{
    return WM_GetSharedDataAddress(&WHi_DataSharingInfo, &WHi_DataSet, aid);
}

void WH_SetJudgeAcceptFunc(WHJudgeAcceptFunc function)
{
    WHi_JudgeAcceptFunc = function;
}

BOOL WH_ChildConnect(s32 mode, WMBssDesc* parent)
{
    WHi_ReceiveSize = CHILD_RECEIVE_SIZE;
    WHi_SendSize = CHILD_SEND_SIZE;
    WHi_ConnectMode = mode;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    switch (mode) {
    case WH_CONNECTMODE_MP_CHILD:
    case WH_CONNECTMODE_KS_CHILD:
    case WH_CONNECTMODE_DS_CHILD:
        MI_CpuCopy8(parent, &WHi_BssDesc, sizeof(WHi_BssDesc));
        DC_FlushRange(&WHi_BssDesc, sizeof(WHi_BssDesc));
        DC_WaitWriteBufferEmpty();
        if (WHi_ChildWEPKeyGenerator != NULL)
            return WH_StateInSetChildWEPKey();
        return WH_StateInStartChild();
    }
    return false;
}

BOOL WH_ParentConnect(s32 mode, u16 tgid, u16 channel)
{
    WHi_ReceiveSize = PARENT_RECEIVE_SIZE;
    WHi_SendSize = PARENT_SEND_SIZE;
    WHi_ConnectMode = mode;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    WHi_ParentParam.tgid = tgid;
    WHi_ParentParam.channel = channel;
    WHi_ParentParam.beaconPeriod = WM_GetDispersionBeaconPeriod();
    WHi_ParentParam.parentMaxSize = PARENT_MAX_SIZE;
    WHi_ParentParam.childMaxSize = CHILD_MAX_SIZE;
    WHi_ParentParam.maxChildren = Wifi::maxChildren;
    WHi_ParentParam.isContinuous = false;
    WHi_ParentParam.isMultiBoot = false;
    WHi_ParentParam.isEntryAllowed = true;
    WHi_ParentParam.isKeySharing = mode == WH_CONNECTMODE_KS_PARENT;
    switch (mode) {
    case WH_CONNECTMODE_MP_PARENT:
    case WH_CONNECTMODE_KS_PARENT:
    case WH_CONNECTMODE_DS_PARENT:
        return WH_StateInSetParentParam();
    }
    return false;
}

// ---------------------------------------------------------------- the device

void WH_StateOutInitialize(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_ChangeSysState(WH_SYSSTATE_FATAL);
        return;
    }
    s32 result = WM_SetIndCallback(WH_IndicateHandler);
    if (result != WM_ERRCODE_SUCCESS) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_FATAL);
        return;
    }
    WH_ChangeSysState(WH_SYSSTATE_IDLE);
}

BOOL WH_StateInInitialize()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_Initialize(Wifi::wmWork, WH_StateOutInitialize, WM_DMA_CHANNEL);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_FATAL);
        return false;
    }
    return true;
}

void WH_IndicateHandler(void* arg)
{
    if (errorOf(arg) == WM_ERRCODE_FIFO_ERROR) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        OS_Terminate();
    }
}

BOOL WH_Initialize()
{
    WHi_ReceiveSize = 0;
    WHi_SendSize = 0;
    WHi_Unused814 = 0;
    WHi_OwnAid = 0;
    WHi_Bitmap = OWN_BIT;
    WHi_ErrorCode = WM_ERRCODE_SUCCESS;
    WHi_ParentParam.userGameInfo = NULL;
    WHi_ParentParam.userGameInfoLength = 0;
    WHi_JudgeAcceptFunc = NULL;
    return WH_StateInInitialize() ? true : false;
}

// ---------------------------------------------------------------- the channel with the least traffic

// Any one of them, from 1 on.
s16 SelectChannel(u16 channels)
{
    s16 channel = 0;
    u16 count = 0;
    for (s16 i = 0; i < WM_CHANNEL_COUNT; i++) {
        if (channels & 1 << i) {
            channel = i + 1;
            count++;
        }
    }
    if (count <= 1)
        return channel;

    stepRandom();
    u16 skipped = count * (WHi_Random & 0xFF) / 256;
    for (s16 i = 0; i < WM_CHANNEL_COUNT; i++) {
        if (channels & 1) {
            if (skipped == 0)
                return i + 1;
            skipped--;
        }
        channels >>= 1;
    }
    return 0;
}

// Ends WH_SYSSTATE_MEASURECHANNEL.
u16 WH_GetMeasureChannel()
{
    WH_ChangeSysState(WH_SYSSTATE_IDLE);
    WHi_Channel = SelectChannel(WHi_LeastBusyChannels);
    return WHi_Channel;
}

s32 WHi_MeasureChannel(WMCallbackFunc callback, u16 channel)
{
    return WM_MeasureChannel(callback, MEASURE_MODE, MEASURE_THRESHOLD, channel, MEASURE_TIME);
}

void WH_StateOutMeasureChannel(void* arg)
{
    const WMMeasureChannelCallback* result = (const WMMeasureChannelCallback*)arg;
    if (result->errcode != WM_ERRCODE_SUCCESS) {
        WH_SetError(result->errcode);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }

    u16 channel = result->channel;
    if (WHi_LeastBusyRatio > result->busyRatio) {
        WHi_LeastBusyRatio = result->busyRatio;
        WHi_LeastBusyChannels = 1 << (channel - 1);
    } else if (WHi_LeastBusyRatio == result->busyRatio) {
        WHi_LeastBusyChannels |= 1 << (channel - 1);
    }

    u16 next = WH_StateInMeasureChannel(channel + 1);
    if (next == WH_ERRCODE_NOMORE_CHANNEL)
        WH_ChangeSysState(WH_SYSSTATE_MEASURECHANNEL);
    else if (next != WM_ERRCODE_OPERATING)
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
}

// The first allowed channel from this one on.
u16 WH_StateInMeasureChannel(u16 channel)
{
    u16 allowed = WM_GetAllowedChannel();
    if (allowed == WM_CHANNELS_UNKNOWN) {
        WH_SetError(WM_ERRCODE_ILLEGAL_STATE);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return WM_ERRCODE_ILLEGAL_STATE;
    }
    if (allowed == 0) {
        WH_SetError(WH_ERRCODE_NO_RADIO);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return WH_ERRCODE_NOMORE_CHANNEL;
    }
    while (!(allowed & 1 << (channel - 1))) {
        channel++;
        if (channel > WM_CHANNEL_COUNT)
            return WH_ERRCODE_NOMORE_CHANNEL;
    }
    return WHi_MeasureChannel(WH_StateOutMeasureChannel, channel);
}

BOOL WH_StartMeasureChannel()
{
    u16 macAddress[3];
    OS_GetMacAddress((u8*)macAddress);
    WHi_Random = FRAME_COUNT_AT_START + macAddress[0] + macAddress[1] + macAddress[2];
    stepRandom();
    WHi_Channel = 0;
    WHi_LeastBusyRatio = BUSY_RATIO_NONE;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);

    u16 result = WH_StateInMeasureChannel(1);
    if (result == WH_ERRCODE_NOMORE_CHANNEL) {
        WH_SetError(WH_ERRCODE_NOMORE_CHANNEL);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

s32 WH_GetSystemState()
{
    return WHi_SysState;
}

u16 WH_GetBitmap()
{
    return WHi_Bitmap;
}

void WH_SetUserGameInfo(void* info, u16 size)
{
    WHi_ParentParam.userGameInfo = info;
    WHi_ParentParam.userGameInfoLength = size;
}

void WH_SetGgid(u32 ggid)
{
    WHi_ParentParam.ggid = ggid;
}

void WH_StateOutEnd(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS)
        WH_ChangeSysState(WH_SYSSTATE_FATAL);
    else
        WH_ChangeSysState(WH_SYSSTATE_STOP);
}

void WH_StateOutReset(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        WH_SetError(errorOf(arg));
    } else {
        WH_ChangeSysState(WH_SYSSTATE_IDLE);
    }
}

BOOL WH_StateInReset()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_Reset(WH_StateOutReset);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- a child, from its end to its start

void WH_StateOutEndChild(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS)
        WH_SetError(errorOf(arg));
    else
        WH_ChangeSysState(WH_SYSSTATE_IDLE);
}

BOOL WH_StateInEndChild()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_Disconnect(WH_StateOutEndChild, 0);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_Reset();
        return false;
    }
    return true;
}

void WH_StateOutEndChildMP(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_Finalize();
        return;
    }
    if (!WH_StateInEndChild())
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
}

BOOL WH_StateInEndChildMP()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_EndMP(WH_StateOutEndChildMP);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

BOOL WH_StateInEndChildKeyShare()
{
    if (WHi_SysState != WH_SYSSTATE_KEYSHARING)
        return false;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_EndDataSharing_0(&WHi_KeySharingInfo);
    if (result != WM_ERRCODE_SUCCESS) {
        WH_SetError(result);
        return false;
    }
    return WH_StateInEndChildMP() ? true : false;
}

BOOL WH_StateInStartChildKeyShare()
{
    if (WHi_SysState == WH_SYSSTATE_KEYSHARING)
        return true;
    if (WHi_SysState != WH_SYSSTATE_CONNECTED)
        return false;
    WH_ChangeSysState(WH_SYSSTATE_KEYSHARING);
    s32 result = WM_StartKeySharing(&WHi_KeySharingInfo, PORT_SHARING);
    if (result != WM_ERRCODE_SUCCESS) {
        WH_SetError(result);
        return false;
    }
    return true;
}

void WH_StateOutStartChildMP(void* arg)
{
    const WMStartMPCallback* event = (const WMStartMPCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        // Packets get lost.
        if (event->errcode == WM_ERRCODE_SEND_FAILED || event->errcode == WM_ERRCODE_TIMEOUT ||
            event->errcode == WM_ERRCODE_INVALID_POLLBITMAP)
            return;
        WH_SetError(event->errcode);
        WH_Reset();
        return;
    }
    if (event->state != WM_STATECODE_MP_START)
        return;

    if (WHi_ConnectMode == WH_CONNECTMODE_KS_CHILD) {
        if (WHi_SysState == WH_SYSSTATE_KEYSHARING)
            return;
        if (WHi_SysState == WH_SYSSTATE_CONNECTED) {
            if (!WH_StateInStartChildKeyShare())
                WH_Finalize();
            return;
        }
    } else if (WHi_ConnectMode == WH_CONNECTMODE_DS_CHILD) {
        s32 result = WM_StartDataSharing(&WHi_DataSharingInfo, PORT_SHARING, SHARING_CONSOLES, WIFI_SHARED_DATA_SIZE, true);
        if (result != WM_ERRCODE_SUCCESS) {
            WH_SetError(result);
            WH_Finalize();
            return;
        }
        WH_ChangeSysState(WH_SYSSTATE_DATASHARING);
        return;
    }
    WH_ChangeSysState(WH_SYSSTATE_CONNECTED);
}

BOOL WH_StateInStartChildMP()
{
    s32 result = WM_StartMP(WH_StateOutStartChildMP, WHi_ReceiveBuffer, WHi_ReceiveSize, WHi_SendBuffer, WHi_SendSize,
                            MP_FREQUENCY);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

void WH_StateOutStartChild(void* arg)
{
    const WMStartConnectCallback* event = (const WMStartConnectCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        WH_SetError(event->errcode);
        if (event->errcode == WM_ERRCODE_OVER_MAX_ENTRY || event->errcode == WM_ERRCODE_NO_ENTRY)
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
        else if (event->errcode == WM_ERRCODE_FAILED)
            WH_ChangeSysState(WH_SYSSTATE_CONNECT_FAIL);
        else
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }

    switch (event->state) {
    case WM_STATECODE_BEACON_LOST:
    case WM_STATECODE_CONNECT_START:
    case WM_STATECODE_DISCONNECTED_FROM_MYSELF:
        break;
    case WM_STATECODE_CONNECTED:
        WH_ChangeSysState(WH_SYSSTATE_CONNECTED);
        if (WH_StateInStartChildMP())
            WHi_OwnAid = event->aid;
        else
            WH_ChangeSysState(WH_SYSSTATE_BUSY);
        break;
    case WM_STATECODE_DISCONNECTED:
        Wifi::disconnectReason = event->reason;
        WH_SetError(WH_ERRCODE_DISCONNECTED);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        break;
    default:
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        break;
    }
}

BOOL WH_StateInStartChild()
{
    if (isConnected())
        return true;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    u16 authMode = WHi_ChildWEPKeyGenerator != NULL ? 1 : 0;
    s32 result = WM_StartConnectEx(WH_StateOutStartChild, &WHi_BssDesc, NULL, true, authMode);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

void WH_StateOutSetChildWEPKey(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }
    if (!WH_StateInStartChild())
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
}

BOOL WH_StateInSetChildWEPKey()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    u16 mode = WHi_ChildWEPKeyGenerator(WHi_WEPKey, &WHi_BssDesc);
    s32 result = WM_SetWEPKey(WH_StateOutSetChildWEPKey, mode, WHi_WEPKey);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- the search for parents

void WH_StateOutEndScan(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        return;
    }
    WH_ChangeSysState(WH_SYSSTATE_IDLE);
    if (!WHi_ConnectsToFirst)
        return;
    if (WHi_ChildWEPKeyGenerator != NULL) {
        if (!WH_StateInSetChildWEPKey())
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
    } else if (!WH_StateInStartChild()) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
    }
}

BOOL WH_StateInEndScan()
{
    s32 result = WM_EndScan(WH_StateOutEndScan);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

// It ends when the channel that it is at is done.
BOOL WH_EndScan()
{
    if (WHi_SysState != WH_SYSSTATE_SCANNING)
        return false;
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    return true;
}

static inline void tellOfParent()
{
    if (WHi_ScanCallback != NULL)
        WHi_ScanCallback(&WHi_BssDesc);
}

// After each channel: goes on with the next one.
void WH_StateOutStartScan(void* arg)
{
    const WMStartScanCallback* event = (const WMStartScanCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        WH_SetError(event->errcode);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }
    if (WHi_SysState != WH_SYSSTATE_SCANNING) {
        if (!WH_StateInEndScan())
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }

    if (event->state == WM_STATECODE_SCAN_START)
        return;
    if (event->state == WM_STATECODE_PARENT_FOUND) {
        DC_InvalidateRange(&WHi_BssDesc, sizeof(WHi_BssDesc));
        if (WHi_FindsPictoChat && CHT_IsPictochatParent(&WHi_BssDesc)) {
            tellOfParent();
        } else if (event->gameInfoLength >= GAME_INFO_MIN_SIZE && event->gameInfo.ggid == WHi_ParentParam.ggid &&
                   (event->gameInfo.attributes & (WM_ATTRIBUTE_ENTRY | WM_ATTRIBUTE_MULTI_BOOT)) == WM_ATTRIBUTE_ENTRY) {
            tellOfParent();
            if (WHi_ConnectsToFirst) {
                if (!WH_StateInEndScan())
                    WH_ChangeSysState(WH_SYSSTATE_ERROR);
                return;
            }
        }
    }
    if (!WH_StateInStartScan())
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
}

BOOL WH_StateInStartScan()
{
    u16 allowed = WM_GetAllowedChannel();
    if (allowed == WM_CHANNELS_UNKNOWN) {
        WH_SetError(WM_ERRCODE_ILLEGAL_STATE);
        return false;
    }
    if (allowed == 0) {
        WH_SetError(WH_ERRCODE_NO_RADIO);
        return false;
    }

    if (WHi_ScanChannel == 0) {
        do {
            WHi_ScanParam.channel++;
            if (WHi_ScanParam.channel > WM_CHANNEL_COUNT)
                WHi_ScanParam.channel = 1;
        } while (!(allowed & 1 << (WHi_ScanParam.channel - 1)));
    } else {
        WHi_ScanParam.channel = WHi_ScanChannel;
    }
    WHi_ScanParam.duration = WM_GetDispersionScanPeriod();
    WHi_ScanParam.to = &WHi_BssDesc;
    s32 result = WM_StartScan(WH_StateOutStartScan, &WHi_ScanParam);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

// channel 0: all of them in turn.
BOOL WH_StartScan(WHStartScanCallbackFunc callback, const u8* bssid, u16 channel)
{
    WH_ChangeSysState(WH_SYSSTATE_SCANNING);
    WHi_ScanCallback = callback;
    WHi_ScanChannel = channel;
    WHi_ScanParam.channel = 0;
    WHi_ConnectsToFirst = false;
    for (s32 i = 0; i < WM_SIZE_BSSID; i++)
        WHi_ScanParam.bssid[i] = bssid[i];
    if (!WH_StateInStartScan()) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

// Scans also find consoles in PictoChat.
void WH_TurnOnPictoCatch()
{
    WHi_FindsPictoChat = true;
}

// ---------------------------------------------------------------- a parent, from its end to its start

void WH_StateOutEndParent(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS)
        WH_SetError(errorOf(arg));
    else
        WH_ChangeSysState(WH_SYSSTATE_IDLE);
}

BOOL WH_StateInEndParent()
{
    s32 result = WM_EndParent(WH_StateOutEndParent);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

void WH_StateOutEndParentMP(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_Reset();
        return;
    }
    if (!WH_StateInEndParent())
        WH_Reset();
}

BOOL WH_StateInEndParentMP()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_EndMP(WH_StateOutEndParentMP);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

BOOL WH_StateInEndParentKeyShare()
{
    s32 result = WM_EndDataSharing_0(&WHi_KeySharingInfo);
    if (result != WM_ERRCODE_SUCCESS) {
        WH_SetError(result);
        return false;
    }
    if (!WH_StateInEndParentMP()) {
        WH_Reset();
        return false;
    }
    return true;
}

BOOL WH_StateInStartParentKeyShare()
{
    WH_ChangeSysState(WH_SYSSTATE_KEYSHARING);
    s32 result = WM_StartKeySharing(&WHi_KeySharingInfo, PORT_SHARING);
    if (result != WM_ERRCODE_SUCCESS) {
        WH_SetError(result);
        return false;
    }
    return true;
}

void WH_StateOutStartParentMP(void* arg)
{
    const WMStartMPCallback* event = (const WMStartMPCallback*)arg;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        WH_SetError(event->errcode);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }
    if (event->state != WM_STATECODE_MP_START)
        return;

    if (WHi_ConnectMode == WH_CONNECTMODE_KS_PARENT) {
        if (WHi_SysState == WH_SYSSTATE_CONNECTED) {
            if (!WH_StateInStartParentKeyShare())
                WH_ChangeSysState(WH_SYSSTATE_ERROR);
            return;
        }
        if (WHi_SysState == WH_SYSSTATE_KEYSHARING)
            return;
    } else if (WHi_ConnectMode == WH_CONNECTMODE_DS_PARENT) {
        s32 result = WM_StartDataSharing(&WHi_DataSharingInfo, PORT_SHARING, SHARING_CONSOLES, WIFI_SHARED_DATA_SIZE, true);
        if (result != WM_ERRCODE_SUCCESS) {
            WH_SetError(result);
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
            return;
        }
        WH_ChangeSysState(WH_SYSSTATE_DATASHARING);
        return;
    }
    WH_ChangeSysState(WH_SYSSTATE_CONNECTED);
}

BOOL WH_StateInStartParentMP()
{
    if (isConnected())
        return true;
    WH_ChangeSysState(WH_SYSSTATE_CONNECTED);
    s32 result = WM_StartMP(WH_StateOutStartParentMP, WHi_ReceiveBuffer, WHi_ReceiveSize, WHi_SendBuffer, WHi_SendSize,
                            MP_FREQUENCY);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    return true;
}

// Also when a child comes or goes.
void WH_StateOutStartParent(void* arg)
{
    WMStartParentCallback* event = (WMStartParentCallback*)arg;
    u16 console = 1 << event->aid;
    if (event->errcode != WM_ERRCODE_SUCCESS) {
        WH_SetError(event->errcode);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }

    switch (event->state) {
    case WM_STATECODE_CONNECTED:
        if (WHi_JudgeAcceptFunc != NULL && !WHi_JudgeAcceptFunc(event)) {
            s32 result = WM_Disconnect(NULL, event->aid);
            if (result != WM_ERRCODE_OPERATING) {
                WH_SetError(result);
                WH_ChangeSysState(WH_SYSSTATE_ERROR);
            }
            break;
        }
        WHi_Bitmap |= console;
        break;
    case WM_STATECODE_DISCONNECTED:
        WHi_Bitmap &= ~console;
        Wifi::disconnectReason = event->reason;
        break;
    case WM_STATECODE_PARENT_START:
        if (!WH_StateInStartParentMP())
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
        break;
    }
}

BOOL WH_StateInStartParent()
{
    if (isConnected())
        return true;
    s32 result = WM_StartParent(WH_StateOutStartParent);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        return false;
    }
    WHi_OwnAid = 0;
    WHi_Bitmap = OWN_BIT;
    return true;
}

void WH_StateOutSetParentWEPKey(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }
    if (!WH_StateInStartParent())
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
}

BOOL WH_StateInSetParentWEPKey()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    u16 mode = WHi_ParentWEPKeyGenerator(WHi_WEPKey, &WHi_ParentParam);
    s32 result = WM_SetWEPKey(WH_StateOutSetParentWEPKey, mode, WHi_WEPKey);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

void WH_StateOutSetParentParam(void* arg)
{
    if (errorOf(arg) != WM_ERRCODE_SUCCESS) {
        WH_SetError(errorOf(arg));
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return;
    }
    if (WHi_ParentWEPKeyGenerator != NULL) {
        if (!WH_StateInSetParentWEPKey())
            WH_ChangeSysState(WH_SYSSTATE_ERROR);
    } else if (!WH_StateInStartParent()) {
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
    }
}

BOOL WH_StateInSetParentParam()
{
    WH_ChangeSysState(WH_SYSSTATE_BUSY);
    s32 result = WM_SetParentParameter(WH_StateOutSetParentParam, &WHi_ParentParam);
    if (result != WM_ERRCODE_OPERATING) {
        WH_SetError(result);
        WH_ChangeSysState(WH_SYSSTATE_ERROR);
        return false;
    }
    return true;
}

// The first one counts, once it has led to WH_SYSSTATE_ERROR.
void WH_SetError(s32 code)
{
    if (WHi_SysState != WH_SYSSTATE_ERROR && WHi_SysState != WH_SYSSTATE_FATAL)
        WHi_ErrorCode = code;
}

void WH_ChangeSysState(s32 state)
{
    WHi_SysState = state;
}
}
