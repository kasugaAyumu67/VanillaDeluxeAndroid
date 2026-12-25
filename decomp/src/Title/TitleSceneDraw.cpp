// ov009
#include "Title/TitleScene.hpp"
#include "Game/OptionsMenu.hpp"
#include "Graphics/UI.hpp"
#include "Math/Math.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Title/TitlePictures.hpp"
#ifdef NSMB_PC
#include "PC/TitleRows.hpp"
#endif

#define MESSAGE_BAR_X 128
#define MESSAGE_BAR_Y 16
#define BACK_X 239
#define BACK_Y 175

#define MENU_HEADING_DISTANCE 64        // pixels, all of them
#define MENU_BUTTON_DISTANCE 250
#define MENU_BUTTON_X 24                // of those that aren't selected
#define MENU_BUTTON_Y -4

#define ARROW_PALETTE_COUNT 6
#define ARROW_SPEED 4                   // frames

enum FileSelectObject {                 // where things are; from the first one on, one for each file
    OBJECT_BUTTON_A = 1,
    OBJECT_PANEL,
    OBJECT_FILE = OBJECT_PANEL + SAVE_FILE_COUNT,
    OBJECT_NEW = OBJECT_FILE + SAVE_FILE_COUNT,
    OBJECT_WORLD = OBJECT_NEW + SAVE_FILE_COUNT,
    OBJECT_WORLD_NUMBER = OBJECT_WORLD + SAVE_FILE_COUNT,
    OBJECT_STARS = OBJECT_WORLD_NUMBER + SAVE_FILE_COUNT,
    OBJECT_ARROW = OBJECT_STARS + SAVE_FILE_COUNT,
    OBJECT_COPY,
    OBJECT_ERASE,
    OBJECT_YES,
    OBJECT_NO
};

enum MainMenuObject {
    OBJECT_HEADING                      // the buttons follow
};

enum OptionsObject {
    OBJECT_SOUND_PANEL,
    OBJECT_CONTROLS_PANEL,
    OBJECT_SOUND_LABEL,
    OBJECT_CONTROLS_LABEL = 6,
    OBJECT_BUTTONS = 9,
    OBJECT_OK = 18
};

enum OptionsTouchBox { BOX_SOUND_ARROWS = 2, BOX_CONTROLS_ARROWS = 4 };         // left and right

enum { ARROW_LEFT, ARROW_RIGHT, ARROW_COUNT };
enum { LABEL_DASH, LABEL_JUMP, LABEL_COUNT };

enum Palette {                          // added to the pictures' own
    PALETTE_SELECTED,
    PALETTE_LEAVING,                    // selected while the menu goes back to the main menu
    PALETTE_NOT_SELECTED,
    PALETTE_COPY_DISABLED = 4,
    PALETTE_ERASE_FILE = 7,
    PALETTE_ERASE_DISABLED,
    PALETTE_COPY_SOURCE = 11,
    PALETTE_FILE_DISABLED,

    PALETTE_COPY_ANSWERS = 4,           // added to the first and third one
    PALETTE_ERASE_ANSWERS = 0,

    BAR_PALETTE_SELECT = 0,
    BAR_PALETTE_ERASE = 4,
    BAR_PALETTE_COPY = 8,

    ARROW_PALETTE = 0,                  // the options, as in a stage
    ARROW_PALETTE_PRESSED,
    ARROW_PALETTE_DIM,
    OK_PALETTE = 0,
    OK_PALETTE_DIM,
    OK_PALETTE_PRESSED,
    BUTTONS_PALETTE_DIM = 0xFF,         // the buttons' colors go with the groups'
    BUTTONS_PALETTE_X = 0xFE,
    BUTTONS_PALETTE_B = 0xFD
};

namespace TitlePictures {

GXOamAttr* filePictures[SAVE_FILE_COUNT] = { file1Picture, file2Picture, file3Picture };
GXOamAttr* starPictures[3] = { star1Picture, star2Picture, star3Picture };
GXOamAttr* worldPictures[8] = {
    world1Picture, world2Picture, world3Picture, world4Picture,
    world5Picture, world6Picture, world7Picture, world8Picture
};
s32 menuObjects[TitleScene::ITEM_COUNT] = { 1, 2, 3, 4 };
GXOamAttr* menuPictures[TitleScene::ITEM_COUNT] = {
    marioGamePicture, marioVsLuigiPicture, minigamesPicture, optionsPicture
};

GXOamAttr* arrowPictures[ARROW_COUNT] = { OptionsMenu::leftArrowPicture, OptionsMenu::rightArrowPicture };
GXOamAttr* groupPictures[2] = { OptionsMenu::groupXPicture, OptionsMenu::groupBPicture };      // by OptionSave::Controls
GXOamAttr* actionPictures[LABEL_COUNT] = { OptionsMenu::dashPicture, OptionsMenu::jumpPicture };
s32 groupObjects[2] = { 8, 7 };                                             // by OptionSave::Controls
s32 soundArrowObjects[ARROW_COUNT] = { 14, 15 };
s32 controlsArrowObjects[ARROW_COUNT] = { 16, 17 };
s32 soundObjects[3] = { 5, 3, 4 };                                          // by OptionSave::Sound
GXOamAttr* soundPictures[3] = {
    OptionsMenu::surroundPicture, OptionsMenu::headphonesPicture, OptionsMenu::stereoPicture
};
s32 actionObjects[2][LABEL_COUNT] = { { 10, 11 }, { 12, 13 } };             // by OptionSave::Controls

}

