// What WBT's packets look like: nothing is aligned.
#include "Nitro/WbtInternal.hpp"

static inline u8* put(u8* to, const void* from, u32 size)
{
    MI_CpuCopy8(from, to, size);
    return to + size;
}

static inline u8* putHeader(u8* to, u8 type, u16 targets, u8 counter)
{
    to = put(to, &type, sizeof(type));
    to = put(to, &targets, sizeof(targets));
    return put(to, &counter, sizeof(counter));
}

static inline s32 makeWithoutData(u8* to, u8 type, u16 targets, u8 counter)
{
    return putHeader(to, type, targets, counter) - to;
}

static inline s32 makeWithBlock(u8* to, u8 type, u16 targets, u8 counter, u32 blockId)
{
    u8* end = putHeader(to, type, targets, counter);
    return put(end, &blockId, sizeof(blockId)) - to;
}

static inline s32 makeWithPacket(u8* to, u8 type, u16 targets, u8 counter, u32 blockId, s32 packet)
{
    u8* end = putHeader(to, type, targets, counter);
    end = put(end, &blockId, sizeof(blockId));
    return put(end, &packet, sizeof(packet)) - to;
}

static inline s32 makeWithData(u8* to, u8 type, u16 targets, u8 counter, u32 blockId, s32 packet, const void* data, s32 size)
{
    u8* end = to + makeWithPacket(to, type, targets, counter, blockId, packet);
    if (data == NULL)
        MI_CpuClear8(end, size);
    else
        MI_CpuCopy8(data, end, size);
    return end + size - to;
}

s32 WBTi_MakeResUserDataCommand(u8* to, u16 targets, u8 counter)
{
    return makeWithoutData(to, WBT_PACKET_USER_DATA_ANSWER, targets, counter);
}

s32 WBTi_MakeReqUserDataCommand(u8* to, u16 targets, u8 counter, const void* data, u8 size)
{
    u8* end = putHeader(to, WBT_PACKET_USER_DATA, targets, counter);
    end = put(end, &size, sizeof(size));
    return put(end, data, WBT_USER_DATA_SIZE) - to;
}

s32 WBTi_MakeResBlockDoneCommand(u8* to, u16 targets, u8 counter, u32 blockId)
{
    return makeWithBlock(to, WBT_PACKET_BLOCK_DONE_ANSWER, targets, counter, blockId);
}

s32 WBTi_MakeReqBlockDoneCommand(u8* to, u16 targets, u8 counter, u32 blockId)
{
    return makeWithBlock(to, WBT_PACKET_BLOCK_DONE, targets, counter, blockId);
}

s32 WBTi_MakeResBlockInfoCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet, const void* data, s32 size)
{
    return makeWithData(to, WBT_PACKET_BLOCK_INFO_ANSWER, targets, counter, blockId, packet, data, size);
}

s32 WBTi_MakeReqBlockInfoCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet)
{
    return makeWithPacket(to, WBT_PACKET_BLOCK_INFO, targets, counter, blockId, packet);
}

s32 WBTi_MakeResBlockCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet, const void* data, s32 size)
{
    return makeWithData(to, WBT_PACKET_BLOCK_ANSWER, targets, counter, blockId, packet, data, size);
}

s32 WBTi_MakeReqBlockCommand(u8* to, u16 targets, u8 counter, u32 blockId, s32 packet)
{
    return makeWithPacket(to, WBT_PACKET_BLOCK, targets, counter, blockId, packet);
}

s32 WBTi_MakeResSyncCommand(u8* to, u16 targets, u8 counter, s16 blockCount, s16 ownPacketSize, s16 peerPacketSize)
{
    u8* end = putHeader(to, WBT_PACKET_SYNC_ANSWER, targets, counter);
    end = put(end, &blockCount, sizeof(blockCount));
    end = put(end, &ownPacketSize, sizeof(ownPacketSize));
    return put(end, &peerPacketSize, sizeof(peerPacketSize)) - to;
}

s32 WBTi_MakeReqSyncCommand(u8* to, u16 targets, u8 counter, s16 ownPacketSize, s16 peerPacketSize)
{
    u8* end = putHeader(to, WBT_PACKET_SYNC, targets, counter);
    end = put(end, &ownPacketSize, sizeof(ownPacketSize));
    return put(end, &peerPacketSize, sizeof(peerPacketSize)) - to;
}

s32 WBTi_MakeReqWaitCommand(u8* to, u16 targets, u8 counter)
{
    return makeWithoutData(to, WBT_PACKET_WAIT, targets, counter);
}
