// ov009
#include "Title/TitleScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/UI.hpp"
#include "Sound/SND.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"

#define BUTTON_DEPTH 4
#define BUTTON_SOUND_FRAMES 30
#define MUSIC_FADE_FRAMES 30

u8 TitleScene::menuSelection;
bool TitleScene::menuChosen;

// These two are other programs' or other scenes' matter, with music of their own.
static inline bool leavesTitle(s32 item)
{
    return item == TitleScene::ITEM_MARIO_VS_LUIGI || item == TitleScene::ITEM_MINIGAMES;
}

void TitleScene::leaveMainMenu()
{
    if (slideTimer < TITLE_SLIDE_FRAMES) {
        slideTimer++;
        return;
    }
    switch (menuSelection) {
    case ITEM_MARIO_GAME:
        menu = FILE_SELECT;
        state = FILES_BEGIN;
        fileSelection = 0;
        loadFileSelect();
        break;
    case ITEM_MARIO_VS_LUIGI:
        switchScene(SCENE_VS_CONNECT, 0);
        Game::fader.enableSubScreenFading();
        break;
    case ITEM_MINIGAMES:
        switchScene(SCENE_MINIGAMES, 0);
        Game::fader.enableSubScreenFading();
        break;
    case ITEM_OPTIONS:
        menu = OPTIONS_MENU;
        state = OPTIONS_LOADING;
        break;
    }
}

void TitleScene::waitInMainMenu()
{
    if (buttonTimer > 0)
        buttonTimer--;
    else
        state = MAIN_LEAVES;
}

void TitleScene::releaseMenuButton()
{
    if (menuButtonDepth > 0) {
        menuButtonDepth--;
    } else {
        buttonTimer = TITLE_WAIT_FRAMES;
        state = MAIN_WAITING;
    }
}

void TitleScene::pressMenuButton()
{
    if (menuButtonDepth < BUTTON_DEPTH)
        menuButtonDepth++;
    if (menuButtonDepth >= BUTTON_DEPTH) {
        slideTimer = 0;
        state = MAIN_BUTTON_UP;
        buttonTimer = 0;
    }
}

void TitleScene::selectMenuButton()
{
    u8 oldState = state;
    u8 oldSelection = menuSelection;
    if (Touch::isPlayerPressed(0)) {
        s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
        if (box >= 0 && box < ITEM_COUNT) {
            if (leavesTitle(box))
                SND::stopBGM(MUSIC_FADE_FRAMES);
            menuSelection = box;
            state = MAIN_BUTTON_DOWN;
            menuChosen = true;
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        if (leavesTitle(oldSelection))
            SND::stopBGM(MUSIC_FADE_FRAMES);
        state = MAIN_BUTTON_DOWN;
        menuChosen = true;
    } else {
        u16 keys = Input::getPressedKeys(Input::localConsoleID);
        if (keys & PAD_KEY_DOWN) {
            if (oldSelection != ITEM_OPTIONS)
                menuSelection++;
        } else if (keys & PAD_KEY_UP) {
            if (oldSelection != ITEM_MARIO_GAME)
                menuSelection--;
        }
    }
    playSounds(oldState, state, oldSelection, menuSelection, BUTTON_SOUND_FRAMES);
}

void TitleScene::slideMainMenuIn()
{
    if (Game::fader.isFading(0) || Game::fader.isFading(1))
        return;
    if (slideTimer != 0) {
        slideTimer--;
    } else {
        state = MAIN_CHOOSING;
        menuChosen = false;
    }
}

void TitleScene::beginMainMenu()
{
    loadMainMenu();
    readFiles();
    state = MAIN_COMES;
    slideTimer = TITLE_SLIDE_FRAMES;
    menuButtonDepth = 0;
}

void TitleScene::updateMainMenu()
{
    static StateFunction functions[MAIN_STATE_COUNT] = {
        &TitleScene::beginMainMenu,
        &TitleScene::slideMainMenuIn,
        &TitleScene::selectMenuButton,
        &TitleScene::pressMenuButton,
        &TitleScene::releaseMenuButton,
        &TitleScene::waitInMainMenu,
        &TitleScene::leaveMainMenu
    };
    (this->*functions[state])();
}
