#include "Nitro/GxInternal.hpp"

extern "C" {
GXVRamBanks GXi_Banks;
u16 GXi_VRamLockID;
}

u32 GX_GetSizeOfTexPltt()
{
    return GX_GetSizeOfX_(GXi_Banks.texPltt);
}

u32 GX_GetSizeOfX_(s32 banks)
{
    u32 size = 0;
    if (banks & GX_VRAM_A)
        size += 0x20000;
    if (banks & GX_VRAM_B)
        size += 0x20000;
    if (banks & GX_VRAM_C)
        size += 0x20000;
    if (banks & GX_VRAM_D)
        size += 0x20000;
    if (banks & GX_VRAM_E)
        size += 0x10000;
    if (banks & GX_VRAM_F)
        size += 0x4000;
    if (banks & GX_VRAM_G)
        size += 0x4000;
    if (banks & GX_VRAM_H)
        size += 0x8000;
    if (banks & GX_VRAM_I)
        size += 0x4000;
    return size;
}

u32 GX_GetBankForSubOBJ()
{
    return GXi_Banks.subOBJ;
}

u32 GX_GetBankForSubBG()
{
    return GXi_Banks.subBG;
}

u32 GX_GetBankForTex()
{
    return GXi_Banks.tex;
}

// ---------------------------------------------------------------- turning off

u32 GX_DisableBankForSubOBJExtPltt()
{
    REG_DB_DISPCNT &= ~GX_DISPCNT_OBJ_EXT_PLTT;
    return GXi_DisableBanks(&GXi_Banks.subOBJExtPltt);
}

u32 GX_DisableBankForSubBGExtPltt()
{
    REG_DB_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
    return GXi_DisableBanks(&GXi_Banks.subBGExtPltt);
}

u32 GX_DisableBankForSubOBJ()
{
    return GXi_DisableBanks(&GXi_Banks.subOBJ);
}

u32 GX_DisableBankForSubBG()
{
    return GXi_DisableBanks(&GXi_Banks.subBG);
}

u32 GX_DisableBankForLCDC()
{
    return GXi_DisableBanks(&GXi_Banks.lcdc);
}

u32 GX_DisableBankForARM7()
{
    return GXi_DisableBanks(&GXi_Banks.arm7);
}

u32 GX_DisableBankForClearImage()
{
    return GXi_DisableBanks(&GXi_Banks.clearImage);
}

u32 GX_DisableBankForTexPltt()
{
    return GXi_DisableBanks(&GXi_Banks.texPltt);
}

u32 GX_DisableBankForTex()
{
    return GXi_DisableBanks(&GXi_Banks.tex);
}

u32 GX_DisableBankForOBJExtPltt()
{
    REG_DISPCNT &= ~GX_DISPCNT_OBJ_EXT_PLTT;
    return GXi_DisableBanks(&GXi_Banks.objExtPltt);
}

u32 GX_DisableBankForBGExtPltt()
{
    REG_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
    return GXi_DisableBanks(&GXi_Banks.bgExtPltt);
}

u32 GX_DisableBankForOBJ()
{
    return GXi_DisableBanks(&GXi_Banks.obj);
}

u32 GX_DisableBankForBG()
{
    return GXi_DisableBanks(&GXi_Banks.bg);
}

u32 GXi_DisableBanks(u16* use)
{
    u16 banks = *use;
    *use = 0;
    if (banks & GX_VRAM_A)
        REG_VRAMCNT_A = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_B)
        REG_VRAMCNT_B = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_C)
        REG_VRAMCNT_C = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_D)
        REG_VRAMCNT_D = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_E)
        REG_VRAMCNT_E = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_F)
        REG_VRAMCNT_F = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_G)
        REG_VRAMCNT_G = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_H)
        REG_VRAMCNT_H = GX_VRAMCNT_OFF;
    if (banks & GX_VRAM_I)
        REG_VRAMCNT_I = GX_VRAMCNT_OFF;
    OSi_UnlockVram(banks, GXi_VRamLockID);
    return banks;
}

// ---------------------------------------------------------------- giving back

