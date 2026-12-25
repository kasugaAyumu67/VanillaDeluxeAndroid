#pragma once

// The parts of the DS SDK's graphics library the game's code uses: the 2D engines (the main one GX_/G2_, the one of the
// other screen GXS_/G2S_), video memory and the geometry engine's commands (G3_) and settings (G3X_).
#include "Nitro/Fx.hpp"

#define GX_REG8(address) (*(volatile u8*)(address))
#define GX_REG16(address) (*(volatile u16*)(address))
#define GX_REG32(address) (*(volatile u32*)(address))

#define REG_DISPCNT GX_REG32(0x04000000)
#define REG_DISPSTAT GX_REG16(0x04000004)
#define REG_VCOUNT GX_REG16(0x04000006)
#define REG_BG0CNT GX_REG16(0x04000008)
#define REG_BG1CNT GX_REG16(0x0400000A)
#define REG_BG2CNT GX_REG16(0x0400000C)
#define REG_BG3CNT GX_REG16(0x0400000E)
#define REG_BG0OFS GX_REG32(0x04000010)
#define REG_BG1OFS GX_REG32(0x04000014)
#define REG_BG2OFS GX_REG32(0x04000018)
#define REG_BG3OFS GX_REG32(0x0400001C)
#define REG_BG2PA 0x04000020            // addresses for G2x_SetBGyAffine_ and so on
#define REG_BG3PA 0x04000030
#define REG_BG3X GX_REG32(0x04000038)
#define REG_WIN0H GX_REG16(0x04000040)
#define REG_WIN1H GX_REG16(0x04000042)
#define REG_WIN0V GX_REG16(0x04000044)
#define REG_WIN1V GX_REG16(0x04000046)
#define REG_WININ GX_REG16(0x04000048)
#define REG_WINOUT GX_REG16(0x0400004A)
#define REG_MOSAIC_BG GX_REG8(0x0400004C)
#define REG_MOSAIC_OBJ GX_REG8(0x0400004D)
#define REG_BLDCNT 0x04000050
#define REG_DISP3DCNT GX_REG16(0x04000060)
#define REG_DISPCAPCNT GX_REG32(0x04000064)
#define REG_MASTER_BRIGHT 0x0400006C
#define REG_POWCNT1 GX_REG16(0x04000304)

#define REG_DB_DISPCNT GX_REG32(0x04001000)
#define REG_DB_BG0CNT GX_REG16(0x04001008)
#define REG_DB_BG1CNT GX_REG16(0x0400100A)
#define REG_DB_BG2CNT GX_REG16(0x0400100C)
#define REG_DB_BG3CNT GX_REG16(0x0400100E)
#define REG_DB_BG0OFS GX_REG32(0x04001010)
#define REG_DB_BG1OFS GX_REG32(0x04001014)
#define REG_DB_BG2OFS GX_REG32(0x04001018)
#define REG_DB_BG3OFS GX_REG32(0x0400101C)
#define REG_DB_BG2PA 0x04001020
#define REG_DB_BG3PA 0x04001030
#define REG_DB_WIN0H GX_REG16(0x04001040)
#define REG_DB_WIN1H GX_REG16(0x04001042)
#define REG_DB_WIN0V GX_REG16(0x04001044)
#define REG_DB_WIN1V GX_REG16(0x04001046)
#define REG_DB_WININ GX_REG16(0x04001048)
#define REG_DB_WINOUT GX_REG16(0x0400104A)
#define REG_DB_MOSAIC_BG GX_REG8(0x0400104C)
#define REG_DB_MOSAIC_OBJ GX_REG8(0x0400104D)
#define REG_DB_BLDCNT 0x04001050
#define REG_DB_MASTER_BRIGHT 0x0400106C

#define REG_GXFIFO GX_REG32(0x04000400)            // takes packed commands and their parameters
#define REG_GXSTAT GX_REG32(0x04000600)
#define GXSTAT_PV_STACK_LEVEL_MASK 0x1F00
#define GXSTAT_PJ_STACK_LEVEL_MASK 0x2000
#define GXSTAT_STACK_BUSY 0x4000        // it still pushes or pops
#define GXSTAT_STACK_ERROR 0x8000       // until it is written
#define GXSTAT_BUSY 0x08000000
#define GXSTAT_FIFO_IRQ_MASK 0xC0000000
#define GXSTAT_FIFO_IRQ_EMPTY 0x80000000

#define GX_PLTT 0x05000000              // the main engine's palettes: BG, 0x200 further on OBJ
#define GX_OBJ_PLTT 0x05000200
#define GXS_PLTT 0x05000400
#define GXS_OBJ_PLTT 0x05000600
#define GX_VRAM_LCDC 0x06800000
#define GX_VRAM_BG 0x06000000
#define GXS_VRAM_BG 0x06200000
#define GX_VRAM_OBJ 0x06400000
#define GXS_VRAM_OBJ 0x06600000
#define GX_OAM 0x07000000
#define GXS_OAM 0x07000400

#define GX_LCD_WIDTH 256
#define GX_LCD_HEIGHT 192

#define GX_RGB(r, g, b) ((r) | (g) << 5 | (b) << 10)
#define GX_COLOR_WHITE 0x7FFF

