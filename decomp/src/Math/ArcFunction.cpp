#include "Math/ArcFunction.hpp"
#include "Math/Math.hpp"

bool ArcFunction::process(Vec3& position)
{
    if (current >= duration)
        return true;
    current++;
    // A parabola: 0 at both ends.
    fx32 height = FX_Mul(factor, FX32(current * (duration - current)));

    Math::step(position.x, target.x, stepX);
    position.y -= value;
    Math::step(position.y, target.y, stepY);
    position.y += height;
    value = height;
    return false;
}

void ArcFunction::init(const Vec3& target, const Vec3& start, fx32 range, s32 duration)
{
    Vec3 distance = Vec3::sub(target, start);

    current = 0;
    this->target = target;
    this->range = range;
    value = 0;
    this->duration = duration;
    factor = FX_Div(this->range * 8, FX32(this->duration * this->duration)) >> 1;
    fx32 step = FX_Div(distance.y, FX32(this->duration));
    stepY = MATH_ABS(step);
    step = FX_Div(distance.x, FX32(this->duration));
    stepX = MATH_ABS(step);
}

ArcFunction::~ArcFunction()
{
}

ArcFunction::ArcFunction()
{
}
