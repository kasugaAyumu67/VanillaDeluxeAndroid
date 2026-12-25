// ov091
#include "Actors/HeightFloor.hpp"
#include "Game/Game.hpp"
#include "Nitro/Fx.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

#define SEGMENT_WIDTH FX32(8)
#define PICTURE_SCALE FX32(64)              // vertices are in units of 64 pixels

#define TOP_COLOR GX_RGB(31, 31, 0)
#define BOTTOM_COLOR GX_RGB(16, 16, 0)

#define REST_HEIGHT FX32(48)
#define WAVE_MIDDLE FX32(32)
#define WAVE_HEIGHT 16
#define WAVE_STEP 0x2000                    // from one place to the next
#define WAVE_SPEED 0x200

const ActorProfile WavyFloor::profile = { WavyFloor::construct, 0xCF, 0xFE, NULL };

static inline fx16 toPicture(fx32 value) { return value >> 6; }

s32 HeightFloor::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(PICTURE_SCALE, PICTURE_SCALE, PICTURE_SCALE);
    G3_MaterialColorDiffAmb(0, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 16, 0);
    G3_TexImageParam(0);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_Color(TOP_COLOR);
    G3_Vtx(0, toPicture(heights[0]), 0);
    G3_Color(BOTTOM_COLOR);
    G3_VtxXY(0, 0);
    for (s32 i = 1; i < SEGMENT_COUNT + 1; i++) {
        fx16 x = toPicture(i * SEGMENT_WIDTH);
        G3_Color(TOP_COLOR);
        G3_VtxXY(x, toPicture(heights[i]));
        G3_Color(BOTTOM_COLOR);
        G3_VtxXY(x, 0);
    }
    G3_End();
    return 1;
}

bool HeightFloor::updateMain()
{
    if (destroyInactive(0))
        return true;
    setPlatforms();
    updatePlatforms();
    return true;
}

s32 HeightFloor::onCreate()
{
    collisionType = COLLISION_UNK1;
    MI_CpuClear32(heights, sizeof(heights));
    createPlatforms();
    return 1;
}

void HeightFloor::updatePlatforms()
{
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        platforms[i].follow();
}

void HeightFloor::setPlatforms()
{
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        platforms[i].setPoints(i * SEGMENT_WIDTH, heights[i], (i + 1) * SEGMENT_WIDTH, heights[i + 1]);
}

void HeightFloor::createPlatforms()
{
    for (s32 i = 0; i < SEGMENT_COUNT; i++) {
        SegmentPlatform& platform = platforms[i];
        platform.init(this, i * SEGMENT_WIDTH, 0, (i + 1) * SEGMENT_WIDTH, 0);
        platform.flags |= Platform::CATCH_FROM_BELOW;
        platform.link();
    }
}

bool WavyFloor::updateMain()
{
    angle += WAVE_SPEED;
    updateHeights();
    return HeightFloor::updateMain();
}

s32 WavyFloor::onCreate()
{
    if (!HeightFloor::onCreate())
        return 0;
    angle = 0;
    updateHeights();
    return 1;
}

void WavyFloor::updateHeights()
{
    u16 place = angle;
    for (s32 i = 1; i < SEGMENT_COUNT + 1; i++) {
        heights[i] = FX_Sin(place) * WAVE_HEIGHT + WAVE_MIDDLE;
        place += WAVE_STEP;
    }
    heights[0] = REST_HEIGHT;
    heights[SEGMENT_COUNT] = REST_HEIGHT;
    for (s32 i = 0; i < CALM_POINTS; i++) {
        fx32 factor = i * (FX32(1) / CALM_POINTS);
        fx32& left = heights[1 + i];
        left = FX_Mul(left - REST_HEIGHT, factor) + REST_HEIGHT;
        fx32& right = heights[SEGMENT_COUNT - 1 - i];
        right = FX_Mul(right - REST_HEIGHT, factor) + REST_HEIGHT;
    }
}

Object* WavyFloor::construct()
{
    return new WavyFloor;
}