enum GXVRam {                           // the banks of video memory, bits
    GX_VRAM_A = 1,
    GX_VRAM_B = 2,
    GX_VRAM_C = 4,
    GX_VRAM_D = 8,
    GX_VRAM_E = 0x10,
    GX_VRAM_F = 0x20,
    GX_VRAM_G = 0x40,
    GX_VRAM_H = 0x80,
    GX_VRAM_I = 0x100,
    GX_VRAM_ALL = 0x1FF
};

enum GXDispMode {
    GX_DISPMODE_OFF,
    GX_DISPMODE_GRAPHICS
};

enum GXBG0As {
    GX_BG0_AS_2D,
    GX_BG0_AS_3D
};

enum GXPlaneMask {                      // what is shown, what a window lets through, what is blended
    GX_PLANE_NONE = 0,
    GX_PLANE_BG0 = 1,                   // the main engine's 3D picture
    GX_PLANE_BG1 = 2,
    GX_PLANE_BG2 = 4,
    GX_PLANE_BG3 = 8,
    GX_PLANE_OBJ = 0x10,
    GX_PLANE_ALL = 0x1F,
    GX_PLANE_BACKDROP = 0x20            // when blending
};

enum GXWndMask {
    GX_WND_NONE = 0,
    GX_WND_W0 = 1,
    GX_WND_W1 = 2,
    GX_WND_OBJ = 4
};

enum GXPower {                          // for GX_SetPower
    GX_POWER_2D_MAIN = 2,
    GX_POWER_RENDER = 4,
    GX_POWER_GEOMETRY = 8,
    GX_POWER_3D = GX_POWER_RENDER | GX_POWER_GEOMETRY,
    GX_POWER_2D_SUB = 0x200,
    GX_POWER_ALL_2D3D = GX_POWER_2D_MAIN | GX_POWER_3D | GX_POWER_2D_SUB
};

enum GXOamMode {
    GX_OAM_MODE_NORMAL,
    GX_OAM_MODE_XLU,                    // see-through
    GX_OAM_MODE_OBJWND,
    GX_OAM_MODE_BITMAPOBJ
};

enum GXOamEffect {
    GX_OAM_EFFECT_NONE,
    GX_OAM_EFFECT_AFFINE,
    GX_OAM_EFFECT_NODISPLAY,
    GX_OAM_EFFECT_AFFINE_DOUBLE         // in a box twice as large
};

// One of the 128 sprites. The fourth half-word isn't the sprite's: those of four together are a matrix.
struct GXOamAttr {
    union {
        u32 attr01;
        struct {
            u16 attr0;
            u16 attr1;
        };
        struct {
            u32 y : 8;
            u32 effect : 2;             // GXOamEffect
            u32 mode : 2;               // GXOamMode
            u32 mosaic : 1;
            u32 colorMode : 1;          // 1: 256 colors
            u32 shape : 2;              // square, wide, tall
            u32 x : 9;
            u32 matrix : 5;             // its number; without one bits 3 and 4 are the flips
            u32 size : 2;
        };
    };
    union {
        u32 attr23;
        struct {
            u16 attr2;
            u16 attr3;
        };
        struct {
            u32 tile : 10;
            u32 priority : 2;
            u32 palette : 4;
            u32 : 16;
        };
    };
};
CHECK_SIZEOF(GXOamAttr, 8);

#define GX_OAM_ATTR0_AFFINE_DOUBLE 0x300
#define GX_OAM_ATTR1_FLIP_H 0x1000
#define GX_OAM_ATTR1_FLIP_V 0x2000

