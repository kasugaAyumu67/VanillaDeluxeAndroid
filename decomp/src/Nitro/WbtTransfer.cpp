// WBT's requests and answers.
#include "Nitro/WbtInternal.hpp"

#define TRIES_MAX 3

extern "C" {
// WBTi_ChoosePacket's.
s32 WBTi_LastPacket = WBT_NO_PACKET;
u32 WBTi_LastBlockId = 0xFFFFFFFF;
s32 WBTi_PacketBeforeLast = WBT_NO_PACKET;
}

// The next command, if there is one and the last one is done.
s32 WBTi_next_user_request(WBTWork* work, u8* to)
{
    s32 size = 0;
    WBTCommand* current = &work->current;
    WBTCommand* next = &work->next;
    if (current->type != WBT_COMMAND_NONE)
        return 0;
    if (next->type == WBT_COMMAND_NONE)
        return 0;
    WBTi_increment_my_user_command_counter();
    u8 counter = WBTi_get_my_user_command_counter();
    switch (next->type) {
    case WBT_COMMAND_SYNC: {
        MIi_CpuCopy32(next, current, sizeof(*current));
        current->counter = counter;
        s16 ownPacketSize = WBTi_get_my_data_packet_size();
        size = WBTi_MakeReqSyncCommand(to, current->targets, current->counter, ownPacketSize,
                                       WBTi_get_peer_data_packet_size());
        break;
    }
    case WBT_COMMAND_GET_BLOCK_INFO:
        MIi_CpuCopy32(next, current, sizeof(*current));
        current->counter = counter;
        for (s32 aid = 0; aid < WBT_AID_COUNT; aid++) {
            if (current->targets >> aid & 1)
                WBTi_BeginReceive(&work->consoles[aid].receive, current->data.block.size, work->consoles[aid].infoBitmap,
                                  current->data.block.to.of[aid]);
        }
        size = WBTi_MakeReqBlockInfoCommand(to, current->targets, current->counter, current->data.block.id, 0);
        break;
    case WBT_COMMAND_GET_BLOCK:
        MIi_CpuCopy32(next, current, sizeof(*current));
        current->counter = counter;
        for (s32 aid = 0; aid < WBT_AID_COUNT; aid++) {
            if (current->targets >> aid & 1)
                WBTi_BeginReceive(&work->consoles[aid].receive, current->data.block.size, current->data.block.bitmaps.of[aid],
                                  current->data.block.to.of[aid]);
        }
        size = WBTi_MakeReqBlockCommand(to, current->targets, current->counter, current->data.block.id, 0);
        break;
    case WBT_COMMAND_USER_DATA:
        MIi_CpuCopy32(next, current, sizeof(*current));
        current->counter = counter;
        size = WBTi_MakeReqUserDataCommand(to, current->targets, current->counter, &current->data.user,
                                           current->data.user.size);
        break;
    }
    next->type = WBT_COMMAND_NONE;
    return size;
}

// The command that isn't done yet, once more.
s32 WBTi_current_user_request(WBTWork* work, u8* to)
{
    s32 size = 0;
    WBTCommand* current = &work->current;
    switch (current->type) {
    case WBT_COMMAND_SYNC: {
        s16 ownPacketSize = WBTi_get_my_data_packet_size();
        size = WBTi_MakeReqSyncCommand(to, current->targets, current->counter, ownPacketSize,
                                       WBTi_get_peer_data_packet_size());
        break;
    }
    case WBT_COMMAND_GET_BLOCK:
    case WBT_COMMAND_GET_BLOCK_INFO:
        for (s32 aid = 0; aid < WBT_AID_COUNT; aid++) {
            u16 console = 1 << aid;
            if (!(current->targets & console))
                continue;
            s32 packet = WBTi_GetMissingPacket(&work->consoles[aid].receive);
            if (packet == WBT_NO_PACKET)
                size = WBTi_MakeReqBlockDoneCommand(to, console, current->counter, current->data.block.id);
            else if (current->type == WBT_COMMAND_GET_BLOCK)
                size = WBTi_MakeReqBlockCommand(to, current->targets, current->counter, current->data.block.id, packet);
            else
                size = WBTi_MakeReqBlockInfoCommand(to, current->targets, current->counter, current->data.block.id, packet);
            if (size != 0)
                return size;
        }
        break;
    case WBT_COMMAND_USER_DATA:
        size = WBTi_MakeReqUserDataCommand(to, current->targets, current->counter, &current->data.user,
                                           current->data.user.size);
        break;
    }
    return size;
}

