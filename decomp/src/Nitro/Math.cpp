// The SDK's mathematics library: what the game links of it.
#include "Nitro/Dgt.hpp"

extern "C" {

// How many bits are 1: sums of 2, 4 and 8 bits next to each other, then all four bytes.
u8 MATH_CountPopulation(u32 value)
{
    value -= value >> 1 & 0x55555555;
    value = (value & 0x33333333) + (value >> 2 & 0x33333333);
    value = value + (value >> 4) & 0x0F0F0F0F;
    value += value >> 8;
    value += value >> 16;
    return value;
}

void MATH_CalcSHA1(void* digest, const void* data, u32 size)
{
    DGTHash2Context context;
    DGT_Hash2Reset(&context);
    DGT_Hash2SetSource(&context, data, size);
    DGT_Hash2GetDigest(&context, digest);
}

}
