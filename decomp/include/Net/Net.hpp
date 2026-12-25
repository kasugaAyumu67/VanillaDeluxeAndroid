#pragma once

#include "Math/Random.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Pad.hpp"

class Heap;

// The connection between the consoles of a multiplayer game: every frame each console sends a packet to all others, and
// all of them go on with the same data. A console is known by its number, "aid": 0 is the parent.
namespace Net {

#define NET_CONSOLE_COUNT 4
#define NET_PACKET_DATA_SIZE 54
#define NET_NO_PARENT 4                 // to connectToParent: the first there is

// The numbers of the game in each region: consoles of different regions don't find each other.
#define NET_GGID_JP 0x42
#define NET_GGID_US 0x400150
#define NET_GGID_EU 0x800055

enum ConnectionState {
    NET_STOPPED,
    NET_PARENT_MULTIBOOT,
    NET_FAKE_CHILD_SCAN,
    NET_PARENT_BROADCAST,
    NET_CHILD_SCAN,
    NET_SYNCHRONIZING,
    NET_SYNC_TRANSFER,
    NET_FAST_TRANSFER,
    NET_UNUSED,
    NET_ERROR
};

enum SessionState {                 // the steps of each connection state
    SESSION_WAITING,
    SESSION_SYNCHRONIZE,
    SESSION_COMPLETE,
    SESSION_INVALID
};

enum ConsoleState {                 // bits
    CONSOLE_RECEIVED = 1,           // its last packet came
    CONSOLE_PAIRED = 2,             // takes part in the game
    CONSOLE_CONNECTED = 4           // was there: it mustn't leave
};

enum ModuleState {                  // bits
    MODULE_INITIALIZED = 2,
    MODULE_HANDLERS_SET = 4,
    MODULE_READY = 6
};

enum ErrorState {                   // bits
    ERROR_NO_PARENT = 1,
    ERROR_PARENT_SILENT = 2,
    ERROR_CONNECTION_FAILED = 4,
    ERROR_CONSOLE_LEFT = 8,
    ERROR_PARENT_LOST = 0x10,
    ERROR_CHILD_LOST = 0x20,
    ERROR_OUT_OF_SYNC = 0x80,
    ERROR_CONSOLE_0_LOST = 0x100,   // and the next three for the others
    ERROR_MULTIBOOT = 0x1000,
    ERROR_WIRELESS = 0x2000,
    ERROR_CONNECTION_LOST = 0x4000,
    ERROR_TIMEOUT = 0x8000
};

enum PacketAction {
    ACTION_NONE,
    ACTION_PAIR,                    // the data is a ConsoleInfo
    ACTION_SYNCHRONIZE,
    ACTION_TRANSFER,                // all with a 3 at the end have the game's data
    ACTION_FAST_ORDERED = 0x13,     // and ask for a transfer type
    ACTION_FAST_UNORDERED = 0x23,
    ACTION_TRANSFER_DONE = 0x33,
    ACTION_TYPE_MASK = 0xF
};

enum ProgramTransferFlags {         // what transferPacket saw, bits
    TRANSFER_PARENT_SYNCHRONIZING = 1,
    TRANSFER_FAST_ORDERED = 2,
    TRANSFER_FAST_UNORDERED = 4,
    TRANSFER_ALL_DONE = 8,
    TRANSFER_MULTIBOOT_STARVING = 0x10
};

enum PacketTransferType {
    TRANSFER_TYPE_SYNC,
    TRANSFER_TYPE_FAST_ORDERED,
    TRANSFER_TYPE_FAST_UNORDERED
};

enum PacketFastTransfer {           // what this console asks the others for
    FAST_TRANSFER_DONE,
    FAST_TRANSFER_ORDERED,
    FAST_TRANSFER_UNORDERED
};

enum PacketTransferIntegrity {
    INTEGRITY_NONE,
    INTEGRITY_STREAM,               // packets come from everyone
    INTEGRITY_ORDER                 // and all are from the same frame
};

enum RandomShareStep { SHARE_DONE, SHARE_SEND, SHARE_AWAIT };

// Who sits at a console.
struct ConsoleInfo {
    MBUserInfo user;
    u8 macAddress[6];
    u8 multiBootChild;
    u8 valid;
};
CHECK_SIZEOF(ConsoleInfo, 0x1E);

struct Packet {
    u16 tick;                       // the frame it is from
    u16 keys;
    u8 action;                      // PacketAction
    u8 padTouch;
    u8 padX;
    u8 padY;
    u8 data[NET_PACKET_DATA_SIZE];
};
CHECK_SIZEOF(Packet, 0x3E);

// Where things are in a packet's data.
enum PacketOffset {
    PACKET_FREE_BYTES = 0,          // 32 bytes for PacketByte and PacketInt; the unused ones carry the PacketBuffers
    PACKET_FREE_BYTES_BITMAP = 0x20,
    PACKET_RANDOM_SEED = 0x24,
    PACKET_RANDOM_SHARING = 0x28,
    PACKET_MARKER = 0x29,
    PACKET_UNUSED_2A = 0x2A
};

#define NET_FREE_BYTE_COUNT 32

struct MultiBootUserParam {         // from the parent to the console it sends the program to
    u8 language;
    u8 character;
};

typedef void (*OnPacketPolling)();
typedef void (*OnConnectionError)();
typedef void (*OnRenderSignalStrength)(u32 charName, u32 paletteSlot);
typedef void (*OnPacketTransferComplete)(u16 aid, void* arg);
typedef void (*TaskFunction)(void* arg);

#define NET_TASK_COUNT 4
#define NET_TASK_ALL (-1)
#define NET_TASK_INVALID (-1)

// Work for the task manager's thread, such as reading files while the packets go on.
struct Task {
    enum State { INVALID, SCHEDULED, CONSUMED };

