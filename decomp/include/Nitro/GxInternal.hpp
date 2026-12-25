#pragma once

// What the parts of the graphics library share among themselves.
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

#define REG_VRAMCNT_A GX_REG8(0x04000240)
#define REG_VRAMCNT_B GX_REG8(0x04000241)
#define REG_VRAMCNT_C GX_REG8(0x04000242)
#define REG_VRAMCNT_D GX_REG8(0x04000243)
#define REG_VRAMCNT_E GX_REG8(0x04000244)
#define REG_VRAMCNT_F GX_REG8(0x04000245)
#define REG_VRAMCNT_G GX_REG8(0x04000246)
#define REG_VRAMCNT_H GX_REG8(0x04000248)
#define REG_VRAMCNT_I GX_REG8(0x04000249)

// What a bank is for. The slot is its place there: in banks of 0x20000 bytes for A to D; F and G have 0x4000 bytes and
// count 0, 0x4000, 0x10000 and 0x14000.
#define GX_VRAMCNT_OFF 0
#define GX_VRAMCNT_LCDC 0x80
#define GX_VRAMCNT_BG(slot) (0x81 | (slot) << 3)
#define GX_VRAMCNT_OBJ(slot) (0x82 | (slot) << 3)
#define GX_VRAMCNT_TEX(slot) (0x83 | (slot) << 3)               // A to D
#define GX_VRAMCNT_TEX_PLTT(slot) (0x83 | (slot) << 3)          // E to G
#define GX_VRAMCNT_BG_EXT_PLTT(slot) (0x84 | (slot) << 3)       // E to G
#define GX_VRAMCNT_OBJ_EXT_PLTT 0x85                            // F and G
#define GX_VRAMCNT_C_SUB_BG 0x84
#define GX_VRAMCNT_D_SUB_OBJ 0x84
#define GX_VRAMCNT_H_SUB_BG 0x81
#define GX_VRAMCNT_H_SUB_BG_EXT_PLTT 0x82
#define GX_VRAMCNT_I_SUB_BG 0x81
#define GX_VRAMCNT_I_SUB_OBJ 0x82

#define GX_DISPCNT_BG_EXT_PLTT 0x40000000
#define GX_DISPCNT_OBJ_EXT_PLTT 0x80000000

// Where the CPU sees the banks that nothing else uses.
#define GX_LCDC_VRAM_A 0x06800000
#define GX_LCDC_VRAM_B 0x06820000
#define GX_LCDC_VRAM_C 0x06840000
#define GX_LCDC_VRAM_D 0x06860000
#define GX_LCDC_VRAM_E 0x06880000
#define GX_LCDC_VRAM_F 0x06890000
#define GX_LCDC_VRAM_G 0x06894000
#define GX_LCDC_VRAM_H 0x06898000

struct GXVRamBanks {                    // which each use has, GXVRam
    u16 lcdc;
    u16 bg;
    u16 obj;
    u16 arm7;
    u16 tex;
    u16 texPltt;
    u16 clearImage;
    u16 bgExtPltt;
    u16 objExtPltt;
    u16 subBG;
    u16 subOBJ;
    u16 subBGExtPltt;
    u16 subOBJExtPltt;
};

#define GX_DMA_NOT_USED (-1)

extern "C" {
extern GXVRamBanks GXi_Banks;
extern u16 GXi_VRamLockID;
extern s32 GXi_DmaChannel;              // for the copies to video memory

void GX_VRAMCNT_SetLCDC_(s32 banks);
u32 GXi_ResetBanks(u16* use);
u32 GXi_DisableBanks(u16* use);
u32 GX_GetSizeOfX_(s32 banks);
void GX_SendFifo48B(const void* from, volatile u32* to);
void GXi_NopClearFifo128_(volatile u32* fifo);
void OSi_UnlockVram(u16 banks, u16 lockID);
}

// Starting the DMA for a few bytes takes longer than copying them.
#define GX_DMA_COPY32_MORE_THAN 0x30
#define GX_DMA_COPY16_MORE_THAN 0x1C

inline void GXi_DmaCopy32(const void* from, void* to, u32 size)
{
    if (GXi_DmaChannel != GX_DMA_NOT_USED && size > GX_DMA_COPY32_MORE_THAN)
        MI_DmaCopy32(GXi_DmaChannel, from, to, size);
    else
        MIi_CpuCopy32(from, to, size);
}

inline void GXi_DmaCopy16(const void* from, void* to, u32 size)
{
    if (GXi_DmaChannel != GX_DMA_NOT_USED && size > GX_DMA_COPY16_MORE_THAN)
        MI_DmaCopy16(GXi_DmaChannel, from, to, size);
    else
        MIi_CpuCopy16(from, to, size);
}

inline void GXi_DmaCopy32Async(const void* from, void* to, u32 size)
{
    if (GXi_DmaChannel != GX_DMA_NOT_USED)
        MI_DmaCopy32Async(GXi_DmaChannel, from, to, size, NULL, NULL);
    else
        MIi_CpuCopy32(from, to, size);
}

inline void GXi_WaitDma()
{
    if (GXi_DmaChannel != GX_DMA_NOT_USED)
        MI_WaitDma(GXi_DmaChannel);
}
