#include "Math/Math.hpp"
#include "Minigame/Fader.hpp"
#include "Nitro/Gx.hpp"

namespace Minigame {

#define ALL_PLANES (GX_PLANE_ALL | GX_PLANE_BACKDROP)

void ColorFader::update()
{
    fx32 before = darkness;
    advance();
    if (darkness == before)
        return;
    s32 brightness = darkness * (color != 0 ? 16 : -16) >> 12;
    if (brightness != 0) {
        G2_SetBlendBrightness(ALL_PLANES, brightness);
        G2S_SetBlendBrightness(ALL_PLANES, brightness);
    } else {
        G2_BlendNone();
        G2S_BlendNone();
    }
}

ColorFader::~ColorFader()
{
}

}
