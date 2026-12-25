// ov009
#include "Title/TitleScene.hpp"
#include "Game/BottomScreen.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Title/TitleSounds.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/TitleRows.hpp"
#endif

enum File {                                 // UI_O_menu_select
    FILE_TOUCH_BOXES = 0x79D,
    FILE_LAYOUT,
    FILE_TILES,
    FILE_PALETTES = 0x776
};

#define FILE_DELAY 2                        // frames between two files that slide
#define FILES_SLIDE_FRAMES (TITLE_SLIDE_FRAMES + (SAVE_FILE_COUNT - 1) * FILE_DELAY)
#define START_FRAMES 68                     // until a chosen file begins
#define MUSIC_FADE_FRAMES 30
#define LUIGI_BUTTONS (PAD_BUTTON_L | PAD_BUTTON_R)

#define OAM_SIZE 0x400

#ifdef NSMB_PC
static inline s32 getSlideFrames() { return PC_hasTitleRows() ? PC_rowFrames() : FILES_SLIDE_FRAMES; }
#else
static inline s32 getSlideFrames() { return FILES_SLIDE_FRAMES; }
#endif

void TitleScene::leaveFileSelect()
{
    if (slideMessageOut()) {
        buttonsY = messageY;
        return;
    }
    switch (fileSelection) {
    case SELECT_ERASE:
        menu = ERASE_MENU;
        state = ERASE_BEGIN;
        beginErase();
        break;
    default:
        menu = COPY_MENU;
        state = COPY_BEGIN;
        beginCopy();
        break;
    }
}

void TitleScene::slideFilesOut()
{
    if (slideTimer < getSlideFrames()) {
        slideTimer++;
        for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
            files[i].x = getFileDistance(slideTimer - i * FILE_DELAY);
            if (files[i].x < 0)
                files[i].x = 0;
        }
        messageY = getMessageDistance(slideTimer);
        backY = messageY;
        buttonsY = messageY;
        placeMessage();
        return;
    }
#ifdef NSMB_PC
    if (menuSelection == ITEM_MINIGAMES || menuSelection == ITEM_MARIO_VS_LUIGI) {
        switchScene(menuSelection == ITEM_MINIGAMES ? SCENE_MINIGAMES : SCENE_VS_CONNECT, 0);
        Game::fader.enableSubScreenFading();
        return;
    }
#endif
    menu = MAIN_MENU;
    state = MAIN_LOADING;
}

void TitleScene::finishFileButton()
{
    if (runButtonTimer())
        return;
    if (goingBack == true) {
        state = FILES_LEAVE;
        slideTimer = 0;
        goingBack = false;
        backHighlighted = false;
        return;
    }
#ifdef NSMB_PC
    if (fileSelection == PC_SELECT_MARIO_VS_LUIGI) {
        switch (PC_askWay(PC_LINK_FOR_MARIO_VS_LUIGI)) {
        case PC_LINK_WAITING:
            return;
        case PC_LINK_BACK:
            SND::playSFX(SFX_BACK, NULL);
            state = FILES_CHOOSING;
            return;
        case PC_LINK_CHOSEN:
            SND::playSFX(SFX_ACCEPT, NULL);
            SND::stopBGM(MUSIC_FADE_FRAMES);
            break;
        }
    }
    if (PC_isModeSelected(*this)) {
        menuSelection = fileSelection == PC_SELECT_MINIGAMES ? ITEM_MINIGAMES : ITEM_MARIO_VS_LUIGI;
        state = FILES_LEAVE;
        slideTimer = 0;
        return;
    }
#endif
    switch (fileSelection) {
    case 0:
    case 1:
    case 2:
        if (!Save::loadMainSave(fileSelection, 0, &Save::mainSave))
            break;
        if (isFileSaved(fileSelection))
            switchScene(Save::getWorldmapSceneID(), Save::mainSave.currentWorld);
        else
            switchScene(SCENE_TITLE, SETTINGS_OPENING);
        Game::fader.enableMainScreenFading();
        Game::fader.enableSubScreenFading();
        break;
    case SELECT_COPY:
    case SELECT_ERASE:
        state = FILES_STAY;
        slideTimer = 0;
        break;
    }
}

void TitleScene::releaseFileButton()
{
    if (runButtonTimer()) {
        setFileButtonDepth(buttonTimer);
        return;
    }
    state = FILES_CHOSEN;
    if (goingBack != true && fileSelection < SAVE_FILE_COUNT)
        buttonTimer = START_FRAMES;
    else
        buttonTimer = TITLE_WAIT_FRAMES;
    backHighlighted = false;
}

