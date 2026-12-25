#pragma once

// What the units of the MB library (download play) share. MBi_ is the parent's side, MBFi_ the one of a "fake child": a
// game from a card that joins a parent as if it were downloading.
#include "Nitro/Fs.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Wm.hpp"

#define MB_CHILD_COUNT 15                   // consoles 1 to 15; tables of them start with number 1
#define MB_GAME_COUNT 16
#define MB_PARENT_COUNT 16                  // that a child can remember
#define MB_PORT 1
#define MB_PRIORITY 3
#define MB_TGID_AUTO 0x10000
#define MB_NO_GAME 0xFF
#define MB_CACHE_LINE 32
#define MB_ROUND_UP(size) (((size) + MB_CACHE_LINE - 1) & ~(MB_CACHE_LINE - 1))

// What the callbacks for the wireless device tell the layer above.
enum MBiEvent {
    MB_EVENT_CHILD_CONNECTED = 0,
    MB_EVENT_CHILD_DISCONNECTED = 1,
    MB_EVENT_PARENT_SENT = 2,
    MB_EVENT_PARENT_RECEIVED = 3,
    MB_EVENT_PARENT_FOUND = 4,
    MB_EVENT_PARENT_NOT_FOUND = 5,
    MB_EVENT_CONNECTED = 6,
    MB_EVENT_CHILD_SENT = 8,
    MB_EVENT_CHILD_RECEIVED = 9,
    MB_EVENT_DISCONNECTED_BY_PARENT = 10,
    MB_EVENT_CONNECT_FAILED = 11,
    MB_EVENT_DISCONNECT_COMPLETE = 15,
    MB_EVENT_END_COMPLETE = 17,
    MB_EVENT_CHILD_SEND_FAILED = 18,
    MB_EVENT_PARENT_SEND_FAILED = 19,
    MB_EVENT_MP_STARTED = 20,
    MB_EVENT_INIT_COMPLETE = 21,
    MB_EVENT_SEND_ENABLED = 25,             // the next message can go
    MB_EVENT_BEACON_SENT = 28,
    MB_EVENT_BEACON_RECEIVED = 29,
    MB_EVENT_DISASSOCIATE = 31,
    MB_EVENT_REASSOCIATE = 32,
    MB_EVENT_AUTHENTICATE = 33,
    MB_EVENT_CHILD_SEND_TIMEOUT = 41,
    MB_EVENT_PARENT_SEND_QUEUE_FULL = 42,
    MB_EVENT_API_ERROR = 255,               // a WM function refused; the argument is a WMCallback
    MB_EVENT_CALLBACK_ERROR = 256           // it failed later on
};
typedef void (*MBiEventCallback)(s32 event, void* arg);

// ---- Messages

enum MBiMessageType {
    MB_MESSAGE_NONE = 0,
    MB_MESSAGE_WAIT_REQUEST = 1,            // the parent's: the child shall ask for a program
    MB_MESSAGE_REFUSED = 2,
    MB_MESSAGE_FILE_INFO = 3,
    MB_MESSAGE_BLOCK = 4,
    MB_MESSAGE_BOOT = 5,
    MB_MESSAGE_MEMBER_FULL = 6,
    MB_MESSAGE_REQUEST = 7,                 // the child's
    MB_MESSAGE_GOT_FILE_INFO = 8,
    MB_MESSAGE_NEXT_BLOCK = 9,
    MB_MESSAGE_GOT_ALL = 10,
    MB_MESSAGE_BOOTING = 11
};

struct MBiParentMessage {
    u8 type;
    u16 fileNo;
    u16 block;
};
CHECK_SIZEOF(MBiParentMessage, 6);
#define MB_PARENT_MESSAGE_SIZE 6            // the most that goes in front of the data

struct MBiChildMessage {
    u8 type;
    union {
        struct {
            u8 index;
            u8 data[17];
        } piece;                            // of an MBiRequest
        struct {
            u16 block;
            u8 data[16];
        } next;
    } u;
};
CHECK_SIZEOF(MBiChildMessage, 0x14);

// What a child asks a parent for. It doesn't fit in one message and goes in pieces.
struct MBiRequest {
    u32 ggid;
    MBUserInfo user;
    u16 version;
    u8 fileNo;
    u8 reserved;
};
#define MB_REQUEST_SIZE 30
#define MB_REQUEST_BUFFER_SIZE 32
#define MB_REQUEST_VERSION 1

