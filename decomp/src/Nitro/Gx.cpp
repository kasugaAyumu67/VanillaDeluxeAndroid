#include "Nitro/GxInternal.hpp"

#define GX_DISPSTAT_V_BLANK_INTR 8
#define GX_DISPSTAT_H_BLANK_INTR 0x10

extern "C" {
u16 GXi_DispMode;                       // for the time the display is on again
u16 GXi_IsDispOn = true;
}

void GXx_SetMasterBrightness_(u32 reg, s32 brightness)
{
    if (brightness == 0)
        GX_REG16(reg) = 0;
    else if (brightness > 0)
        GX_REG16(reg) = 0x4000 | brightness;
    else
        GX_REG16(reg) = 0x8000 | -brightness;
}

void GXS_SetGraphicsMode(s32 bgMode)
{
    REG_DB_DISPCNT = (REG_DB_DISPCNT & ~7) | bgMode;
}

void GX_SetGraphicsMode(s32 dispMode, s32 bgMode, s32 bg0As)
{
    u32 control = REG_DISPCNT & ~0xF000F;
    GXi_DispMode = dispMode;
    if (!GXi_IsDispOn)
        dispMode = GX_DISPMODE_OFF;
    REG_DISPCNT = control | dispMode << 16 | bgMode | bg0As << 3;
    if (GXi_DispMode == GX_DISPMODE_OFF)
        GXi_IsDispOn = false;
}

void GX_DispOn()
{
    GXi_IsDispOn = true;
    if (GXi_DispMode != GX_DISPMODE_OFF)
        REG_DISPCNT = (REG_DISPCNT & ~0x30000) | GXi_DispMode << 16;
    else
        REG_DISPCNT |= GX_DISPMODE_GRAPHICS << 16;
}

s32 GX_VBlankIntr(s32 enable)
{
    s32 before = REG_DISPSTAT & GX_DISPSTAT_V_BLANK_INTR;
    if (enable)
        REG_DISPSTAT |= GX_DISPSTAT_V_BLANK_INTR;
    else
        REG_DISPSTAT &= ~GX_DISPSTAT_V_BLANK_INTR;
    return before;
}

s32 GX_HBlankIntr(s32 enable)
{
    s32 before = REG_DISPSTAT & GX_DISPSTAT_H_BLANK_INTR;
    if (enable)
        REG_DISPSTAT |= GX_DISPSTAT_H_BLANK_INTR;
    else
        REG_DISPSTAT &= ~GX_DISPSTAT_H_BLANK_INTR;
    return before;
}
