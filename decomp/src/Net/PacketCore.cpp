#include "Net/Net.hpp"
#include "System/Heap.hpp"

namespace Net {

u16 packetSequencerBitmap = 1;

// Four bytes of a console's packet, the lowest first.
static inline u32 getPacketInt(u16 aid, u32 offset)
{
    u32 low = getPacketByte(aid, offset);
    low |= getPacketByte(aid, offset + 1) << 8;
    u32 high = getPacketByte(aid, offset + 3) << 8;
    high |= getPacketByte(aid, offset + 2);
    return high << 16 | low;
}

static inline void setPacketInt(u32 offset, u32 value)
{
    setPacketByte(offset, value);
    setPacketByte(offset + 1, value >> 8);
    setPacketByte(offset + 2, value >> 16);
    setPacketByte(offset + 3, value >> 24);
}

bool Core::writePacketSequencer(u32 id, u8 size, const u8* data)
{
    if (!(packetSequencerBitmap & 1 << id))
        return false;
    return packetSequenceBuilder.pushPacket(id, size, data);
}

void Core::deletePacketSequencer(u32 id)
{
    packetSequencerBitmap &= ~(1 << id);
}

s32 Core::createPacketSequencer(u8** consoleBuffers, u8 bufferSize, OnPacketTransferComplete complete, void* arg)
{
    for (s32 id = 1; id < NET_SEQUENCER_COUNT; id++) {
        if (packetSequencerBitmap & 1 << id)
            continue;
        packetSequencerBitmap |= 1 << id;
        PacketSequencer& sequencer = packetSequencers[id];
        for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++)
            sequencer.buffers[aid] = consoleBuffers[aid];
        sequencer.completeCallback = complete;
        sequencer.completeArgument = arg;
        sequencer.bufferSize = bufferSize;
        return id;
    }
    return -1;
}

u32 Core::readPacketInt(s32 aid, u32 offset)
{
    if (!(packetFreeBytesRecvBitmap[aid] & 0xF << offset))
        return 0;
    u32 value = getPacketByte(aid, offset);
    value |= getPacketByte(aid, offset + 1) << 8;
    value |= getPacketByte(aid, offset + 2) << 16;
    value |= getPacketByte(aid, offset + 3) << 24;
    return value;
}

u8 Core::readPacketByte(s32 aid, u32 offset)
{
    if (!(packetFreeBytesRecvBitmap[aid] & 1 << offset))
        return 0;
    return getPacketByte(aid, offset);
}

void Core::writePacketInt(u32 offset, u32 value)
{
    packetFreeBytes[offset] = value;
    packetFreeBytes[offset + 1] = value >> 8;
    packetFreeBytes[offset + 2] = value >> 16;
    packetFreeBytes[offset + 3] = value >> 24;
}

void Core::writePacketByte(u32 offset, u8 value)
{
    packetFreeBytes[offset] = value;
}

void Core::freePacketBytes(u32 offset, u32 mask)
{
    packetFreeBytesSendBitmap &= ~(mask << offset);
    packetFreeBytes[offset] = 0;
}

s32 Core::allocPacketBytes(u32 mask)
{
    for (s32 offset = 0; offset < NET_FREE_BYTE_COUNT; offset++) {
        if (packetFreeBytesSendBitmap & mask << offset)
            continue;
        packetFreeBytesSendBitmap |= mask << offset;
        return offset;
    }
    return -1;
}

// The parent draws a number and all consoles start from it, once everyone has seen it.
bool Core::shareRandomSeed()
{
    if (!isConnected()) {
        randomShareStep = SHARE_DONE;
        return true;
    }
    switch (randomShareStep) {
    case SHARE_DONE:
        randomShareStep = SHARE_SEND;
        // fallthrough
    case SHARE_SEND:
        if (!isTransferStable())
            return false;
        if (getPacketByte(0, PACKET_RANDOM_SHARING) == 0) {
            if (Wifi::isParent()) {
                randomCallCount++;
                setPacketInt(PACKET_RANDOM_SEED, random.update());
            }
            setPacketByte(PACKET_RANDOM_SHARING, true);
            randomShareStep = SHARE_AWAIT;
        }
        break;
    case SHARE_AWAIT:
        if (checkAllPacketBits(PACKET_RANDOM_SHARING, 0xFF)) {
            new (&random) Random(getPacketInt(0, PACKET_RANDOM_SEED));
            randomCallCount = 0;
            setPacketByte(PACKET_RANDOM_SHARING, false);
            randomShareStep = SHARE_DONE;
        }
        break;
    }
    return randomShareStep == SHARE_DONE;
}