struct MBiPieceBuffer {
    u8 data[MB_CHILD_COUNT][MB_REQUEST_BUFFER_SIZE];
    u32 received[MB_CHILD_COUNT];           // a bit for each piece
};
CHECK_SIZEOF(MBiPieceBuffer, 0x21C);

// ---- A thread that does what the callbacks have no time for

struct MBiTask;
typedef void (*MBiTaskFunction)(MBiTask* task);

struct MBiTask {
    MBiTask* next;
    u32 isBusy : 1;
    u32 priority : 31;
    MBiTaskFunction function;
    MBiTaskFunction callback;               // when it is done
    void* args[4];
};
CHECK_SIZEOF(MBiTask, 0x20);

struct MBiTaskThread {
    OSThread thread;
    MBiTask* first;                         // the most important one
    MBiTask endTask;                        // MBi_EndTaskThread's
};
CHECK_SIZEOF(MBiTaskThread, 0xE4);          // the stack follows

// In place of a priority for MBi_SetTask, compared to the thread that calls it.
#define MB_TASK_PRIORITY_HIGHER (OS_THREAD_PRIORITY_MAX + 1)
#define MB_TASK_PRIORITY_LOWER (OS_THREAD_PRIORITY_MAX + 2)
#define MB_TASK_PRIORITY_SAME (OS_THREAD_PRIORITY_MAX + 3)

// ---- Parts of a program that are in memory while it is sent

#define MB_CACHE_ENTRY_COUNT 4

enum MBiCacheState {
    MB_CACHE_EMPTY,
    MB_CACHE_LOADING,
    MB_CACHE_READY,
    MB_CACHE_LOCKED                         // stays
};

struct MBiCacheEntry {
    u32 offset;                             // on the card
    u32 size;
    u8* data;
    u32 state;                              // MBiCacheState
};

struct MBiCache {
    u32 wait;                               // how often a block may be missing before it is loaded
    u32 unk4[3];
    char archiveName[4];
    u32 archiveNameLength;
    u32 unk18[6];
    MBiCacheEntry entries[MB_CACHE_ENTRY_COUNT];
};
CHECK_SIZEOF(MBiCache, 0x70);

// ---- The programs that a parent offers

struct MBiSegmentInfo {
    u32 receiveTo;                          // in the child's memory, where it is received and where it stays
    u32 to;
    u32 size;
    u32 isForArm7 : 1;
};

// The header, ARM9's and ARM7's code.
#define MB_SEGMENT_COUNT 3

struct MBiFileInfo {                        // what the child gets first
    u32 entryArm9;
    u32 entryArm7;
    u32 reserved8;
    MBiSegmentInfo segments[MB_SEGMENT_COUNT];
    u8 signature[0x88];
    u8 userParam[32];
};
CHECK_SIZEOF(MBiFileInfo, 0xE4);

// Where a block comes from and goes to.
struct MBiBlockInfo {
    u32 receiveTo;
    u32 size;
    u32 offset;                             // in what is sent
    u8 segment;
};

struct MBiBlockTable {
    u32 offsets[MB_SEGMENT_COUNT];          // of the segments in what is sent
    u16 firstBlocks[MB_SEGMENT_COUNT];
    u16 blockCount;
};
CHECK_SIZEOF(MBiBlockTable, 0x14);

struct MBiGame {
    MBiFileInfo fileInfo;
    MBGameInfo gameInfo;
    MBiBlockTable blocks;
    const MBGameRegistry* registry;
    void* segment;                          // MB_ReadSegment filled it
    u16 currentBlock;
    u16 nextBlock;
    u16 receivers;                          // these are bits by the consoles' numbers
    u16 players;                            // 0 is the parent
    u16 changedPlayers;
    u8 isUsed;
    u8 pad5CB;
    MBiCache* cache;
    u32* segmentOffsets;                    // on the card
};
CHECK_SIZEOF(MBiGame, 0x5D4);

// ---- The two work areas of MB_Init

struct MBiParent {                          // a console that was found
    WMBssDesc desc;
    WMStartScanCallback found;
    u8 reserved[8];
};
CHECK_SIZEOF(MBiParent, 0x180);

enum MBiMode { MB_MODE_PARENT = 1, MB_MODE_CHILD = 2 };

