// ov008
#include "Ending/MainScreen.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/OAM.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"

enum {                                  // in the first text file
    TEXT_SAVE_REQUEST = 7,
    TEXT_EXIT_REQUEST = 9,
    TEXT_SAVING = 11,
    TEXT_EXIT = 12
};

enum { SPRITE_FILES = 0 };             // what loadFilesToVRAM() has for this

#define FILE_DIALOG_PALETTE 0x75C
#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define ERROR_WRITING 15                // for the scene that tells it
#define FADE_FRAMES 30
#define TEXT_FRAMES 120
#define ALL_PLANES (GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ | GX_PLANE_BACKDROP)

namespace End {

namespace MainScreen {

u8 dialogSelection;
u8 state;
s32 dialogTimer;
s32 brightnessTimer;
void* bmg;
TextBox textbox;

void loadText(u32 stringIndex, bool dialogBox)
{
    if (dialogBox)
        textbox.setDialogBox();
    else
        textbox.setStandardBox();
    textbox.loadText(bmg, stringIndex);
}

void setExit()
{
    loadText(TEXT_EXIT, false);
    state = STATE_EXIT;
    dialogTimer = TEXT_FRAMES;
}

void setSave()
{
    loadText(TEXT_SAVING, false);
    state = STATE_SAVE;
    dialogTimer = TEXT_FRAMES;
    App::sleepControl |= App::WRITING_SAVE;
}

void setExitRequest()
{
    loadText(TEXT_EXIT_REQUEST, true);
    state = STATE_EXIT_REQUEST;
    dialogSelection = SELECTION_NO;
}

void setSaveRequest()
{
    loadText(TEXT_SAVE_REQUEST, true);
    state = STATE_SAVE_REQUEST;
    dialogSelection = SELECTION_YES;
}

void setStoryCompleted()
{
    if (state == STATE_NONE) {
        state = STATE_INIT;
        Save::mainSave.completion |= MainSave::STORY_COMPLETED;
    }
}

void render()
{
    if (state <= 2)
        return;
    switch (state) {
    case STATE_FADE_IN:
    case STATE_SAVE_REQUEST:
    case STATE_EXIT_REQUEST:
        textbox.renderArrows(dialogSelection, 0, 0);
        break;
    case STATE_EXIT:
        if (dialogTimer == 0)
            TextBox::renderAButton(0, 0);
        break;
    }
    textbox.renderText(0, 0);
    TextBox::renderOpaqueBox(0, 0, NULL);
}

static inline void leave()
{
    Scene::switchScene(SCENE_TITLE, 0);
    state = STATE_END;
}

static inline void updateRequest()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_KEY_LEFT) {
        if (dialogSelection > SELECTION_YES) {
            dialogSelection--;
            SND::playSFX(SFX_CURSOR, NULL);
        }
    }
    else if (keys & PAD_KEY_RIGHT) {
        if (dialogSelection < SELECTION_NO) {
            dialogSelection++;
            SND::playSFX(SFX_CURSOR, NULL);
        }
    }
    else if (keys & PAD_BUTTON_A) {
        SND::playSFX(SFX_ACCEPT, NULL);
        switch (state) {
        case STATE_SAVE_REQUEST:
            if (dialogSelection == SELECTION_YES)
                setSave();
            else
                setExitRequest();
            break;
        case STATE_EXIT_REQUEST:
            if (dialogSelection == SELECTION_YES)
                leave();
            else
                setSaveRequest();
            break;
        }
    }
    else if (keys & PAD_BUTTON_B) {
        SND::playSFX(SFX_ACCEPT, NULL);
        switch (state) {
        case STATE_SAVE_REQUEST:
            setExitRequest();
            break;
        case STATE_EXIT_REQUEST:
            setSaveRequest();
            break;
        }
    }
}

void update()
{
    switch (state) {
    case STATE_INIT: {
        brightnessTimer = FADE_FRAMES;
        setSaveRequest();
        state = STATE_FADE_IN;
        u32 planes = Game::visiblePlaneMain & ~(GX_PLANE_BG0 | GX_PLANE_BG1);
        GX_SetVisiblePlane(planes);
        Game::visiblePlaneMain = planes;
        G2_SetBlendBrightness(ALL_PLANES, -16);
        break;
    }
    case STATE_FADE_IN: {
        brightnessTimer--;
        if (brightnessTimer <= 0) {
            G2_SetBlendBrightness(ALL_PLANES, 0);
            state = STATE_SAVE_REQUEST;
            break;
        }
        s32 darkness = brightnessTimer * 16 / FADE_FRAMES;
        if (darkness > 16)
            darkness = 16;
        else if (darkness < 0)
            darkness = 0;
        G2_SetBlendBrightness(ALL_PLANES, -darkness);
        break;
    }
    case STATE_SAVE_REQUEST:
    case STATE_EXIT_REQUEST:
        updateRequest();
        break;
    case STATE_SAVE:
        if (dialogTimer > 0) {
            dialogTimer--;
            break;
        }
        if (Save::onStoryFinished(Save::optionSave.activeSlot, &Save::mainSave))
            setExit();
        else
            Scene::switchToFileCorruptedScene(ERROR_WRITING);
        App::sleepControl &= ~App::WRITING_SAVE;
        break;
    case STATE_EXIT:
        if (dialogTimer > 0) {
            dialogTimer--;
            break;
        }
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            leave();
        }
        break;
    }
}

void destroy()
{
    FS::unloadFile(bmg);
}

void setup()
{
    state = STATE_NONE;
    dialogSelection = SELECTION_YES;
    OAM::setFilesUnloaded();
    OAM::curTileOffset = 0;
    OAM::loadFilesToVRAM(SPRITE_FILES);
    FS::loadOBJPalette(FILE_DIALOG_PALETTE, 0, true);
    textbox.setDefaultBox();
    textbox.loadSingleplayerDialogOptions();
    bmg = FS::loadExtFile(Font::getScriptFileID(0));
}

}

}
