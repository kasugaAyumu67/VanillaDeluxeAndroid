// ov009
#include "Title/TitleDemo.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/View.hpp"

#define ANGLE_STEP 0x3000

static inline fx32 wholePixels(fx32 value) { return value & -FX32(1); }

static inline void begin(TitleShake* shake, fx32 amplitude, fx32 step)
{
    shake->amplitude = amplitude;
    shake->amplitudeStep = step;
    shake->angle = 0;
    shake->angleStep = ANGLE_STEP;
}

void TitleShake::startLightest()
{
    request = LIGHTEST;
}

void TitleShake::startLight()
{
    request = LIGHT;
}

void TitleShake::startStrong()
{
    request = STRONG;
}

void TitleShake::startStrongest()
{
    request = STRONGEST;
}

void TitleShake::update()
{
    if (amplitude == 0) {
        switch (request) {
        case STRONGEST:
            begin(this, FX32(6), -FX32(0.125));
            break;
        case STRONG:
            begin(this, FX32(3), -FX32(0.125));
            break;
        case LIGHT:
            begin(this, FX32(2), -FX32(0.09375));
            break;
        case LIGHTEST:
            begin(this, FX32(1), -FX32(0.0625));
            break;
        default:
            return;
        }
        request = NONE;
    }

    angle += angleStep;
    amplitude += amplitudeStep;
    if (amplitude < 0) {
        amplitude = 0;
        amplitudeStep = 0;
        angleStep = 0;
    }
    offset = amplitude * FX_Cos(angle) >> 12;

    FixedOrthoView* view = (FixedOrthoView*)GFX::camera;
    fx32 y = wholePixels(Stage::cameraY[0]) + Stage::cameraHeight[0] + offset;
    view->target.x = wholePixels(Stage::cameraX[0]);
    view->target.y = -y;
    view->target.z = 0;
}

void TitleShake::reset()
{
    request = NONE;
    amplitude = 0;
    amplitudeStep = 0;
    angle = 0;
    angleStep = 0;
}
