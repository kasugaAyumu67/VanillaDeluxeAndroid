#include "Nitro/GxInternal.hpp"

extern "C" {
s32 GXi_DmaChannel = 3;

s32 GXi_SubBGExtPlttBanks;
u32 GXi_OBJExtPlttAddress;
s32 GXi_OBJExtPlttBanks;
u32 GXi_BGExtPlttOffset;                // of the first palette in the banks there are
u32 GXi_BGExtPlttAddress;
s32 GXi_BGExtPlttBanks;
u32 GXi_TexAddress;
u32 GXi_TexPlttAddress;
s32 GXi_TexPlttBanks;
s32 GXi_TexBanks;
u32 GXi_TexSecondAddress;               // when the banks aren't next to each other: where the rest goes
u32 GXi_TexFirstSize;                   // and what fits in before
}

// Only what is given back can be written, so that those with Begin take the banks away for the time.

// ---------------------------------------------------------------- the large palettes

void GXS_EndLoadBGExtPltt()
{
    GXi_WaitDma();
    GX_SetBankForSubBGExtPltt(GXi_SubBGExtPlttBanks);
    GXi_SubBGExtPlttBanks = 0;
}

void GXS_LoadBGExtPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32Async(from, (void*)(GX_LCDC_VRAM_H + offset), size);
}

void GXS_BeginLoadBGExtPltt()
{
    GXi_SubBGExtPlttBanks = GX_ResetBankForSubBGExtPltt();
}

void GX_EndLoadOBJExtPltt()
{
    GXi_WaitDma();
    GX_SetBankForOBJExtPltt(GXi_OBJExtPlttBanks);
    GXi_OBJExtPlttBanks = 0;
    GXi_OBJExtPlttAddress = 0;
}

void GX_LoadOBJExtPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32Async(from, (void*)(GXi_OBJExtPlttAddress + offset), size);
}

void GX_BeginLoadOBJExtPltt()
{
    GXi_OBJExtPlttBanks = GX_ResetBankForOBJExtPltt();
    switch (GXi_OBJExtPlttBanks) {
    case GX_VRAM_F:
        GXi_OBJExtPlttAddress = GX_LCDC_VRAM_F;
        break;
    case GX_VRAM_G:
        GXi_OBJExtPlttAddress = GX_LCDC_VRAM_G;
        break;
    }
}

void GX_EndLoadBGExtPltt()
{
    GXi_WaitDma();
    GX_SetBankForBGExtPltt(GXi_BGExtPlttBanks);
    GXi_BGExtPlttBanks = 0;
    GXi_BGExtPlttAddress = 0;
    GXi_BGExtPlttOffset = 0;
}

void GX_LoadBGExtPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32Async(from, (void*)(GXi_BGExtPlttAddress + offset - GXi_BGExtPlttOffset), size);
}

void GX_BeginLoadBGExtPltt()
{
    GXi_BGExtPlttBanks = GX_ResetBankForBGExtPltt();
    switch (GXi_BGExtPlttBanks) {
    case GX_VRAM_E:
        GXi_BGExtPlttAddress = GX_LCDC_VRAM_E;
        GXi_BGExtPlttOffset = 0;
        break;
    case GX_VRAM_G:
        GXi_BGExtPlttAddress = GX_LCDC_VRAM_G;
        GXi_BGExtPlttOffset = 0x4000;
        break;
    case GX_VRAM_F:
    case GX_VRAM_F | GX_VRAM_G:
        GXi_BGExtPlttAddress = GX_LCDC_VRAM_F;
        GXi_BGExtPlttOffset = 0;
        break;
    }
}

// ---------------------------------------------------------------- the 2D engines' tiles, maps, sprites and palettes

void GX_LoadBG1Char(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32(from, (u8*)G2_GetBG1CharPtr() + offset, size);
}

void GXS_LoadBG0Char(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32(from, (u8*)G2S_GetBG0CharPtr() + offset, size);
}

void GXS_LoadBG3Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2S_GetBG3ScrPtr() + offset, size);
}

void GX_LoadBG3Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2_GetBG3ScrPtr() + offset, size);
}

void GXS_LoadBG2Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2S_GetBG2ScrPtr() + offset, size);
}

void GX_LoadBG2Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2_GetBG2ScrPtr() + offset, size);
}

void GX_LoadBG1Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2_GetBG1ScrPtr() + offset, size);
}

void GXS_LoadBG0Scr(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (u8*)G2S_GetBG0ScrPtr() + offset, size);
}

void GXS_LoadOBJ(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32(from, (void*)(GXS_VRAM_OBJ + offset), size);
}

