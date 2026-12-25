// ov009
#include "Title/TitleScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/UI.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"

enum File {                             // UI_O_menu_option
    FILE_TOUCH_BOXES = 0x79A,
    FILE_LAYOUT,
    FILE_TILES,
    FILE_PALETTES = 0x775
};

// As in a stage, see OptionsMenu.
#define SLIDE_FRAMES 15
#define DISTANCE 320                    // in the first or last SLIDE_FRAMES - CONTROLS_FRAMES frames
#define CONTROLS_FRAMES 3               // how much later the second row comes
#define CONTROLS_DISTANCE 80

enum TouchBox {
    BOX_SOUND,
    BOX_CONTROLS,
    BOX_SOUND_LEFT,
    BOX_SOUND_RIGHT,
    BOX_CONTROLS_LEFT,
    BOX_CONTROLS_RIGHT,
    BOX_OK
};

void TitleScene::slideOptionsOut()
{
    if (slideTimer < SLIDE_FRAMES) {
        slideTimer++;
        optionsX = slideTimer * DISTANCE / (SLIDE_FRAMES - CONTROLS_FRAMES);
        controlsX = slideTimer < CONTROLS_FRAMES ? -optionsX : -CONTROLS_DISTANCE;
        okY = (optionsX + controlsX) >> 2;
        return;
    }
    menu = MAIN_MENU;
    state = MAIN_LOADING;
    if (!Save::writeOptionSave(&Save::optionSave))
        stopForError(ERROR_WRITING_OPTIONS);
}

void TitleScene::waitAfterOK()
{
    if (runButtonTimer())
        return;
    state = OPTIONS_LEAVE;
    slideTimer = 0;
    controlsX = 0;
    optionsX = 0;
    okY = 0;
}

void TitleScene::releaseOK()
{
    if (runButtonTimer()) {
        okDepth = buttonTimer;
    } else {
        state = OPTIONS_WAITING;
        buttonTimer = TITLE_WAIT_FRAMES;
    }
}

void TitleScene::pressOK()
{
    if (runButtonTimer()) {
        okDepth = TITLE_BUTTON_FRAMES - buttonTimer;
    } else {
        state = OPTIONS_OK_UP;
        buttonTimer = TITLE_BUTTON_FRAMES;
    }
}

inline void TitleScene::selectOK()
{
    optionsRow = ROW_OK;
    state = OPTIONS_OK_DOWN;
    buttonTimer = TITLE_BUTTON_FRAMES;
}

inline void TitleScene::choosePreviousSound()
{
    if (soundMode == OptionSave::SURROUND)
        soundMode = OptionSave::STEREO;
    else
        soundMode--;
}

inline void TitleScene::chooseNextSound()
{
    if (soundMode == OptionSave::STEREO)
        soundMode = OptionSave::SURROUND;
    else
        soundMode++;
}

void TitleScene::chooseOptions()
{
    s32 oldSoundMode = soundMode;
    s32 oldControls = controls;
    if (Touch::isPlayerPressed(0)) {
        switch (UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0])) {
        case BOX_SOUND:
        case BOX_SOUND_RIGHT:
            optionsRow = ROW_SOUND;
            chooseNextSound();
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_SOUND_LEFT:
            optionsRow = ROW_SOUND;
            choosePreviousSound();
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_CONTROLS:
        case BOX_CONTROLS_LEFT:
        case BOX_CONTROLS_RIGHT:
            optionsRow = ROW_CONTROLS;
            controls ^= 1;
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_OK:
            selectOK();
            SND::playSFX(SFX_ACCEPT, NULL);
            break;
        }
    } else {
        u16 keys = Input::getPressedKeys(0);
        if ((keys & PAD_BUTTON_A && optionsRow == ROW_OK) || keys & PAD_BUTTON_B) {
            selectOK();
            SND::playSFX(keys & PAD_BUTTON_B ? SFX_BACK : SFX_ACCEPT, NULL);
        } else {
            keys = Input::getPressedKeys(Input::localConsoleID);
            if (keys & (PAD_KEY_DOWN | PAD_BUTTON_A)) {
                if (optionsRow < ROW_OK) {
                    optionsRow++;
                    SND::playSFX(SFX_CURSOR, NULL);
                }
            } else if (keys & PAD_KEY_UP) {
                if (optionsRow != ROW_SOUND) {
                    optionsRow--;
                    SND::playSFX(SFX_CURSOR, NULL);
                }
            } else if (keys & PAD_KEY_LEFT) {
                if (optionsRow == ROW_SOUND)
                    choosePreviousSound();
                else if (optionsRow == ROW_CONTROLS)
                    controls ^= 1;
                if (optionsRow != ROW_OK)
                    SND::playSFX(SFX_CURSOR, NULL);
            } else if (keys & PAD_KEY_RIGHT) {
                if (optionsRow == ROW_SOUND)
                    chooseNextSound();
                else if (optionsRow == ROW_CONTROLS)
                    controls ^= 1;
                if (optionsRow != ROW_OK)
                    SND::playSFX(SFX_CURSOR, NULL);
            }
        }
    }

    if (soundMode != oldSoundMode)
        Game::setSoundMode((OptionSave::Sound)soundMode);
    if (controls != oldControls) {
        Game::controls[0] = controls;
        Save::optionSave.controls = controls;
    }
}

void TitleScene::slideOptionsIn()
{
    if (slideTimer != 0) {
        slideTimer--;
    } else {
        state = OPTIONS_CHOOSING;
        controlsX = 0;
    }
    if (slideTimer < CONTROLS_FRAMES) {
        optionsX = 0;
        controlsX = slideTimer * CONTROLS_DISTANCE / CONTROLS_FRAMES;
    } else {
        optionsX = (slideTimer - CONTROLS_FRAMES) * DISTANCE / (SLIDE_FRAMES - CONTROLS_FRAMES);
    }
    okY = (optionsX + controlsX) >> 2;
}

void TitleScene::loadOptions()
{
    BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_TOUCH_BOXES, false);
    UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false), boxes);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    FS::loadFileLZ77(FILE_TILES, (void*)GXS_VRAM_OBJ);
    FS::loadFileLZ77(FILE_PALETTES, (void*)GXS_OBJ_PLTT);
    state = OPTIONS_COME;
    optionsRow = ROW_SOUND;
    slideTimer = SLIDE_FRAMES;
    controlsX = CONTROLS_DISTANCE;
    optionsX = DISTANCE;
    okY = CONTROLS_DISTANCE;
    okDepth = 0;
}

void TitleScene::updateOptions()
{
    static StateFunction functions[OPTIONS_STATE_COUNT] = {
        &TitleScene::loadOptions,
        &TitleScene::slideOptionsIn,
        &TitleScene::chooseOptions,
        &TitleScene::pressOK,
        &TitleScene::releaseOK,
        &TitleScene::waitAfterOK,
        &TitleScene::slideOptionsOut
    };
    (this->*functions[state])();
}