extern "C" {
void GX_DispOn();
void GX_SetGraphicsMode(s32 dispMode, s32 bgMode, s32 bg0As);        // GXDispMode, 0 to 6, GXBG0As
void GXS_SetGraphicsMode(s32 bgMode);
s32 GX_VBlankIntr(s32 enable);          // returns what it was
s32 GX_HBlankIntr(s32 enable);
void GXx_SetMasterBrightness_(u32 reg, s32 brightness);              // -16 black, 16 white

// Give banks to a use (GXVRam). Reset takes them back and returns which; disable turns them off as well.
void GX_SetBankForLCDC(s32 banks);
void GX_SetBankForBG(s32 banks);
void GX_SetBankForOBJ(s32 banks);
void GX_SetBankForBGExtPltt(s32 banks);
void GX_SetBankForOBJExtPltt(s32 banks);
void GX_SetBankForTex(s32 banks);
void GX_SetBankForTexPltt(s32 banks);
void GX_SetBankForSubBG(s32 banks);
void GX_SetBankForSubOBJ(s32 banks);
void GX_SetBankForSubBGExtPltt(s32 banks);
u32 GX_ResetBankForBG();
u32 GX_ResetBankForOBJ();
u32 GX_ResetBankForBGExtPltt();
u32 GX_ResetBankForOBJExtPltt();
u32 GX_ResetBankForTex();
u32 GX_ResetBankForTexPltt();
u32 GX_ResetBankForClearImage();
u32 GX_ResetBankForSubBG();
u32 GX_ResetBankForSubOBJ();
u32 GX_ResetBankForSubBGExtPltt();
u32 GX_ResetBankForSubOBJExtPltt();
u32 GX_DisableBankForLCDC();
u32 GX_DisableBankForBG();
u32 GX_DisableBankForOBJ();
u32 GX_DisableBankForARM7();
u32 GX_DisableBankForTex();
u32 GX_DisableBankForTexPltt();
u32 GX_DisableBankForClearImage();
u32 GX_DisableBankForBGExtPltt();
u32 GX_DisableBankForOBJExtPltt();
u32 GX_DisableBankForSubBG();
u32 GX_DisableBankForSubOBJ();
u32 GX_DisableBankForSubBGExtPltt();
u32 GX_DisableBankForSubOBJExtPltt();
u32 GX_GetBankForTex();
u32 GX_GetBankForSubBG();
u32 GX_GetBankForSubOBJ();
u32 GX_GetSizeOfTexPltt();

// Copy to video memory; the offsets and sizes are in bytes. Those with Begin and End belong between the two.
void GX_LoadOAM(const void* from, u32 offset, u32 size);
void GXS_LoadOAM(const void* from, u32 offset, u32 size);
void GXS_LoadOBJ(const void* from, u32 offset, u32 size);
void GX_LoadBGPltt(const void* from, u32 offset, u32 size);
void GXS_LoadBGPltt(const void* from, u32 offset, u32 size);
void GX_LoadOBJPltt(const void* from, u32 offset, u32 size);
void GXS_LoadOBJPltt(const void* from, u32 offset, u32 size);
void GX_LoadBG1Char(const void* from, u32 offset, u32 size);
void GX_LoadBG1Scr(const void* from, u32 offset, u32 size);
void GX_LoadBG2Scr(const void* from, u32 offset, u32 size);
void GX_LoadBG3Scr(const void* from, u32 offset, u32 size);
void GXS_LoadBG0Char(const void* from, u32 offset, u32 size);
void GXS_LoadBG0Scr(const void* from, u32 offset, u32 size);
void GXS_LoadBG2Scr(const void* from, u32 offset, u32 size);
void GXS_LoadBG3Scr(const void* from, u32 offset, u32 size);
void GX_BeginLoadBGExtPltt();
void GX_LoadBGExtPltt(const void* from, u32 offset, u32 size);
void GX_EndLoadBGExtPltt();
void GXS_BeginLoadBGExtPltt();
void GXS_LoadBGExtPltt(const void* from, u32 offset, u32 size);
void GXS_EndLoadBGExtPltt();
void GX_BeginLoadOBJExtPltt();
void GX_LoadOBJExtPltt(const void* from, u32 offset, u32 size);
void GX_EndLoadOBJExtPltt();
void GX_BeginLoadTex();
void GX_LoadTex(const void* from, u32 offset, u32 size);
void GX_EndLoadTex();
void GX_BeginLoadTexPltt();
void GX_LoadTexPltt(const void* from, u32 offset, u32 size);
void GX_EndLoadTexPltt();

// Where a background's tiles (Char) and its map (Scr) are, by its control register.
void* G2_GetBG0CharPtr();
void* G2_GetBG0ScrPtr();
void* G2_GetBG1CharPtr();
void* G2_GetBG1ScrPtr();
void* G2_GetBG2CharPtr();
void* G2_GetBG2ScrPtr();
void* G2_GetBG3CharPtr();
void* G2_GetBG3ScrPtr();
void* G2S_GetBG0CharPtr();
void* G2S_GetBG0ScrPtr();
void* G2S_GetBG1CharPtr();
void* G2S_GetBG1ScrPtr();
void* G2S_GetBG2CharPtr();
void* G2S_GetBG2ScrPtr();
void* G2S_GetBG3CharPtr();
void* G2S_GetBG3ScrPtr();

void G2x_SetBGyAffine_(u32 reg, const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y);
void G2x_SetBlendAlpha_(u32 reg, s32 plane1, s32 plane2, s32 ev1, s32 ev2);     // GXPlaneMask; 16 is all of it
void G2x_SetBlendBrightness_(u32 reg, s32 planes, s32 brightness);               // -16 black, 16 white

void G3X_Init();
void G3X_Reset();
void G3X_InitTable();
void G3X_InitMtxStack();
void G3X_ResetMtxStack();
void G3X_ClearFifo();
s32 G3X_GetMtxStackLevelPV(s32* level);          // -1: the engine is still busy
s32 G3X_GetMtxStackLevelPJ(s32* level);
void G3X_SetClearColor(u16 color, s32 alpha, s32 depth, s32 polygonID, s32 fog);
void G3X_SetFog(s32 enable, s32 alphaOnly, s32 slope, s32 offset);
void G3X_SetFogTable(const void* table);
void G3X_SetToonTable(const u16* colors);
void G3X_SetHOffset(s32 offset);
s32 G3X_GetClipMtx(MtxFx44* m);                 // what the last commands made; -1: the engine is still busy
s32 G3X_GetVectorMtx(MtxFx33* m);

void G3_LoadMtx43(const MtxFx43* m);
void G3_MultMtx43(const MtxFx43* m);
void G3_MultMtx33(const MtxFx33* m);
void G3_RotZ(fx32 sin, fx32 cos);

// Projections and the camera; they go to the geometry engine when draw is set, and to out when that isn't NULL.
void G3i_PerspectiveW_(fx32 fovySin, fx32 fovyCos, fx32 aspect, fx32 near, fx32 far, fx32 scaleW, s32 draw, MtxFx44* out);
void G3i_OrthoW_(fx32 top, fx32 bottom, fx32 left, fx32 right, fx32 near, fx32 far, fx32 scaleW, s32 draw, MtxFx44* out);
void G3i_LookAt_(const VecFx32* position, const VecFx32* up, const VecFx32* target, s32 draw, MtxFx43* out);
}

