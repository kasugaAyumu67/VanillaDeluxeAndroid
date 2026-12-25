// ov009
#include "Title/TitleDemo.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"

#define PLAYER 0                        // whose fade it is

static inline void useDefaultFade()
{
    Game::fader.fadingType = Fader::FADE_ONLY;
    Game::fader.fadeMaskShape[0] = 0;
    Game::fader.fadeMaskShape[1] = 0;
}

void TitleFader::start(s32 request, BOOL subScreen)
{
    if (request > this->request) {
        this->request = request;
        this->subScreen = subScreen;
    }
}

void TitleFader::enableBothScreens()
{
    Game::fader.enableMainScreenFading();
    Game::fader.enableSubScreenFading();
}

void TitleFader::update()
{
    if (!Game::fader.fadedIn() || !Game::fader.fadedOut())      // neither on its way in nor out
        return;
    if (request == NONE)
        return;

    if (subScreen)
        Game::fader.fadingTarget[PLAYER] |= Fader::SUB_SCREEN;
    else
        Game::fader.fadingTarget[PLAYER] &= ~Fader::SUB_SCREEN;
    switch (request) {
    case DEMO_IN:
    case LOGO_IN:
        useDefaultFade();
        Game::fader.prepareFadeIn();
        break;
    case DEMO_OUT:
    case LOGO_OUT:
        useDefaultFade();
        Game::fader.prepareFadeOut();
        break;
    }
    lastRequest = request;
    request = NONE;
}

bool TitleFader::create()
{
    FadeMask::loadMaskModelFile();
    Stage::cameraWidth[0] = FX32(256);
    Stage::cameraHeight[0] = FX32(192);
    request = NONE;
    subScreen = false;
    lastRequest = DEMO_IN;
    return true;
}

TitleFader::~TitleFader()
{
}

TitleFader::TitleFader()
{
}
