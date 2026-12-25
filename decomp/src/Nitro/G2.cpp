#include "Nitro/Gx.hpp"

#define BG_MODE(displayControl) ((displayControl) & 7)
#define IS_BITMAP(control) ((control) & 0x80)      // for the backgrounds that can turn and be one
#define CHAR_BASE(control) ((((control) & 0x3C) >> 2) * 0x4000)
#define SCR_BASE(control) ((((control) & 0x1F00) >> 8) * 0x800)
#define BITMAP_BASE(control) ((((control) & 0x1F00) >> 8) * 0x4000)

// What GX_SetBGCharOffset and GX_SetBGScrOffset set, for all the main engine's backgrounds.
static inline u32 getCharOffset() { return ((REG_DISPCNT & 0x07000000) >> 24) * 0x10000; }
static inline u32 getScrOffset() { return ((REG_DISPCNT & 0x38000000) >> 27) * 0x10000; }

// ---------------------------------------------------------------- tiles

void* G2S_GetBG3CharPtr()
{
    s32 mode = BG_MODE(REG_DB_DISPCNT);
    u32 control = REG_DB_BG3CNT;
    if (mode < 3 || (mode < 6 && !IS_BITMAP(control)))
        return (void*)(GXS_VRAM_BG + CHAR_BASE(control));
    return NULL;
}

void* G2_GetBG3CharPtr()
{
    s32 mode = BG_MODE(REG_DISPCNT);
    u32 control = REG_BG3CNT;
    if (mode < 3 || (mode < 6 && !IS_BITMAP(control)))
        return (void*)(GX_VRAM_BG + getCharOffset() + CHAR_BASE(control));
    return NULL;
}

void* G2S_GetBG2CharPtr()
{
    s32 mode = BG_MODE(REG_DB_DISPCNT);
    u32 control = REG_DB_BG2CNT;
    if (mode < 5 || !IS_BITMAP(control))
        return (void*)(GXS_VRAM_BG + CHAR_BASE(control));
    return NULL;
}

void* G2_GetBG2CharPtr()
{
    s32 mode = BG_MODE(REG_DISPCNT);
    u32 control = REG_BG2CNT;
    if (mode < 5 || !IS_BITMAP(control))
        return (void*)(GX_VRAM_BG + getCharOffset() + CHAR_BASE(control));
    return NULL;
}

void* G2S_GetBG1CharPtr()
{
    return (void*)(GXS_VRAM_BG + CHAR_BASE(REG_DB_BG1CNT));
}

void* G2_GetBG1CharPtr()
{
    return (void*)(GX_VRAM_BG + getCharOffset() + CHAR_BASE(REG_BG1CNT));
}

void* G2S_GetBG0CharPtr()
{
    return (void*)(GXS_VRAM_BG + CHAR_BASE(REG_DB_BG0CNT));
}

void* G2_GetBG0CharPtr()
{
    return (void*)(GX_VRAM_BG + getCharOffset() + CHAR_BASE(REG_BG0CNT));
}

// ---------------------------------------------------------------- maps, or the bitmap

void* G2S_GetBG3ScrPtr()
{
    u32 control = REG_DB_BG3CNT;
    switch (BG_MODE(REG_DB_DISPCNT)) {
    case 0:
    case 1:
    case 2:
        return (void*)(GXS_VRAM_BG + SCR_BASE(control));
    case 3:
    case 4:
    case 5:
        if (IS_BITMAP(control))
            return (void*)(GXS_VRAM_BG + BITMAP_BASE(control));
        return (void*)(GXS_VRAM_BG + SCR_BASE(control));
    }
    return NULL;
}

void* G2_GetBG3ScrPtr()
{
    u32 control = REG_BG3CNT;
    u32 offset = getScrOffset();
    switch (BG_MODE(REG_DISPCNT)) {
    case 0:
    case 1:
    case 2:
        return (void*)(GX_VRAM_BG + offset + SCR_BASE(control));
    case 3:
    case 4:
    case 5:
        if (IS_BITMAP(control))
            return (void*)(GX_VRAM_BG + BITMAP_BASE(control));
        return (void*)(GX_VRAM_BG + offset + SCR_BASE(control));
    }
    return NULL;
}