// ---------------------------------------------------------------- the 2D engines

inline void GX_SetPower(s32 power) { REG_POWCNT1 = (REG_POWCNT1 & ~GX_POWER_ALL_2D3D) | power; }
inline s32 GX_GetPower() { return REG_POWCNT1 & GX_POWER_ALL_2D3D; }
inline void GX_SetDispSelect(bool mainOnTop) { REG_POWCNT1 = (REG_POWCNT1 & ~0x8000) | (mainOnTop ? 0x8000 : 0); }
inline s32 GX_GetDispSelect() { return (REG_POWCNT1 & 0x8000) >> 15; }

inline void GX_SetVisiblePlane(s32 planes) { REG_DISPCNT = (REG_DISPCNT & ~0x1F00) | planes << 8; }
inline void GXS_SetVisiblePlane(s32 planes) { REG_DB_DISPCNT = (REG_DB_DISPCNT & ~0x1F00) | planes << 8; }
inline s32 GX_GetVisiblePlane() { return (REG_DISPCNT & 0x1F00) >> 8; }
inline s32 GXS_GetVisiblePlane() { return (REG_DB_DISPCNT & 0x1F00) >> 8; }
inline void GX_SetVisibleWnd(s32 windows) { REG_DISPCNT = (REG_DISPCNT & ~0xE000) | windows << 13; }
inline void GXS_SetVisibleWnd(s32 windows) { REG_DB_DISPCNT = (REG_DB_DISPCNT & ~0xE000) | windows << 13; }
inline void GXS_DispOn() { REG_DB_DISPCNT |= 0x10000; }

inline u16 GX_WndRange(s32 from, s32 to) { return (from << 8 & 0xFF00) | (to & 0xFF); }

inline void G2_SetWnd0Position(s32 left, s32 top, s32 right, s32 bottom)
{
    REG_WIN0H = GX_WndRange(left, right);
    REG_WIN0V = GX_WndRange(top, bottom);
}

inline void G2_SetWnd1Position(s32 left, s32 top, s32 right, s32 bottom)
{
    REG_WIN1H = GX_WndRange(left, right);
    REG_WIN1V = GX_WndRange(top, bottom);
}

// Which planes (GXPlaneMask) show in a window; blended only with effect.
inline void G2_SetWnd0InsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_WININ & ~0x3F) | planes;
    if (effect)
        value |= 0x20;
    REG_WININ = value;
}

inline void G2_SetWnd1InsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_WININ & ~0x3F00) | planes << 8;
    if (effect)
        value |= 0x2000;
    REG_WININ = value;
}

inline void G2_SetWndOutsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_WINOUT & ~0x3F) | planes;
    if (effect)
        value |= 0x20;
    REG_WINOUT = value;
}

inline void G2_SetWndOBJInsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_WINOUT & ~0x3F00) | planes << 8;
    if (effect)
        value |= 0x2000;
    REG_WINOUT = value;
}

inline void G2S_SetWnd0Position(s32 left, s32 top, s32 right, s32 bottom)
{
    REG_DB_WIN0H = GX_WndRange(left, right);
    REG_DB_WIN0V = GX_WndRange(top, bottom);
}

inline void G2S_SetWnd1Position(s32 left, s32 top, s32 right, s32 bottom)
{
    REG_DB_WIN1H = GX_WndRange(left, right);
    REG_DB_WIN1V = GX_WndRange(top, bottom);
}

inline void G2S_SetWnd0InsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_DB_WININ & ~0x3F) | planes;
    if (effect)
        value |= 0x20;
    REG_DB_WININ = value;
}

inline void G2S_SetWnd1InsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_DB_WININ & ~0x3F00) | planes << 8;
    if (effect)
        value |= 0x2000;
    REG_DB_WININ = value;
}

inline void G2S_SetWndOutsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_DB_WINOUT & ~0x3F) | planes;
    if (effect)
        value |= 0x20;
    REG_DB_WINOUT = value;
}

inline void G2S_SetWndOBJInsidePlane(s32 planes, bool effect)
{
    u32 value = (REG_DB_WINOUT & ~0x3F00) | planes << 8;
    if (effect)
        value |= 0x2000;
    REG_DB_WINOUT = value;
}

#define GX_BG_OFS(x, y) (((x) & 0x1FF) | ((y) << 16 & 0x1FF0000))

