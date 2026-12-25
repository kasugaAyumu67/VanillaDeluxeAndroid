// ov006
#include "Game/SoundTestScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Input.hpp"

enum { SFX_COUNT = 0x1C3 };
enum { MUSIC_FADE_FRAMES = 30 };

#define LEAVE_KEYS (PAD_BUTTON_SELECT | PAD_BUTTON_START)

const ObjectProfile SoundTestScene::profile = { SoundTestScene::construct, SCENE_SOUND_TEST, 0x17 };

s32 SoundTestScene::onUpdate()
{
    if (!Game::fader.fadedIn())
        return 1;
    if ((Input::getHeldKeys(Input::localConsoleID) & LEAVE_KEYS) == LEAVE_KEYS) {
        SND::stopBGM(MUSIC_FADE_FRAMES);
        switchScene(SCENE_STAGE_SELECT, 0);
    }
    Input::updateVerticalSelectionIterator(&row, ROW_COUNT);
    u16 keys;
    switch (row) {
    case ROW_MUSIC:
        Input::updateHorizontalSelectionIterator(&seqID, BGM_COUNT);
        keys = Input::getPressedKeys(Input::localConsoleID);
        if (keys & PAD_BUTTON_B)
            SND::stopSounds();
        else if (keys & PAD_BUTTON_A)
            SND::playBGM(seqID, false);
        break;
    case ROW_EFFECT:
        Input::updateHorizontalSelectionIterator(&sfxID, SFX_COUNT);
        keys = Input::getPressedKeys(Input::localConsoleID);
        if (keys & PAD_BUTTON_B)
            SND::stopSounds();
        else if (keys & PAD_BUTTON_A)
            SND::playSFX(sfxID);
        else if (keys & PAD_BUTTON_X)
            SND::playSFXUnique(sfxID);
        break;
    }
    return 1;
}

s32 SoundTestScene::onRender()
{
    return 1;
}

void SoundTestScene::onCleanupResources()
{
}

s32 SoundTestScene::onDestroy()
{
    SND::stopSounds();
    return 1;
}

s32 SoundTestScene::onCreate()
{
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForBG(GX_VRAM_C);
    GX_SetBankForOBJ(GX_VRAM_F | GX_VRAM_G);
    GX_SetBankForLCDC(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    Game::visiblePlaneMain = GX_PLANE_BG1 | GX_PLANE_OBJ;
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BGCNT(0, 0, 8, 4, 1));
    G2_BG1Mosaic(false);
    G2_SetBG1Offset(0, 0);
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    row = ROW_MUSIC;
    seqID = 0;
    sfxID = 0;
    SND::loadAllSoundEffects();
    return 1;
}

Object* SoundTestScene::construct()
{
    return new SoundTestScene;
}
