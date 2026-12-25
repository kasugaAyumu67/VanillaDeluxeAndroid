#pragma once

// Local wireless: what the game's code uses of the DS SDK's WM (the device), MB (download play) and WFS (a file system
// shared by download play) libraries and of the WH and MBP modules, which Nintendo gave away as examples.
#include "Nitro/Os.hpp"

struct FSFile;

#define WM_SIZE_BSSID 6
#define WM_SIZE_SSID 32
#define WM_SIZE_CHILD_SSID 24
#define WM_SIZE_USER_GAMEINFO 112

struct WMGameInfo {
    u16 magicNumber;
    u8 version;
    u8 platform;
    u32 ggid;                   // the game's number
    u16 tgid;                   // a number for each session
    u8 userGameInfoLength;
    u8 attributes;              // WM_ATTRIBUTE_...
    u16 parentMaxSize;
    u16 childMaxSize;
    u32 userGameInfo[WM_SIZE_USER_GAMEINFO / 4];
};

#define WM_ATTRIBUTE_ENTRY 1        // children may connect
#define WM_ATTRIBUTE_MULTI_BOOT 2   // download play
#define WM_ATTRIBUTE_KEY_SHARING 4
#define WM_ATTRIBUTE_CONTINUOUS 8   // more than one exchange each frame

// What a console that looks for others hears of one.
struct WMBssDesc {
    u16 length;                 // 0: none
    u16 rssi;
    u8 bssid[WM_SIZE_BSSID];
    u16 ssidLength;
    u8 ssid[WM_SIZE_SSID];
    u16 capabilities;
    u16 rates;
    u16 supportedRates;
    u16 beaconPeriod;
    u16 dtimPeriod;
    u16 channel;
    u16 cfpPeriod;
    u16 cfpMaxDuration;
    u16 gameInfoLength;
    u16 otherElementCount;
    WMGameInfo gameInfo;
};
CHECK_SIZEOF(WMBssDesc, 0xC0);

// What a parent tells of itself.
struct WMParentParam {
    const void* userGameInfo;
    u16 userGameInfoLength;
    u16 reserved6;
    u32 ggid;
    u16 tgid;
    u16 isEntryAllowed;
    u16 maxChildren;
    u16 isMultiBoot;
    u16 isKeySharing;
    u16 isContinuous;           // more than one exchange each frame
    u16 beaconPeriod;           // ms
    u16 reserved1A[12];
    u16 channel;
    u16 parentMaxSize;          // bytes in a packet
    u16 childMaxSize;
    u16 reserved38[4];
};
CHECK_SIZEOF(WMParentParam, 0x40);

struct WMScanParam {
    WMBssDesc* to;
    u16 channel;
    u16 duration;               // ms
    u8 bssid[WM_SIZE_BSSID];    // the one to look for, all bytes 0xFF: any
    u16 reserved;
};
CHECK_SIZEOF(WMScanParam, 0x10);

enum WMState {
    WM_STATE_READY,
    WM_STATE_STOP,
    WM_STATE_IDLE,
    WM_STATE_CLASS1,
    WM_STATE_TESTMODE,
    WM_STATE_SCAN,
    WM_STATE_CONNECT,
    WM_STATE_PARENT,
    WM_STATE_CHILD,
    WM_STATE_MP_PARENT,
    WM_STATE_MP_CHILD,
    WM_STATE_DCF_CHILD
};

struct WMStatus {               // the other processor keeps it
    u16 state;                  // WMState
    u16 busyApiid;
    u8 unk4[8];
    BOOL isMPOn;
    u8 unk10[0x2C];
    u16 mpSendSize;             // bytes in a packet
    u16 mpReceiveSize;
    u8 unk40[0x32];
    u16 mpReceiveBufferSize;
    u8 unk74[8];
    const void* mpSendBuffer;
    u8 unk80[6];
    u16 mpReadyConsoles;        // these are bits by the consoles' numbers
    u8 unk88[0x14];
    u16 mpIgnoresSizes;         // WM_StartMP takes buffers that are too small
    u8 unk9E[0x1E];
    u16 linkLevel;
    u8 unkBE[8];
    u16 powerMode;              // 1: always on
    u8 unkC8[0x20];
    WMParentParam parentParam;
    u8 unk128[0x5A];
    u16 children;
    u8 unk184[4];
    u16 aid;                    // 0: a parent
    u8 unk18A[0x636];
};
CHECK_SIZEOF(WMStatus, 0x7C0);