struct MBiWork {                            // for the wireless device
    WMParentParam param;
    u8 sendBuffer[0x400];
    WMBssDesc scanned;
    u16 parentPacketSize;
    u16 childPacketSize;
    void* receiveBuffer;
    WMCallbackFunc wmCallback;              // MBi_ParentCallback for a parent
    u8 isSending;
    u8 isStarted;
    u8 pad50E[10];
    u16 sendBufferSize;
    u16 receiveBufferSize;
    MBiEventCallback callback;
    WMBssDesc* parent;                      // the child's
    u16 mode;                               // MBiMode
    u16 isEnding;
    u16 isMPStarted;
    u16 connected;                          // the parent: a bit for each console
    u16 isContinuous;                       // more than one exchange each frame
    u16 pad52E;
    u16 name[4];                            // the user's and the program's; longer ones go on after it
    u16 programName[8];
    u16 unk548[0x4C];
    u16 foundCount;                         // from here on it is the child's
    u16 aid;
    BOOL isScanning;
    BOOL isScanningAllChannels;
    s32 lastFound;
    u32 unk5F0[4];
    MBiParent found[MB_PARENT_COUNT];
};
CHECK_SIZEOF(MBiWork, 0x1E00);

struct MBiParentWork {
    u8 message[0x400];                      // the next one to send
    u8 receiveBuffer[0xF00];
    MBUserInfo user;
    u16 isInitialized;
    u32 blockSize;                          // what fits in a message
    BOOL isMPStarting;
    BOOL isWMReady;                         // the device was already on: MB doesn't start and end it
    u8 pad1324[0x1C];
    MBUserInfo childUsers[MB_CHILD_COUNT];
    u16 childVersions[MB_CHILD_COUNT];
    u32 childGgids[MB_CHILD_COUNT];
    MBCommPStateCallback stateCallback;
    s32 childStates[MB_CHILD_COUNT];        // MBCommPState
    u8 gameCount;
    u8 currentGame;                         // whose block goes next
    u8 childGames[MB_CHILD_COUNT];          // MB_NO_GAME: none
    u8 playerCount;
    u16 players;
    MBiPieceBuffer pieces;
    u16 childResponses[MB_CHILD_COUNT];     // MB_CommResponseRequest's answer, for the next message
    MBUserInfo askedUser;                   // for MB_CommGetChildUser
    MBiGame games[MB_GAME_COUNT];
    BOOL hasVramHandler;                    // the other processor listens to PXI_FIFO_TAG_WVR
    u8 pad74CC[0x14];
    u8 taskThread[0x800];                   // MBiTaskThread
    MBiTask cacheTask;
};
CHECK_SIZEOF(MBiParentWork, 0x7D00);

// ---- A program's description in the beacons that a parent sends all the time

enum MBiGameInfoKind {                      // MBGameInfo's dataAttribute
    MB_GAME_INFO_WITH_ICON = 0,
    MB_GAME_INFO_WITHOUT_ICON = 1,
    MB_GAME_INFO_MEMBERS = 2                // only what changes
};

struct MBiBeaconSender {
    MBGameInfo* games;                      // the first of a list
    MBGameInfo* current;
    const u8* fragment;                     // the next part of it
    u8 state;
    u8 unkD;
    u8 volatileSequence;
    u8 fragmentNo;
    u8 fragmentCount;
    u8 beaconNo;
};
CHECK_SIZEOF(MBiBeaconSender, 0x14);
enum MBiBeaconSendState {
    MB_BEACON_SEND_READY = 1,               // the next program comes
    MB_BEACON_SEND_INIT_FIXED = 2,
    MB_BEACON_SEND_FIXED = 3,
    MB_BEACON_SEND_INIT_VOLATILE = 4,
    MB_BEACON_SEND_VOLATILE = 5
};

// What a beacon has as its game's information. The program's description comes in parts, what changes as a whole.
#define MB_BEACON_FRAGMENT_SIZE 0x62
#define MB_BEACON_MEMBER_COUNT 4            // the ones that are new
struct MBiBeacon {
    u32 ggid;
    u8 kind : 2;                            // MBiGameInfoKind
    u8 fileNo : 6;
    u8 fixedSequence;
    u8 volatileSequence;
    u8 beaconNo;
    u16 checksum;                           // of all from here on
    union {
        struct {
            u8 fragmentNo;
            u8 fragmentCount;
            u8 size;
            u8 reserved;
            u8 data[MB_BEACON_FRAGMENT_SIZE];
        } fixed;
        struct {
            u8 playerCount;
            u8 reserved;
            u16 playerBits;
            u16 changedPlayerBits;
            MBUserInfo members[MB_BEACON_MEMBER_COUNT];
            u8 userData[8];
        } changing;
    } u;
};
CHECK_SIZEOF(MBiBeacon, WM_SIZE_USER_GAMEINFO);
#define MB_BEACON_CHECKED_SIZE (sizeof(MBiBeacon) - 8)

