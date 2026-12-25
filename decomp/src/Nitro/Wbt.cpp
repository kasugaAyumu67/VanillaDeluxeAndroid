#include "Nitro/WbtInternal.hpp"

extern "C" {
s32 WBTi_LastAnsweredAid = 1;               // the parent's: whose turn it was
s32 WBTi_OwnAid = WBT_AID_NONE;
BOOL WBTi_IsInitialized;
u8 WBTi_CommandCounter;
s16 WBTi_PeerPacketSize;                    // without the headers
s16 WBTi_OwnPacketSize;
WBTBlock* WBTi_Blocks;
WBTWork WBTi_Work;
}

static inline void reset(WBTCallback callback)
{
    WBTi_set_block_info_list_header(NULL);
    WBTWork* work = WBTi_GetCommandParameter();
    work->current.type = WBT_COMMAND_NONE;
    work->current.targets = 0;
    work->current.peers = 0;
    work->current.callback = NULL;
    work->system.type = WBT_COMMAND_NONE;
    work->system.targets = 0;
    work->system.peers = 0;
    work->system.callback = callback;
    for (s32 i = 0; i < WBT_AID_COUNT; i++)
        work->consoles[i].message.lastCounter = 0;
    WBTCommand none;
    none.type = WBT_COMMAND_NONE;
    WBTi_SetUserCommand(&none);
    WBTi_reset_my_user_command_counter();
}

static inline s32 roundUpDivide(s32 value, s32 by)
{
    return value / by + (value % by != 0 ? 1 : 0);
}

static inline BOOL isValidSize(u16 size)
{
    return size != 0 && size != 0xFFFF;
}

void WBT_MpChildRecvHook(const void* data, u16 size)
{
    if (data != NULL && isValidSize(size))
        WBTi_ReadParentPacket((const u8*)data, size);
}

s32 WBT_MpChildSendHook(void* to, u16 size)
{
    s32 used = 0;
    if (size > 0 && to != NULL)
        used = WBTi_MakeChildPacket((u8*)to);
    return used;
}

void WBT_MpParentRecvHook(const void* data, u16 size, u16 aid)
{
    if (data != NULL && isValidSize(size))
        WBTi_ReadChildPacket(aid, (const u8*)data, size);
}

u16 WBT_MpParentSendHook(void* to, u16 size)
{
    u16 used = 0;
    if (size > 0 && to != NULL)
        used = WBTi_MakeParentPacket((u8*)to);
    return used;
}

void WBT_End()
{
    u32 irq = OS_DisableInterrupts();
    if (WBTi_IsInitialized) {
        WBTi_IsInitialized = false;
        WBT_SetOwnAid(WBT_AID_NONE);
        reset(NULL);
        WBTi_set_my_data_packet_size(-1);
        WBTi_set_peer_data_packet_size(-1);
    }
    OS_RestoreInterrupts(irq);
}

// The parent tells what the sizes are, with WBT_RequestSync.
void WBT_InitChild(WBTCallback callback)
{
    u32 irq = OS_DisableInterrupts();
    if (WBTi_IsInitialized != true) {
        WBTi_IsInitialized = true;
        WBT_SetOwnAid(WBT_AID_NONE);
        reset(callback);
        WBTi_set_my_data_packet_size(0);
        WBTi_set_peer_data_packet_size(0);
    }
    OS_RestoreInterrupts(irq);
}

void WBT_InitParent(s32 parentPacketSize, s32 childPacketSize, WBTCallback callback)
{
    u32 irq = OS_DisableInterrupts();
    if (WBTi_IsInitialized != true) {
        WBTi_IsInitialized = true;
        WBT_SetOwnAid(0);
        reset(callback);
        WBTi_set_my_data_packet_size(parentPacketSize - WBT_PACKET_HEADER_SIZE);
        WBTi_set_peer_data_packet_size(childPacketSize - WBT_PACKET_HEADER_SIZE);
    }
    OS_RestoreInterrupts(irq);
}

// One packet can only say one thing.
s32 WBTi_MakeChildPacket(u8* to)
{
    WBTWork* work = WBTi_GetCommandParameter();
    s32 size = WBTi_token_check_req_user_data(work, 0, to);
    if (size == 0)
        size = WBTi_token_check_req_sync(work, 0, to);
    if (size == 0)
        size = WBTi_token_check_req_get_blockinfo(work, 0, to);
    if (size == 0)
        size = WBTi_token_check_req_get_block_done(work, 0, to);
    if (size == 0)
        size = WBTi_token_check_req_get_block(work, 0, to);
    if (size == 0)
        size = WBTi_token_check_req_get_blockinfo2(work, 0, to);
    if (size == 0)
        size = WBTi_current_user_request(work, to);
    if (size == 0)
        size = WBTi_next_user_request(work, to);
    if (size == 0)
        size = WBTi_MakeReqWaitCommand(to, WBT_TO_ALL, 0);
    return size;
}