#define WM_ALL_CONSOLES 0xFFFF
#define WM_CHANNEL_COUNT 16
#define WM_CHANNELS_UNKNOWN 0x8000      // WM_GetAllowedChannel's when the device isn't ready

// Data sharing: in each frame all consoles get what each of them sent. Key sharing is the same for the buttons.
#define WM_SHARED_DATA_SIZE 0x1FC
struct WMDataSet {
    u16 consoles;               // a bit for each that takes part
    u16 received;               // and for each whose data is here
    u16 data[WM_SHARED_DATA_SIZE / 2];
};
CHECK_SIZEOF(WMDataSet, 0x200);
#define WM_DATA_SET_COUNT 4
struct WMDataSharingInfo {
    WMDataSet sets[WM_DATA_SET_COUNT];          // used in turns
    u16 sequenceNumbers[WM_DATA_SET_COUNT];     // of the packets they went or came with
    u16 writeIndex;             // the set that is being filled
    u16 sendIndex;              // on its way
    u16 readIndex;              // the next for WM_StepDataSharing
    u16 consoles;
    u16 dataSize;               // one console's
    u16 consoleCount;
    u16 setSize;                // with the header
    u16 port;
    u16 isDouble;               // two sets are on their way: one more frame of delay, but no frame without data
    u16 sequenceNumber;         // of what WM_StepDataSharing gave last
    u16 state;                  // WMDataSharingState
    u16 reserved;
};
CHECK_SIZEOF(WMDataSharingInfo, 0x820);
enum WMDataSharingState {
    WM_DATA_SHARING_STATE_READY,
    WM_DATA_SHARING_STATE_START,
    WM_DATA_SHARING_STATE_RETRY = 4,            // the last one couldn't be sent
    WM_DATA_SHARING_STATE_ERROR
};
#define WM_DMA_CHANNEL 1

enum WMErrCode {
    WM_ERRCODE_SUCCESS,
    WM_ERRCODE_FAILED,
    WM_ERRCODE_OPERATING,       // it has begun, the callback comes later
    WM_ERRCODE_ILLEGAL_STATE,
    WM_ERRCODE_WM_DISABLE,
    WM_ERRCODE_NO_KEYSET,       // sharing: nothing came since the last time
    WM_ERRCODE_INVALID_PARAM,
    WM_ERRCODE_NO_CHILD,
    WM_ERRCODE_FIFO_ERROR,      // the other processor doesn't answer
    WM_ERRCODE_TIMEOUT,
    WM_ERRCODE_SEND_QUEUE_FULL,
    WM_ERRCODE_NO_ENTRY,        // the parent takes nobody now
    WM_ERRCODE_OVER_MAX_ENTRY,
    WM_ERRCODE_INVALID_POLLBITMAP,
    WM_ERRCODE_NO_DATA,
    WM_ERRCODE_SEND_FAILED,
    WM_ERRCODE_FLASH_ERROR = 19
};
enum WMApiID {                  // what a callback is for
    WM_APIID_INITIALIZE = 0,
    WM_APIID_RESET = 1,
    WM_APIID_END = 2,
    WM_APIID_ENABLE = 3,
    WM_APIID_DISABLE = 4,
    WM_APIID_SET_PARENT_PARAM = 7,
    WM_APIID_START_PARENT = 8,
    WM_APIID_END_PARENT = 9,
    WM_APIID_START_SCAN = 10,
    WM_APIID_END_SCAN = 11,
    WM_APIID_START_CONNECT = 12,
    WM_APIID_DISCONNECT = 13,
    WM_APIID_START_MP = 14,
    WM_APIID_SET_MP_DATA = 15,
    WM_APIID_END_MP = 16,
    WM_APIID_START_DCF = 17,
    WM_APIID_SET_DCF_DATA = 18,
    WM_APIID_SET_WEP_KEY = 20,
    WM_APIID_START_KEY_SHARING = 21,
    WM_APIID_SET_GAME_INFO = 24,
    WM_APIID_SET_BEACON_IND = 25,
    WM_APIID_SET_LIFETIME = 29,
    WM_APIID_MEASURE_CHANNEL = 30,
    WM_APIID_SET_ENTRY = 33,
    WM_APIID_SET_MP_PARAMETER = 35,
    WM_APIID_COUNT = 44,
    WM_APIID_INDICATION = 128,      // WM_SetIndCallback's
    WM_APIID_PORT_SEND = 129,       // comes to the callback as WM_APIID_SET_MP_DATA
    WM_APIID_PORT_RECV = 130        // WM_SetPortCallback's
};
enum WMStateCode {
    WM_STATECODE_PARENT_START = 0,
    WM_STATECODE_BEACON_SENT = 2,
    WM_STATECODE_SCAN_START = 3,
    WM_STATECODE_PARENT_NOT_FOUND = 4,
    WM_STATECODE_PARENT_FOUND = 5,
    WM_STATECODE_CONNECT_START = 6,
    WM_STATECODE_CONNECTED = 7,
    WM_STATECODE_BEACON_LOST = 8,
    WM_STATECODE_DISCONNECTED = 9,
    WM_STATECODE_MP_START = 10,
    WM_STATECODE_MPEND_IND = 11,
    WM_STATECODE_MP_IND = 12,
    WM_STATECODE_MPACK_IND = 13,
    WM_STATECODE_BEACON_RECV = 16,
    WM_STATECODE_DISASSOCIATE = 17,
    WM_STATECODE_REASSOCIATE = 18,
    WM_STATECODE_AUTHENTICATE = 19,
    WM_STATECODE_PORT_RECV = 21,
    WM_STATECODE_FIFO_ERROR = 22,
    WM_STATECODE_PORT_INIT = 25,
    WM_STATECODE_DISCONNECTED_FROM_MYSELF = 26
};