// When all else is done: also for a block that isn't there, without its data.
s32 WBTi_token_check_req_get_blockinfo2(WBTWork* work, s32 aid, u8* to)
{
    WBTMessage* message = &work->consoles[aid].message;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    u16 targets = WBT_GetOwnAid() == 0 ? WBT_TO_ALL : WBT_TO_PARENT;
    if (message->type != WBT_PACKET_BLOCK_INFO)
        return 0;
    const void* data = WBTi_GetPacketData(message->blockId, message->packet);
    s32 size = WBTi_MakeResBlockInfoCommand(to, targets, message->counter, message->blockId, message->packet, data,
                                            WBTi_get_my_data_packet_size());
    message->state = WBT_MESSAGE_DONE;
    return size;
}

s32 WBTi_token_check_req_get_blockinfo(WBTWork* work, s32 aid, u8* to)
{
    WBTMessage* message = &work->consoles[aid].message;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    u16 targets = WBT_GetOwnAid() == 0 ? WBT_TO_ALL : WBT_TO_PARENT;
    if (message->type != WBT_PACKET_BLOCK_INFO)
        return 0;
    const void* data = WBTi_GetPacketData(message->blockId, message->packet);
    if (data == NULL)
        return 0;
    s32 size = WBTi_MakeResBlockInfoCommand(to, targets, message->counter, message->blockId, message->packet, data,
                                            WBTi_get_my_data_packet_size());
    message->state = WBT_MESSAGE_DONE;
    return size;
}

s32 WBTi_token_check_req_get_block(WBTWork* work, s32 aid, u8* to)
{
    WBTCommand* system = &work->system;
    WBTMessage* message = &work->consoles[aid].message;
    s32 size = 0;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    // All children hear it: another one may miss the same packet.
    u16 targets = WBT_GetOwnAid() == 0 ? WBT_TO_CHILDREN : WBT_TO_PARENT;
    if (message->type != WBT_PACKET_BLOCK)
        return 0;
    WBTBlock* block = WBTi_get_block_info_list(message->blockId);
    if (block != NULL) {
        s32 packet = WBTi_ChoosePacket(message->blockId, message->packet);
        if (packet != WBT_NO_PACKET) {
            if (block->isAskedFor == false) {
                const void* data = WBTi_GetPacketData(message->blockId, packet);
                size = WBTi_MakeResBlockCommand(to, targets, message->counter, message->blockId, packet, data,
                                                WBTi_get_my_data_packet_size());
            } else if (block->isAskedFor == true) {
                WBTDataRequest* request = &system->data.request;
                request->blockId = message->blockId;
                request->packet = packet;
                request->packetSize = WBTi_get_my_data_packet_size();
                request->data = NULL;
                WBTi_CallSystemCallback(work, WBT_EVENT_REQUEST_DATA, aid, 0);
                if (request->data != NULL)
                    size = WBTi_MakeResBlockCommand(to, targets, message->counter, request->blockId, request->packet, request->data,
                                                    request->packetSize);
            }
        }
    }
    message->state = WBT_MESSAGE_DONE;
    return size;
}

s32 WBTi_token_check_req_user_data(WBTWork* work, s32 aid, u8* to)
{
    WBTMessage* message = &work->consoles[aid].message;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    if (message->type != WBT_PACKET_USER_DATA)
        return 0;
    s32 size = WBTi_MakeResUserDataCommand(to, 1 << aid, message->counter);
    message->state = WBT_MESSAGE_DONE;
    return size;
}

s32 WBTi_token_check_req_get_block_done(WBTWork* work, s32 aid, u8* to)
{
    WBTMessage* message = &work->consoles[aid].message;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    if (message->type != WBT_PACKET_BLOCK_DONE)
        return 0;
    s32 size = WBTi_MakeResBlockDoneCommand(to, 1 << aid, message->counter, message->blockId);
    message->state = WBT_MESSAGE_DONE;
    return size;
}

s32 WBTi_token_check_req_sync(WBTWork* work, s32 aid, u8* to)
{
    WBTMessage* message = &work->consoles[aid].message;
    if (message->state != WBT_MESSAGE_WAITS)
        return 0;
    if (message->type != WBT_PACKET_SYNC)
        return 0;
    s32 blockCount = WBT_NumOfRegisteredBlock();
    s16 ownPacketSize = WBTi_get_my_data_packet_size();
    s32 size = WBTi_MakeResSyncCommand(to, 1 << aid, message->counter, blockCount, ownPacketSize,
                                       WBTi_get_peer_data_packet_size());
    message->state = WBT_MESSAGE_DONE;
    return size;
}

