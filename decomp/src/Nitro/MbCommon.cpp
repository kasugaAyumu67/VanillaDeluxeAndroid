#include "Nitro/MbInternal.hpp"

// The one's complement sum of all words: 0 when the memory has the right one among them.
u16 MBi_calc_cksum(const void* data, s32 size)
{
    const u16* from = (const u16*)data;
    u32 sum = 0;
    for (s32 count = size / 2; count > 0; count--)
        sum += *from++;
    sum = (sum & 0xFFFF) + (sum >> 16);
    sum += sum >> 16;
    return ~sum;
}

s32 MBi_BlockHeaderEnd(s32 size, u16 receivers, void* message)
{
    DC_FlushRange(message, MB_ROUND_UP(size));
    DC_WaitWriteBufferEmpty();
    return MBi_SendMP(message, size, receivers);
}