struct WMCallback {
    u16 apiid;
    u16 errcode;
};

struct WMIndCallback {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 reason;
};

struct WMStartParentCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u8 macAddress[6];
    u16 aid;
    u16 reason;
    u8 ssid[WM_SIZE_CHILD_SSID];
    u16 parentSize;             // bytes in a packet
    u16 childSize;
};
CHECK_SIZEOF(WMStartParentCallback, 0x30);

struct WMStartConnectCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u16 aid;
    u16 reason;
    u16 wepFlag;
    u8 macAddress[6];           // the parent's
    u16 parentSize;             // bytes in a packet
    u16 childSize;
};
CHECK_SIZEOF(WMStartConnectCallback, 0x1A);

struct WMDisconnectCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 tried;                  // a bit for each console
    u16 disconnected;
};

struct WMStartMPCallback {
    u16 apiid;
    u16 errcode;
    u16 state;
    void* received;             // for WM_ReadMPData
};

struct WMStartScanCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u8 macAddress[6];
    u16 channel;
    u16 linkLevel;
    u16 ssidLength;
    u16 ssid[WM_SIZE_SSID / 2];
    u16 gameInfoLength;
    WMGameInfo gameInfo;
};

struct WMMeasureChannelCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 channel;
    u16 busyRatio;              // percent of the time
};

struct WMPortCallback {         // for what WM_SetPortCallback set
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 port;
    void* buffer;
    const void* data;
    u16 length;
    u16 aid;
    u8 macAddress[6];
    u16 sequenceNumber;
    void* arg;
    u16 ownAid;
    u16 connected;              // a bit for each console
    u8 ssid[WM_SIZE_CHILD_SSID];
    u16 reason;
    u16 rssi;
    u16 sendSize;               // the most in a packet
    u16 receiveSize;
};
CHECK_SIZEOF(WMPortCallback, 0x44);

typedef void (*WMCallbackFunc)(void* arg);

struct WMSetMPDataCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u16 port;
    u16 to;                     // these are bits by the consoles' numbers
    u16 notReached;
    u16 reached;
    u16 reserved;
    const void* data;
    u16 size;
    u16 sequenceNumber;
    WMCallbackFunc callback;
    void* arg;
};
CHECK_SIZEOF(WMSetMPDataCallback, 0x24);

