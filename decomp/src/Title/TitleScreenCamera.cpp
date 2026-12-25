// ov009
#include "Title/TitleScreenCamera.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define DISTANCE FX32(1024)             // from what it looks at
#define NEAR FX32(1)
#define FAR FX32(2048)
#define SCALE_W FX32(128)
#define LIGHT_COUNT 4

const ObjectProfile TitleScreenCamera::profile = { TitleScreenCamera::construct, 0x143, 3 };

static inline fx32 wholePixels(fx32 value) { return value & -FX32(1); }

void TitleScreenCamera::setOrtho(fx32 top, fx32 bottom, fx32 left, fx32 right)
{
#ifdef NSMB_PC          // as much more on each side; the 2D picture stays in the middle
    fx32 more = (fx64)(right - left) * (PC_viewWidth() - FX32(256)) / FX32(512);
    PC_shared.values[PC_OUT_TITLE_WIDTH] = FX32(256) + (fx64)more * FX32(512) / (right - left);
    left -= more;
    right += more;
#endif
    G3i_OrthoW_(top, bottom, left, right, NEAR, FAR, SCALE_W, true, NULL);
    NNS_G3dGlbOrthoW(top, bottom, left, right, NEAR, FAR, SCALE_W);
}

s32 TitleScreenCamera::onUpdate()
{
    NNS_G3dGeFlushBuffer();
    position.x = target.x;
    position.y = target.y;
    position.z = target.z + DISTANCE;
    return true;
}

s32 TitleScreenCamera::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3i_LookAt_(&position, &up, &target, true, &viewMatrix);
    NNS_G3dGlbLookAt(&position, &up, &target);
    return FixedOrthoView::onRender();
}

s32 TitleScreenCamera::onCreate()
{
    GFX::cameraScale = FX32(1);
    MTX_Identity43_(&GFX::cameraRotation);
    up.x = 0;
    up.y = FX32(1);
    up.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;

    Vec3 direction(0, FX32(-1), FX32(-1));
    direction.normalize();
    for (s32 i = 0; i < LIGHT_COUNT; i++) {
        GFX::setLightVector(i, direction);
        GFX::lightColors[i] = GX_COLOR_WHITE;
    }
    NNS_G3dGlbLightVector(0, direction.x, direction.y, direction.z);
    NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    NNS_G3dGlbMaterialColorDiffAmb(GX_RGB(20, 10, 10), GX_RGB(6, 6, 6), false);
    NNS_G3dGlbMaterialColorSpecEmi(GX_RGB(10, 16, 0), GX_RGB(6, 6, 14), false);
    NNS_G3dGlbPolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 28, GX_POLYGON_ATTR_MISC_XLU_DEPTH_UPDATE);
    GFX::sortMode = GX_SORTMODE_MANUAL;
    GFX::bufferMode = GX_BUFFERMODE_Z;

    fx32 bottom = wholePixels(Stage::cameraY[0]) + Stage::cameraHeight[0];
    target.x = wholePixels(Stage::cameraX[0]);
    target.y = -bottom;
    target.z = 0;
    setOrtho(Stage::cameraHeight[0], 0, 0, Stage::cameraWidth[0]);
    onUpdate();
    return true;
}

Object* TitleScreenCamera::construct()
{
    return new TitleScreenCamera;
}

FixedOrthoView::~FixedOrthoView()
{
}
