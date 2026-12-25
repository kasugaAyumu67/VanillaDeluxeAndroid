// ov129
#include "Minigame/StarterRoulette.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

#define ROULETTE_FRAMES 180
#define SLOWER 150                      // what timer has when the names begin to change more slowly,
#define SLOWEST 90                      // and when they stop at the right one

void StarterRoulette::draw()
{
    if (timer >= 0)
        VersusGame::drawPlayerName(shownPlayer, x, y + 8, side, OWN_PRIORITY);
}

void StarterRoulette::update()
{
    if (timer <= 0)
        return;
    if (Math::stepFx<s32>(timer, 0, 1)) {
        removeBanners(Banner::WHO_WILL_START);
        timer = -1;
        return;
    }
    if (stepTimer <= 0 || !Math::stepFx<s32>(stepTimer, 0, 1))
        return;

    shownPlayer++;
    if (shownPlayer == Net::connectedConsoleCount)
        shownPlayer = 0;
    if (timer > SLOWER)
        stepTimer = 5;
    else if (timer > SLOWEST)
        stepTimer = 12;
    else if (shownPlayer != starter)
        stepTimer = 20;

    if (timer <= SLOWEST && shownPlayer == starter) {
        Sound::playSFX(Sound::SFX_VS_MENU_GAMEDECISION);
        timer = SLOWEST;
    } else {
        Sound::playSFX(Sound::SFX_VS_MENU_GAMESELECT);
    }
}

void StarterRoulette::start(s32 starter)
{
    x = 128;
    y = 96;
    this->starter = starter;
    shownPlayer = 0;
    stepTimer = 5;
    side = ON_UPPER;
    timer = ROULETTE_FRAMES;
    showBanner(Banner::WHO_WILL_START, x, y - 8, side, OWN_PRIORITY, Banner::STILL);
}

StarterRoulette::StarterRoulette()
{
    timer = -1;
}

}
