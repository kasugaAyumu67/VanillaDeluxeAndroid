#include "Minigame/Display.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/SoftResetListener.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Program.hpp"
#include "Graphics/TileText.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "System/App.hpp"
#include "System/Save.hpp"


namespace Minigame {

void SoftResetListener::onReset()
{
    Minigame::scoresChanged = 0;
    Minigame::ShapeFader::resetInstance();
    if (Sound::ready)
        Sound::unmute();
    setSoundMode((u8)Save::optionSave.soundMode);
}

SoftResetListener::~SoftResetListener()
{
}

SoftResetListener::SoftResetListener()
{
}

void Scene::setDefaultFader()
{
    setFader(&defaultFader);
    defaultFader.step = 0;
}

void Scene::setFader(FaderBase* fader)
{
    if (currentFader != NULL) {
        if (currentFader->isFadedIn())
            fader->setFadedIn();
        else if (currentFader->isFadedOut())
            fader->setFadedOut();
    }
    currentFader = fader;
    sceneFader = fader;
}

Object* Scene::tryChangeScene()
{
    if (isSceneActive || nextSceneID == SCENE_NONE)
        return NULL;
    if (nextSceneID == SCENE_RESET)
        App::reset(APP_RESET_PARAM(App::BOOT_GAME, App::BOOT_TITLE, 2));
    Object* scene = spawnScene(nextSceneID, nextSceneSettings, OBJECT_SCENE);
    if (scene == NULL)
        return NULL;
    nextSceneID = SCENE_NONE;
    isSceneActive = true;
    return scene;
}

void Scene::prepareFirstScene()
{
    if (Wifi::isMultiBootChild()) {
        nextSceneID = SCENE_MULTIBOOT_CHILD;
    } else {
        load(NULL);
        TileText::initialize();
        GX_SetPower(GX_POWER_ALL_2D3D);
        GX_DispOn();
        GXS_DispOn();
        nextSceneID = SCENE_FIRST;
    }
    isSceneActive = false;
}

void Scene::switchScene(s32 sceneID, u32 settings, u16 fadeColor)
{
    if (setNextScene(sceneID, settings))
        defaultFader.color = fadeColor;
}

bool Scene::setNextScene(s32 sceneID, u32 settings)
{
    if (sceneID == nextSceneID)
        return false;
    nextSceneID = sceneID;
    nextSceneSettings = settings;
    return true;
}

}