s32 WBTi_ReadParentPacket(const u8* data, s32 size)
{
    return WBTi_get_token_from_recv_buffer(WBTi_GetCommandParameter(), 0, data, size);
}

void WBTi_ReadChildPacket(s32 aid, const u8* data, s32 size)
{
    if (size > 0)
        WBTi_get_token_from_recv_buffer(WBTi_GetCommandParameter(), aid, data, size);
}

// The children take turns.
s32 WBTi_MakeParentPacket(u8* to)
{
    WBTWork* work = WBTi_GetCommandParameter();
    s32 size;
    s32 aid = WBTi_LastAnsweredAid;
    do {
        aid++;
        if (aid >= WBT_AID_COUNT)
            aid = 1;
        size = WBTi_token_check_req_user_data(work, aid, to);
        if (size == 0)
            size = WBTi_token_check_req_sync(work, aid, to);
        if (size == 0)
            size = WBTi_token_check_req_get_blockinfo(work, aid, to);
        if (size == 0)
            size = WBTi_token_check_req_get_block_done(work, aid, to);
        if (size != 0) {
            WBTi_LastAnsweredAid = aid;
            return size;
        }
    } while (aid != WBTi_LastAnsweredAid);

    size = WBTi_current_user_request(work, to);
    if (size != 0)
        return size;
    size = WBTi_next_user_request(work, to);
    if (size != 0)
        return size;

    aid = WBTi_LastAnsweredAid;
    do {
        aid++;
        if (aid >= WBT_AID_COUNT)
            aid = 1;
        size = WBTi_token_check_req_get_block(work, aid, to);
        if (size != 0) {
            WBTi_LastAnsweredAid = aid;
            return size;
        }
    } while (aid != WBTi_LastAnsweredAid);
    for (aid = 1; aid < WBT_AID_COUNT; aid++) {
        size = WBTi_token_check_req_get_blockinfo2(work, aid, to);
        if (size != 0)
            return size;
    }
    return WBTi_MakeReqWaitCommand(to, WBT_TO_CHILDREN, 0);
}

// The callback comes for each console that hadn't answered. False: there were none.
BOOL WBT_CancelCurrentCommand(u16 targets)
{
    BOOL isCanceled = false;
    u32 irq = OS_DisableInterrupts();
    if (WBTi_IsInitialized == true) {
        WBTCommand* current = &WBTi_GetCommandParameter()->current;
        if (current->type != WBT_COMMAND_NONE) {
            for (s32 aid = 0; aid < WBT_AID_COUNT; aid++) {
                u16 console = 1 << aid;
                if (targets & (current->targets & console)) {
                    isCanceled = true;
                    current->targets &= ~console;
                    current->event = WBT_EVENT_CANCELED;
                    current->peers = console;
                    if (current->callback != NULL)
                        current->callback(current);
                }
            }
            current->type = WBT_COMMAND_NONE;
        }
    }
    OS_RestoreInterrupts(irq);
    return isCanceled;
}

BOOL WBT_PutUserData(u16 targets, const void* data, s32 size, WBTCallback callback)
{
    WBTCommand command;
    if (size < 0 || size > WBT_USER_DATA_SIZE)
        return false;
    command.targets = targets;
    command.type = WBT_COMMAND_USER_DATA;
    command.callback = callback;
    MI_CpuCopy8(data, &command.data.user, size);
    command.data.user.size = size;
    return WBTi_SetUserCommand(&command);
}

BOOL WBT_GetBlock(u16 targets, u32 id, const WBTBuffers* to, u32 size, const WBTPacketBitmaps* bitmaps, WBTCallback callback)
{
    WBTCommand command;
    command.data.block.id = id;
    command.targets = targets;
    command.type = WBT_COMMAND_GET_BLOCK;
    command.callback = callback;
    command.data.block.size = size;
    MIi_CpuCopy32(to, &command.data.block.to, sizeof(command.data.block.to));
    MIi_CpuCopy32(bitmaps, &command.data.block.bitmaps, sizeof(command.data.block.bitmaps));
    return WBTi_SetUserCommand(&command);
}

BOOL WBT_GetBlockInfo(u16 targets, u32 index, const WBTInfoBuffers* to, WBTCallback callback)
{
    WBTCommand command;
    command.data.block.id = index;
    command.targets = targets;
    command.type = WBT_COMMAND_GET_BLOCK_INFO;
    command.callback = callback;
    command.data.block.size = sizeof(WBTBlockInfo);
    MIi_CpuCopy32(to, &command.data.block.to, sizeof(command.data.block.to));
    return WBTi_SetUserCommand(&command);
}

BOOL WBT_RequestSync(u16 targets, WBTCallback callback)
{
    WBTCommand command;
    command.targets = targets;
    command.type = WBT_COMMAND_SYNC;
    command.callback = callback;
    return WBTi_SetUserCommand(&command);
}