struct MBiReceivedGame {
    MBGameInfo info;
    WMBssDesc desc;
    u32 fragments;                          // that came, a bit for each
    u32 allFragments;
    u16 members;
    s16 lifetime;                           // forgotten when it runs out
    u16 linkLevel;
    u8 beaconNo;                            // of the last one
    u8 sameBeaconCount;
};
CHECK_SIZEOF(MBiReceivedGame, 0x590);

struct MBiBeaconReceiver {                  // bits by the number of the game
    u16 known;
    u16 readable;                           // MB_GetGameInfoRecvList gives it
    u16 complete;
    u16 locked;                             // the one that the scan stays at
    s16 lockLifetime;
    s16 lockMissCount;
    u16 step;                               // how fast time goes by
    u16 padE;
    MBiReceivedGame games[MB_PARENT_COUNT];
};
CHECK_SIZEOF(MBiBeaconReceiver, 0x5910);

enum MBiBeaconEvent {
    MB_BEACON_EVENT_COMPLETE = 1,
    MB_BEACON_EVENT_INCOMPLETE = 2,         // it was complete and has changed
    MB_BEACON_EVENT_LOST = 3,
    MB_BEACON_EVENT_LIST_FULL = 4
};
typedef void (*MBiBeaconCallback)(s32 event, MBiReceivedGame* game, s32 index);
typedef void (*MBiScanLockCallback)(const u8* bssid);
typedef void (*MBiScanUnlockCallback)();

// ---- The fake child

struct MBFiWm {                             // its part for the wireless device
    MBiEventCallback callback;
    void* sendBuffer;
    void* receiveBuffer;
    u32 unkC;
    u16 sendBufferSize;
    u16 receiveBufferSize;
    u16 parentPacketSize;
    u16 childPacketSize;
    u16 blockSize;
    u16 isMPStarted;
    u16 isEnding;
    u16 unk1E;
    u16 isSending;
    u16 pad22;
};
CHECK_SIZEOF(MBFiWm, 0x24);

enum MBFiState {                            // the first ones are MBCommCState
    MBF_STATE_NONE = 0,
    MBF_STATE_CONNECTING = 1,
    MBF_STATE_CONNECTED = 2,
    MBF_STATE_CONNECT_FAILED = MB_COMM_CSTATE_CONNECT_FAILED,
    MBF_STATE_DISCONNECTED_BY_PARENT = MB_COMM_CSTATE_DISCONNECTED_BY_PARENT,
    MBF_STATE_REQUESTING = 5,
    MBF_STATE_REFUSED = MB_COMM_CSTATE_REQ_REFUSED,
    MBF_STATE_GOT_FILE_INFO = 7,
    MBF_STATE_RECEIVING = 8,
    MBF_STATE_RECEIVED = 9,
    MBF_STATE_BOOTING = 10,
    MBF_STATE_BOOT_READY = MB_COMM_CSTATE_BOOT_READY,
    MBF_STATE_DISCONNECTED = 12,
    MBF_STATE_MEMBER_FULL = 14,
    MBF_STATE_ERROR = MB_COMM_CSTATE_ERROR,
    MBF_STATE_END = MB_COMM_CSTATE_FAKE_END
};

struct MBFiWork {
    u8 sendBuffer[0x20];
    u8 receiveBuffer[0x480];
    u8 message[0x20];                       // the next one to send
    WMBssDesc desc;                         // what the scan found, then the parent
    WMScanParam scan;
    u8 pad590[0x10];
    MBFiWm wm;
    MBUserInfo user;
    u16 pad5DA;
    MBFakeScanCallback scanCallback;
    MBCommCStateCallback stateCallback;
    u32 ggid;                               // the parents to look for
    MBiBeaconReceiver beacons;
    BOOL isScanning;
    BOOL isEndingScan;
    BOOL isScanLocked;                      // it stays on one channel to hear all of a parent's beacons
    BOOL isEnding;
    u32 parentGgid;                         // what it asks the parent for
    u16 fileNo;
    u16 state;                              // MBFiState
    u8 reserved[0x10];
};
CHECK_SIZEOF(MBFiWork, 0x5F20);