    OSTick start;                   // 0: hasn't begun
    TaskFunction callback;
    void* callbackArg;
    s32 timeout;                    // seconds
    s32 state;                      // State

    Task() : callback(NULL), state(INVALID) {}
    BOOL expired() const;
    bool isFree() const { return callback == NULL && state == INVALID; }
};
CHECK_SIZEOF(Task, 0x18);

class TaskManager {
public:
    Task tasks[NET_TASK_COUNT];
    s32 scheduledTaskID;            // the next to fill
    s32 consumedTaskID;             // the next to run

    TaskManager();
    s32 scheduleTask(TaskFunction function, void* arg, u32 timeout);       // its number
    void execute();
    void clearTask(u32 taskID);
    BOOL validateTask(u32 taskID);      // true: it's over or there is none
    BOOL validateAllTasks();
};
CHECK_SIZEOF(TaskManager, 0x68);

// One of the packet's bytes, for every console.
class PacketByte {
public:
    u32 byteOffset;

    PacketByte();
    virtual ~PacketByte();
    u8 read(s32 aid);
    void write(u8 value);
};
CHECK_SIZEOF(PacketByte, 8);

class PacketInt {
public:
    u32 byteOffset;

    PacketInt();
    virtual ~PacketInt();
    u32 read(s32 aid);
    void write(u32 value);
};
CHECK_SIZEOF(PacketInt, 8);

// Data that takes several frames to send. There can be three at a time.
class PacketBuffer {
public:
    u8* buffers[NET_CONSOLE_COUNT];     // what came from each console
    u8 sequencerID;
    u8 bufferSize;
    bool configured;

    PacketBuffer();
    virtual ~PacketBuffer();
    void create(u8 size, OnPacketTransferComplete complete, void* arg);
    bool send(const u8* data);
};
CHECK_SIZEOF(PacketBuffer, 0x18);

// The receiving side: a sequence is the sequencer's number, the length and the data, a byte at a time.
struct PacketSequencer {
    enum Step { SEQUENCER_ID, BUFFER_LENGTH, BUFFER_DATA };

    OnPacketTransferComplete completeCallback;
    void* completeArgument;
    u8* buffers[NET_CONSOLE_COUNT];
    u8 bufferSize;
};
CHECK_SIZEOF(PacketSequencer, 0x1C);

#define NET_SEQUENCER_COUNT 4           // 0 isn't used: it means that nothing is sent

#define NET_SEQUENCE_QUEUE_SIZE 4

// The sending side: buffers that wait for their turn.
class PacketSequenceBuilder {
public:
    struct Packet {
        const u8* data;
        u8 size;                    // what is left
        u8 sequencerID;             // 0: free
    };

    Packet queue[NET_SEQUENCE_QUEUE_SIZE];
    u8 writePacketID;
    u8 buildPacketID;
    u8 sequenceStep;                // PacketSequencer::Step

    PacketSequenceBuilder();
    virtual ~PacketSequenceBuilder();
    void clear();
    bool pushPacket(u32 sequencerID, u8 size, const u8* data);
    u8 nextByte();