inline void G2_SetBG0Offset(s32 x, s32 y) { REG_BG0OFS = GX_BG_OFS(x, y); }
inline void G2_SetBG1Offset(s32 x, s32 y) { REG_BG1OFS = GX_BG_OFS(x, y); }
inline void G2_SetBG2Offset(s32 x, s32 y) { REG_BG2OFS = GX_BG_OFS(x, y); }
inline void G2_SetBG3Offset(s32 x, s32 y) { REG_BG3OFS = GX_BG_OFS(x, y); }
inline void G2S_SetBG0Offset(s32 x, s32 y) { REG_DB_BG0OFS = GX_BG_OFS(x, y); }
inline void G2S_SetBG1Offset(s32 x, s32 y) { REG_DB_BG1OFS = GX_BG_OFS(x, y); }
inline void G2S_SetBG2Offset(s32 x, s32 y) { REG_DB_BG2OFS = GX_BG_OFS(x, y); }
inline void G2S_SetBG3Offset(s32 x, s32 y) { REG_DB_BG3OFS = GX_BG_OFS(x, y); }

inline void G2_SetBG2Affine(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y)
{
    G2x_SetBGyAffine_(REG_BG2PA, matrix, centerX, centerY, x, y);
}

inline void G2_SetBG3Affine(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y)
{
    G2x_SetBGyAffine_(REG_BG3PA, matrix, centerX, centerY, x, y);
}

inline void G2S_SetBG2Affine(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y)
{
    G2x_SetBGyAffine_(REG_DB_BG2PA, matrix, centerX, centerY, x, y);
}

inline void G2S_SetBG3Affine(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y)
{
    G2x_SetBGyAffine_(REG_DB_BG3PA, matrix, centerX, centerY, x, y);
}

// A smaller priority is further in front.
inline void G2_SetBG0Priority(s32 priority) { REG_BG0CNT = (REG_BG0CNT & ~3) | priority; }
inline void G2_SetBG1Priority(s32 priority) { REG_BG1CNT = (REG_BG1CNT & ~3) | priority; }
inline void G2_SetBG2Priority(s32 priority) { REG_BG2CNT = (REG_BG2CNT & ~3) | priority; }
inline void G2_SetBG3Priority(s32 priority) { REG_BG3CNT = (REG_BG3CNT & ~3) | priority; }
inline void G2S_SetBG0Priority(s32 priority) { REG_DB_BG0CNT = (REG_DB_BG0CNT & ~3) | priority; }
inline void G2S_SetBG1Priority(s32 priority) { REG_DB_BG1CNT = (REG_DB_BG1CNT & ~3) | priority; }
inline void G2S_SetBG2Priority(s32 priority) { REG_DB_BG2CNT = (REG_DB_BG2CNT & ~3) | priority; }
inline void G2S_SetBG3Priority(s32 priority) { REG_DB_BG3CNT = (REG_DB_BG3CNT & ~3) | priority; }

inline void G2_BG0Mosaic(bool on) { REG_BG0CNT = on ? REG_BG0CNT | 0x40 : REG_BG0CNT & ~0x40; }
inline void G2_BG1Mosaic(bool on) { REG_BG1CNT = on ? REG_BG1CNT | 0x40 : REG_BG1CNT & ~0x40; }
inline void G2_BG2Mosaic(bool on) { REG_BG2CNT = on ? REG_BG2CNT | 0x40 : REG_BG2CNT & ~0x40; }
inline void G2_BG3Mosaic(bool on) { REG_BG3CNT = on ? REG_BG3CNT | 0x40 : REG_BG3CNT & ~0x40; }
inline void G2S_BG0Mosaic(bool on) { REG_DB_BG0CNT = on ? REG_DB_BG0CNT | 0x40 : REG_DB_BG0CNT & ~0x40; }
inline void G2S_BG1Mosaic(bool on) { REG_DB_BG1CNT = on ? REG_DB_BG1CNT | 0x40 : REG_DB_BG1CNT & ~0x40; }
inline void G2S_BG2Mosaic(bool on) { REG_DB_BG2CNT = on ? REG_DB_BG2CNT | 0x40 : REG_DB_BG2CNT & ~0x40; }
inline void G2S_BG3Mosaic(bool on) { REG_DB_BG3CNT = on ? REG_DB_BG3CNT | 0x40 : REG_DB_BG3CNT & ~0x40; }
inline void G2S_SetBGMosaicSize(s32 width, s32 height) { REG_DB_MOSAIC_BG = width | height << 4; }     // pixels - 1

// The rest of a background's control register. The bases count in 0x800 bytes (map) and 0x4000 bytes (tiles).
#define GX_BGCNT_256_COLORS 0x80
#define GX_BGCNT(size, colors, mapBase, tileBase, slot) \
    ((size) << 14 | (colors) | (mapBase) << 8 | (tileBase) << 2 | (slot) << 13)

inline void G2_SetBG0Control(s32 control) { REG_BG0CNT = (REG_BG0CNT & 0x43) | control; }
inline void G2_SetBG1Control(s32 control) { REG_BG1CNT = (REG_BG1CNT & 0x43) | control; }
inline void G2_SetBG2Control(s32 control) { REG_BG2CNT = (REG_BG2CNT & 0x43) | control; }
inline void G2_SetBG3Control(s32 control) { REG_BG3CNT = (REG_BG3CNT & 0x43) | control; }
inline void G2S_SetBG0Control(s32 control) { REG_DB_BG0CNT = (REG_DB_BG0CNT & 0x43) | control; }
inline void G2S_SetBG1Control(s32 control) { REG_DB_BG1CNT = (REG_DB_BG1CNT & 0x43) | control; }
inline void G2S_SetBG2Control(s32 control) { REG_DB_BG2CNT = (REG_DB_BG2CNT & 0x43) | control; }
inline void G2S_SetBG3Control(s32 control) { REG_DB_BG3CNT = (REG_DB_BG3CNT & 0x43) | control; }

