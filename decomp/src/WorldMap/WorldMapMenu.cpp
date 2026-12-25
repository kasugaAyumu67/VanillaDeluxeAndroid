// ov008
#include "Game/Game.hpp"
#include "Game/OptionsMenu.hpp"
#include "Game/StageData.hpp"
#include "Player/PlayerBase.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMapScene.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define SFX_CURSOR 0xE5
#define SFX_DIALOG 0xE6
#define SFX_LEAVE_DIALOG 0xE7
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA
#define SFX_PAUSE 0xEB

#define TEXT_SAVE 7
#define TEXT_QUIT 8
#define TEXT_SAVING 0xB
#define TEXT_SAVED 0xC
#define TEXT_MENU_SAVE 0xD
#define TEXT_MENU 0xE
#define TEXT_CHALLENGE_MODE 0xF
#define TEXT_COLOR 0xB

#define MUSIC_FADE_FRAMES 30
#define SAVING_FRAMES 120                   // the text stays at least as long
#define BOX_SPEED FX32(0.125)
#define SAVE_FAILED 0xF                     // for the scene that says so

#define WORLD_8 7

const u8 WorldMapScene::menuLines[LINE_COUNT][2] = { { 0, 0 }, { 0xFF, 1 }, { 1, 2 }, { 2, 3 } };

const s32 WorldMapScene::pageTexts[4][2] = {
    { TEXT_MENU, TEXT_MENU_SAVE },
    { TEXT_SAVE, TEXT_SAVE },
    { TEXT_SAVE, TEXT_SAVE },               // hidden
    { TEXT_QUIT, TEXT_QUIT }
};

u8 WorldMapScene::menuPage;
bool WorldMapScene::saveDialogDue;
bool WorldMapScene::stateChanged;
bool WorldMapScene::canSave;

static inline u16 getKeys()
{
    return Input::getPressedKeys(Input::localConsoleID);
}

static inline void moveChoice()
{
    u16 keys = Input::getRepeatedKeys(0);
    if ((keys & PAD_KEY_RIGHT && WorldMap::dialogSelection == WorldMapScene::CHOICE_YES)
        || (keys & PAD_KEY_LEFT && WorldMap::dialogSelection == WorldMapScene::CHOICE_NO)) {
        SND::playSFX(SFX_CURSOR, NULL);
        WorldMap::dialogSelection ^= 1;
    }
}

static inline void beginSaving()
{
    WorldMap::dialog = WorldMap::DIALOG_SAVING;
    WorldMap::loadText(TEXT_SAVING, false, WorldMap::textFile);
    Scene::softResetEnabled = false;
}

static inline bool save()
{
    bool saved = Save::writeSave(Save::optionSave.activeSlot, &Save::mainSave);
    if (saved) {
        WorldMap::dialog = WorldMap::DIALOG_A_BUTTON;
        WorldMap::loadText(TEXT_SAVED, false, WorldMap::textFile);
        Scene::softResetEnabled = true;
    }
    else {
        Scene::switchToFileCorruptedScene(SAVE_FAILED);
    }
    return saved;
}

#ifdef NSMB_PC
bool PC_saveDue;

void PC_autosave()
{
    if (!PC_saveDue)
        return;
    PC_saveDue = false;
    if (Save::writeSave(Save::optionSave.activeSlot, &Save::mainSave))
        PC_shared.values[PC_OUT_AUTOSAVES]++;
    else
        Scene::switchToFileCorruptedScene(SAVE_FAILED);
}
#endif

void WorldMap::changeScene(u16 scene, u32 settings)
{
    SND::stopBGM(MUSIC_FADE_FRAMES);
    Scene::switchScene(scene, settings);
}

void WorldMapScene::renderText(s32 kind, u8 choice)
{
    switch (kind) {
    case TEXT_LINES:
    case TEXT_YES_NO:
        textBox.renderArrows(choice, 0, 0);
        break;
    case TEXT_A_BUTTON:
        TextBox::renderAButton(0, 0);
        break;
    }
    textBox.renderText(0, 0);
}

void WorldMapScene::loadPageText()
{
    FontString* text = WorldMap::loadText(pageTexts[menuPage][canSave], menuPage != PAGE_MENU, WorldMap::textFile);
    if (text != NULL)
        text->paletteIndices[2] = TEXT_COLOR;
}

FontString* WorldMap::loadText(s32 index, bool choices, void* file)
{
    dialogSelection = WorldMapScene::CHOICE_NO;
    if (currentText == index)
        return NULL;
    currentText = index;
    if (choices)
        WorldMapScene::textBox.setDialogBox();
    else
        WorldMapScene::textBox.setStandardBox();
    return WorldMapScene::textBox.loadText(file, index);
}

s32 WorldMapScene::getMenuLine(s32 line)
{
    return menuLines[line][canSave];
}

