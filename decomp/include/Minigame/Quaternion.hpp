#pragma once

#include "Math/Math.hpp"

namespace Minigame {

// A rotation: the sine of half the angle along the axis, and the cosine.
struct Quaternion {
    fx32 x;
    fx32 y;
    fx32 z;
    fx32 w;

    void normalize();
};
CHECK_SIZEOF(Quaternion, 0x10);

extern const Quaternion identityQuaternion;

void multiply(const Quaternion* a, const Quaternion* b, Quaternion* out);           // first b, then a
void lerp(const Quaternion* a, const Quaternion* b, fx32 t, Quaternion* out);       // not normalized
void setRotationBetween(Quaternion* out, const Vec3& from, const Vec3& to);         // nothing for opposite directions
void toMatrix(const Quaternion* quaternion, MtxFx33* matrix);
void toMatrix(const Quaternion* quaternion, MtxFx43* matrix);

}
