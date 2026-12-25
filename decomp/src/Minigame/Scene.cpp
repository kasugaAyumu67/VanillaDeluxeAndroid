#include "Minigame/Scene.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/SoftResetListener.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

bool Minigame::Scene::isSceneActive = true;
u16 Minigame::Scene::nextSceneID = SCENE_NONE;
Minigame::FaderBase* Minigame::Scene::currentFader;
u32 Minigame::Scene::nextSceneSettings;
Minigame::Scene* Minigame::Scene::currentScene;
Minigame::SoftResetListener Minigame::softResetListener;
Minigame::BlackFader Minigame::Scene::softResetFader;
Minigame::ColorFader Minigame::Scene::defaultFader;

namespace Minigame {

#define FADE_FRAMES 30
#define SOFT_RESET_FADE_FRAMES 16

void Scene::postRender(BaseReturnState state)
{
    Base::postRender(state);
}

bool Scene::preRender()
{
    if (!Base::preRender())
        return false;
    Net::renderSignalStrengthIcon(wifiIconOBJIndex, wifiIconOBJPalette, false);
    return true;
}

void Scene::postUpdate(BaseReturnState state)
{
    Base::postUpdate(state);
}

static inline void leaveForSoftReset(Scene* scene)
{
    Scene::switchScene(SCENE_RESET, 0, 0);
    FaderBase* fader = &Scene::defaultFader;
    fader->fadeOut(0, 0);
    scene->destroy();
    SoftReset::listener = &softResetListener;
    if (Net::isConnected())
        Net::stopConnection();
}

bool Scene::preUpdate()
{
    if (!Base::preUpdate())
        return false;
    if (SoftReset::requested) {
        if (resetFader == NULL) {
            softResetFader.darkness = 0;
            softResetFader.fadeOut(SOFT_RESET_FADE_FRAMES, 0);
            resetFader = &softResetFader;
        } else if (softResetFader.isFadedOut()) {
            leaveForSoftReset(this);
        }
        return false;
    }
    if (nextSceneID != SCENE_NONE) {
        if (currentFader->isFadedIn())
            currentFader->fadeOut(FADE_FRAMES, 0);
        else if (currentFader->isFadedOut())
            destroy();
        return true;
    }
    if (skipFlags & SKIP_UPDATE) {
        if (hasChildNotCreated())
            return false;
        skipFlags &= ~SKIP_UPDATE;
        skipFlags &= ~SKIP_RENDER;
    }
    if (currentFader->isFadedOut())
        currentFader->fadeIn(FADE_FRAMES, 0);
    return true;
}

void Scene::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        isSceneActive = false;
    if (id == SCENE_BOOT)
        setFader(&defaultFader);
    if (SoftReset::requested) {
        unload();
        SoftReset::finish();
    }
    Base::postDestroy(state);
}

bool Scene::preDestroy()
{
    if (!Base::preDestroy())
        return false;
    if (Sound::ready)
        Sound::effectPlayer.stopAll();
    return true;
}

void Scene::postCreate(BaseReturnState state)
{
    Net::uploadSignalStrengthPalette(wifiIconOBJIndex, wifiIconOBJPalette, false);
    Object::postCreate(state);
}

bool Scene::preCreate()
{
    if (!preCreateScene())
        return false;
    resetDisplay();
    wifiIconOBJIndex = 0x3FF;
    wifiIconOBJPalette = 15;
    return true;
}

bool Scene::preCreateScene()
{
    currentScene = this;
    if (!Base::preCreate())
        return false;
    setFader(&defaultFader);
    resetFader = NULL;
    if (Sound::ready)
        Sound::resetMusic();
    return true;
}

Scene::Scene()
{
    skipFlags |= SKIP_UPDATE;
    skipFlags |= SKIP_RENDER;
}

}