// How the sprites' tiles are numbered.
#define GX_OBJVRAMMODE_CHAR_2D 0
#define GX_OBJVRAMMODE_CHAR_1D_32K 0x10
#define GX_OBJVRAMMODE_CHAR_1D_64K 0x100010
#define GX_OBJVRAMMODE_CHAR_1D_128K 0x200010
#define GX_OBJVRAMMODE_CHAR_1D_256K 0x300010

inline void GX_SetOBJVRamModeChar(s32 mode) { REG_DISPCNT = (REG_DISPCNT & ~0x300010) | mode; }
inline void GXS_SetOBJVRamModeChar(s32 mode) { REG_DB_DISPCNT = (REG_DB_DISPCNT & ~0x300010) | mode; }
inline s32 GX_GetOBJVRamModeChar() { return REG_DISPCNT & 0x300010; }
inline s32 GXS_GetOBJVRamModeChar() { return REG_DB_DISPCNT & 0x300010; }
inline void GX_SetOBJVRamModeBmp(s32 mode) { REG_DISPCNT = (REG_DISPCNT & ~0x400060) | mode; }
inline void GXS_SetOBJVRamModeBmp(s32 mode) { REG_DB_DISPCNT = (REG_DB_DISPCNT & ~0x60) | mode; }

// Leaves the sprites' memory free in the horizontal blank; fewer sprites to a line then.
inline void GX_HBlankOBJProc(bool on) { REG_DISPCNT = on ? REG_DISPCNT | 0x800000 : REG_DISPCNT & ~0x800000; }
inline void GXS_HBlankOBJProc(bool on) { REG_DB_DISPCNT = on ? REG_DB_DISPCNT | 0x800000 : REG_DB_DISPCNT & ~0x800000; }

// In steps of 0x10000 bytes, for all the main engine's backgrounds.
inline void GX_SetBGScrOffset(s32 offset) { REG_DISPCNT = (REG_DISPCNT & ~0x38000000) | offset << 27; }
inline void GX_SetBGCharOffset(s32 offset) { REG_DISPCNT = (REG_DISPCNT & ~0x07000000) | offset << 24; }

inline void GX_BGExtPltt(bool on) { REG_DISPCNT = on ? REG_DISPCNT | 0x40000000 : REG_DISPCNT & ~0x40000000; }
inline void GX_OBJExtPltt(bool on) { REG_DISPCNT = on ? REG_DISPCNT | 0x80000000 : REG_DISPCNT & ~0x80000000; }

inline void G2_SetBlendAlpha(s32 plane1, s32 plane2, s32 ev1, s32 ev2)
{
    G2x_SetBlendAlpha_(REG_BLDCNT, plane1, plane2, ev1, ev2);
}

inline void G2S_SetBlendAlpha(s32 plane1, s32 plane2, s32 ev1, s32 ev2)
{
    G2x_SetBlendAlpha_(REG_DB_BLDCNT, plane1, plane2, ev1, ev2);
}

inline void G2_SetBlendBrightness(s32 planes, s32 brightness) { G2x_SetBlendBrightness_(REG_BLDCNT, planes, brightness); }
inline void G2S_SetBlendBrightness(s32 planes, s32 brightness) { G2x_SetBlendBrightness_(REG_DB_BLDCNT, planes, brightness); }
inline void G2_BlendNone() { GX_REG16(REG_BLDCNT) = 0; }
inline void G2S_BlendNone() { GX_REG16(REG_DB_BLDCNT) = 0; }

inline void GX_SetMasterBrightness(s32 brightness) { GXx_SetMasterBrightness_(REG_MASTER_BRIGHT, brightness); }
inline void GXS_SetMasterBrightness(s32 brightness) { GXx_SetMasterBrightness_(REG_DB_MASTER_BRIGHT, brightness); }

// ---------------------------------------------------------------- the 3D engine

enum GXMtxMode {
    GX_MTXMODE_PROJECTION,
    GX_MTXMODE_POSITION,
    GX_MTXMODE_POSITION_VECTOR,
    GX_MTXMODE_TEXTURE
};

enum GXBegin {
    GX_BEGIN_TRIANGLES,
    GX_BEGIN_QUADS,
    GX_BEGIN_TRIANGLE_STRIP,
    GX_BEGIN_QUAD_STRIP
};

enum GXSortMode { GX_SORTMODE_AUTO, GX_SORTMODE_MANUAL };
enum GXBufferMode { GX_BUFFERMODE_Z, GX_BUFFERMODE_W };

enum GXCull {
    GX_CULL_ALL,
    GX_CULL_FRONT,
    GX_CULL_BACK,
    GX_CULL_NONE
};

// Bits of the parameters of a texture, for G3_TexImageParam.
#define GX_TEXREPEAT_S 0x10000
#define GX_TEXREPEAT_T 0x20000
#define GX_TEXREPEAT_MASK 0xF0000       // with the bits that turn every second one around
#define GX_TEXGEN_MASK 0xC0000000       // what makes the coordinates
#define GX_TEXGEN_TEXCOORD 0x40000000
#define GX_TEXGEN_NORMAL 0x80000000
#define GX_TEXGEN_VERTEX 0xC0000000

