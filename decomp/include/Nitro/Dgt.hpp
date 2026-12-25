#pragma once

// The DS SDK's hash functions.
#include "Types.hpp"

struct DGTHash2Context {            // SHA-1
    u32 state[5];
    u32 bitCountLow;
    u32 bitCountHigh;
    u32 bufferedSize;
    u8 buffer[64];
    u32 unk60[2];
};
#define DGT_HASH2_DIGEST_SIZE 20

extern "C" {
void DGT_Hash2Reset(DGTHash2Context* context);
void DGT_Hash2SetSource(DGTHash2Context* context, const void* data, u32 size);
void DGT_Hash2GetDigest(DGTHash2Context* context, void* digest);        // of all that came since the reset
void DGT_Hash2CalcHmac(void* digest, const void* data, u32 size, const void* key, s32 keySize);
BOOL DGT_SetOverlayTableMode(BOOL on);          // for tables of overlays, without their file numbers; gives what it was
}