// What a parent gets from its children in one exchange.
struct WMMPReceived {
    u16 length;
    u16 rssi;
    u16 aid;
    u16 hasNoResponse;
    u16 header;
    u16 data[1];
};
struct WMMPReceivedHeader {
    u16 consoles;
    u16 errors;
    u16 count;
    u16 length;                 // of one WMMPReceived
    u16 txCount;
    WMMPReceived received[1];
};

struct WMMPParam {
    u32 mask;                   // WM_MP_PARAM_...: which of these are set
    u16 minFrequency;           // exchanges each frame
    u16 frequency;
    u16 maxFrequency;
    u16 pollBitmap;
    u16 parentVCount;
    u16 childVCount;
    u16 parentInterval;
    u16 childInterval;
    u16 unk14;
    u16 defaultRetryCount;
    u8 pollsFewest;             // only the consoles that something is for
    u8 isSinglePacket;
    u8 ignoresFatalError;
    u8 unk1B;
};
CHECK_SIZEOF(WMMPParam, 0x1C);
#define WM_MP_PARAM_MIN_FREQUENCY 1
#define WM_MP_PARAM_FREQUENCY 2
#define WM_MP_PARAM_MAX_FREQUENCY 4
#define WM_MP_PARAM_DEFAULT_RETRY_COUNT 0x200
#define WM_MP_PARAM_POLLS_FEWEST 0x400
#define WM_MP_PARAM_SINGLE_PACKET 0x800
#define WM_MP_PARAM_IGNORES_FATAL_ERROR 0x1000

enum WHSysState {
    WH_SYSSTATE_STOP,
    WH_SYSSTATE_IDLE,
    WH_SYSSTATE_SCANNING,
    WH_SYSSTATE_BUSY,
    WH_SYSSTATE_CONNECTED,
    WH_SYSSTATE_DATASHARING,
    WH_SYSSTATE_KEYSHARING,
    WH_SYSSTATE_MEASURECHANNEL,
    WH_SYSSTATE_CONNECT_FAIL,
    WH_SYSSTATE_ERROR,
    WH_SYSSTATE_FATAL
};
enum WHErrCode {                // besides WM's
    WH_ERRCODE_DISCONNECTED = 20,
    WH_ERRCODE_NO_RADIO = 22,   // no channel is allowed
    WH_ERRCODE_NOMORE_CHANNEL = 24
};
enum WHConnectMode {            // packets, key sharing, data sharing
    WH_CONNECTMODE_MP_PARENT,
    WH_CONNECTMODE_MP_CHILD,
    WH_CONNECTMODE_KS_PARENT,
    WH_CONNECTMODE_KS_CHILD,
    WH_CONNECTMODE_DS_PARENT,
    WH_CONNECTMODE_DS_CHILD
};

typedef BOOL (*WHJudgeAcceptFunc)(WMStartParentCallback* arg);
typedef void (*WHStartScanCallbackFunc)(WMBssDesc* desc);

#define MB_USER_NAME_LENGTH 10

struct MBUserInfo {
    u8 favoriteColor : 4;
    u8 playerNo : 4;
    u8 nameLength;
    u16 name[MB_USER_NAME_LENGTH];
};
CHECK_SIZEOF(MBUserInfo, 0x16);

// The program a parent offers.
struct MBGameRegistry {
    const char* romFilePath;            // NULL: itself
    const u16* gameName;
    const u16* gameIntroduction;
    const char* iconCharPath;
    const char* iconPalettePath;
    u32 ggid;
    u8 maxPlayers;
    u8 reserved[3];
    u8 userParam[32];
};
CHECK_SIZEOF(MBGameRegistry, 0x3C);

struct MBGameInfoFixed {
    u16 iconPalette[16];
    u8 iconChar[512];
    MBUserInfo parent;
    u8 maxPlayers;
    u8 reserved;
    u16 gameName[48];
    u16 gameIntroduction[96];
};
CHECK_SIZEOF(MBGameInfoFixed, 0x358);

struct MBGameInfoVolatile {
    u8 playerCount;
    u8 reserved;
    u16 playerBits;
    u16 changedPlayerBits;
    MBUserInfo members[15];
    u8 userData[8];
};
CHECK_SIZEOF(MBGameInfoVolatile, 0x158);