enum ReadStep {
    STEP_TYPE = 1,
    STEP_TARGETS,
    STEP_COUNTER,
    STEP_BLOCK_COUNT,
    STEP_PACKET_SIZES,
    STEP_BLOCK_ID = 7,
    STEP_PACKET,
    STEP_USER_DATA,
    STEP_USER_DATA_SIZE
};

static inline BOOL isForThisConsole(u16 targets)
{
    if (WBT_GetOwnAid() == WBT_AID_NONE)
        return false;
    return targets & 1 << WBT_GetOwnAid() ? true : false;
}

// Reads what a console sent.
s32 WBTi_get_token_from_recv_buffer(WBTWork* work, s32 aid, const u8* data, s32 size)
{
    WBTCommand* current = &work->current;
    WBTMessage* message = &work->consoles[aid].message;
    WBTReceive* receive = &work->consoles[aid].receive;
    s32 used = 0;
    s32 step = STEP_TYPE;
    message->state = WBT_MESSAGE_DONE;
    if (size == 0)
        return 0;
    while (used < size) {
        switch (step) {
        case STEP_TYPE:
            MI_CpuCopy8(data, &message->type, sizeof(message->type));
            data += sizeof(message->type);
            used += sizeof(message->type);
            step = STEP_TARGETS;
            break;
        case STEP_TARGETS:
            MI_CpuCopy8(data, &message->targets, sizeof(message->targets));
            data += sizeof(message->targets);
            used += sizeof(message->targets);
            if (!isForThisConsole(message->targets))
                return used;
            step = STEP_COUNTER;
            break;
        case STEP_COUNTER:
            MI_CpuCopy8(data, &message->counter, sizeof(message->counter));
            data += sizeof(message->counter);
            used += sizeof(message->counter);
            switch (message->type) {
            case WBT_PACKET_WAIT:
                return used;
            case WBT_PACKET_SYNC:
                step = STEP_PACKET_SIZES;
                break;
            case WBT_PACKET_SYNC_ANSWER:
                step = STEP_BLOCK_COUNT;
                break;
            case WBT_PACKET_USER_DATA_ANSWER:
                if (current->type == WBT_COMMAND_USER_DATA)
                    WBTi_OnAnswer(work, message->type, aid);
                return used;
            case WBT_PACKET_USER_DATA:
                step = STEP_USER_DATA_SIZE;
                break;
            default:
                step = STEP_BLOCK_ID;
                break;
            }
            break;
        case STEP_USER_DATA_SIZE:
            MI_CpuCopy8(data, &message->userDataSize, sizeof(message->userDataSize));
            data += sizeof(message->userDataSize);
            used += sizeof(message->userDataSize);
            step = STEP_USER_DATA;
            break;
        case STEP_USER_DATA:
            message->data = data;
            WBTi_CallSystemCallback(work, message->type, aid, 0);
            message->state = WBT_MESSAGE_WAITS;
            return used + WBT_USER_DATA_SIZE;
        case STEP_BLOCK_COUNT:
            MI_CpuCopy8(data, &message->blockCount, sizeof(message->blockCount));
            data += sizeof(message->blockCount);
            used += sizeof(message->blockCount);
            if (message->type == WBT_PACKET_SYNC_ANSWER)
                step = STEP_PACKET_SIZES;
            break;
        case STEP_PACKET_SIZES:
            MI_CpuCopy8(data, &message->peerPacketSize, sizeof(message->peerPacketSize));
            data += sizeof(message->peerPacketSize);
            used += sizeof(message->peerPacketSize);
            MI_CpuCopy8(data, &message->ownPacketSize, sizeof(message->ownPacketSize));
            used += sizeof(message->ownPacketSize);
            // The parent says what they are.
            if (WBT_GetOwnAid() != 0) {
                WBTi_set_my_data_packet_size(message->ownPacketSize);
                WBTi_set_peer_data_packet_size(message->peerPacketSize);
            }
            if (message->type == WBT_PACKET_SYNC) {
                WBTi_CallSystemCallback(work, message->type, aid, 0);
                message->state = WBT_MESSAGE_WAITS;
            } else if (message->type == WBT_PACKET_SYNC_ANSWER) {
                if (current->type == WBT_COMMAND_SYNC)
                    WBTi_OnAnswer(work, message->type, aid);
            } else {
                WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_TYPE);
            }
            return used;
        case STEP_BLOCK_ID:
            MI_CpuCopy8(data, &message->blockId, sizeof(message->blockId));
            data += sizeof(message->blockId);
            used += sizeof(message->blockId);
            switch (message->type) {
            case WBT_PACKET_BLOCK_DONE:
                WBTi_CallSystemCallback(work, message->type, aid, 0);
                message->state = WBT_MESSAGE_WAITS;
                return used;
            case WBT_PACKET_BLOCK_DONE_ANSWER:
                if (current->type == WBT_COMMAND_GET_BLOCK) {
                    if (current->data.block.id == message->blockId)
                        WBTi_OnAnswer(work, WBT_PACKET_BLOCK_ANSWER, aid);
                } else if (current->type == WBT_COMMAND_GET_BLOCK_INFO) {
                    if (current->data.block.id == message->blockId)
                        WBTi_OnAnswer(work, WBT_PACKET_BLOCK_INFO_ANSWER, aid);
                }
                return used;
            case WBT_PACKET_BLOCK:
            case WBT_PACKET_BLOCK_ANSWER:
            case WBT_PACKET_BLOCK_INFO:
            case WBT_PACKET_BLOCK_INFO_ANSWER:
                step = STEP_PACKET;
                break;
            default:
                WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_TYPE);
                break;
            }
            break;
        case STEP_PACKET:
            MI_CpuCopy8(data, &message->packet, sizeof(message->packet));
            data += sizeof(message->packet);
            used += sizeof(message->packet);
            switch (message->type) {
            case WBT_PACKET_BLOCK:
            case WBT_PACKET_BLOCK_INFO:
                message->state = WBT_MESSAGE_WAITS;
                return used;
            case WBT_PACKET_BLOCK_ANSWER:
            case WBT_PACKET_BLOCK_INFO_ANSWER:
                message->data = data;
                if (current->type != WBT_COMMAND_GET_BLOCK && current->type != WBT_COMMAND_GET_BLOCK_INFO)
                    return used;
                if (message->blockId == current->data.block.id && current->targets & (u16)(1 << aid)
                    && !WBTi_HasPacket(receive, message->packet)) {
                    if (WBTi_StorePacket(receive, message->packet, message->data) == true)
                        WBTi_MarkPacket(receive, message->packet);
                    else
                        WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_PACKET_NUMBER);
                }
                return used;
            default:
                WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_TYPE);
                break;
            }
            break;
        default:
            WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_STEP);
            break;
        }
    }
    WBTi_CallSystemCallback(work, WBT_EVENT_ERROR, aid, WBT_ERROR_SIZE);
    return used;
}