using namespace TitlePictures;

static inline u8 getArrowPalette(s32 arrow, bool selected, s32 box, s32 firstBox)
{
    if ((arrow == ARROW_LEFT && box == firstBox) || (arrow == ARROW_RIGHT && box == firstBox + 1))
        return ARROW_PALETTE_PRESSED;
    if (!selected)
        return ARROW_PALETTE_DIM;
    if ((arrow == ARROW_LEFT && Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_LEFT) ||
        (arrow == ARROW_RIGHT && Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_RIGHT))
        return ARROW_PALETTE_PRESSED;
    return ARROW_PALETTE;
}

static inline u8 getButtonsPalette(s32 controls, bool selected)
{
    if (controls == OptionSave::JUMP_A_B)
        return selected ? BUTTONS_PALETTE_B : BUTTONS_PALETTE_DIM;
    return selected ? BUTTONS_PALETTE_X : 0;
}

u8 TitleScene::getAnswerPalette(s32 which)
{
    switch (menu) {
    case COPY_MENU:
        return PALETTE_COPY_ANSWERS + (which == answer ? PALETTE_SELECTED : PALETTE_NOT_SELECTED);
    case ERASE_MENU:
        return PALETTE_ERASE_ANSWERS + (which == answer ? PALETTE_SELECTED : PALETTE_NOT_SELECTED);
    }
    return PALETTE_SELECTED;
}

u8 TitleScene::getEraseButtonPalette()
{
    switch (menu) {
    case FILE_SELECT:
        if (!isAnyFileSaved())
            return PALETTE_ERASE_DISABLED;
        if (fileSelection != SELECT_ERASE)
            return PALETTE_NOT_SELECTED;
        return state == FILES_LEAVE && !goingBack ? PALETTE_LEAVING : PALETTE_SELECTED;
    }
    return PALETTE_SELECTED;
}

u8 TitleScene::getCopyButtonPalette()
{
    switch (menu) {
    case FILE_SELECT:
        if (!isAnyFileSaved())
            return PALETTE_COPY_DISABLED;
        if (fileSelection != SELECT_COPY)
            return PALETTE_NOT_SELECTED;
        return state == FILES_LEAVE && !goingBack ? PALETTE_LEAVING : PALETTE_SELECTED;
    }
    return PALETTE_SELECTED;
}

u8 TitleScene::getFilePalette(s32 file)
{
    switch (menu) {
    case FILE_SELECT:
        if (file != fileSelection)
            return PALETTE_NOT_SELECTED;
        return state == FILES_LEAVE && !goingBack ? PALETTE_LEAVING : PALETTE_SELECTED;
    case COPY_MENU:
        if (copySourceChosen) {
            if (file == copySource)
                return PALETTE_COPY_SOURCE;
            return file == copyTarget ? PALETTE_SELECTED : PALETTE_NOT_SELECTED;
        }
        if (file == copySource)
            return PALETTE_SELECTED;
        return isFileSaved(file) ? PALETTE_NOT_SELECTED : PALETTE_FILE_DISABLED;
    case ERASE_MENU:
        if (eraseFileChosen)
            return file == fileToErase ? PALETTE_ERASE_FILE : PALETTE_FILE_DISABLED;
        if (file == fileToErase)
            return PALETTE_SELECTED;
        return isFileSaved(file) ? PALETTE_NOT_SELECTED : PALETTE_FILE_DISABLED;
    }
    return PALETTE_SELECTED;
}