WBTBlock* WBT_UnregisterBlock(u32 id)
{
    u32 irq = OS_DisableInterrupts();
    WBTBlock* previous = NULL;
    WBTBlock* block = WBTi_get_block_info_list_header();
    while (block != NULL && block->info.id != id) {
        previous = block;
        block = block->next;
    }
    if (block != NULL) {
        if (previous == NULL)
            WBTi_set_block_info_list_header(block->next);
        else
            previous->next = block->next;
    }
    OS_RestoreInterrupts(irq);
    return block;
}

BOOL WBT_RegisterBlock(WBTBlock* block, u32 id, const void* userInfo, const void* data, u32 size, u16 permission)
{
    u32 irq = OS_DisableInterrupts();
    if (WBTi_get_block_info_list_header() == NULL) {
        WBTi_set_block_info_list_header(block);
    } else {
        WBTBlock* last = WBTi_get_block_info_list_header();
        while (last->next != NULL)
            last = last->next;
        last->next = block;
    }
    if (data == NULL) {
        block->isAskedFor = true;
    } else {
        block->data = data;
        block->isAskedFor = false;
    }
    block->next = NULL;
    block->info.id = id;
    block->info.size = size;
    block->permission = permission;
    if (userInfo != NULL)
        MI_CpuCopy8(userInfo, block->info.userInfo, WBT_USER_INFO_SIZE);
    else
        MI_CpuClear8(block->info.userInfo, WBT_USER_INFO_SIZE);
    OS_RestoreInterrupts(irq);
    return true;
}

s32 WBT_NumOfRegisteredBlock()
{
    s32 count = 0;
    for (const WBTBlock* block = WBTi_get_block_info_list_header(); block != NULL; block = block->next)
        count++;
    return count;
}

BOOL WBT_SetPacketSize(s32 parentPacketSize, s32 childPacketSize)
{
    s32 type = WBTi_GetCommandParameter()->current.type;
    if (type == WBT_COMMAND_GET_BLOCK || type == WBT_COMMAND_GET_BLOCK_INFO)
        return false;
    WBTi_set_my_data_packet_size(parentPacketSize - WBT_PACKET_HEADER_SIZE);
    WBTi_set_peer_data_packet_size(childPacketSize - WBT_PACKET_HEADER_SIZE);
    return true;
}

s32 WBT_CalcPacketbitmapSize(s32 size)
{
    s32 packetCount = roundUpDivide(size, WBTi_get_peer_data_packet_size());
    s32 words = (packetCount >> 5) + (packetCount & 31 ? 1 : 0);
    return words * sizeof(u32);
}

s32 WBT_AidbitmapToAid(u16 bitmap)
{
    for (s32 aid = 0; aid < WBT_AID_COUNT; aid++) {
        if (bitmap >> aid & 1)
            return aid;
    }
    return WBT_AID_NONE;
}

s32 WBT_GetOwnAid()
{
    return WBTi_OwnAid;
}

void WBT_SetOwnAid(s32 aid)
{
    WBTi_OwnAid = aid;
}

WBTBlock* WBTi_get_block_info_list(u32 id)
{
    for (WBTBlock* block = WBTi_get_block_info_list_header(); block != NULL; block = block->next) {
        if (block->info.id == id)
            return block;
    }
    return NULL;
}

void WBTi_set_block_info_list_header(WBTBlock* block)
{
    WBTi_Blocks = block;
}

WBTBlock* WBTi_get_block_info_list_header()
{
    return WBTi_Blocks;
}

BOOL WBTi_SetUserCommand(const WBTCommand* command)
{
    u32 irq = OS_DisableInterrupts();
    if (WBTi_IsInitialized != true) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    const WBTCommand* waiting = WBTi_GetUserCommand();
    if (waiting == NULL || waiting->type != WBT_COMMAND_NONE) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    MIi_CpuCopy32(command, &WBTi_Work.next, sizeof(WBTi_Work.next));
    OS_RestoreInterrupts(irq);
    return true;
}

WBTCommand* WBTi_GetUserCommand()
{
    return &WBTi_Work.next;
}

WBTWork* WBTi_GetCommandParameter()
{
    return &WBTi_Work;
}

void WBTi_set_my_data_packet_size(s16 size)
{
    WBTi_OwnPacketSize = size;
}

void WBTi_set_peer_data_packet_size(s16 size)
{
    WBTi_PeerPacketSize = size;
}

s16 WBTi_get_my_data_packet_size()
{
    return WBTi_OwnPacketSize;
}

s16 WBTi_get_peer_data_packet_size()
{
    return WBTi_PeerPacketSize;
}

void WBTi_reset_my_user_command_counter()
{
    WBTi_CommandCounter = 0;
}

void WBTi_increment_my_user_command_counter()
{
    WBTi_CommandCounter++;
    if (WBTi_CommandCounter == 0)
        WBTi_CommandCounter = 1;
}

u8 WBTi_get_my_user_command_counter()
{
    return WBTi_CommandCounter;
}