    bool isFree(u8 id) const { return queue[id].sequencerID == 0; }
};
CHECK_SIZEOF(PacketSequenceBuilder, 0x28);

extern u8 multiBootParentBssid[6];
extern const void* const signalStrengthGraphics[4][2];
extern MBGameRegistry gameInfoJP;
extern MBGameRegistry gameInfoEU;
extern MBGameRegistry gameInfoUS;

extern u8 currentLanguage;
extern bool taskManagerActive;
extern u8 localAid;
extern bool packetOrderStability;
extern u8 packetTransType;          // PacketTransferType
extern u8 connectionState;          // ConnectionState
extern u8 packetTransIntegrity;     // PacketTransferIntegrity
extern u8 connectedConsoleCount;
extern bool taskManagerBusy;
extern u8 expectedConsoleCount;     // how many got the program
extern bool multiBootSession;
extern u8 sessionState;             // SessionState
extern u8 moduleState;              // ModuleState
extern u8 maxSessionChildren;
extern u8 unused820;
extern u8 unused824;
extern u8 unused828;
extern u8 maxConsoleCount;
extern u8 packetFastTrans;          // PacketFastTransfer
extern u8 unused834;
extern u8 unused838;
extern u16 errorState;              // ErrorState
extern u16 packetTick;
extern u16 timeoutTimer;            // frames
extern u16 unused848;
extern MultiBootUserParam multiBootDownloadParam;
extern ConsoleInfo* consoleGameInfos;       // of every console
extern u8* consoleStates;           // ConsoleState, of every console
extern u32 ggid;
extern u32 randomBranchAddress;     // who asked for the last random number: to find what gets out of sync
extern OnPacketPolling onPacketPolling;             // while a packet is waited for
extern OnConnectionError onConnectionError;
extern OnRenderSignalStrength onRenderSignalStrength;
extern Heap* taskManagerHeap;
extern u8* taskManagerStack;
extern s32 syncCount;
extern OSMessage taskManagerMsgPool[5];
extern OSMutex taskManagerMutex;
extern OSMessageQueue taskManagerMsgQueue;
extern Packet sendPacket;
extern TaskManager taskManager;
extern OSThread taskManagerThread;
extern u8 randomCallCount;
extern u8 marker;
extern u8 randomShareStep;          // RandomShareStep
extern u8 packetSequencerSteps[NET_CONSOLE_COUNT];          // PacketSequencer::Step
extern u8 packetSequencerIDs[NET_CONSOLE_COUNT];
extern u8 packetSequencerBufCursors[NET_CONSOLE_COUNT];
extern u8 packetSequencerBufLengths[NET_CONSOLE_COUNT];
extern u32 packetFreeBytesSendBitmap;
extern u32 packetFreeBytesRecvBitmap[NET_CONSOLE_COUNT];
extern u8 packetFreeBytes[NET_FREE_BYTE_COUNT];
extern Random random;               // the same on all consoles
extern PacketSequenceBuilder packetSequenceBuilder;
extern PacketSequencer packetSequencers[NET_SEQUENCER_COUNT];
extern u16 packetSequencerBitmap;

inline bool isActive()
{
    return connectionState != NET_STOPPED && connectionState != NET_ERROR;
}

inline bool isConnected()
{
    return isActive() && connectionState != NET_UNUSED;
}

// Packets come from everyone and in order: the game can rely on them.
inline bool isTransferStable()
{
    return packetTransIntegrity == INTEGRITY_ORDER;
}

// The connection is over, whether errorState says so already or not.
inline bool isWirelessBroken()
{
    return (packetTransType != TRANSFER_TYPE_SYNC && Wifi::hasErrorOccurred()) || (errorState & ERROR_WIRELESS) != 0;
}

inline bool isReady()
{
    return moduleState == MODULE_READY;
}

inline void signalTimeout()
{
    errorState |= ERROR_TIMEOUT;
}

inline ConsoleInfo* getConsoleGameInfo(s32 aid)
{
    ConsoleInfo* info = &consoleGameInfos[aid];
    return info->valid ? info : NULL;
}

void initialize(s8 maxConsoles);
void setHandlers(OnPacketPolling packetPolling, OnConnectionError connectionError, OnRenderSignalStrength renderSignalStrength);
void setDefaultHandlers();
void onPacketPollingDefault();
void onRenderSignalStrengthDefault(u32 charName, u32 paletteSlot);
void updatePacket();                // before a frame's end
void update();                      // after it
bool assert(int condition);

BOOL initializeWireless();
BOOL shutdownWireless();
BOOL startParentBroadcast();
BOOL startChildScan();
BOOL startMultiBootParent(u8 character);
BOOL startMultiBootParent(MBGameRegistry* gameInfo);
BOOL startFakeChild();
void startMultiBootTransfer();
BOOL connectToParent(u32 parentIndex);
void acceptChildren();
void stopConnection();
MBUserInfo* getParentGameInfo(u32 parentIndex);         // who has it, NULL: none
u8* getParentBssid(u32 parentIndex);
bool hasMultiBootChildren();
u32 getMultiBootGgid();
bool checkMultiBootGgid();
u32 getLocalizedGgid();
MBGameRegistry* getLocalizedGameInfo();

Packet* getPacket(s32 aid);         // the last from a console, NULL: none
PacketAction getPacketAction(s32 aid);
u16 getPacketTick(s32 aid);
u8 getPacketByte(s32 aid, u32 offset);
void setPacketByte(u32 offset, u8 data);
u16 getConsoleKeys(s32 aid);
TPData getConsoleTouchPad(s32 aid);
void clearUnused2A();

// A marker is a bit each console sets when it gets somewhere; checkMarker tells whether all have.
void setMarker(u32 index);
void clearMarker(u32 index);
bool checkMarker(u32 index);

u32 getRandom();
u32 getRandom12();                  // 0 to 4095
inline u32 getRandomBelow(u32 count) { return (getRandom() & 0x7FFF) * count >> 15; }
void syncRandomFast();              // from the frame's number
bool syncRandomFull();              // from the parent's: call it until it's true

s32 scheduleTask(TaskFunction function, void* arg, u32 timeout, PacketFastTransfer fastTransfer);     // without a connection: at once
BOOL isTaskDone(s32 taskID);
void setTaskFastTransfer();
void revertFastTransfer(PacketFastTransfer type);

void uploadSignalStrengthIcon(void* charPtr, const void* iconTop, const void* iconBottom, u32 charName, u8 subScreen);
void uploadSignalStrengthPalette(u32 charName, u32 paletteSlot, u8 subScreen);
void renderSignalStrengthIcon(u32 charName, u32 paletteSlot, u8 subScreen);

// What the rest of the game doesn't use.
namespace Core {

void setConnectionState(ConnectionState state);
void parentMultiBootState();        // a frame in each connection state
void fakeChildState();
void parentBroadcastState();
void childScanState();
void fastTransferState();
void unusedState();

void resetSessionInfo(BOOL populateParentInfo);
void resetConnection();
void readUserInfo(MBUserInfo* info);
WMBssDesc* getParentBssDesc(u32 parentIndex);
BOOL startParentBroadcast();
BOOL startChildScan();
void multiBootPairChildren();
void pairConsoles();
s32 updateConnectedConsoles();
PacketAction getFastTransferAction(PacketAction action);
void beginSynchronization();
void beginSyncTransfer();
void stabilizeTransfer();
u32 transferPacket(PacketAction action);        // ProgramTransferFlags
void selectSyncTransfer();
void selectFastTransfer(PacketTransferType type);
void setFastTransfer(PacketFastTransfer type);
void revertTaskFastTransfer();

void startTaskManager();
void stopTaskManager();
void taskManagerProc(void* arg);

void initPacket();
void clearPacket();
void processSendPacket();
void processRecvPacket();

s32 allocPacketBytes(u32 mask);     // bit 0 is the first byte; returns its offset
void freePacketBytes(u32 offset, u32 mask);
void writePacketByte(u32 offset, u8 value);
void writePacketInt(u32 offset, u32 value);
u8 readPacketByte(s32 aid, u32 offset);
u32 readPacketInt(s32 aid, u32 offset);
bool checkAllPacketBits(u32 offset, u8 mask);

s32 createPacketSequencer(u8** consoleBuffers, u8 bufferSize, OnPacketTransferComplete complete, void* arg);
void deletePacketSequencer(u32 id);
bool writePacketSequencer(u32 id, u8 size, const u8* data);
void advancePacketSequencer(u16 aid, u8 data);

void setMarker(u32 index);
void clearMarker(u32 index);
bool checkMarker(u32 index);
bool shareRandomSeed();

}

// Notes who takes part in a game that began with download play, and returns how many do.
inline s32 Core::updateConnectedConsoles()
{
    s32 count = 0;
    u32 connected = Wifi::getConnectedBitmap();
    for (s32 aid = 0; aid < maxConsoleCount; aid++) {
        if (connected & 1 << aid) {
            consoleStates[aid] |= CONSOLE_CONNECTED;
            count++;
        } else if (consoleStates[aid] & CONSOLE_CONNECTED) {
            errorState = ERROR_CONSOLE_LEFT;
        }
    }
    return count;
}

// What to ask the others for, or action if this console has no wish.
inline PacketAction Core::getFastTransferAction(PacketAction action)
{
    switch (packetFastTrans) {
    case FAST_TRANSFER_ORDERED:
        return ACTION_FAST_ORDERED;
    case FAST_TRANSFER_UNORDERED:
        return ACTION_FAST_UNORDERED;
    default:
        return action;
    }
}

inline u8 PacketByte::read(s32 aid)
{
    return Core::readPacketByte(aid, byteOffset);
}

inline void PacketByte::write(u8 value)
{
    Core::writePacketByte(byteOffset, value);
}

inline u32 PacketInt::read(s32 aid)
{
    return Core::readPacketInt(aid, byteOffset);
}

inline void PacketInt::write(u32 value)
{
    Core::writePacketInt(byteOffset, value);
}

}