void WorldMapScene::updateLeaving()
{
}

void WorldMap::goToNextWorld()
{
    u32 current = Save::mainSave.currentWorld;
    sceneState = SCENE_NEXT_WORLD;
    playerCanAct = false;
    Save::mainSave.worldFlags[current] |= MainSave::WORLD_FINISHED;
    if (current != WORLD_8)
        current = getNextWorld(current);
    changeScene(SCENE_WORLD_MAP, current | WorldMapScene::SETTING_NEXT_WORLD | WorldMapScene::SETTING_OFFERS_SAVE);
}

u32 WorldMap::getNextWorld(u32 world)
{
    u32 next;
    s8 powerup = Game::getPlayerPowerup(0);
    switch (world) {
    case 0:
        next = 1;
        break;
    case 1:
        next = powerup == POWERUP_MINI ? 3 : 2;
        break;
    case 2:
        next = 4;
        break;
    case 3:
        next = 4;
        break;
    case 4:
        next = powerup == POWERUP_MINI ? 6 : 5;
        break;
    case 5:
        next = 7;
        break;
    case 6:
        next = 7;
        break;
    case 7:
        next = 7;
        break;
    }
    return next;
}

void WorldMapScene::updateSaveDialog()
{
    if (stateChanged) {
        stateChanged = false;
        WorldMap::dialogSelection = CHOICE_YES;
        saveStep = DIALOG_OPENING;
        unk874 = 1;
    }

    switch (saveStep) {
    case DIALOG_OPENING:
        WorldMap::textScale += BOX_SPEED;
        if (WorldMap::textScale >= FX32(1)) {
            WorldMap::textScale = FX32(1);
            saveStep = DIALOG_ASKING;
        }
        break;
    case DIALOG_ASKING:
        moveChoice();
        if (getKeys() & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            if (WorldMap::dialogSelection == CHOICE_YES) {
                beginSaving();
                saveStep = DIALOG_WRITING;
                saveTimer = SAVING_FRAMES;
                App::sleepControl |= App::WRITING_SAVE;
            }
            else {
                SND::playSFX(SFX_LEAVE_DIALOG, NULL);
                saveStep = DIALOG_CLOSING;
            }
        }
        // The game has no break here: the timer runs while it asks.
    case DIALOG_WRITING:
        if (--saveTimer != 0)
            break;
        if (save())
            saveStep = DIALOG_DONE;
        App::sleepControl &= ~App::WRITING_SAVE;
        break;
    case DIALOG_DONE:
        if (getKeys() & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            saveStep = DIALOG_CLOSING;
        }
        break;
    case DIALOG_CLOSING:
        WorldMap::textScale -= BOX_SPEED;
        if (WorldMap::textScale > 0)
            break;
        WorldMap::textScale = 0;
        WorldMap::sceneState = WorldMap::SCENE_MAP;
        WorldMap::dialog = WorldMap::DIALOG_NONE;
        WorldMap::playerCanAct = true;
        WorldMap::currentText = -1;
        menuLine = 0;
        menuPage = PAGE_MENU;
        loadPageText();
        break;
    }
}

void WorldMap::showSaveDialog()
{
    sceneState = SCENE_SAVE_DIALOG;
    dialog = DIALOG_YES_NO;
    textScale = 0;
    WorldMapScene::saveDialogDue = true;
    WorldMapScene::stateChanged = true;
    playerCanAct = false;
    loadText(TEXT_SAVE, true, textFile);
    SND::playSFX(SFX_DIALOG, NULL);
}