u32 GX_ResetBankForSubOBJExtPltt()
{
    REG_DB_DISPCNT &= ~GX_DISPCNT_OBJ_EXT_PLTT;
    return GXi_ResetBanks(&GXi_Banks.subOBJExtPltt);
}

u32 GX_ResetBankForSubBGExtPltt()
{
    REG_DB_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
    return GXi_ResetBanks(&GXi_Banks.subBGExtPltt);
}

u32 GX_ResetBankForSubOBJ()
{
    return GXi_ResetBanks(&GXi_Banks.subOBJ);
}

u32 GX_ResetBankForSubBG()
{
    return GXi_ResetBanks(&GXi_Banks.subBG);
}

u32 GX_ResetBankForClearImage()
{
    return GXi_ResetBanks(&GXi_Banks.clearImage);
}

u32 GX_ResetBankForTexPltt()
{
    return GXi_ResetBanks(&GXi_Banks.texPltt);
}

u32 GX_ResetBankForTex()
{
    return GXi_ResetBanks(&GXi_Banks.tex);
}

u32 GX_ResetBankForOBJExtPltt()
{
    REG_DISPCNT &= ~GX_DISPCNT_OBJ_EXT_PLTT;
    return GXi_ResetBanks(&GXi_Banks.objExtPltt);
}

u32 GX_ResetBankForBGExtPltt()
{
    REG_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
    return GXi_ResetBanks(&GXi_Banks.bgExtPltt);
}

u32 GX_ResetBankForOBJ()
{
    return GXi_ResetBanks(&GXi_Banks.obj);
}

u32 GX_ResetBankForBG()
{
    return GXi_ResetBanks(&GXi_Banks.bg);
}

u32 GXi_ResetBanks(u16* use)
{
    u16 banks = *use;
    *use = 0;
    GXi_Banks.lcdc |= banks;
    GX_VRAMCNT_SetLCDC_(banks);
    return banks;
}

// ---------------------------------------------------------------- giving to a use

// What the use had before and doesn't get again is free. GX_VRAMCNT_SetLCDC_ comes once the others are set.
static inline void setBanks(u16& use, s32 banks)
{
    u16 before = use;
    use = banks;
    GXi_Banks.lcdc = ~banks & (GXi_Banks.lcdc | before);
}

