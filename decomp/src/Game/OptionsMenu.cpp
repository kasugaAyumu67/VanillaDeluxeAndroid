// ov000
#include "Game/OptionsMenu.hpp"
#include "Entity/Scene.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Graphics/SubScroll.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA

#define ERROR_WRITING_OPTIONS 15        // for the scene that tells it

#define HUD_FRAMES 12
#define HUD_DISTANCE 250                // pixels, like the ones below
#define MAP_HUD_Y 4
#define MENU_FRAMES 15
#define MENU_DISTANCE 320               // in the first or last MENU_FRAMES - CONTROLS_FRAMES frames
#define CONTROLS_FRAMES 3               // how much later the second row comes
#define CONTROLS_DISTANCE 80
#define OK_FRAMES 3
#define WAIT_FRAMES 10

#define ROW_PLANES (GX_PLANE_BG1 | GX_PLANE_BG2)

namespace OptionsMenu {

enum LayoutObject {                     // where things are
    OBJECT_SOUND_PANEL,
    OBJECT_CONTROLS_PANEL,
    OBJECT_SOUND_LABEL,
    OBJECT_CONTROLS_LABEL = 6,
    OBJECT_BUTTONS = 9,
    OBJECT_OK = 18
};

enum TouchBox {
    BOX_NONE = -1,
    BOX_SOUND,
    BOX_CONTROLS,
    BOX_SOUND_ARROWS,                   // left and right
    BOX_CONTROLS_ARROWS = 4,
    BOX_OK = 6
};

enum { ARROW_LEFT, ARROW_RIGHT, ARROW_COUNT };
enum { LABEL_DASH, LABEL_JUMP, LABEL_COUNT };

enum Palette {                          // added to the pictures' own
    ARROW_PALETTE,
    ARROW_PALETTE_PRESSED,
    ARROW_PALETTE_DIM,
    OK_PALETTE = 0,
    OK_PALETTE_DIM,
    OK_PALETTE_PRESSED,
    BUTTONS_PALETTE_DIM = 0xFF,         // the buttons' colors go with the groups'
    BUTTONS_PALETTE_X = 0xFE,
    BUTTONS_PALETTE_B = 0xFD
};

GXOamAttr* arrowPictures[ARROW_COUNT] = { leftArrowPicture, rightArrowPicture };
GXOamAttr* groupPictures[2] = { groupXPicture, groupBPicture };             // by OptionSave::Controls
GXOamAttr* actionPictures[LABEL_COUNT] = { dashPicture, jumpPicture };
s32 groupObjects[2] = { 8, 7 };                                             // by OptionSave::Controls
s32 soundArrowObjects[ARROW_COUNT] = { 14, 15 };
s32 controlsArrowObjects[ARROW_COUNT] = { 16, 17 };
s32 soundObjects[3] = { 5, 3, 4 };                                          // by OptionSave::Sound
GXOamAttr* soundPictures[3] = { surroundPicture, headphonesPicture, stereoPicture };
s32 actionObjects[2][LABEL_COUNT] = { { 10, 11 }, { 12, 13 } };             // by OptionSave::Controls

u8 slideTimer;
u8 row;
s8 okTimer;
u8 step;
s32 hudX;
s32 menuX;
s32 okDepth;
u32 soundMode;
u32 controls;
s32 okY;
s32 controlsX;

static inline u8 getArrowPalette(s32 arrow, s32 arrowRow, s32 box, s32 firstBox)
{
    if ((arrow == ARROW_LEFT && box == firstBox) || (arrow == ARROW_RIGHT && box == firstBox + 1))
        return ARROW_PALETTE_PRESSED;
    if (row != arrowRow)
        return ARROW_PALETTE_DIM;
    if ((arrow == ARROW_LEFT && Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_LEFT) ||
        (arrow == ARROW_RIGHT && Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_RIGHT))
        return ARROW_PALETTE_PRESSED;
    return ARROW_PALETTE;
}

static inline u8 getButtonsPalette()
{
    if (controls == OptionSave::JUMP_A_B)
        return row == ROW_CONTROLS ? BUTTONS_PALETTE_B : BUTTONS_PALETTE_DIM;
    return row == ROW_CONTROLS ? BUTTONS_PALETTE_X : 0;
}

static inline void moveHUD()
{
    hudX = slideTimer * HUD_DISTANCE / HUD_FRAMES;
    s32 y = Scene::currentSceneID == SCENE_WORLD_MAP ? MAP_HUD_Y : 0;
    SubScroll::set(0, hudX, y);
    SubScroll::set(1, hudX, y);
    SubScroll::set(2, hudX, y);
}

static inline void saveOptions()
{
    if (!Save::writeOptionSave(&Save::optionSave))
        Scene::switchToFileCorruptedScene(ERROR_WRITING_OPTIONS);
}

static inline void selectOK()
{
    row = ROW_OK;
    step = OK_GOES_DOWN;
    okTimer = OK_FRAMES;
}

static inline void choosePreviousSound()
{
    if (soundMode == OptionSave::SURROUND)
        soundMode = OptionSave::STEREO;
    else
        soundMode--;
}

static inline void chooseNextSound()
{
    if (soundMode == OptionSave::STEREO)
        soundMode = OptionSave::SURROUND;
    else
        soundMode++;
}

void render()
{
    if (step == LOADING)
        return;

    s32 box = BOX_NONE;
    if (GX_GetDispSelect() != 0)
        box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);

