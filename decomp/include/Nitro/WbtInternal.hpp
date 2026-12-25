#pragma once

// What the units of the WBT library share. Each side has one command at a time; its request goes out again and again until all
// consoles that it is for have answered. The answers to the others' requests go first.
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Wbt.hpp"

#define WBT_AID_NONE -1
#define WBT_FIRST_BLOCK_ID 1000             // smaller ones are places in the list of blocks, for their infos
#define WBT_NO_PACKET -1
#define WBT_TO_PARENT 1                     // these are bits by the consoles' numbers
#define WBT_TO_CHILDREN 0xFFFE
#define WBT_TO_ALL 0xFFFF

// The first byte of what is sent. An answer's is also the WBTCommand's event.
enum WBTPacketType {
    WBT_PACKET_WAIT = 1,                    // nothing to say
    WBT_PACKET_SYNC = 2,
    WBT_PACKET_SYNC_ANSWER = 3,
    WBT_PACKET_BLOCK = 4,
    WBT_PACKET_BLOCK_ANSWER = 5,
    WBT_PACKET_BLOCK_INFO = 6,
    WBT_PACKET_BLOCK_INFO_ANSWER = 7,
    WBT_PACKET_BLOCK_DONE = 8,              // the console has all of it
    WBT_PACKET_BLOCK_DONE_ANSWER = 9,
    WBT_PACKET_USER_DATA = 10,
    WBT_PACKET_USER_DATA_ANSWER = 11
};

enum WBTError {                             // with WBT_EVENT_ERROR
    WBT_ERROR_TYPE = 3,
    WBT_ERROR_STEP = 4,
    WBT_ERROR_SIZE = 5,                     // it ends too early
    WBT_ERROR_PACKET_NUMBER = 6
};

enum WBTMessageState {
    WBT_MESSAGE_DONE = 1,
    WBT_MESSAGE_WAITS = 2                   // for an answer
};

struct WBTMessage {                         // the last one of a console
    u8 state;                               // WBTMessageState
    u8 type;                                // WBTPacketType
    u8 counter;
    u8 lastCounter;                         // of the one that the system callback was told of
    s16 ownPacketSize;
    s16 peerPacketSize;
    u16 targets;
    s16 blockCount;
    u8 unkC;
    u8 userDataSize;
    u32 blockId;
    s32 packet;
    u32 unk18[2];
    const void* data;
};
CHECK_SIZEOF(WBTMessage, 0x24);

struct WBTReceive {                         // a block that comes in packets
    s32 size;
    s32 packetCount;
    s32 asked;
    s32 last;
    s32 receivedCount;
    u32* bitmap;                            // of the packets that came
    void* to;
};
CHECK_SIZEOF(WBTReceive, 0x1C);

struct WBTConsole {
    WBTMessage message;
    WBTReceive receive;
    u32 infoBitmap[10];                     // for a WBTBlockInfo
};
CHECK_SIZEOF(WBTConsole, 0x68);

struct WBTWork {
    WBTCommand current;
    WBTCommand next;
    WBTCommand system;                      // for the system callback
    WBTConsole consoles[WBT_AID_COUNT];
};
CHECK_SIZEOF(WBTWork, 0x854);

extern "C" {
// These give the size of what they write for the other side, 0: nothing to send.
s32 WBTi_next_user_request(WBTWork* work, u8* to);
s32 WBTi_current_user_request(WBTWork* work, u8* to);
s32 WBTi_token_check_req_get_blockinfo2(WBTWork* work, s32 aid, u8* to);
s32 WBTi_token_check_req_get_blockinfo(WBTWork* work, s32 aid, u8* to);
s32 WBTi_token_check_req_get_block(WBTWork* work, s32 aid, u8* to);
s32 WBTi_token_check_req_user_data(WBTWork* work, s32 aid, u8* to);
s32 WBTi_token_check_req_get_block_done(WBTWork* work, s32 aid, u8* to);
s32 WBTi_token_check_req_sync(WBTWork* work, s32 aid, u8* to);

s32 WBTi_get_token_from_recv_buffer(WBTWork* work, s32 aid, const u8* data, s32 size);      // how much of it was read
void WBTi_OnAnswer(WBTWork* work, s32 event, s32 aid);
void WBTi_CallSystemCallback(WBTWork* work, s32 event, s32 aid, u16 error);

BOOL WBTi_StorePacket(WBTReceive* receive, s32 packet, const void* data);                   // false: there is no such packet
s32 WBTi_GetMissingPacket(WBTReceive* receive);                                             // WBT_NO_PACKET: all came
void WBTi_MarkPacket(WBTReceive* receive, s32 packet);
BOOL WBTi_HasPacket(const WBTReceive* receive, s32 packet);
void WBTi_BeginReceive(WBTReceive* receive, s32 size, u32* bitmap, void* to);
const void* WBTi_GetPacketData(u32 blockId, s32 packet);                                    // NULL: there is no such block
s32 WBTi_ChoosePacket(u32 blockId, s32 asked);

s32 WBTi_MakeResUserDataCommand(u8* to, u16 targets, u8 counter);
s32 WBTi_MakeReqUserDataCommand(u8* to, u16 targets, u8 counter, const void* data, u8 size);
s32 WBTi_MakeResBlockDoneCommand(u8* to, u16 targets, u8 counter, u32 blockId);
s32 WBTi_MakeReqBlockDoneCommand(u8* to, u16 targets, u8 counter, u32 blockId);
s32 WBTi_MakeResBlockInfoCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet, const void* data, s32 size);
s32 WBTi_MakeReqBlockInfoCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet);
s32 WBTi_MakeResBlockCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet, const void* data, s32 size);
s32 WBTi_MakeReqBlockCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet);
s32 WBTi_MakeResSyncCommand(u8* to, u16 targets, u8 counter, s16 blockCount, s16 ownPacketSize, s16 peerPacketSize);
s32 WBTi_MakeReqSyncCommand(u8* to, u16 targets, u8 counter, s16 ownPacketSize, s16 peerPacketSize);
s32 WBTi_MakeReqWaitCommand(u8* to, u16 targets, u8 counter);

s32 WBTi_MakeChildPacket(u8* to);
s32 WBTi_ReadParentPacket(const u8* data, s32 size);
void WBTi_ReadChildPacket(s32 aid, const u8* data, s32 size);
s32 WBTi_MakeParentPacket(u8* to);

s32 WBT_NumOfRegisteredBlock();
s32 WBT_CalcPacketbitmapSize(s32 size);     // bytes
s32 WBT_GetOwnAid();
WBTBlock* WBTi_get_block_info_list(u32 id);
void WBTi_set_block_info_list_header(WBTBlock* block);
WBTBlock* WBTi_get_block_info_list_header();
BOOL WBTi_SetUserCommand(const WBTCommand* command);
WBTCommand* WBTi_GetUserCommand();
WBTWork* WBTi_GetCommandParameter();
void WBTi_set_my_data_packet_size(s16 size);
void WBTi_set_peer_data_packet_size(s16 size);
s16 WBTi_get_my_data_packet_size();
s16 WBTi_get_peer_data_packet_size();
void WBTi_reset_my_user_command_counter();
void WBTi_increment_my_user_command_counter();
u8 WBTi_get_my_user_command_counter();
}