struct MBGameInfo {
    MBGameInfoFixed fixed;
    MBGameInfoVolatile changing;
    u16 broadcastPlayerBits;
    u8 dataAttribute;
    u8 fixedSequence;
    u8 volatileSequence;
    u8 fileNo;
    u8 reserved[2];
    u32 ggid;
    MBGameInfo* next;           // the parent's list
};
CHECK_SIZEOF(MBGameInfo, 0x4C0);

struct MBPChildInfo {
    MBUserInfo user;
    u8 macAddress[6];
    u16 playerNo;
};
CHECK_SIZEOF(MBPChildInfo, 0x1E);

enum MBPState {
    MBP_STATE_STOP,
    MBP_STATE_IDLE,
    MBP_STATE_ENTRY,
    MBP_STATE_DATASENDING,
    MBP_STATE_REBOOTING,
    MBP_STATE_COMPLETE,
    MBP_STATE_CANCEL,
    MBP_STATE_ERROR
};
enum MBPChildState {
    MBP_CHILDSTATE_NONE,
    MBP_CHILDSTATE_CONNECTING,
    MBP_CHILDSTATE_REQUEST,
    MBP_CHILDSTATE_ENTRY,
    MBP_CHILDSTATE_DOWNLOADING,
    MBP_CHILDSTATE_BOOTABLE,
    MBP_CHILDSTATE_REBOOT
};
enum MBPBmpType {
    MBP_BMPTYPE_CONNECT,
    MBP_BMPTYPE_REQUEST,
    MBP_BMPTYPE_ENTRY,
    MBP_BMPTYPE_DOWNLOADING,
    MBP_BMPTYPE_BOOTABLE,
    MBP_BMPTYPE_REBOOT
};

enum MBCommCState {
    MB_COMM_CSTATE_CONNECT_FAILED = 3,
    MB_COMM_CSTATE_DISCONNECTED_BY_PARENT = 4,
    MB_COMM_CSTATE_REQ_REFUSED = 6,
    MB_COMM_CSTATE_BOOT_READY = 11,
    MB_COMM_CSTATE_ERROR = 19,
    MB_COMM_CSTATE_FAKE_END = 20
};
enum MBCommPState {             // of one child, or for all of them
    MB_COMM_PSTATE_NONE,
    MB_COMM_PSTATE_INIT_COMPLETE,
    MB_COMM_PSTATE_CONNECTED,
    MB_COMM_PSTATE_DISCONNECTED,
    MB_COMM_PSTATE_KICKED,
    MB_COMM_PSTATE_REQ_ACCEPTED,
    MB_COMM_PSTATE_SEND_PROCEED,
    MB_COMM_PSTATE_SEND_COMPLETE,
    MB_COMM_PSTATE_BOOT_REQUEST,
    MB_COMM_PSTATE_BOOT_STARTABLE,
    MB_COMM_PSTATE_REQUESTED,
    MB_COMM_PSTATE_MEMBER_FULL,
    MB_COMM_PSTATE_END,
    MB_COMM_PSTATE_ERROR,
    MB_COMM_PSTATE_WAIT_TO_SEND
};
enum MBErrCode {                // MB_COMM_PSTATE_ERROR's argument points to one
    MB_ERRCODE_SUCCESS = 0,
    MB_ERRCODE_INVALID_PARAM = 1,
    MB_ERRCODE_INVALID_STATE = 2,
    MB_ERRCODE_WM_FAILURE = 8,
    MB_ERRCODE_FATAL = 9
};
enum MBCommResponse {           // to a child's request
    MB_COMM_RESPONSE_KICK,
    MB_COMM_RESPONSE_ACCEPT,
    MB_COMM_RESPONSE_DOWNLOAD,
    MB_COMM_RESPONSE_BOOT
};
enum {
    MB_FAKESCAN_PARENT_FOUND = 0,
    MB_FAKESCAN_PARENT_LOST = 1,
    MB_FAKESCAN_ERROR = 2,
    MB_FAKESCAN_STARTED = 2,    // the game's own use of it
    MB_FAKESCAN_ENDED = 3
};

