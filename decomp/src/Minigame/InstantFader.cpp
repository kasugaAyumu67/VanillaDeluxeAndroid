// ov001
#include "Entity/Process.hpp"
#include "Minigame/BootScene.hpp"

namespace Minigame {

InstantFader::~InstantFader()
{
}

BootScene::~BootScene()
{
}

Object* createBootScene()
{
    return new BootScene;
}

const ObjectProfile bootSceneProfile = { createBootScene, SCENE_BOOT, SCENE_BOOT };

void InstantFader::setFadedIn()
{
}

void InstantFader::setFadedOut()
{
}

bool InstantFader::isFading()
{
    return state != FADED_IN;
}

bool InstantFader::isFadedOut()
{
    return state == FADED_OUT;
}

bool InstantFader::isFadedIn()
{
    return state == FADED_IN;
}

bool InstantFader::fadeOut(s32, s32)
{
    state = FADED_OUT;
    return true;
}

bool InstantFader::fadeIn(s32, s32)
{
    state = FADED_IN;
    return true;
}

void InstantFader::update()
{
}

InstantFader::InstantFader()
{
    fadeIn(0, 0);
}

}