// A console has answered this one's command. When all have, the next one can come.
void WBTi_OnAnswer(WBTWork* work, s32 event, s32 aid)
{
    WBTCommand* current = &work->current;
    u16 console = 1 << aid;
    const WBTMessage* message = &work->consoles[aid].message;
    current->peers = console;
    if (current->counter != message->counter)
        return;
    current->answeredCounter = message->counter;
    if (current->targets & console) {
        current->targets &= ~console;
        if (event == WBT_PACKET_SYNC_ANSWER) {
            current->data.sync.blockCount = message->blockCount;
            current->data.sync.peerPacketSize = message->peerPacketSize;
            current->data.sync.ownPacketSize = message->ownPacketSize;
        }
        current->event = event;
        current->error = 0;
        if (current->callback != NULL)
            current->callback(current);
    }
    if (current->targets == 0)
        current->type = WBT_COMMAND_NONE;
}

// Once for each message, however often it came.
void WBTi_CallSystemCallback(WBTWork* work, s32 event, s32 aid, u16 error)
{
    WBTMessage* message = &work->consoles[aid].message;
    WBTCommand* system = &work->system;
    if (event != WBT_EVENT_REQUEST_DATA && message->counter == message->lastCounter)
        return;
    if (event == WBT_PACKET_BLOCK_DONE && message->blockId < WBT_FIRST_BLOCK_ID)
        return;
    system->type = WBT_COMMAND_SYSTEM;
    system->peers = 1 << aid;
    message->lastCounter = message->counter;
    system->answeredCounter = message->counter;
    system->error = error;
    switch (event) {
    case WBT_PACKET_SYNC:
        system->data.sync.blockCount = message->blockCount;
        system->data.sync.peerPacketSize = message->peerPacketSize;
        system->data.sync.ownPacketSize = message->ownPacketSize;
        break;
    case WBT_PACKET_BLOCK_DONE:
        system->data.request.blockId = message->blockId;
        break;
    case WBT_PACKET_USER_DATA:
        if (message->userDataSize > WBT_USER_DATA_SIZE) {
            system->data.user.size = 0;
        } else {
            system->data.user.size = message->userDataSize;
            MI_CpuCopy8(message->data, &system->data.user, system->data.user.size);
        }
        break;
    }
    system->event = event;
    if (system->callback != NULL)
        system->callback(system);
}