void* G2S_GetBG2ScrPtr()
{
    u32 control = REG_DB_BG2CNT;
    switch (BG_MODE(REG_DB_DISPCNT)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (void*)(GXS_VRAM_BG + SCR_BASE(control));
    case 5:
        if (IS_BITMAP(control))
            return (void*)(GXS_VRAM_BG + BITMAP_BASE(control));
        return (void*)(GXS_VRAM_BG + SCR_BASE(control));
    }
    return NULL;
}

void* G2_GetBG2ScrPtr()
{
    u32 control = REG_BG2CNT;
    u32 offset = getScrOffset();
    switch (BG_MODE(REG_DISPCNT)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (void*)(GX_VRAM_BG + offset + SCR_BASE(control));
    case 5:
        if (IS_BITMAP(control))
            return (void*)(GX_VRAM_BG + BITMAP_BASE(control));
        return (void*)(GX_VRAM_BG + offset + SCR_BASE(control));
    case 6:                             // the large bitmap
        return (void*)GX_VRAM_BG;
    }
    return NULL;
}

void* G2S_GetBG1ScrPtr()
{
    return (void*)(GXS_VRAM_BG + SCR_BASE(REG_DB_BG1CNT));
}

void* G2_GetBG1ScrPtr()
{
    return (void*)(GX_VRAM_BG + getScrOffset() + SCR_BASE(REG_BG1CNT));
}

void* G2S_GetBG0ScrPtr()
{
    return (void*)(GXS_VRAM_BG + SCR_BASE(REG_DB_BG0CNT));
}

void* G2_GetBG0ScrPtr()
{
    return (void*)(GX_VRAM_BG + getScrOffset() + SCR_BASE(REG_BG0CNT));
}

// ---------------------------------------------------------------- blending and turning

#define BLDCNT_ALPHA 0x40
#define BLDCNT_BRIGHTER 0x80
#define BLDCNT_DARKER 0xC0
#define BLDY_OFFSET 4                   // from BLDCNT

void G2x_SetBlendBrightness_(u32 reg, s32 planes, s32 brightness)
{
    if (brightness < 0) {
        GX_REG16(reg) = planes | BLDCNT_DARKER;
        GX_REG16(reg + BLDY_OFFSET) = -brightness;
    } else {
        GX_REG16(reg) = planes | BLDCNT_BRIGHTER;
        GX_REG16(reg + BLDY_OFFSET) = brightness;
    }
}

void G2x_SetBlendAlpha_(u32 reg, s32 plane1, s32 plane2, s32 ev1, s32 ev2)
{
    GX_REG32(reg) = plane1 | BLDCNT_ALPHA | plane2 << 8 | (ev1 | ev2 << 8) << 16;
}

// The hardware's numbers have 8 binary places.
static inline u32 toMatrixParameters(fx32 left, fx32 right)
{
    return (u16)(left >> 4) | (u32)(u16)(right >> 4) << 16;
}

void G2x_SetBGyAffine_(u32 reg, const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y)
{
    GX_REG32(reg) = toMatrixParameters(matrix->m[0][0], matrix->m[0][1]);
    GX_REG32(reg + 4) = toMatrixParameters(matrix->m[1][0], matrix->m[1][1]);
    s32 fromCenterX = x - centerX;
    s32 fromCenterY = y - centerY;
    fx32 startX = matrix->m[0][0] * fromCenterX + matrix->m[0][1] * fromCenterY + (centerX << 12);
    fx32 startY = matrix->m[1][0] * fromCenterX + matrix->m[1][1] * fromCenterY + (centerY << 12);
    GX_REG32(reg + 8) = startX >> 4;
    GX_REG32(reg + 12) = startY >> 4;
}