void TitleScene::pressFileButton()
{
    if (runButtonTimer()) {
        setFileButtonDepth(TITLE_BUTTON_FRAMES - buttonTimer);
        return;
    }
    state = FILES_BUTTON_UP;
    buttonTimer = TITLE_BUTTON_FRAMES;
}

void TitleScene::setFileButtonDepth(s32 depth)
{
    if (goingBack == true) {
        backDepth = depth;
        return;
    }
#ifdef NSMB_PC
    if (PC_isModeSelected(*this)) {
        menuButtons[fileSelection - PC_SELECT_MINIGAMES].x = depth;
        return;
    }
#endif
    switch (fileSelection) {
    case 0:
    case 1:
    case 2:
        placeFile(fileSelection, depth, depth);
        break;
    case SELECT_COPY:
        leftButtonDepth = depth;
        break;
    case SELECT_ERASE:
        rightButtonDepth = depth;
        break;
    }
}

// Whoever holds L and R while choosing a file plays as Luigi.
inline void TitleScene::chooseCharacter()
{
    bool luigi = (Input::getHeldKeys(Input::localConsoleID) & LUIGI_BUTTONS) == LUIGI_BUTTONS;
#ifdef NSMB_PC
    luigi = luigi || (PC_hasTitleRows() && PC_value(PC_LUIGI) != 0);        // (as shown beside the file)
#endif
    if (luigi) {
        Game::luigiMode = true;
        SND::playSFX(SFX_LUIGI_DECIDE, NULL);
    } else {
        Game::luigiMode = false;
    }
    SND::Internal::setLuigiSounds(Game::luigiMode);
}

void TitleScene::selectFile()
{
    u8 oldState = state;
    u8 oldSelection = fileSelection;
    if (Touch::isPlayerPressed(0)) {
        if (isBackTouched() == true) {
            state = FILES_BUTTON_DOWN;
            goingBack = true;
            backHighlighted = true;
#ifdef NSMB_PC
        } else if (PC_hasTitleRows() && PC_touchedTitleRow() >= 0) {
            s32 row = PC_touchedTitleRow();
            if (row == PC_TOUCH_CHARACTER) {
                PC_changeCharacter(1);
                return;
            }
            fileSelection = PC_SELECT_MINIGAMES + row;
            state = FILES_BUTTON_DOWN;
            if (fileSelection == PC_SELECT_MINIGAMES)
                SND::stopBGM(MUSIC_FADE_FRAMES);
#endif
        } else {
            s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
            switch (box) {
            case 0:
            case 1:
            case 2:
                fileSelection = box;
                state = FILES_BUTTON_DOWN;
                SND::stopBGM(MUSIC_FADE_FRAMES);
                SND::playSFX(SFX_FILE_SELECTED, NULL);
                buttonTimer = TITLE_BUTTON_FRAMES;
                chooseCharacter();
                return;
            case TOUCH_COPY:
                if (isAnyFileSaved() == true) {
                    fileSelection = SELECT_COPY;
                    state = FILES_BUTTON_DOWN;
                }
                break;
            case TOUCH_ERASE:
                if (isAnyFileSaved() == true) {
                    fileSelection = SELECT_ERASE;
                    state = FILES_BUTTON_DOWN;
                }
                break;
            }
        }
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_A) {
        state = FILES_BUTTON_DOWN;
        if (fileSelection < SAVE_FILE_COUNT) {
            SND::playSFX(SFX_FILE_SELECTED, NULL);
            SND::stopBGM(MUSIC_FADE_FRAMES);
            chooseCharacter();
        } else {
            SND::playSFX(SFX_ACCEPT, NULL);
#ifdef NSMB_PC
            if (fileSelection == PC_SELECT_MINIGAMES)
                SND::stopBGM(MUSIC_FADE_FRAMES);
#endif
        }
        buttonTimer = TITLE_BUTTON_FRAMES;
        return;
    } else if (Input::getPressedKeys(0) & PAD_BUTTON_B) {
        state = FILES_BUTTON_DOWN;
        goingBack = true;
        backHighlighted = true;
    } else {
        u16 keys = Input::getPressedKeys(Input::localConsoleID);
#ifdef NSMB_PC
        if (PC_hasTitleRows()) {
            if (keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT) && oldSelection < SAVE_FILE_COUNT) {
                PC_changeCharacter(keys & PAD_KEY_LEFT ? -1 : 1);
                return;
            }
            // Between the files and the two buttons.
            if (keys & PAD_KEY_DOWN && (oldSelection == SAVE_FILE_COUNT - 1 || oldSelection == PC_SELECT_MINIGAMES)) {
                fileSelection = oldSelection == PC_SELECT_MINIGAMES ? PC_SELECT_MARIO_VS_LUIGI : PC_SELECT_MINIGAMES;
                keys = 0;
            } else if (keys & PAD_KEY_DOWN && oldSelection == PC_SELECT_MARIO_VS_LUIGI && isAnyFileSaved()) {
                fileSelection = SELECT_COPY;
                keys = 0;
            } else if (keys & PAD_KEY_UP && oldSelection >= SELECT_COPY) {
                fileSelection = oldSelection == PC_SELECT_MINIGAMES ? SAVE_FILE_COUNT - 1
                                : oldSelection == PC_SELECT_MARIO_VS_LUIGI ? PC_SELECT_MINIGAMES : PC_SELECT_MARIO_VS_LUIGI;
                keys = 0;
            }
        }
#endif
        if (keys & PAD_KEY_DOWN && oldSelection < SELECT_COPY) {
            if (oldSelection + 1 == SELECT_COPY && !isAnyFileSaved())
                return;
            fileSelection++;
        } else if (keys & PAD_KEY_RIGHT && oldSelection == SELECT_COPY) {
            fileSelection = SELECT_ERASE;
        } else if (keys & PAD_KEY_LEFT && oldSelection == SELECT_ERASE) {
            fileSelection = SELECT_COPY;
        } else if (keys & PAD_KEY_UP && oldSelection != 0) {
            if (oldSelection == SELECT_ERASE)
                fileSelection = SAVE_FILE_COUNT - 1;
            else
                fileSelection--;
        }
    }
    playSounds(oldState, state, oldSelection, fileSelection, TITLE_BUTTON_FRAMES);
}

