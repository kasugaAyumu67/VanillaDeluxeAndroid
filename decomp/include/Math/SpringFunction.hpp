#pragma once

#include "Types.hpp"

// A value that swings to its pivot like a weight on a spring, less each time.
class SpringFunction {
public:
    fx32 value;
    fx32 pivot;
    fx32 forceStep;                 // the speed
    fx32 forceMax;
    fx32 attenuationStep;           // what the speed loses each frame on this swing, 0 when it is still
    fx32 force;                     // the speed at the start of a swing, for each unit of distance
    fx32 attenuation;               // the part of the speed that is lost each frame
    u16 springTimer;                // swings left
    bool apexReached;               // the speed changed its sign: the next swing starts
    bool stopped;

    void create(fx32 force, fx32 attenuation, fx32 origin, fx32 forceMax);
    fx32 processSpring(fx32 pivot, bool restart);           // once a frame; returns the value
    fx32 processExponentialSmooth(fx32 pivot, fx32 max, fx32 factor, fx32 min);     // without swinging: Math::lerpFx32
};
CHECK_SIZEOF(SpringFunction, 0x20);