extern "C" {
extern u16 MBi_DmaChannel;
extern void* MBi_WmBuffer;
extern MBiWork* MBi_Work;
extern MBiParentWork* MBi_ParentWork;
extern WMScanParam MBi_ScanParam;
extern MBiTaskThread* MBi_TaskThreadWork;
extern MBiBeaconSender MBi_BeaconSender;
extern void (*MBi_BeaconSendCallback)(u32 ggid);
extern MBiBeaconReceiver* MBi_BeaconReceiver;
extern MBiScanLockCallback MBi_ScanLockCallback;
extern MBiScanUnlockCallback MBi_ScanUnlockCallback;
extern u16 MBi_LifetimeTable;               // for WM_SetLifeTime
extern u16 MBi_LifetimeCam;
extern u16 MBi_LifetimeFrame;
extern u16 MBi_LifetimeMP;
extern const u16* MBi_ProgramName;
extern BOOL MBi_ParentPowerSave;

void MBi_CommParentCallback(s32 event, void* arg);          // MBiEventCallback
void MBi_CommChangeParentState(u16 aid, s32 state, void* arg);
void MBi_CommChangeParentStateCallbackOnly(u16 aid, s32 state, void* arg);
BOOL MBi_IsChild(u16 aid);                                  // 1 to 15

void MBi_ClearSendStatus();
void MB_InitSendGameInfoStatus();
void MB_AddGameInfo(MBGameInfo* game);
void MB_UpdateGameInfoMember(MBGameInfo* game, const MBUserInfo* members, u16 players, u16 changed);
void MBi_MakeGameInfo(MBGameInfo* info, const MBGameRegistry* registry, const MBUserInfo* parent);
void MB_SendGameInfoBeacon(u32 ggid, u16 tgid, u8 attribute);

void MBi_SetScanLockFunc(MBiScanLockCallback lock, MBiScanUnlockCallback unlock);
void MBi_SetBeaconRecvStatusBuffer(MBiBeaconReceiver* receiver);
void MB_InitRecvGameInfoStatus();
MBiReceivedGame* MB_GetGameInfoRecvList(s32 index);         // NULL: not all of it came
BOOL MB_RecvGameInfoBeacon(MBiBeaconCallback callback, u16 linkLevel, WMBssDesc* desc);
void MB_CountGameInfoLifetime(MBiBeaconCallback callback, BOOL foundParent);

void MBi_CheckWmErrcode(u16 api, s32 error);
BOOL MBi_IsStarted();
u8 MBi_GetAttribute();
u16 MBi_GetTgid();
u32 MBi_GetGgid();
s32 MBi_BlockHeaderEnd(s32 size, u16 receivers, void* message);
u16 MBi_calc_cksum(const void* data, s32 size);
// False: there is no such block.
BOOL MBi_get_blockinfo(MBiBlockInfo* to, const MBiBlockTable* table, u32 block, const MBiFileInfo* fileInfo);
s32 MBi_SendMP(const void* data, s32 size, s32 receivers);      // these give a WMErrCode
s32 MBi_SetMPData(WMCallbackFunc callback, const void* data, u16 size, u16 timeout, u16 receivers);
void MBi_SetMaxScanTime(u16 time);
s32 MBi_CommEnd();
s32 MBi_CallReset();
void MBi_CallReset_0(MBiTask* task);
s32 MBi_StartParentCore(u32 channel);
s32 MBi_StartCommon();
BOOL MBi_IsCommSizeValid(u16 parentPacketSize, u16 childPacketSize, u16 maxChildren);
u16 MBi_GetBeaconPeriodDispersion();
void MBi_ChildCallback(void* arg);
void MBi_ChildPortCallback(void* arg);
void MBi_ParentCallback(void* arg);
void MBi_OnInitializeDone();
BOOL MBi_IsSendEnabled();
BOOL MBi_SetNextScanChannel(WMScanParam* param);            // false: there is none

BOOL MBi_ReadFromCache(MBiCache* cache, u32 offset, void* to, u32 size);
void MBi_AttachCacheBuffer(MBiCache* cache, u32 offset, u32 size, void* data, u32 state);
void MBi_InitCache(MBiCache* cache);

void MBi_InitTaskThread(void* work, u32 size);
void MBi_TaskThread(void* arg);
BOOL MBi_IsTaskAvailable();
void MBi_InitTaskInfo(MBiTask* task);
BOOL MBi_IsTaskBusy(volatile MBiTask* task);
void MBi_SetTask(MBiTask* task, MBiTaskFunction function, MBiTaskFunction callback, u32 priority);
void MBi_EndTaskThread(MBiTaskFunction callback);

// These give where the message ends, NULL when it has no data.
void* MBi_MakeParentSendBuffer(const MBiParentMessage* message, u8* to);
const u8* MBi_SetRecvBufferFromParent(MBiParentMessage* message, const u8* from);
u8* MBi_MakeChildSendBuffer(const MBiChildMessage* message, u8* to);
const void* MBi_SetRecvBufferFromChild(const u8* from, MBiChildMessage* message, u16 child);

void MBi_SetChildMPMaxSize(u16 size);
void MBi_SetParentPieceBuffer(MBiPieceBuffer* buffer);
void MBi_ClearParentPieceBuffer(u16 child);
const MBiRequest* MBi_ReceiveRequestDataPiece(const MBiChildMessage* message, u16 child);       // NULL: not all of it came
u8 MBi_SendRequestDataPiece(u8* to, const MBiRequest* request);

void MBi_WMSetBuffer(MBFiWm* wm);
void MBi_WMSetCallback(MBiEventCallback callback);
void MBi_WMClearCallback();
void MBi_WMStartConnect(WMBssDesc* parent);
void MBi_ChildStartMP(void* sendBuffer, void* receiveBuffer);
s32 MBi_MPSendToParent(u32 size, u16 to, const void* data);
void MBi_WMDisconnect();
void MBi_WMReset();
}

