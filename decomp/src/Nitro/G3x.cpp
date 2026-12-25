#include "Nitro/GxInternal.hpp"

#define REG_EDGE_COLOR 0x04000330
#define REG_CLEAR_COLOR GX_REG32(0x04000350)
#define REG_CLEAR_DEPTH GX_REG16(0x04000354)
#define REG_CLRIMAGE_OFFSET GX_REG16(0x04000356)
#define REG_FOG_OFFSET GX_REG16(0x0400035C)
#define REG_FOG_TABLE 0x04000360        // and right behind it the one for toon shading
#define REG_TOON_TABLE 0x04000380
#define REG_CLIPMTX_RESULT 0x04000640
#define REG_VECMTX_RESULT 0x04000680
#define REG_SHININESS G3_COMMAND(0x040004D0)

#define DISP3DCNT_FOG 0x80
#define DISP3DCNT_FOG_ALPHA_ONLY 0x40
#define DISP3DCNT_FOG_SLOPE_SHIFT 8
#define DISP3DCNT_FOG_SLOPE_MASK 0xF00
#define DISP3DCNT_LINE_OVERFLOW 0x1000              // errors, until they are written
#define DISP3DCNT_VERTEX_OVERFLOW 0x2000

#define GX_CLEAR_DEPTH_FARTHEST 0x7FFF
#define GX_CLEAR_COLOR_FOG 0x8000

static inline void waitForEngine()
{
    while (REG_GXSTAT & GXSTAT_BUSY) {
    }
}

static inline void clearErrors()
{
    REG_DISP3DCNT |= DISP3DCNT_VERTEX_OVERFLOW;
    REG_DISP3DCNT |= DISP3DCNT_LINE_OVERFLOW;
}

static inline void resetPolygonState()
{
    G3_PolygonAttr(0, 0, GX_CULL_BACK, 0, 31, 0);
    G3_TexImageParam(0);
    G3_TexPlttBase(0);
}

// Does nothing, so often that what was sent before it is through: a packed command may still lack parameters.
void GXi_NopClearFifo128_(volatile u32* fifo)
{
    for (s32 i = 0; i < 128 / 4; i++) {
        fifo[0] = 0;
        fifo[1] = 0;
        fifo[2] = 0;
        fifo[3] = 0;
    }
}

void G3X_SetHOffset(s32 offset)
{
    REG_BG0OFS = offset;
}

s32 G3X_GetMtxStackLevelPJ(s32* level)
{
    if (REG_GXSTAT & GXSTAT_STACK_BUSY)
        return -1;
    *level = (REG_GXSTAT & GXSTAT_PJ_STACK_LEVEL_MASK) >> 13;
    return 0;
}

s32 G3X_GetMtxStackLevelPV(s32* level)
{
    if (REG_GXSTAT & GXSTAT_STACK_BUSY)
        return -1;
    *level = (REG_GXSTAT & GXSTAT_PV_STACK_LEVEL_MASK) >> 8;
    return 0;
}

void G3X_InitTable()
{
    if (GXi_DmaChannel != GX_DMA_NOT_USED) {
        MI_DmaFill32Async(GXi_DmaChannel, (void*)REG_EDGE_COLOR, 0, 0x10, NULL, NULL);
        MI_DmaFill32(GXi_DmaChannel, (void*)REG_FOG_TABLE, 0, 0x60);
    } else {
        MI_CpuClear32((void*)REG_EDGE_COLOR, 0x10);
        MI_CpuClear32((void*)REG_FOG_TABLE, 0x60);
    }
    for (s32 i = 0; i < 0x20; i++)
        REG_SHININESS = 0;
}

void G3X_SetClearColor(u16 color, s32 alpha, s32 depth, s32 polygonID, s32 fog)
{
    u32 value = color | alpha << 16 | polygonID << 24;
    if (fog)
        value |= GX_CLEAR_COLOR_FOG;
    REG_CLEAR_COLOR = value;
    REG_CLEAR_DEPTH = depth;
}