struct MBFakeScanArg {          // of an MBFakeScanCallback, except with MB_FAKESCAN_ERROR
    u16 index;
    MBGameInfo* info;
    WMBssDesc* desc;
};

typedef void (*MBCommCStateCallback)(u32 status, void* arg);
typedef void (*MBCommPStateCallback)(u16 aid, u32 status, void* arg);
typedef void (*MBFakeScanCallback)(u16 type, void* arg);

// What a parent gave a program it sent: for the program itself, and where it was heard of.
#define MB_DOWNLOAD_PARAMETER ((u8*)0x027FFBE0)
#define MB_PARENT_BSS_DESC ((WMBssDesc*)0x027FFC42)

// NULL: the program came from a card.
inline WMBssDesc* MB_GetMultiBootParentBssDesc()
{
    return OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT ? MB_PARENT_BSS_DESC : NULL;
}

enum WFSState { WFS_STATE_STOP, WFS_STATE_IDLE, WFS_STATE_READY };

typedef void (*WFSEventCallback)(void* arg);
typedef void* (*WFSAllocator)(void* arg, u32 size, void* block);        // frees the block when there is one

extern "C" {
s32 WM_Init(void* work, u16 dmaChannel);
s32 WM_Finish();
s32 WM_Enable(WMCallbackFunc callback);
s32 WM_Disable(WMCallbackFunc callback);
s32 WM_SetIndCallback(WMCallbackFunc callback);
s32 WM_SetEntry(WMCallbackFunc callback, BOOL enabled);
s32 WM_SetMPFrequency(WMCallbackFunc callback, u16 frequency);
u32 WM_GetLinkLevel();
s32 WM_Initialize(void* work, WMCallbackFunc callback, u16 dmaChannel);
s32 WM_Reset(WMCallbackFunc callback);
s32 WM_End(WMCallbackFunc callback);
s32 WM_ReadStatus(WMStatus* to);
u16 WM_GetAllowedChannel();                             // a bit for each
u16 WM_GetDispersionScanPeriod();                       // ms, a little different for each console
u16 WM_GetDispersionBeaconPeriod();
s32 WM_MeasureChannel(WMCallbackFunc callback, u16 mode, u16 threshold, u16 channel, u16 time);
s32 WM_SetWEPKey(WMCallbackFunc callback, u16 mode, const void* key);
s32 WM_SetParentParameter(WMCallbackFunc callback, const WMParentParam* param);
s32 WM_StartParent(WMCallbackFunc callback);
s32 WMi_StartParentEx(WMCallbackFunc callback, BOOL powerSave);
s32 WM_SetLifeTime(WMCallbackFunc callback, u16 table, u16 cam, u16 frame, u16 mp);
s32 WM_SetBeaconIndication(WMCallbackFunc callback, u16 enabled);
s32 WM_SetGameInfo(WMCallbackFunc callback, const void* gameInfo, u16 size, u32 ggid, u16 tgid, u8 attribute);
u16 WM_GetNextTgid();
s32 WM_EndParent(WMCallbackFunc callback);
s32 WM_StartScan(WMCallbackFunc callback, const WMScanParam* param);
s32 WM_EndScan(WMCallbackFunc callback);
s32 WM_StartConnectEx(WMCallbackFunc callback, const WMBssDesc* parent, const u8* ssid, BOOL powerSave, u16 authMode);
s32 WM_Disconnect(WMCallbackFunc callback, u16 aid);
s32 WM_StartMP(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize, u16 frequency);
s32 WM_StartMPEx(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize, u16 frequency,
                 u16 defaultRetryCount, BOOL pollFewest, BOOL singlePacket, BOOL fixedFrequency, BOOL ignoreFatalError);
s32 WM_EndMP(WMCallbackFunc callback);
s32 WM_SetPortCallback(u16 port, WMCallbackFunc callback, void* arg);
s32 WM_SetMPDataToPortEx(WMCallbackFunc callback, void* arg, const void* data, u16 size, u16 to, u16 port, u16 priority);
s32 WM_StartDataSharing(WMDataSharingInfo* info, u16 port, u16 consoles, u16 size, BOOL doubleMode);
s32 WM_StepDataSharing(WMDataSharingInfo* info, const void* send, WMDataSet* receive);
void* WM_GetSharedDataAddress(WMDataSharingInfo* info, WMDataSet* data, u16 aid);
s32 WM_StartKeySharing(WMDataSharingInfo* info, u16 port);
s32 WM_EndDataSharing(WMDataSharingInfo* info);
s32 WM_EndDataSharing_0(WMDataSharingInfo* info);       // for key sharing
s32 WM_SetMPParameter(WMCallbackFunc callback, const WMMPParam* param);
s32 WM_GetMPSendBufferSize();
s32 WM_GetMPReceiveBufferSize();
WMMPReceived* WM_ReadMPData(const WMMPReceivedHeader* header, u16 aid);      // NULL: nothing came
u16 WM_GetAID();
u16 WM_GetConnectedAIDs();
BOOL CHT_IsPictochatParent(const WMBssDesc* desc);

void WH_SetGgid(u32 ggid);
BOOL WH_Initialize();
BOOL WH_End();
void WH_Finalize();
void WH_Reset();
s32 WH_GetSystemState();
BOOL WH_StartMeasureChannel();
u16 WH_GetMeasureChannel();
void WH_SetUserGameInfo(void* info, u16 size);
void WH_SetJudgeAcceptFunc(WHJudgeAcceptFunc function);
BOOL WH_ParentConnect(s32 mode, u16 tgid, u16 channel);
BOOL WH_ChildConnect(s32 mode, WMBssDesc* parent);
void WH_TurnOnPictoCatch();
BOOL WH_StartScan(WHStartScanCallbackFunc callback, const u8* bssid, u16 channel);
BOOL WH_EndScan();
BOOL WH_StepDS(const void* data);
void* WH_GetSharedDataAdr(u16 aid);
u16 WH_GetBitmap();
u16 WH_GetCurrentAid();

void MBP_Init(u32 ggid, u32 tgid);
void MBP_Start(const MBGameRegistry* game, u16 channel);
void MBP_StartDownloadAll();
BOOL MBP_IsBootableAll();
void MBP_StartRebootAll();
void MBP_Cancel();
u16 MBP_GetState();
u16 MBP_GetChildBmp(s32 type);
s32 MBP_GetChildState(u16 aid);
const MBPChildInfo* MBP_GetChildInfo(u16 aid);
const u8* MBP_GetChildMacAddress(u16 aid);
u16 MBP_GetPlayerNo(const u8* macAddress);

s32 MB_Init(void* work, const MBUserInfo* user, u32 ggid, u32 tgid, u32 dmaChannel);
void MB_End();
s32 MB_StartParent(u32 channel);
BOOL MB_SetParentCommParam(u16 sendSize, u16 maxChildren);
void MB_CommSetParentStateCallback(MBCommPStateCallback callback);
u32 MB_GetSegmentLength(FSFile* program);               // NULL: itself; 0: it can't be sent
BOOL MB_ReadSegment(FSFile* program, void* to, u32 size);
BOOL MB_RegisterFile(const MBGameRegistry* game, const void* segment);
BOOL MB_CommResponseRequest(u16 aid, u32 response);
BOOL MB_CommIsBootable(u16 aid);
const MBUserInfo* MB_CommGetChildUser(u16 aid);
void MB_DisconnectChild(u16 aid);

u32 MB_FakeGetWorkSize();
void MB_FakeInit(void* work, const MBUserInfo* user);
void MB_FakeEnd();
void MB_FakeSetCStateCallback(MBCommCStateCallback callback);
void MB_FakeStartScanParent(MBFakeScanCallback callback, u32 ggid);
void MB_FakeEndScan();
BOOL MB_FakeEntryToParent(u32 index);
BOOL MB_FakeGetParentBssDesc(u16 index, WMBssDesc* desc);
BOOL MB_FakeGetParentGameInfo(u16 index, MBGameInfo* info);

void WFS_InitParent(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg, s32 packetSize, void* table,
                    BOOL shareRom);
void WFS_InitChild(s32 port, WFSEventCallback callback, WFSAllocator allocator, void* allocatorArg);
void WFS_Start();
void WFS_End();
s32 WFS_GetStatus();
void WFS_EnableSync(u32 consoles);
u32 WFS_GetCurrentBitmap();
}
