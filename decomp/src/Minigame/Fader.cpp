#include "Minigame/Fader.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/Gx.hpp"

const u16 Minigame::blackBackdrop = 0;

namespace Minigame {

#define FX32_SHIFT 12

bool BlackFader::advance()
{
    return Math::stepFx<fx32>(darkness, step >= 0 ? FX32(1) : 0, MATH_ABS(step));
}

void BlackFader::setFadedIn()
{
    darkness = 0;
}

void BlackFader::setFadedOut()
{
    darkness = FX32(1);
}

bool BlackFader::isFading()
{
    return !isFadedIn() && !isFadedOut();
}

bool BlackFader::isFadedOut()
{
    return darkness == FX32(1);
}

bool BlackFader::isFadedIn()
{
    return darkness == 0;
}

bool BlackFader::fadeOut(s32 frames, s32)
{
    if (frames == 0)
        step = FX32(1);
    else
        step = FX_Div(FX32(1), frames << FX32_SHIFT);
    return isFadedOut();
}

bool BlackFader::fadeIn(s32 frames, s32)
{
    if (frames == 0)
        step = -FX32(1);
    else
        step = FX_Div(-FX32(1), frames << FX32_SHIFT);
    return isFadedIn();
}

void BlackFader::update()
{
    fx32 before = darkness;
    advance();
    if (darkness == before)
        return;
    s32 brightness = -(darkness * 16) >> FX32_SHIFT;
    GX_SetMasterBrightness(brightness);
    GXS_SetMasterBrightness(brightness);
    if (brightness <= -16) {
        Game::flushDataCache(&blackBackdrop, sizeof(blackBackdrop));
        GX_LoadBGPltt(&blackBackdrop, 0, sizeof(blackBackdrop));
        GXS_LoadBGPltt(&blackBackdrop, 0, sizeof(blackBackdrop));
    }
}

BlackFader::~BlackFader()
{
}

FaderBase::~FaderBase()
{
}

}
