#include "Math/Math.hpp"
#include "Math/SpringFunction.hpp"

#define SWING_COUNT 16

fx32 SpringFunction::processExponentialSmooth(fx32 pivot, fx32 max, fx32 factor, fx32 min)
{
    if (this->pivot != pivot) {
        this->pivot = pivot;
        stopped = false;
    }
    if (Math::lerpFx32(value, pivot, max, factor, min) == 0)
        stopped = true;
    return value;
}

fx32 SpringFunction::processSpring(fx32 pivot, bool restart)
{
    if (restart || (this->pivot != pivot && attenuationStep == 0)) {
        this->pivot = pivot;
        springTimer = SWING_COUNT;
        apexReached = true;
        stopped = false;
    }

    if (apexReached) {
        apexReached = false;
        forceStep = FX_Mul(force, pivot - value);
        if (forceStep > forceMax)
            forceStep = forceMax;

        if (MATH_ABS(forceStep) < force || springTimer == 0) {
            forceStep = 0;
            attenuationStep = 0;
            value = pivot;
            springTimer = SWING_COUNT;
            stopped = true;
        } else {
            attenuationStep = FX_Mul(forceStep, attenuation);
            springTimer--;
        }
    }

    if (attenuationStep != 0) {
        value += forceStep;
        fx32 lastStep = forceStep;
        forceStep -= attenuationStep;
        if ((forceStep ^ lastStep) < 0) {
            apexReached = true;
            attenuationStep = 0;
        }
    }
    return value;
}

void SpringFunction::create(fx32 force, fx32 attenuation, fx32 origin, fx32 forceMax)
{
    this->force = force;
    this->attenuation = attenuation;
    value = origin;
    pivot = origin;
    forceStep = 0;
    this->forceMax = forceMax;
    attenuationStep = 0;
    springTimer = 0;
    apexReached = false;
    stopped = false;
}
