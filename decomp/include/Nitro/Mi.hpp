#pragma once

// The DS SDK's memory copies and fills.
#include "Types.hpp"

extern "C" {
void MI_CpuFill8(void* to, u8 value, u32 size);
void MI_CpuCopy8(const void* from, void* to, u32 size);
void MIi_CpuClear16(u16 value, void* to, u32 size);
void MIi_CpuClear32(u32 value, void* to, u32 size);
void MIi_CpuCopy16(const void* from, void* to, u32 size);
void MIi_CpuCopy32(const void* from, void* to, u32 size);
void MIi_CpuCopyFast(const void* from, void* to, u32 size);
void MIi_CpuClearFast(u32 value, void* to, u32 size);
void MIi_CpuSend32(const void* from, volatile u32* to, u32 size);        // all of it to the same address
void MI_Copy32B(const void* from, void* to);
void MI_Copy36B(const void* from, void* to);
void MI_Copy48B(const void* from, void* to);
void MI_Copy64B(const void* from, void* to);
void MI_Zero36B(void* to);

// The hardware that copies while the program goes on. The functions without Async wait until it is done.
typedef void (*MIDmaCallback)(void* arg);
void MI_DmaCopy16(u32 channel, const void* from, void* to, u32 size);
void MI_DmaCopy32(u32 channel, const void* from, void* to, u32 size);
void MI_DmaCopy32Async(u32 channel, const void* from, void* to, u32 size, MIDmaCallback callback, void* arg);
void MI_DmaFill32(u32 channel, void* to, u32 value, u32 size);
void MI_DmaFill32Async(u32 channel, void* to, u32 value, u32 size, MIDmaCallback callback, void* arg);
void MI_WaitDma(u32 channel);
void MI_StopDma(u32 channel);
s32 MI_IsDmaBusy(u32 channel);
void MI_HBlankDmaCopy16(u32 channel, const void* from, void* to, u32 size);      // size for each line
void MI_SendGXCommandAsync(u32 channel, const void* from, u32 size, MIDmaCallback callback, void* arg);      // to the geometry engine
void MI_SendGXCommandAsyncFast(u32 channel, const void* from, u32 size, MIDmaCallback callback, void* arg);

// Compressed data starts with a word: 0x10, and the size in the upper 24 bits. LZ16 writes 16 bits at a time (VRAM).
void MI_UncompressLZ8(const void* from, void* to);
void MI_UncompressLZ16(const void* from, void* to);

struct MIUncompContextLZ {
    u8* to;
    s32 remaining;              // how much is still to come
    u16 unk8;
    u8 unkA;
    u8 flags;                   // for the next pieces, the highest bit first
    u8 flagsLeft;
    u8 length;                  // the first byte of a copy, whose second comes with the next data
    bool hasLength;
};
CHECK_SIZEOF(MIUncompContextLZ, 0x10);
void MI_InitUncompContextLZ(MIUncompContextLZ* context, void* to, const u32* header);
s32 MI_ReadUncompLZ8(MIUncompContextLZ* context, const void* from, u32 size);      // how much is still to come

void DC_InvalidateAll();
void DC_StoreAll();
void DC_FlushAll();
void DC_WaitWriteBufferEmpty();
void IC_InvalidateAll();
void DC_InvalidateRange(void* start, u32 size);
void DC_StoreRange(const void* start, u32 size);
void DC_FlushRange(const void* start, u32 size);
void DC_WaitWriteBufferEmpty();
void IC_InvalidateRange(void* start, u32 size);
}

#define REG_DMA_CONTROL(channel) (*(volatile u32*)(0x040000B8 + (channel) * 12))
#define MI_DMA_ENABLE 0x80000000
#define MI_DMA_TIMING_MASK 0x38000000
#define MI_DMA_TIMING_V_BLANK 0x08000000
#define MI_DMA_TIMING_H_BLANK 0x10000000

enum MIProcessor { MI_PROCESSOR_ARM9, MI_PROCESSOR_ARM7 };

inline void MI_CpuClear8(void* to, u32 size)
{
    MI_CpuFill8(to, 0, size);
}

inline void MI_CpuClear16(void* to, u32 size)
{
    MIi_CpuClear16(0, to, size);
}

inline void MI_CpuClear32(void* to, u32 size)
{
    MIi_CpuClear32(0, to, size);
}

inline u32 MI_GetUncompressedSize(const void* header)
{
    return *(const u32*)header >> 8;
}