enum GXTexFmt {
    GX_TEXFMT_NONE,
    GX_TEXFMT_A3I5,
    GX_TEXFMT_PLTT4,
    GX_TEXFMT_PLTT16,
    GX_TEXFMT_PLTT256,
    GX_TEXFMT_COMP4x4,
    GX_TEXFMT_A5I3,
    GX_TEXFMT_DIRECT
};

enum GXPolygonMode {
    GX_POLYGONMODE_MODULATE,
    GX_POLYGONMODE_DECAL,
    GX_POLYGONMODE_TOON,
    GX_POLYGONMODE_SHADOW
};

enum GXPolygonAttrMisc {
    GX_POLYGON_ATTR_LIGHTS_MASK = 0xF,
    GX_POLYGON_ATTR_MODE_MASK = 0x30,                   // where the GXPolygonMode is
    GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE = 0x800,
    GX_POLYGON_ATTR_MISC_FAR_CLIPPING = 0x1000,
    GX_POLYGON_ATTR_MISC_DISP_1DOT = 0x2000,
    GX_POLYGON_ATTR_MISC_DEPTHTEST_DECAL = 0x4000,
    GX_POLYGON_ATTR_MISC_FOG = 0x8000,
    GX_POLYGON_ATTR_ALPHA_MASK = 0x1F0000,
    GX_POLYGON_ATTR_ID_MASK = 0x3F000000
};

// The numbers of the commands, for those that wait in a list.
#define G3OP_NOP 0
#define G3OP_MTX_MODE 0x10
#define G3OP_MTX_PUSH 0x11
#define G3OP_MTX_POP 0x12
#define G3OP_MTX_STORE 0x13
#define G3OP_MTX_RESTORE 0x14
#define G3OP_MTX_IDENTITY 0x15
#define G3OP_MTX_LOAD_4x4 0x16
#define G3OP_MTX_LOAD_4x3 0x17
#define G3OP_MTX_MULT_4x4 0x18
#define G3OP_MTX_MULT_4x3 0x19
#define G3OP_MTX_MULT_3x3 0x1A
#define G3OP_MTX_SCALE 0x1B
#define G3OP_MTX_TRANS 0x1C
#define G3OP_TEXCOORD 0x22
#define G3OP_POLYGON_ATTR 0x29
#define G3OP_TEXIMAGE_PARAM 0x2A
#define G3OP_TEXPLTT_BASE 0x2B
#define G3OP_DIF_AMB 0x30
#define G3OP_SPE_EMI 0x31
#define G3OP_LIGHT_VECTOR 0x32
#define G3OP_LIGHT_COLOR 0x33
#define G3OP_VIEWPORT 0x60
#define G3OP_PACK(op1, op2, op3, op4) ((op1) | (op2) << 8 | (op3) << 16 | (u32)(op4) << 24)      // the parameters follow

#define G3_COMMAND(address) GX_REG32(address)

inline void G3_MtxMode(s32 mode) { G3_COMMAND(0x04000440) = mode; }
inline void G3_PushMtx() { G3_COMMAND(0x04000444) = 0; }
inline void G3_PopMtx(s32 count) { G3_COMMAND(0x04000448) = count; }
inline void G3_StoreMtx(s32 slot) { G3_COMMAND(0x0400044C) = slot; }
inline void G3_RestoreMtx(s32 slot) { G3_COMMAND(0x04000450) = slot; }
inline void G3_Identity() { G3_COMMAND(0x04000454) = 0; }

inline void G3_Scale(fx32 x, fx32 y, fx32 z)
{
    G3_COMMAND(0x0400046C) = x;
    G3_COMMAND(0x0400046C) = y;
    G3_COMMAND(0x0400046C) = z;
}

inline void G3_Translate(fx32 x, fx32 y, fx32 z)
{
    G3_COMMAND(0x04000470) = x;
    G3_COMMAND(0x04000470) = y;
    G3_COMMAND(0x04000470) = z;
}

inline void G3_Color(u16 color) { G3_COMMAND(0x04000480) = color; }
inline void G3_TexCoord(fx32 s, fx32 t) { G3_COMMAND(0x04000488) = (u16)(fx16)(s >> 8) | (u32)(u16)(fx16)(t >> 8) << 16; }
inline void G3_DirectTexCoord(u32 st) { G3_COMMAND(0x04000488) = st; }     // s | t << 16, with 4 binary places

inline void G3_Vtx(fx16 x, fx16 y, fx16 z)
{
    G3_COMMAND(0x0400048C) = (u16)x | (u32)(u16)y << 16;
    G3_COMMAND(0x0400048C) = (u16)z;
}

// Ten bits for each.
inline void G3_Vtx10(fx16 x, fx16 y, fx16 z)
{
    G3_COMMAND(0x04000490) = (x >> 6 & 0x3FF) | (y >> 6 & 0x3FF) << 10 | (z >> 6 & 0x3FF) << 20;
}

inline void G3_VtxXY(fx16 x, fx16 y) { G3_COMMAND(0x04000494) = (u16)x | (u32)(u16)y << 16; }

