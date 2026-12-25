#pragma once

#include "Math/Vec.hpp"
#include "Nitro/Fx.hpp"

namespace Minigame {

// ov127: the camera of a scene with a 3D picture.
class Camera {
public:
    MtxFx43 view;
    MtxFx43 unk30;
    MtxFx44 projection;
    VecFx32 target;
    VecFx32 position;
    VecFx32 up;                         // y at first
    s16 halfFieldOfView;                // vertical, an angle

    Camera();
    void apply();                       // to the 3D hardware and the graphics system

    // Where a point of the world is on the camera's screen, in pixels; after apply().
    void project(const VecFx32& point, Vec2s* out) const;
    void project(const VecFx32& point, s32* x, s32* y) const;
};
CHECK_SIZEOF(Camera, 0xC8);

}
