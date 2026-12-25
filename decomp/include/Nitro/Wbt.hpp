#pragma once

// Blocks of data between a parent and its children over local wireless. The parent registers blocks, the children ask for
// them by number; their commands and small messages go in the same packets.
#include "Types.hpp"

#define WBT_AID_COUNT 16
#define WBT_USER_INFO_SIZE 32
#define WBT_USER_DATA_SIZE 9            // at most, in one message
#define WBT_PACKET_HEADER_SIZE 14

struct WBTBlockInfo {
    u32 id;
    u32 size;
    u8 userInfo[WBT_USER_INFO_SIZE];
};
CHECK_SIZEOF(WBTBlockInfo, 0x28);

struct WBTBlock {                       // a registered one
    WBTBlockInfo info;
    WBTBlock* next;
    const void* data;
    u16 permission;                     // nothing reads it
    u16 isAskedFor;                     // there is no data: WBT_EVENT_REQUEST_DATA asks for each piece
};
CHECK_SIZEOF(WBTBlock, 0x34);

// Where the data of each console goes, by its number.
struct WBTBuffers {
    void* of[WBT_AID_COUNT];
};
struct WBTInfoBuffers {
    WBTBlockInfo* of[WBT_AID_COUNT];
};
struct WBTPacketBitmaps {               // the packets that came
    u32* of[WBT_AID_COUNT];
};

enum WBTCommandType {
    WBT_COMMAND_NONE = 0,
    WBT_COMMAND_SYNC = 2,
    WBT_COMMAND_GET_BLOCK = 4,
    WBT_COMMAND_GET_BLOCK_INFO = 6,
    WBT_COMMAND_USER_DATA = 10,
    WBT_COMMAND_SYSTEM = 12             // for the system callback: something came, see WBTEvent
};
enum WBTEvent {
    WBT_EVENT_USER_DATA = 10,
    WBT_EVENT_REQUEST_DATA = 13,
    WBT_EVENT_ERROR = 15,
    WBT_EVENT_CANCELED = 16
};

struct WBTSync {
    s16 blockCount;
    s16 peerPacketSize;                 // without the header
    s16 ownPacketSize;
};
struct WBTDataRequest {                 // the callback fills in the data, NULL: not yet
    u32 blockId;
    s32 packet;
    const void* data;
    s16 packetSize;
};
struct WBTGetBlock {                    // or its WBTBlockInfo
    u32 id;
    s32 size;
    WBTBuffers to;
    WBTPacketBitmaps bitmaps;           // not for an info
};
struct WBTUserData {
    u8 bytes[WBT_USER_DATA_SIZE];
    u8 size;
};

// What the callbacks get.
struct WBTCommand {
    s32 type;                           // WBTCommandType
    s32 event;                          // WBTEvent
    u16 targets;                        // the consoles that haven't answered yet
    u16 peers;                          // who answered or asked
    u8 counter;                         // of the commands, never 0
    u8 answeredCounter;
    u16 error;
    void (*callback)(void* command);
    union {
        WBTSync sync;
        WBTDataRequest request;
        WBTGetBlock block;
        WBTUserData user;
        u8 userData[WBT_USER_DATA_SIZE];
    } data;
};
CHECK_SIZEOF(WBTCommand, 0x9C);

typedef void (*WBTCallback)(void* command);

extern "C" {
void WBT_InitParent(s32 parentPacketSize, s32 childPacketSize, WBTCallback callback);
void WBT_InitChild(WBTCallback callback);
void WBT_End();
BOOL WBT_SetPacketSize(s32 parentPacketSize, s32 childPacketSize);      // false while blocks are on their way
BOOL WBT_RegisterBlock(WBTBlock* block, u32 id, const void* userInfo, const void* data, u32 size, u16 permission);
WBTBlock* WBT_UnregisterBlock(u32 id);

// These only begin, one after the other; false: another one waits already.
BOOL WBT_RequestSync(u16 targets, WBTCallback callback);
BOOL WBT_GetBlockInfo(u16 targets, u32 index, const WBTInfoBuffers* to, WBTCallback callback);
BOOL WBT_GetBlock(u16 targets, u32 id, const WBTBuffers* to, u32 size, const WBTPacketBitmaps* bitmaps, WBTCallback callback);
BOOL WBT_PutUserData(u16 targets, const void* data, s32 size, WBTCallback callback);
BOOL WBT_CancelCurrentCommand(u16 targets);

s32 WBT_AidbitmapToAid(u16 bitmap);     // the lowest
void WBT_SetOwnAid(s32 aid);

// For what comes and goes through WM's port: the size of what is to be sent.
u16 WBT_MpParentSendHook(void* to, u16 size);
s32 WBT_MpChildSendHook(void* to, u16 size);
void WBT_MpParentRecvHook(const void* data, u16 size, u16 aid);
void WBT_MpChildRecvHook(const void* data, u16 size);
}