void WorldMapScene::updatePause()
{
    if (stateChanged) {
        stateChanged = false;
        menuLine = 0;
        menuPage = PAGE_MENU;
        saveStep = SAVE_ASKING;
        menuStep = MENU_OPENING;
        resetChallengeCode();
    }

    switch (menuStep) {
    case MENU_OPENING:
        WorldMap::textScale += BOX_SPEED;
        if (WorldMap::textScale >= FX32(1)) {
            WorldMap::textScale = FX32(1);
            menuStep = MENU_OPEN;
        }
        break;
    case MENU_OPEN:
        if (menuPage == PAGE_MENU && updateChallengeCode()
            && Stage::startChallengeMode(WorldMap::nodes[Save::mainSave.currentWorldmapNode].stage) != 0
            && Stage::challengeModeEnabled) {
            WorldMap::dialog = WorldMap::DIALOG_A_BUTTON;
            WorldMap::loadText(TEXT_CHALLENGE_MODE, false, WorldMap::textFile);
            menuPage = PAGE_CHALLENGE_MODE;
        }
        break;
    case MENU_CLOSES:
        SND::playSFX(SFX_PAUSE, NULL);
        menuStep = MENU_CLOSING;
        // goes on
    case MENU_CLOSING:
        WorldMap::textScale -= BOX_SPEED;
        if (WorldMap::textScale <= 0) {
            WorldMap::textScale = 0;
            WorldMap::paused = false;
            WorldMap::sceneState = WorldMap::SCENE_MAP;
            WorldMap::dialog = WorldMap::DIALOG_NONE;
            menuLine = 0;
            menuPage = PAGE_MENU;
            WorldMap::playerCanAct = true;
            SND::Internal::pauseSeq(false);
        }
        break;
    }
    if (WorldMap::textScale != FX32(1))
        return;

    u8 oldPage = menuPage;
    switch (menuPage) {
    case PAGE_MENU: {
        u16 repeated = Input::getRepeatedKeys(0);
        if (repeated & PAD_KEY_DOWN) {
            if (menuLine < lastMenuLine) {
                SND::playSFX(SFX_CURSOR, NULL);
                menuLine++;
            }
        }
        else if (repeated & PAD_KEY_UP) {
            if (menuLine != 0) {
                SND::playSFX(SFX_CURSOR, NULL);
                menuLine--;
            }
        }
        u16 keys = getKeys();
        if (keys & PAD_BUTTON_START) {
            menuCloses = true;
        }
        else if (keys & PAD_BUTTON_A) {
            if (menuLine == getMenuLine(LINE_CONTINUE)) {
                menuCloses = true;
            }
            else {
                SND::playSFX(SFX_ACCEPT, NULL);
                if (menuLine == getMenuLine(LINE_SAVE)) {
                    menuPage = PAGE_SAVE;
                    WorldMap::dialogSelection = CHOICE_NO;
                    saveStep = SAVE_ASKING;
                    unk874 = 1;
                }
                else if (menuLine == getMenuLine(LINE_OPTIONS)) {
                    menuPage = PAGE_OPTIONS;
                    WorldMap::dialogSelection = CHOICE_NO;
                    OptionsMenu::open();
                }
                else if (menuLine == getMenuLine(LINE_QUIT)) {
                    menuPage = PAGE_QUIT;
                    WorldMap::dialogSelection = CHOICE_NO;
                }
            }
        }
        else if (keys & PAD_BUTTON_B) {
            menuCloses = true;
        }
        break;
    }
    case PAGE_SAVE:
        switch (saveStep) {
        case SAVE_ASKING: {
            moveChoice();
            u16 keys = getKeys();
            if (keys & PAD_BUTTON_A) {
                SND::playSFX(SFX_ACCEPT, NULL);
                if (WorldMap::dialogSelection != CHOICE_YES) {
                    menuPage = PAGE_MENU;
                }
                else {
                    beginSaving();
                    saveStep = SAVE_WRITING;
                    saveTimer = SAVING_FRAMES;
                    App::sleepControl |= App::WRITING_SAVE;
                }
            }
            else if (keys & PAD_BUTTON_B) {
                SND::playSFX(SFX_BACK, NULL);
                menuPage = PAGE_MENU;
            }
            break;
        }
        case SAVE_WRITING:
            if (--saveTimer != 0)
                break;
            if (save())
                saveStep = SAVE_DONE;
            App::sleepControl &= ~App::WRITING_SAVE;
            break;
        case SAVE_DONE:
            if (getKeys() & PAD_BUTTON_A) {
                SND::playSFX(SFX_ACCEPT, NULL);
                menuStep = MENU_CLOSING;
            }
            break;
        }
        break;
    case PAGE_QUIT: {
        moveChoice();
        u16 keys = getKeys();
        if (keys & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            if (WorldMap::dialogSelection == CHOICE_YES) {
                WorldMap::changeScene(SCENE_TITLE, 0);
                return;
            }
            menuPage = PAGE_MENU;
        }
        else if (keys & PAD_BUTTON_B) {
            SND::playSFX(SFX_BACK, NULL);
            menuPage = PAGE_MENU;
        }
        break;
    }
    case PAGE_OPTIONS:
        updateLowerScreen();
        if (OptionsMenu::step == OptionsMenu::CLOSED)
            menuPage = PAGE_MENU;
        break;
    case PAGE_CHALLENGE_MODE:
        if (getKeys() & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            menuPage = PAGE_MENU;
            WorldMap::dialog = WorldMap::DIALOG_PAUSE_MENU;
        }
        break;
    }
    if (oldPage != menuPage)
        loadPageText();
    if (menuCloses) {
        menuCloses = false;
        menuStep = MENU_CLOSES;
    }
}

void WorldMap::showPauseMenu()
{
    sceneState = SCENE_PAUSE;
    dialog = DIALOG_PAUSE_MENU;
    textScale = 0;
    paused = true;
    WorldMapScene::stateChanged = true;
    playerCanAct = false;
    SND::Internal::pauseSeq(true);
    SND::playSFX(SFX_PAUSE, NULL);
    WorldMapScene::loadPageText();
}
