#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/TileText.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "VS/VSStage.hpp"

bool Scene::isSceneActive = true;
u16 Scene::previousSceneID = SCENE_NONE;
u16 Scene::nextSceneID = SCENE_NONE;
u16 Scene::currentSceneID = SCENE_NONE;
bool Scene::softResetArmed;
bool Scene::softResetEnabled;
bool Scene::softResetting;
u32 Scene::nextSceneSettings;

#define FADE_FRAMES 32
#define SOFT_RESET_MUSIC_FRAMES 30

void Scene::switchToFileCorruptedScene(u32 settings)
{
    softResetEnabled = false;
    switchScene(SCENE_FILE_CORRUPTED, settings);
}

void Scene::switchScene(u16 sceneID, u32 settings)
{
    if (softResetting)
        return;
    App::sleepControl |= App::SWITCHING_SCENE;
    nextSceneID = sceneID;
    nextSceneSettings = settings;
    Game::fader.prepareFadeOut();
}

void Scene::disableVRAMBanks()
{
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}

Object* Scene::tryChangeScene()
{
    if (isSceneActive || nextSceneID == SCENE_NONE)
        return NULL;
    previousSceneID = currentSceneID;
    currentSceneID = nextSceneID;
    App::sleepControl &= ~App::SWITCHING_SCENE;
    if (currentSceneID == SCENE_TITLE) {
        Game::vsMode = 0;
        softResetEnabled = true;
    }
    if (currentSceneID == SCENE_MINIGAMES)
        App::reset(APP_RESET_PARAM(App::BOOT_MINIGAMES, 1, 1));
    Object* scene = spawnScene(nextSceneID, nextSceneSettings, OBJECT_SCENE);
    if (scene == NULL)
        return NULL;
    nextSceneID = SCENE_NONE;
    isSceneActive = true;
    return scene;
}

void Scene::prepareFirstScene()
{
    new (&Game::fader) Fader;
    if (Wifi::isMultiBootChild()) {
        nextSceneID = SCENE_MULTIBOOT_CHILD;
    } else if (App::getBootScene() == 0) {
        nextSceneID = SCENE_BOOT;
    } else {
        App::initBoot();
        TileText::initialize();
        Game::fader.setDark();
        Save::ReturnCode result = Save::readOptionSave(&Save::optionSave);
        if (result == Save::SUCCESS) {
            nextSceneID = SCENE_TITLE;
            Game::controls[0] = Save::optionSave.controls;
            Game::setSoundMode((OptionSave::Sound)Save::optionSave.soundMode);
        } else {
            if (result == Save::BACKUP_BROKEN || result == Save::BOTH_BROKEN)
                nextSceneSettings = 7;
            else
                nextSceneSettings = 6;
            nextSceneID = SCENE_FILE_CORRUPTED;
            softResetEnabled = false;
        }
    }
    softResetArmed = false;
    isSceneActive = false;
}

void Scene::postRender(BaseReturnState state)
{
    Base::postRender(state);
}

bool Scene::preRender()
{
    if (!Base::preRender())
        return false;
    Net::renderSignalStrengthIcon(wifiIconOBJIndex, wifiIconOBJPalette, true);
    return true;
}

void Scene::postUpdate(BaseReturnState state)
{
    Base::postUpdate(state);
}

bool Scene::preUpdate()
{
    if (!Base::preUpdate())
        return false;
    if (nextSceneID != SCENE_NONE) {
        if (!Game::fader.fadedOut())
            Game::fader.fadeOut(FADE_FRAMES);
        else if (Game::fader.fadedOut())
            destroy();
        return false;
    }
    if (skipFlags & SKIP_UPDATE) {
        if (!hasChildNotCreated()) {
            skipFlags &= ~SKIP_UPDATE;
            skipFlags &= ~SKIP_RENDER;
        }
        return false;
    }
    for (s32 i = 0; i < 2; i++) {
        if (Game::fader.fadingState[i] & Fader::START_IN)
            Game::fader.updateFadeIn(FADE_FRAMES, i);
        if (Game::fader.fadingState[i] & Fader::START_OUT)
            Game::fader.updateFadeOut(FADE_FRAMES, i);
    }
    if (Input::softResetHeld) {
        if (softResetArmed && softResetEnabled) {
            if (Wifi::isMultiBootChild()) {
                Net::errorState |= Net::ERROR_TIMEOUT;
            } else {
                softResetArmed = false;
                SND::stopBGM(SOFT_RESET_MUSIC_FRAMES);
                Game::fader.enableMainScreenFading();
                Game::fader.enableSubScreenFading();
                switchScene(SCENE_TITLE, 0);
                softResetting = true;
            }
            return false;
        }
        return true;
    }
    softResetArmed = true;
    return true;
}

void Scene::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        isSceneActive = false;
    Base::postDestroy(state);
}

bool Scene::preDestroy()
{
    if (!Base::preDestroy())
        return false;
    Game::fader.fadingType = Fader::FADE_ONLY;
    return true;
}

void Scene::postCreate(BaseReturnState state)
{
    Net::uploadSignalStrengthPalette(wifiIconOBJIndex, wifiIconOBJPalette, true);
    if (state == STATE_SUCCESS)
        Game::activeFader = &Game::fader;
    Object::postCreate(state);
}

bool Scene::preCreate()
{
    if (!Base::preCreate())
        return false;
    if (id != SCENE_BOOT)
        Game::fader.setupSceneFading(Fader::FADE_ONLY, false, true);
    wifiIconOBJIndex = 0x1FC;
    wifiIconOBJPalette = 15;
    return true;
}

Scene::~Scene()
{
    if (softResetting) {
        if (Net::isConnected()) {
            if (Wifi::isChild() && !Wifi::isMultiBootChild())
                Game::controls[0] = Save::optionSave.controls;
            Net::stopConnection();
        }
        FS::Cache::clear();
        if (Game::vsMode != 0 && VSStage::filesLoaded) {
            VSStage::unloadFiles();
            VSStage::filesLoaded = false;
        }
        Game::fader.fadingTarget[0] |= Fader::SUB_SCREEN;
        Game::fader.fadingTarget[1] |= Fader::SUB_SCREEN;
        Game::fader.setDark();
    }
}

Scene::Scene()
{
    skipFlags |= SKIP_UPDATE;
    skipFlags |= SKIP_RENDER;
    Stage::actorFreezeFlag = 0;
    Stage::actorHideFlag = 0;
    softResetting = false;
}

void Scene::onGameInit()
{
}