inline void G3_Normal(fx16 x, fx16 y, fx16 z)
{
    G3_COMMAND(0x04000484) = (x >> 3 & 0x3FF) | (y >> 3 & 0x3FF) << 10 | (z >> 3 & 0x3FF) << 20;
}
#define G3_PACK_NORMAL(x, y, z) (((x) >> 3 & 0x3FF) | ((y) >> 3 & 0x3FF) << 10 | ((z) >> 3 & 0x3FF) << 20)
inline void G3_DirectNormal(u32 normal) { G3_COMMAND(0x04000484) = normal; }       // packed

// The parameters of the commands that take several things in one word.
#define G3_PACK_POLYGON_ATTR(lights, polygonMode, cull, polygonID, alpha, misc) \
    ((lights) | (polygonMode) << 4 | (cull) << 6 | (misc) | (polygonID) << 24 | (alpha) << 16)
#define G3_PACK_LIGHT_VECTOR(light, x, y, z) \
    (((x) >> 3 & 0x3FF) | ((y) >> 3 & 0x3FF) << 10 | ((z) >> 3 & 0x3FF) << 20 | (light) << 30)
#define G3_PACK_LIGHT_COLOR(light, color) ((color) | (light) << 30)
#define G3_PACK_DIF_AMB(diffuse, ambient, setVertexColor) ((diffuse) | (u32)(ambient) << 16 | (setVertexColor) << 15)
#define G3_PACK_SPE_EMI(specular, emission, shininess) ((specular) | (u32)(emission) << 16 | (shininess) << 15)
#define G3_PACK_VIEWPORT(left, bottom, right, top) ((left) | (bottom) << 8 | (right) << 16 | (u32)(top) << 24)

inline void G3_PolygonAttr(s32 lights, s32 polygonMode, s32 cull, s32 polygonID, s32 alpha, s32 misc)
{
    G3_COMMAND(0x040004A4) = G3_PACK_POLYGON_ATTR(lights, polygonMode, cull, polygonID, alpha, misc);
}

inline void G3_TexImageParam(u32 param) { G3_COMMAND(0x040004A8) = param; }
inline void G3_TexPlttBase(u32 base) { G3_COMMAND(0x040004AC) = base; }

inline void G3_LightVector(s32 light, fx16 x, fx16 y, fx16 z)
{
    G3_COMMAND(0x040004C8) = G3_PACK_LIGHT_VECTOR(light, x, y, z);
}

inline void G3_LightColor(s32 light, u16 color) { G3_COMMAND(0x040004CC) = G3_PACK_LIGHT_COLOR(light, color); }

inline void G3_MaterialColorDiffAmb(u16 diffuse, u16 ambient, bool setVertexColor)
{
    G3_COMMAND(0x040004C0) = G3_PACK_DIF_AMB(diffuse, ambient, setVertexColor);
}

inline void G3_MaterialColorSpecEmi(u16 specular, u16 emission, bool shininess)
{
    G3_COMMAND(0x040004C4) = G3_PACK_SPE_EMI(specular, emission, shininess);
}

inline void G3_Begin(s32 primitive) { G3_COMMAND(0x04000500) = primitive; }
inline void G3_End() { G3_COMMAND(0x04000504) = 0; }
inline void G3_SwapBuffers(s32 sortMode, s32 bufferMode) { G3_COMMAND(0x04000540) = sortMode | bufferMode << 1; }

inline void G3_ViewPort(s32 left, s32 bottom, s32 right, s32 top)
{
    G3_COMMAND(0x04000580) = G3_PACK_VIEWPORT(left, bottom, right, top);
}

// The 3D engine's switches. The two bits left out in reading report errors and go off when written.
#define G3X_DISP3DCNT_KEEP(mask) (REG_DISP3DCNT & (u16)~(0x3000 | (mask)))

inline void G3X_SetFogColor(u16 color, s32 alpha) { GX_REG32(0x04000358) = color | alpha << 16; }
inline void G3X_Texture(bool on) { REG_DISP3DCNT = on ? G3X_DISP3DCNT_KEEP(0) | 1 : G3X_DISP3DCNT_KEEP(1); }
inline void G3X_AlphaBlend(bool on) { REG_DISP3DCNT = on ? G3X_DISP3DCNT_KEEP(0) | 8 : G3X_DISP3DCNT_KEEP(8); }
inline void G3X_AlphaTest(bool on) { REG_DISP3DCNT = on ? G3X_DISP3DCNT_KEEP(0) | 4 : G3X_DISP3DCNT_KEEP(4); }
inline void G3X_AntiAlias(bool on) { REG_DISP3DCNT = on ? G3X_DISP3DCNT_KEEP(0) | 0x10 : G3X_DISP3DCNT_KEEP(0x10); }
inline void G3X_EdgeMarking(bool on) { REG_DISP3DCNT = on ? G3X_DISP3DCNT_KEEP(0) | 0x20 : G3X_DISP3DCNT_KEEP(0x20); }
inline void G3X_SetShading(bool highlight) { REG_DISP3DCNT = highlight ? G3X_DISP3DCNT_KEEP(0) | 2 : G3X_DISP3DCNT_KEEP(2); }