void GXS_LoadOAM(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32(from, (void*)(GXS_OAM + offset), size);
}

void GX_LoadOAM(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32(from, (void*)(GX_OAM + offset), size);
}

void GXS_LoadOBJPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (void*)(GXS_OBJ_PLTT + offset), size);
}

void GX_LoadOBJPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (void*)(GX_OBJ_PLTT + offset), size);
}

void GXS_LoadBGPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (void*)(GXS_PLTT + offset), size);
}

void GX_LoadBGPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy16(from, (void*)(GX_PLTT + offset), size);
}

// ---------------------------------------------------------------- textures

#define IN_4K(address) ((address) >> 12)

// By the banks E, F and G.
extern "C" const u16 GXi_TexPlttAddresses[8] = {
    0,
    IN_4K(GX_LCDC_VRAM_E),
    IN_4K(GX_LCDC_VRAM_F),
    IN_4K(GX_LCDC_VRAM_E),
    IN_4K(GX_LCDC_VRAM_G),
    0,                                  // E and G have a hole between them
    IN_4K(GX_LCDC_VRAM_F),
    IN_4K(GX_LCDC_VRAM_E)
};

struct GXTexPlace {                     // in 4 KB
    u16 address;
    u16 secondAddress;
    u16 firstSize;
};

// By the banks A to D.
extern "C" const GXTexPlace GXi_TexPlaces[16] = {
    { 0, 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_B), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_C), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), IN_4K(GX_LCDC_VRAM_C), IN_4K(0x20000) },
    { IN_4K(GX_LCDC_VRAM_B), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_D), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), IN_4K(GX_LCDC_VRAM_D), IN_4K(0x20000) },
    { IN_4K(GX_LCDC_VRAM_B), IN_4K(GX_LCDC_VRAM_D), IN_4K(0x20000) },
    { IN_4K(GX_LCDC_VRAM_A), IN_4K(GX_LCDC_VRAM_D), IN_4K(0x40000) },
    { IN_4K(GX_LCDC_VRAM_C), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), IN_4K(GX_LCDC_VRAM_C), IN_4K(0x20000) },
    { IN_4K(GX_LCDC_VRAM_B), 0, 0 },
    { IN_4K(GX_LCDC_VRAM_A), 0, 0 }
};

void GX_EndLoadTexPltt()
{
    GXi_WaitDma();
    GX_SetBankForTexPltt(GXi_TexPlttBanks);
    GXi_TexPlttBanks = 0;
    GXi_TexPlttAddress = 0;
}

void GX_LoadTexPltt(const void* from, u32 offset, u32 size)
{
    GXi_DmaCopy32Async(from, (void*)(GXi_TexPlttAddress + offset), size);
}

void GX_BeginLoadTexPltt()
{
    GXi_TexPlttBanks = GX_ResetBankForTexPltt();
    GXi_TexPlttAddress = GXi_TexPlttAddresses[GXi_TexPlttBanks >> 4] << 12;
}

void GX_EndLoadTex()
{
    GXi_WaitDma();
    GX_SetBankForTex(GXi_TexBanks);
    GXi_TexFirstSize = 0;
    GXi_TexSecondAddress = 0;
    GXi_TexAddress = 0;
    GXi_TexBanks = 0;
}

void GX_LoadTex(const void* from, u32 offset, u32 size)
{
    void* to;
    if (GXi_TexSecondAddress == 0)
        to = (void*)(GXi_TexAddress + offset);
    else if (offset + size < GXi_TexFirstSize)
        to = (void*)(GXi_TexAddress + offset);
    else if (offset >= GXi_TexFirstSize)
        to = (void*)(GXi_TexSecondAddress + offset - GXi_TexFirstSize);
    else {
        u32 firstSize = GXi_TexFirstSize - offset;
        to = (void*)GXi_TexSecondAddress;
        GXi_DmaCopy32(from, (void*)(GXi_TexAddress + offset), firstSize);
        from = (const u8*)from + firstSize;
        size -= firstSize;
    }
    GXi_DmaCopy32Async(from, to, size);
}

void GX_BeginLoadTex()
{
    GXi_TexBanks = GX_ResetBankForTex();
    GXi_TexAddress = GXi_TexPlaces[GXi_TexBanks].address << 12;
    GXi_TexSecondAddress = GXi_TexPlaces[GXi_TexBanks].secondAddress << 12;
    GXi_TexFirstSize = GXi_TexPlaces[GXi_TexBanks].firstSize << 12;
}
