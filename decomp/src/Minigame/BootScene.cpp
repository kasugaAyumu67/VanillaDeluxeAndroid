#include "Minigame/BootScene.hpp"
#include "Game/Game.hpp"
#include "Game/Task.hpp"
#include "Graphics/TileText.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Program.hpp"
#include "Nitro/Gx.hpp"
#include "System/Save.hpp"
#include "System/SoftReset.hpp"

#define LID_OPENED_SFX 11
#define LID_CLOSED_SFX 10
#define LOAD_PRIORITY 15
#define LOAD_STACK_SIZE 0x1000

namespace Minigame {

bool BootScene::loaded;

s32 onLidOpened()
{
    return playLidSFX(LID_OPENED_SFX, 120);
}

s32 onLidClosed()
{
    return playLidSFX(LID_CLOSED_SFX, 60);
}

void BootScene::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        SoftReset::disabled = false;
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_DispOn();
    GXS_DispOn();
    Scene::postDestroy(state);
}

s32 BootScene::onUpdate()
{
    FaderBase* current = &fader;
    if (!loaded) {
        loaded = Game::taskCleanup();
        if (!loaded)
            return true;
        TileText::initialize();
    }
    if (!current->isFadedIn())
        return true;
    if (step == READ_SAVE && Save::readMGSave(&Save::minigameSave) == Save::BOTH_BROKEN)
        Save::createMGSave();
    step = DONE;
    if (Math::tick(timer) == 0)
        switchScene(SCENE_FIRST, 0, 0);
    return true;
}

s32 BootScene::onCreate()
{
    u16 black = 0;
    GX_LoadBGPltt(&black, 0, sizeof(black));
    GXS_LoadBGPltt(&black, 0, sizeof(black));
    visiblePlanes = 0;
    visiblePlanesSub = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    timer = 0;
    step = READ_SAVE;
    unk66 = 0;
    Game::setFrameLength(1);
    defaultFader.color = 0;
    setFader(&fader);
    loaded = Game::runTask(load, NULL, LOAD_PRIORITY, NULL, LOAD_STACK_SIZE);
    return true;
}

}