void TitleScene::renderMessageBar(u8 palette)
{
    OAM::drawSub(messageBarPicture, MESSAGE_BAR_X, MESSAGE_BAR_Y - messageY, OAM::PRIORITY_1, palette, 0, NULL, 0, NULL,
                 OAM::SETTINGS_NONE);
#ifdef NSMB_PC
    // On a wide screen, the bar goes on to both of its sides (a pixel over it, so that no gap shows).
    if (PC_value(PC_SPRITE_LEFT_SUB) < 0) {
        OAM::drawSub(messageBarPicture, MESSAGE_BAR_X - 255, MESSAGE_BAR_Y - messageY, OAM::PRIORITY_1, palette, 0, NULL, 0,
                     NULL, OAM::SETTINGS_NONE);
        OAM::drawSub(messageBarPicture, MESSAGE_BAR_X + 255, MESSAGE_BAR_Y - messageY, OAM::PRIORITY_1, palette, 0, NULL, 0,
                     NULL, OAM::SETTINGS_NONE);
    }
#endif
}

void TitleScene::renderBackButton()
{
    OAM::drawSub(backPicture, BACK_X + backDepth, BACK_Y + backY + backDepth, OAM::PRIORITY_1, backHighlighted == true, 0,
                 NULL, 0, NULL, OAM::SETTINGS_NONE);
}

void TitleScene::renderFile(s32 file, u8 palette)
{
    const Offset& offset = files[file];
    const Save::FileSummary& summary = summaries[file];
    UI::drawSub(OBJECT_FILE + file, filePictures[file], palette, offset.x, offset.y);
    if (isFileSaved(file)) {
        UI::drawSub(OBJECT_WORLD + file, worldPicture, palette, offset.x, offset.y);
        UI::drawSub(OBJECT_WORLD_NUMBER + file, worldPictures[summary.world], palette, offset.x, offset.y);
    } else {
        UI::drawSub(OBJECT_NEW + file, newFilePicture, palette, offset.x, offset.y);
    }
    UI::drawSub(OBJECT_PANEL + file, filePanelPicture, palette, offset.x, offset.y);

    s32 stars = 0;
    if (summary.flags & Save::FileSummary::STORY_COMPLETED)
        stars = 1;
    if (summary.flags & Save::FileSummary::LEVELS_COMPLETED)
        stars = 2;
    if (summary.flags & Save::FileSummary::EVERYTHING_COMPLETED)
        stars = 3;
    if (stars != 0)
        UI::drawSub(OBJECT_STARS + file, starPictures[stars - 1], 0, offset.x, offset.y);
}

inline void TitleScene::renderAnswers()
{
    UI::drawSub(OBJECT_YES, yesPicture, getAnswerPalette(ANSWER_YES), leftButtonDepth, buttonsY + leftButtonDepth);
    UI::drawSub(OBJECT_NO, noPicture, getAnswerPalette(ANSWER_NO), rightButtonDepth, buttonsY + rightButtonDepth);
}

void TitleScene::renderOptions()
{
    if (state == OPTIONS_LOADING)
        return;
    s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);

    s32 x = optionsX;
    u8 palette = optionsRow != ROW_SOUND;
    UI::drawSub(OBJECT_SOUND_LABEL, OptionsMenu::soundLabelPicture, palette, x, 0);
    UI::drawSub(soundObjects[soundMode], soundPictures[soundMode], palette, x, 0);
    UI::drawSub(OBJECT_SOUND_PANEL, OptionsMenu::soundPanelPicture, palette, x, 0);
    for (s32 i = 0; i < ARROW_COUNT; i++) {
        UI::drawSub(soundArrowObjects[i], arrowPictures[i],
                    getArrowPalette(i, optionsRow == ROW_SOUND, box, BOX_SOUND_ARROWS), x, 0);
    }

    x = optionsX + controlsX;
    palette = getButtonsPalette(controls, optionsRow == ROW_CONTROLS);
    UI::drawSub(OBJECT_BUTTONS, OptionsMenu::buttonsPicture, palette, x, 0);
    palette = optionsRow != ROW_CONTROLS;
    UI::drawSub(OBJECT_CONTROLS_LABEL, OptionsMenu::controlsLabelPicture, palette, x, 0);
    for (s32 i = 0; i < LABEL_COUNT; i++)
        UI::drawSub(actionObjects[controls][i], actionPictures[i], palette, x, 0);
    UI::drawSub(groupObjects[controls], groupPictures[controls], palette, x, 0);
    UI::drawSub(OBJECT_CONTROLS_PANEL, OptionsMenu::controlsPanelPicture, palette, x, 0);
    for (s32 i = 0; i < ARROW_COUNT; i++) {
        UI::drawSub(controlsArrowObjects[i], arrowPictures[i],
                    getArrowPalette(i, optionsRow == ROW_CONTROLS, box, BOX_CONTROLS_ARROWS), x, 0);
    }

    palette = OK_PALETTE_DIM;
    if (optionsRow == ROW_OK)
        palette = state == OPTIONS_OK_DOWN || state == OPTIONS_OK_UP ? OK_PALETTE_PRESSED : OK_PALETTE;
    UI::drawSub(OBJECT_OK, OptionsMenu::okPicture, palette, okDepth, okY + okDepth);
}