bool Core::checkAllPacketBits(u32 offset, u8 mask)
{
    if (!isConnected())
        return (getPacketByte(localAid, offset) & mask) != 0;
    if (!isTransferStable())
        return false;
    for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++) {
        if ((consoleStates[aid] & CONSOLE_PAIRED) && !(getPacketByte(aid, offset) & mask))
            return false;
    }
    return true;
}

bool Core::checkMarker(u32 index)
{
    return checkAllPacketBits(PACKET_MARKER, 1 << index);
}

void Core::clearMarker(u32 index)
{
    marker &= ~(1 << index);
}

void Core::setMarker(u32 index)
{
    marker |= 1 << index;
}

void Core::advancePacketSequencer(u16 aid, u8 data)
{
    u8& step = packetSequencerSteps[aid];
    switch (step) {
    case PacketSequencer::SEQUENCER_ID:
        if (data != 0 && data < NET_SEQUENCER_COUNT && (packetSequencerBitmap & 1 << data)) {
            packetSequencerIDs[aid] = data;
            step++;
        }
        break;
    case PacketSequencer::BUFFER_LENGTH:
        packetSequencerBufLengths[aid] = data;
        packetSequencerBufCursors[aid] = 0;
        step++;
        break;
    case PacketSequencer::BUFFER_DATA: {
        u8* buffer = packetSequencers[packetSequencerIDs[aid]].buffers[aid];
#ifdef NSMB_PC
        if (packetSequencerBufCursors[aid] >= packetSequencers[packetSequencerIDs[aid]].bufferSize)
            buffer = NULL;              // (a length that its sender got wrong)
#endif
        if (buffer != NULL)
            buffer[packetSequencerBufCursors[aid]] = data;
        packetSequencerBufCursors[aid]++;
        if (packetSequencerBufCursors[aid] >= packetSequencerBufLengths[aid]) {
            const PacketSequencer& sequencer = packetSequencers[packetSequencerIDs[aid]];
            if (sequencer.completeCallback != NULL)
                sequencer.completeCallback(aid, sequencer.completeArgument);
            step = PacketSequencer::SEQUENCER_ID;
        }
        break;
    }
    }
}

void Core::processRecvPacket()
{
    for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++) {
        u32 bitmap = getPacketInt(aid, PACKET_FREE_BYTES_BITMAP);
        packetFreeBytesRecvBitmap[aid] = bitmap;
        for (s32 i = 0; i < NET_FREE_BYTE_COUNT; i++) {
            if (!(bitmap & 1 << i))
                advancePacketSequencer(aid, getPacketByte(aid, i));
        }
    }
}

void Core::processSendPacket()
{
    for (s32 i = 0; i < NET_FREE_BYTE_COUNT; i++)
        setPacketByte(i, packetFreeBytesSendBitmap & 1 << i ? packetFreeBytes[i] : packetSequenceBuilder.nextByte());
    setPacketInt(PACKET_FREE_BYTES_BITMAP, packetFreeBytesSendBitmap);
    setPacketByte(PACKET_MARKER, marker);
}

void Core::clearPacket()
{
    packetSequenceBuilder.clear();
    for (s32 i = 0; i < NET_FREE_BYTE_COUNT; i++)
        packetFreeBytes[i] = 0;
    for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++) {
        packetSequencerBufLengths[aid] = 0;
        packetSequencerBufCursors[aid] = 0;
        packetSequencerIDs[aid] = 0;
        packetSequencerSteps[aid] = PacketSequencer::SEQUENCER_ID;
    }
    marker = 0;
    randomShareStep = SHARE_DONE;
}

void Core::initPacket()
{
    for (s32 i = 0; i < NET_FREE_BYTE_COUNT; i++)
        packetFreeBytes[i] = 0;
    for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++)
        packetFreeBytesRecvBitmap[aid] = 0;
    packetSequencerBitmap = 1;
    for (s32 id = 0; id < NET_SEQUENCER_COUNT; id++) {
        packetSequencers[id].completeCallback = NULL;
        packetSequencers[id].completeArgument = NULL;
        for (s32 aid = 0; aid < NET_CONSOLE_COUNT; aid++)
            packetSequencers[id].buffers[aid] = NULL;
    }
    randomShareStep = SHARE_DONE;
    marker = 0;
    new (&random) Random(Random::generateSeed());
}

}