// The MBErrCode for a WMErrCode that a function gave.
inline u16 MBi_GetErrorOfCode(u16 errcode)
{
    switch (errcode) {
    case WM_ERRCODE_FAILED:
    case WM_ERRCODE_WM_DISABLE:
    case WM_ERRCODE_NO_KEYSET:
    case WM_ERRCODE_INVALID_PARAM:
    case WM_ERRCODE_FIFO_ERROR:
    case WM_ERRCODE_TIMEOUT:
        return MB_ERRCODE_FATAL;
    default:
        return MB_ERRCODE_WM_FAILURE;
    }
}

// And for the WMApiID of what failed later on.
inline u16 MBi_GetErrorOfApi(u16 apiid)
{
    switch (apiid) {
    case WM_APIID_INITIALIZE:
    case WM_APIID_SET_PARENT_PARAM:
    case WM_APIID_START_PARENT:
    case WM_APIID_DISCONNECT:
    case WM_APIID_START_MP:
    case WM_APIID_SET_MP_DATA:
    case WM_APIID_START_DCF:
    case WM_APIID_SET_DCF_DATA:
    case WM_APIID_START_KEY_SHARING:
    case WM_APIID_SET_BEACON_IND:
    case WM_APIID_SET_LIFETIME:
        return MB_ERRCODE_FATAL;
    default:
        return MB_ERRCODE_WM_FAILURE;
    }
}

// A child is gone: nothing is left of what it asked for.
inline void MBi_ForgetChild(u16 aid)
{
    u32 i = aid - 1;
    MBi_ParentWork->childVersions[i] = 0;
    MI_CpuClear8(&MBi_ParentWork->childGgids[i], sizeof(u32));
    MI_CpuClear8(&MBi_ParentWork->childUsers[i], sizeof(MBUserInfo));
    MBi_ClearParentPieceBuffer(aid);
    MBi_ParentWork->childResponses[i] = 0;

    if (MBi_ParentWork->childGames[i] != MB_NO_GAME) {
        MBiGame* game = &MBi_ParentWork->games[MBi_ParentWork->childGames[i]];
        game->players &= ~(1 << aid);
        game->changedPlayers |= 1 << aid;
        MBi_ParentWork->childGames[i] = MB_NO_GAME;
        game->receivers &= ~(1 << aid);
    }
    if (MBi_ParentWork->players & 1 << aid) {
        MBi_ParentWork->playerCount--;
        MBi_ParentWork->players &= ~(1 << aid);
    }
}

