#pragma once

// The DS SDK's mathematics library.
#include "Types.hpp"

extern "C" {
u8 MATH_CountPopulation(u32 value);             // how many bits are 1
void MATH_CalcSHA1(void* digest, const void* data, u32 size);
}