    s32 x = menuX;
    u8 palette = row != ROW_SOUND;
    UI::drawSub(OBJECT_SOUND_LABEL, soundLabelPicture, palette, x, 0);
    UI::drawSub(soundObjects[soundMode], soundPictures[soundMode], palette, x, 0);
    UI::drawSub(OBJECT_SOUND_PANEL, soundPanelPicture, palette, x, 0);
    for (s32 i = 0; i < ARROW_COUNT; i++)
        UI::drawSub(soundArrowObjects[i], arrowPictures[i], getArrowPalette(i, ROW_SOUND, box, BOX_SOUND_ARROWS), x, 0);

    x = menuX + controlsX;
    UI::drawSub(OBJECT_BUTTONS, buttonsPicture, getButtonsPalette(), x, 0);
    palette = row != ROW_CONTROLS;
    UI::drawSub(OBJECT_CONTROLS_LABEL, controlsLabelPicture, palette, x, 0);
    for (s32 i = 0; i < LABEL_COUNT; i++)
        UI::drawSub(actionObjects[controls][i], actionPictures[i], palette, x, 0);
    UI::drawSub(groupObjects[controls], groupPictures[controls], palette, x, 0);
    UI::drawSub(OBJECT_CONTROLS_PANEL, controlsPanelPicture, palette, x, 0);
    for (s32 i = 0; i < ARROW_COUNT; i++)
        UI::drawSub(controlsArrowObjects[i], arrowPictures[i], getArrowPalette(i, ROW_CONTROLS, box, BOX_CONTROLS_ARROWS),
                    x, 0);

    palette = OK_PALETTE_DIM;
    if (row == ROW_OK)
        palette = step == OK_GOES_DOWN || step == OK_COMES_UP ? OK_PALETTE_PRESSED : OK_PALETTE;
    UI::drawSub(OBJECT_OK, okPicture, palette, okDepth, okY + okDepth);
}

void restoreMap()
{
    BottomScreen::showMapGraphics();
    GXS_SetVisiblePlane(GXS_GetVisiblePlane() | GX_PLANE_BG0 | ROW_PLANES);
    slideTimer = HUD_FRAMES;
    step = HUD_COMES;
}

void restoreStage()
{
    BottomScreen::showStageGraphics();
    if (Game::mapFlags & Game::MAP_TOAD_HOUSE || Game::currentWorldNode == StageHUD::NODE_WARP_CANNON)
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() | GX_PLANE_BG2);
    else
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() | ROW_PLANES);
    slideTimer = HUD_FRAMES;
    step = HUD_COMES;
}

void load()
{
    BottomScreen::showOptionsGraphics();
    row = ROW_SOUND;
    soundMode = Save::optionSave.soundMode;
    controls = Game::controls[0];
    step = MENU_COMES;
}

void slideHUDIn()
{
    if (slideTimer != 0) {
        slideTimer--;
        moveHUD();
    } else {
        step = CLOSED;
    }
}

void slideOut()
{
    if (slideTimer < MENU_FRAMES) {
        slideTimer++;
        menuX = slideTimer * MENU_DISTANCE / (MENU_FRAMES - CONTROLS_FRAMES);
        controlsX = slideTimer < CONTROLS_FRAMES ? -menuX : -CONTROLS_DISTANCE;
        okY = (menuX + controlsX) >> 2;
        return;
    }
    step++;
    saveOptions();
}

