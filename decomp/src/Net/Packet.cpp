#include "Net/Net.hpp"
#include "System/Heap.hpp"

namespace Net {

bool PacketBuffer::send(const u8* data)
{
    if (!configured || !isConnected())
        return false;
    return Core::writePacketSequencer(sequencerID, bufferSize, data);
}

void PacketBuffer::create(u8 size, OnPacketTransferComplete complete, void* arg)
{
    if (configured)
        return;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++)
        buffers[i] = new u8[size];
    sequencerID = Core::createPacketSequencer(buffers, size, complete, arg);
    bufferSize = size;
    configured = true;
}

PacketBuffer::~PacketBuffer()
{
    if (!configured)
        return;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        Core::deletePacketSequencer(sequencerID);
        delete[] buffers[i];
    }
}

PacketBuffer::PacketBuffer()
{
    configured = false;
}

PacketInt::~PacketInt()
{
    Core::freePacketBytes(byteOffset, 0xF);
}

PacketInt::PacketInt()
{
    byteOffset = Core::allocPacketBytes(0xF);
    write(0);
}

PacketByte::~PacketByte()
{
    Core::freePacketBytes(byteOffset, 1);
}

PacketByte::PacketByte()
{
    byteOffset = Core::allocPacketBytes(1);
    write(0);
}

}