void GX_SetBankForSubBGExtPltt(s32 banks)
{
    setBanks(GXi_Banks.subBGExtPltt, banks);
    switch (banks) {
    case 0:
        REG_DB_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
        break;
    case GX_VRAM_H:
        REG_DB_DISPCNT |= GX_DISPCNT_BG_EXT_PLTT;
        REG_VRAMCNT_H = GX_VRAMCNT_H_SUB_BG_EXT_PLTT;
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForSubOBJ(s32 banks)
{
    setBanks(GXi_Banks.subOBJ, banks);
    switch (banks) {
    case GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_D_SUB_OBJ;
        break;
    case GX_VRAM_I:
        REG_VRAMCNT_I = GX_VRAMCNT_I_SUB_OBJ;
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForSubBG(s32 banks)
{
    setBanks(GXi_Banks.subBG, banks);
    switch (banks) {
    case GX_VRAM_C:
        REG_VRAMCNT_C = GX_VRAMCNT_C_SUB_BG;
        break;
    case GX_VRAM_H | GX_VRAM_I:
        REG_VRAMCNT_I = GX_VRAMCNT_I_SUB_BG;
        // fall through
    case GX_VRAM_H:
        REG_VRAMCNT_H = GX_VRAMCNT_H_SUB_BG;
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForLCDC(s32 banks)
{
    GXi_Banks.lcdc |= banks;
    GX_VRAMCNT_SetLCDC_(banks);
}

void GX_SetBankForTexPltt(s32 banks)
{
    setBanks(GXi_Banks.texPltt, banks);
    switch (banks) {
    case GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_TEX_PLTT(1);
        // fall through
    case GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_TEX_PLTT(0);
        break;
    case GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_TEX_PLTT(0);
        break;
    case GX_VRAM_E | GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_TEX_PLTT(3);
        // fall through
    case GX_VRAM_E | GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_TEX_PLTT(2);
        // fall through
    case GX_VRAM_E:
        REG_VRAMCNT_E = GX_VRAMCNT_TEX_PLTT(0);
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForTex(s32 banks)
{
    setBanks(GXi_Banks.tex, banks);
    if (banks == 0) {
        G3X_Texture(false);
    } else {
        G3X_Texture(true);
        switch (banks) {
        case GX_VRAM_A | GX_VRAM_C:
            REG_VRAMCNT_A = GX_VRAMCNT_TEX(0);
            REG_VRAMCNT_C = GX_VRAMCNT_TEX(1);
            break;
        case GX_VRAM_A | GX_VRAM_D:
            REG_VRAMCNT_A = GX_VRAMCNT_TEX(0);
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(1);
            break;
        case GX_VRAM_B | GX_VRAM_D:
            REG_VRAMCNT_B = GX_VRAMCNT_TEX(0);
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(1);
            break;
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_D:
            REG_VRAMCNT_A = GX_VRAMCNT_TEX(0);
            REG_VRAMCNT_B = GX_VRAMCNT_TEX(1);
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(2);
            break;
        case GX_VRAM_A | GX_VRAM_C | GX_VRAM_D:
            REG_VRAMCNT_A = GX_VRAMCNT_TEX(0);
            REG_VRAMCNT_C = GX_VRAMCNT_TEX(1);
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(2);
            break;
        case GX_VRAM_D:
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(0);
            break;
        case GX_VRAM_C | GX_VRAM_D:
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(1);
            // fall through
        case GX_VRAM_C:
            REG_VRAMCNT_C = GX_VRAMCNT_TEX(0);
            break;
        case GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(2);
            // fall through
        case GX_VRAM_B | GX_VRAM_C:
            REG_VRAMCNT_C = GX_VRAMCNT_TEX(1);
            // fall through
        case GX_VRAM_B:
            REG_VRAMCNT_B = GX_VRAMCNT_TEX(0);
            break;
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
            REG_VRAMCNT_D = GX_VRAMCNT_TEX(3);
            // fall through
        case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C:
            REG_VRAMCNT_C = GX_VRAMCNT_TEX(2);
            // fall through
        case GX_VRAM_A | GX_VRAM_B:
            REG_VRAMCNT_B = GX_VRAMCNT_TEX(1);
            // fall through
        case GX_VRAM_A:
            REG_VRAMCNT_A = GX_VRAMCNT_TEX(0);
            break;
        }
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForOBJExtPltt(s32 banks)
{
    setBanks(GXi_Banks.objExtPltt, banks);
    switch (banks) {
    case 0:
        REG_DISPCNT &= ~GX_DISPCNT_OBJ_EXT_PLTT;
        break;
    case GX_VRAM_F:
        REG_DISPCNT |= GX_DISPCNT_OBJ_EXT_PLTT;
        REG_VRAMCNT_F = GX_VRAMCNT_OBJ_EXT_PLTT;
        break;
    case GX_VRAM_G:
        REG_DISPCNT |= GX_DISPCNT_OBJ_EXT_PLTT;
        REG_VRAMCNT_G = GX_VRAMCNT_OBJ_EXT_PLTT;
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForBGExtPltt(s32 banks)
{
    setBanks(GXi_Banks.bgExtPltt, banks);
    switch (banks) {
    case 0:
        REG_DISPCNT &= ~GX_DISPCNT_BG_EXT_PLTT;
        break;
    case GX_VRAM_E:
        REG_DISPCNT |= GX_DISPCNT_BG_EXT_PLTT;
        REG_VRAMCNT_E = GX_VRAMCNT_BG_EXT_PLTT(0);
        break;
    case GX_VRAM_G:
        REG_DISPCNT |= GX_DISPCNT_BG_EXT_PLTT;
        REG_VRAMCNT_G = GX_VRAMCNT_BG_EXT_PLTT(1);
        break;
    case GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_BG_EXT_PLTT(1);
        // fall through
    case GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_BG_EXT_PLTT(0);
        REG_DISPCNT |= GX_DISPCNT_BG_EXT_PLTT;
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForOBJ(s32 banks)
{
    setBanks(GXi_Banks.obj, banks);
    switch (banks) {
    case GX_VRAM_A | GX_VRAM_B:
        REG_VRAMCNT_B = GX_VRAMCNT_OBJ(1);
        // fall through
    case GX_VRAM_A:
        REG_VRAMCNT_A = GX_VRAMCNT_OBJ(0);
        break;
    case GX_VRAM_B:
        REG_VRAMCNT_B = GX_VRAMCNT_OBJ(0);
        break;
    case GX_VRAM_E | GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_OBJ(3);
        // fall through
    case GX_VRAM_E | GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_OBJ(2);
        // fall through
    case GX_VRAM_E:
        REG_VRAMCNT_E = GX_VRAMCNT_OBJ(0);
        break;
    case GX_VRAM_E | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_OBJ(2);
        REG_VRAMCNT_E = GX_VRAMCNT_OBJ(0);
        break;
    case GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_OBJ(1);
        // fall through
    case GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_OBJ(0);
        break;
    case GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_OBJ(0);
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_SetBankForBG(s32 banks)
{
    setBanks(GXi_Banks.bg, banks);
    switch (banks) {
    case GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_C | GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_BG(1);
        // fall through
    case GX_VRAM_C:
        REG_VRAMCNT_C = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_BG(2);
        // fall through
    case GX_VRAM_B | GX_VRAM_C:
        REG_VRAMCNT_C = GX_VRAMCNT_BG(1);
        // fall through
    case GX_VRAM_B:
        REG_VRAMCNT_B = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C | GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_BG(3);
        // fall through
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_C:
        REG_VRAMCNT_C = GX_VRAMCNT_BG(2);
        // fall through
    case GX_VRAM_A | GX_VRAM_B:
        REG_VRAMCNT_B = GX_VRAMCNT_BG(1);
        // fall through
    case GX_VRAM_A:
        REG_VRAMCNT_A = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_A | GX_VRAM_B | GX_VRAM_D:
        REG_VRAMCNT_A = GX_VRAMCNT_BG(0);
        REG_VRAMCNT_B = GX_VRAMCNT_BG(1);
        REG_VRAMCNT_D = GX_VRAMCNT_BG(2);
        break;
    case GX_VRAM_A | GX_VRAM_C | GX_VRAM_D:
        REG_VRAMCNT_D = GX_VRAMCNT_BG(2);
        // fall through
    case GX_VRAM_A | GX_VRAM_C:
        REG_VRAMCNT_A = GX_VRAMCNT_BG(0);
        REG_VRAMCNT_C = GX_VRAMCNT_BG(1);
        break;
    case GX_VRAM_A | GX_VRAM_D:
        REG_VRAMCNT_A = GX_VRAMCNT_BG(0);
        REG_VRAMCNT_D = GX_VRAMCNT_BG(1);
        break;
    case GX_VRAM_B | GX_VRAM_D:
        REG_VRAMCNT_B = GX_VRAMCNT_BG(0);
        REG_VRAMCNT_D = GX_VRAMCNT_BG(1);
        break;
    case GX_VRAM_E | GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_BG(3);
        // fall through
    case GX_VRAM_E | GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_BG(2);
        // fall through
    case GX_VRAM_E:
        REG_VRAMCNT_E = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_E | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_BG(2);
        REG_VRAMCNT_E = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_F | GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_BG(1);
        // fall through
    case GX_VRAM_F:
        REG_VRAMCNT_F = GX_VRAMCNT_BG(0);
        break;
    case GX_VRAM_G:
        REG_VRAMCNT_G = GX_VRAMCNT_BG(0);
        break;
    }
    GX_VRAMCNT_SetLCDC_(GXi_Banks.lcdc);
}

void GX_VRAMCNT_SetLCDC_(s32 banks)
{
    if (banks & GX_VRAM_A)
        REG_VRAMCNT_A = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_B)
        REG_VRAMCNT_B = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_C)
        REG_VRAMCNT_C = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_D)
        REG_VRAMCNT_D = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_E)
        REG_VRAMCNT_E = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_F)
        REG_VRAMCNT_F = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_G)
        REG_VRAMCNT_G = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_H)
        REG_VRAMCNT_H = GX_VRAMCNT_LCDC;
    if (banks & GX_VRAM_I)
        REG_VRAMCNT_I = GX_VRAMCNT_LCDC;
}