void wait()
{
    if (okTimer != 0) {
        okTimer--;
        return;
    }
    step++;
    slideTimer = 0;
    controlsX = 0;
    menuX = 0;
    okY = 0;
}

void releaseOK()
{
    if (okTimer != 0) {
        okTimer--;
        okDepth = okTimer;
        return;
    }
    okTimer = WAIT_FRAMES;
    step++;
}

void pressOK()
{
    if (okTimer == 0) {
        okTimer = OK_FRAMES;
        step++;
        return;
    }
    okTimer--;
    okDepth = OK_FRAMES - okTimer;
}

void update()
{
    u32 oldSoundMode = soundMode;
    u32 oldControls = controls;
    Touch::updatePlayers();
    if (Touch::isPlayerPressed(0) && GX_GetDispSelect() == 1) {
        switch (UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0])) {
        case BOX_SOUND:
        case BOX_SOUND_ARROWS + ARROW_RIGHT:
            row = ROW_SOUND;
            chooseNextSound();
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_SOUND_ARROWS:
            row = ROW_SOUND;
            choosePreviousSound();
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_CONTROLS:
        case BOX_CONTROLS_ARROWS:
        case BOX_CONTROLS_ARROWS + ARROW_RIGHT:
            row = ROW_CONTROLS;
            controls ^= 1;
            SND::playSFX(SFX_CURSOR, NULL);
            break;
        case BOX_OK:
            selectOK();
            SND::playSFX(SFX_ACCEPT, NULL);
            saveOptions();
            break;
        }
    } else {
        u16 keys = Input::getPressedKeys(0);
        if ((keys & PAD_BUTTON_A && row == ROW_OK) || keys & PAD_BUTTON_B) {
            selectOK();
            if (keys & PAD_BUTTON_B) {
                SND::playSFX(SFX_BACK, NULL);
            } else {
                SND::playSFX(SFX_ACCEPT, NULL);
                saveOptions();
            }
        } else {
            keys = Input::getPressedKeys(Input::localConsoleID);
            if (keys & (PAD_KEY_DOWN | PAD_BUTTON_A)) {
                if (row < ROW_OK) {
                    row++;
                    SND::playSFX(SFX_CURSOR, NULL);
                }
            } else if (keys & PAD_KEY_UP) {
                if (row != ROW_SOUND) {
                    row--;
                    SND::playSFX(SFX_CURSOR, NULL);
                }
            } else if (keys & PAD_KEY_LEFT) {
                if (row == ROW_SOUND)
                    choosePreviousSound();
                else if (row == ROW_CONTROLS)
                    controls ^= 1;
                if (row != ROW_OK)
                    SND::playSFX(SFX_CURSOR, NULL);
            } else if (keys & PAD_KEY_RIGHT) {
                if (row == ROW_SOUND)
                    chooseNextSound();
                else if (row == ROW_CONTROLS)
                    controls ^= 1;
                if (row != ROW_OK)
                    SND::playSFX(SFX_CURSOR, NULL);
            }
        }
    }

    if (soundMode != oldSoundMode)
        Game::setSoundMode((OptionSave::Sound)soundMode);
    if (controls != oldControls) {
        Game::controls[0] = controls;
        Save::optionSave.controls = controls;
        Input::setPlayerMapping(controls, 0);
    }
}

void slideIn()
{
    if (slideTimer != 0) {
        slideTimer--;
    } else {
        controlsX = 0;
        step++;
    }
    if (slideTimer < CONTROLS_FRAMES) {
        menuX = 0;
        controlsX = slideTimer * CONTROLS_DISTANCE / CONTROLS_FRAMES;
    } else {
        menuX = (slideTimer - CONTROLS_FRAMES) * MENU_DISTANCE / (MENU_FRAMES - CONTROLS_FRAMES);
    }
    okY = (menuX + controlsX) >> 2;
}

void slideHUDOut()
{
    if (slideTimer < HUD_FRAMES) {
        slideTimer++;
        moveHUD();
        return;
    }
    if (Scene::currentSceneID == SCENE_WORLD_MAP)
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~(GX_PLANE_BG0 | ROW_PLANES));
    else
        GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~ROW_PLANES);
    slideTimer = MENU_FRAMES;
    controlsX = CONTROLS_DISTANCE;
    menuX = MENU_DISTANCE;
    okY = CONTROLS_DISTANCE;
    okDepth = 0;
    step++;
}

void open()
{
    slideTimer = 0;
    step = HUD_LEAVES;
}

}