void TitleScene::renderEraseMenu()
{
    text.draw();
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
        renderFile(i, getFilePalette(i));
    if (answersShown)
        renderAnswers();
    if (state == ERASE_DONE && messageTimer == 0)
        UI::drawSub(OBJECT_BUTTON_A, buttonAPicture, 0, 0, 0);
    if (!backHidden)
        renderBackButton();
    renderMessageBar(BAR_PALETTE_ERASE);
}

void TitleScene::renderCopyMenu()
{
    text.draw();
    for (s32 i = SAVE_FILE_COUNT - 1; i >= 0; i--) {
        Offset& file = files[i];
        if (file.y < fileY[i]) {
            file.y += file.speed;
            if (file.y > fileY[i]) {
                file.y = fileY[i];
                file.speed = 0;
            }
        } else if (file.y > fileY[i]) {
            file.y -= file.speed;
            if (file.y < fileY[i]) {
                file.y = fileY[i];
                file.speed = 0;
            }
        }
        renderFile(i, getFilePalette(i));
    }
    if (answersShown)
        renderAnswers();
    if (arrowShown) {
        if (!(copyDone && arrowPalette == 0) && Math::frameCounter % ARROW_SPEED == 0) {
            if (arrowPalette < ARROW_PALETTE_COUNT - 1)
                arrowPalette++;
            else
                arrowPalette = 0;
        }
        UI::drawSub(OBJECT_ARROW, arrowDownPicture, arrowPalette, 0, 0);
    }
    if (state == COPY_DONE && messageTimer == 0)
        UI::drawSub(OBJECT_BUTTON_A, buttonAPicture, 0, 0, 0);
    if (!backHidden)
        renderBackButton();
    renderMessageBar(BAR_PALETTE_COPY);
}

void TitleScene::renderFileSelect()
{
    if (state == FILES_BEGIN)
        return;
    text.draw();
#ifdef NSMB_PC
    if (PC_hasTitleRows()) {
        for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
            PCHud piece(PC_HUD_ROW + i);
            Offset offset = files[i];
            if (state == FILES_COME || state == FILES_LEAVE)
                placeFile(i, 0, 0);                     // (the program slides them)
            renderFile(i, getFilePalette(i));
            files[i] = offset;
        }
        {
            PCHud piece(PC_HUD_COPY);
            UI::drawSub(OBJECT_COPY, copyPicture, getCopyButtonPalette(), leftButtonDepth, buttonsY + leftButtonDepth);
        }
        {
            PCHud piece(PC_HUD_ERASE);
            UI::drawSub(OBJECT_ERASE, erasePicture, getEraseButtonPalette(), rightButtonDepth, buttonsY + rightButtonDepth);
        }
        PC_drawTitleRows(*this);
        renderBackButton();
        renderMessageBar(BAR_PALETTE_SELECT);
        return;
    }
#endif
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++)
        renderFile(i, getFilePalette(i));
    UI::drawSub(OBJECT_COPY, copyPicture, getCopyButtonPalette(), leftButtonDepth, buttonsY + leftButtonDepth);
    UI::drawSub(OBJECT_ERASE, erasePicture, getEraseButtonPalette(), rightButtonDepth, buttonsY + rightButtonDepth);
    renderBackButton();
    renderMessageBar(BAR_PALETTE_SELECT);
}

void TitleScene::renderMainMenu()
{
    if (state == MAIN_LOADING)
        return;
    UI::drawSub(OBJECT_HEADING, selectGamePicture, 0, 0, -slideTimer * MENU_HEADING_DISTANCE / TITLE_SLIDE_FRAMES);
    s32 slideX = slideTimer * MENU_BUTTON_DISTANCE / TITLE_SLIDE_FRAMES;
    for (s32 i = 0; i < ITEM_COUNT; i++) {
        u8 palette;
        s32 x;
        if (i == menuSelection) {
            palette = state == MAIN_BUTTON_DOWN || state == MAIN_BUTTON_UP;
            x = slideX + menuButtons[i].x - menuButtonDepth * 2;
        } else {
            palette = 2;
            x = slideX + menuButtons[i].x + MENU_BUTTON_X;
        }
        UI::drawSub(menuObjects[i], menuPictures[i], palette, x, MENU_BUTTON_Y);
    }
}

s32 TitleScene::onRender()
{
    static StateFunction functions[MENU_COUNT] = {
        &TitleScene::renderMainMenu,
        &TitleScene::renderFileSelect,
        &TitleScene::renderCopyMenu,
        &TitleScene::renderEraseMenu,
        &TitleScene::renderOptions
    };
    (this->*functions[menu])();
    demo.render();
    return true;
}
