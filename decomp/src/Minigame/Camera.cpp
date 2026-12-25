// ov127
#include "Minigame/Camera.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

#define ASPECT FX32(4.0 / 3)
#define NEAR_PLANE FX32(1)
#define FAR_PLANE FX32(5000)

// Half of the screen's size, to the middle of the last pixel.
#define HALF_WIDTH FX32(GX_LCD_WIDTH / 2 - 0.5)
#define HALF_HEIGHT FX32(GX_LCD_HEIGHT / 2 - 0.5)

static inline void toScreen(const Camera* camera, const VecFx32& point, s32* x, s32* y)
{
    VecFx32 place;
    MTX_MultVec43(&point, &camera->view, &place);
    fx32 slope = FX_Div(FX_SinIdx(camera->halfFieldOfView), FX_CosIdx(camera->halfFieldOfView));
    fx32 height = FX_Mul(slope, -place.z);          // half of what the camera sees at this distance
    *y = -((FX_Mul(FX_Div(place.y, height), HALF_HEIGHT) - HALF_HEIGHT) >> 12);
    *x = (FX_Mul(FX_Div(place.x, FX_Mul(height, ASPECT)), HALF_WIDTH) + HALF_WIDTH) >> 12;
}

void Camera::project(const VecFx32& point, Vec2s* out) const
{
    s32 x, y;
    toScreen(this, point, &x, &y);
    out->x = x;
    out->y = y;
}

void Camera::project(const VecFx32& point, s32* x, s32* y) const
{
    toScreen(this, point, x, y);
}

void Camera::apply()
{
    // The hardware needs an up vector that is at a right angle to where the camera looks.
    Vec3 straightUp(up);
    Vec3 direction;
    Vec3 side;
    VEC_Subtract(&target, &position, &direction);
    if (direction.normalizeSafe()) {
        side.cross(direction, straightUp);
        if (side.normalizeSafe()) {
            straightUp.cross(side, direction);
        } else {
            straightUp.x = 0;
            straightUp.y = 0;
            straightUp.z = FX32(1);
        }
    }

    NNS_G3dGeFlushBuffer();
    fx32 sine = FX_SinIdx(halfFieldOfView);
    fx32 cosine = FX_CosIdx(halfFieldOfView);
    G3i_PerspectiveW_(sine, cosine, ASPECT, NEAR_PLANE, FAR_PLANE, FX32(1), true, &projection);
    G3i_LookAt_(&position, &straightUp, &target, true, &view);
    NNS_G3dGlbPerspectiveW(sine, cosine, ASPECT, NEAR_PLANE, FAR_PLANE, FX32(1));
    NNS_G3dGlbLookAt(&position, &straightUp, &target);
    GFX::setViewMatrix(view);
}

Camera::Camera()
{
    up.x = 0;
    up.y = FX32(1);
    up.z = 0;
}

}
