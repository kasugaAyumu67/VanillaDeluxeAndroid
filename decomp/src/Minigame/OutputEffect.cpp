#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

void setOutputEffect(NNSSndCaptureOutputEffectType effect)
{
    if (!Sound::ready)
        return;
    NNS_SndCaptureChangeOutputEffect(effect);
    Sound::outputEffect = effect;
}

}