void TitleScene::slideFilesIn()
{
#ifdef NSMB_PC
    if (Game::fader.isFading(1))                        // (back from the minigames or Mario vs. Luigi)
        return;
#endif
    if (slideTimer != 0) {
        slideTimer--;
        messageY = getMessageDistance(slideTimer);
    } else {
        state = FILES_CHOOSING;
        messageY = 0;
        filesStay = false;
    }
    buttonsY = messageY;
    placeMessage();
    if (filesStay)
        return;
    backY = messageY;
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        files[i].x = getFileDistance(slideTimer - (SAVE_FILE_COUNT - 1 - i) * FILE_DELAY);
        if (files[i].x < 0)
            files[i].x = 0;
    }
}

void TitleScene::beginFileSelect()
{
    if (!filesStay) {
        backY = TITLE_MESSAGE_DISTANCE;
        resetOffsets();
        for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
            files[i].x = TITLE_FILE_DISTANCE;
    }
    messageY = TITLE_MESSAGE_DISTANCE;
    buttonsY = TITLE_MESSAGE_DISTANCE;
    rightButtonDepth = 0;
    leftButtonDepth = 0;
    setMessage(MESSAGE_SELECT_FILE, messageY);
    goingBack = false;
    backHighlighted = false;
    state = FILES_COME;
    slideTimer = getSlideFrames();
#ifdef NSMB_PC
    if (filesStay && PC_hasTitleRows())
        slideTimer = TITLE_SLIDE_FRAMES;
    menuSelection = ITEM_MARIO_GAME;
    PC_forgetTitleRows();
#endif
}

void TitleScene::loadFileSelect()
{
    MIi_CpuClearFast(GX_LCD_HEIGHT, (void*)GXS_OAM, OAM_SIZE);      // all sprites below the screen
    BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_TOUCH_BOXES, false);
    UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false), boxes);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    FS::loadFileLZ77(FILE_TILES, (void*)GXS_VRAM_OBJ);
    FS::loadFileLZ77(FILE_PALETTES, (void*)GXS_OBJ_PLTT);
    BottomScreen::loadMenuPictures();
}

void TitleScene::updateFileSelect()
{
    static StateFunction functions[FILES_STATE_COUNT] = {
        &TitleScene::beginFileSelect,
        &TitleScene::slideFilesIn,
        &TitleScene::selectFile,
        &TitleScene::pressFileButton,
        &TitleScene::releaseFileButton,
        &TitleScene::finishFileButton,
        &TitleScene::slideFilesOut,
        &TitleScene::leaveFileSelect
    };
    (this->*functions[state])();
}