BOOL WBTi_StorePacket(WBTReceive* receive, s32 packet, const void* data)
{
    s32 packetCount = receive->packetCount;
    s32 packetSize = WBTi_get_peer_data_packet_size();
    u8* to = (u8*)receive->to;
    if (packet >= packetCount)
        return false;
    s32 size = packetSize;
    if (packet == packetCount - 1) {
        s32 rest = receive->size % packetSize;
        if (rest != 0)
            size = rest;
    }
    MI_CpuCopy8(data, to + packet * packetSize, size);
    return true;
}

// The first one after the last that came, and round again.
s32 WBTi_GetMissingPacket(WBTReceive* receive)
{
    s32 packetCount = receive->packetCount;
    s32 packet = receive->last + 1;
    if (packet >= packetCount)
        packet = 0;
    s32 first = packet;
    do {
        if (!(receive->bitmap[packet >> 5] & 1 << (packet & 31))) {
            receive->asked = packet;
            return packet;
        }
        packet++;
        if (packet >= packetCount)
            packet = 0;
    } while (packet != first);
    return WBT_NO_PACKET;
}

void WBTi_MarkPacket(WBTReceive* receive, s32 packet)
{
    receive->receivedCount++;
    receive->last = packet;
    receive->bitmap[packet >> 5] |= 1 << (packet & 31);
}

BOOL WBTi_HasPacket(const WBTReceive* receive, s32 packet)
{
    return receive->bitmap[packet >> 5] & 1 << (packet & 31) ? true : false;
}

void WBTi_BeginReceive(WBTReceive* receive, s32 size, u32* bitmap, void* to)
{
    s32 packetSize = WBTi_get_peer_data_packet_size();
    receive->size = size;
    receive->asked = 0;
    receive->last = 0;
    receive->receivedCount = 0;
    receive->packetCount = size / packetSize + (size % packetSize != 0 ? 1 : 0);
    receive->bitmap = bitmap;
    receive->to = to;
    MI_CpuClear8(bitmap, WBT_CalcPacketbitmapSize(size));
}

const void* WBTi_GetPacketData(u32 blockId, s32 packet)
{
    WBTBlock* block = WBTi_get_block_info_list_header();
    if (blockId < WBT_FIRST_BLOCK_ID) {
        for (u32 i = 0; block != NULL; i++) {
            if (i == blockId)
                return (const u8*)&block->info + packet * WBTi_get_my_data_packet_size();
            block = block->next;
        }
        return NULL;
    }
    for (; block != NULL; block = block->next) {
        if (block->info.id == blockId)
            return (const u8*)block->data + packet * WBTi_get_my_data_packet_size();
    }
    return NULL;
}

// Not one that was just sent: another one instead, since the same request may have come from several children.
s32 WBTi_ChoosePacket(u32 blockId, s32 asked)
{
    s32 packet = asked;
    WBTBlock* block = WBTi_get_block_info_list_header();
    if (blockId < WBT_FIRST_BLOCK_ID)
        return packet;
    for (; block != NULL; block = block->next) {
        if (block->info.id != blockId)
            continue;
        if (blockId == WBTi_LastBlockId) {
            for (s32 tries = 0; tries < TRIES_MAX && (packet == WBTi_LastPacket || packet == WBTi_PacketBeforeLast); tries++) {
                packet++;
                s32 roundUp = WBTi_get_my_data_packet_size() - 1;
                if (packet > (s32)(block->info.size + roundUp) / WBTi_get_my_data_packet_size() - 1)
                    packet = 0;
            }
        }
        WBTi_LastBlockId = blockId;
        WBTi_PacketBeforeLast = WBTi_LastPacket;
        WBTi_LastPacket = packet;
        return packet;
    }
    return WBT_NO_PACKET;
}