void G3X_SetToonTable(const u16* colors)
{
    MIi_CpuCopy16(colors, (void*)REG_TOON_TABLE, 0x40);
}

void G3X_SetFogTable(const void* table)
{
    MI_Copy32B(table, (void*)REG_FOG_TABLE);
}

s32 G3X_GetVectorMtx(MtxFx33* m)
{
    if (REG_GXSTAT & GXSTAT_BUSY)
        return -1;
    MI_Copy36B((const void*)REG_VECMTX_RESULT, m);
    return 0;
}

s32 G3X_GetClipMtx(MtxFx44* m)
{
    if (REG_GXSTAT & GXSTAT_BUSY)
        return -1;
    MI_Copy64B((const void*)REG_CLIPMTX_RESULT, m);
    return 0;
}

void G3X_SetFog(s32 enable, s32 alphaOnly, s32 slope, s32 offset)
{
    if (!enable) {
        REG_DISP3DCNT = G3X_DISP3DCNT_KEEP(DISP3DCNT_FOG);
        return;
    }
    REG_FOG_OFFSET = offset;
    REG_DISP3DCNT = G3X_DISP3DCNT_KEEP(DISP3DCNT_FOG_SLOPE_MASK | DISP3DCNT_FOG_ALPHA_ONLY)
                    | slope << DISP3DCNT_FOG_SLOPE_SHIFT | alphaOnly << 6 | DISP3DCNT_FOG;
}

static inline void clearStackErrorAndGetLevels(s32& levelPV, s32& levelPJ)
{
    REG_GXSTAT |= GXSTAT_STACK_ERROR;
    while (G3X_GetMtxStackLevelPV(&levelPV) != 0) {
    }
    while (G3X_GetMtxStackLevelPJ(&levelPJ) != 0) {
    }
}

void G3X_ResetMtxStack()
{
    s32 levelPV;
    s32 levelPJ;
    clearStackErrorAndGetLevels(levelPV, levelPJ);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    if (levelPJ != 0)
        G3_PopMtx(levelPJ);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PopMtx(levelPV);
    G3_Identity();
}

// The same, and nothing stays of the projection.
void G3X_InitMtxStack()
{
    s32 levelPV;
    s32 levelPJ;
    clearStackErrorAndGetLevels(levelPV, levelPJ);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    if (levelPJ != 0)
        G3_PopMtx(levelPJ);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_PopMtx(levelPV);
    G3_Identity();
}

void G3X_ClearFifo()
{
    GXi_NopClearFifo128_(&REG_GXFIFO);
    waitForEngine();
}

void G3X_Reset()
{
    waitForEngine();
    REG_GXSTAT |= GXSTAT_STACK_ERROR;
    clearErrors();
    G3X_ResetMtxStack();
    resetPolygonState();
}

void G3X_Init()
{
    G3X_ClearFifo();
    G3_End();
    waitForEngine();
    REG_DISP3DCNT = 0;
    REG_GXSTAT = 0;
    REG_BG0OFS = 0;
    clearErrors();
    G3X_SetShading(false);
    G3X_AntiAlias(true);
    G3X_AlphaTest(false);
    REG_GXSTAT |= GXSTAT_STACK_ERROR;
    REG_GXSTAT = (REG_GXSTAT & ~GXSTAT_FIFO_IRQ_MASK) | GXSTAT_FIFO_IRQ_EMPTY;
    G3X_InitMtxStack();
    REG_CLEAR_COLOR = 0;
    REG_CLEAR_DEPTH = GX_CLEAR_DEPTH_FARTHEST;
    REG_CLRIMAGE_OFFSET = 0;
    G3X_SetFogColor(0, 0);
    REG_FOG_OFFSET = 0;
    REG_BG0CNT &= ~3;                   // its priority: the first
    G3X_InitTable();
    resetPolygonState();
}
