#include "Math/Random.hpp"

extern "C" {
void OS_GetLowEntropyData(u32 out[8]);
void MATH_CalcSHA1(void* digest, const void* data, u32 size);
}

u32 Random::update()
{
    u64 product = (u64)value * 0x19660D + 0x3C6EF35F;
    value = (u32)(product >> 32) + (u32)product;
    return value;
}

u32 Random::generateSeed()
{
    u32 noise[8];
    u32 digest[5];
    OS_GetLowEntropyData(noise);
    MATH_CalcSHA1(digest, noise, sizeof(noise));
    u32 seed = 0;
    for (u32 i = 0; i < 5; i++)
        seed ^= digest[i];
    return seed;
}

Random::Random(u32 seed)
{
    value = seed;
}
