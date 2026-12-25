#include "Net/Net.hpp"
#include "System/Heap.hpp"

namespace Net {

u8 PacketSequenceBuilder::nextByte()
{
    u8 value = 0;
    switch (sequenceStep) {
    case PacketSequencer::SEQUENCER_ID:
        if (!isFree(buildPacketID)) {
            value = queue[buildPacketID].sequencerID;
            sequenceStep++;
        }
        break;
    case PacketSequencer::BUFFER_LENGTH:
        value = queue[buildPacketID].size;
        sequenceStep++;
        break;
    case PacketSequencer::BUFFER_DATA: {
        Packet& packet = queue[buildPacketID];
        value = *packet.data;
        packet.size--;
        if (packet.size == 0) {
            packet.sequencerID = 0;
            buildPacketID++;
            if (buildPacketID >= NET_SEQUENCE_QUEUE_SIZE)
                buildPacketID = 0;
            sequenceStep = PacketSequencer::SEQUENCER_ID;
        } else {
            packet.data++;
        }
        break;
    }
    }
    return value;
}

bool PacketSequenceBuilder::pushPacket(u32 sequencerID, u8 size, const u8* data)
{
    if (!isFree(writePacketID))
        return false;
    Packet& packet = queue[writePacketID];
    packet.data = data;
    packet.size = size;
    packet.sequencerID = sequencerID;
    writePacketID++;
    if (writePacketID >= NET_SEQUENCE_QUEUE_SIZE)
        writePacketID = 0;
    return true;
}

void PacketSequenceBuilder::clear()
{
    for (s32 i = 0; i < NET_SEQUENCE_QUEUE_SIZE; i++)
        queue[i].sequencerID = 0;
    writePacketID = 0;
    buildPacketID = 0;
    sequenceStep = PacketSequencer::SEQUENCER_ID;
}

PacketSequenceBuilder::~PacketSequenceBuilder()
{
}

PacketSequenceBuilder::PacketSequenceBuilder()
{
    clear();
}

}
