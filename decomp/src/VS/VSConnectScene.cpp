// ov052
#include "VS/VSConnectScene.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/View.hpp"
// Both screens are one: the buttons are lower, below what the upper screen says.
#define BUTTONS_LOWER 38
#define SET_TEXT(id) (PC_message = (id), text.setPlayerText(id))
#else
#define SET_TEXT(id) text.setPlayerText(id)
#endif
#include "Game/BottomScreen.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/SceneOverlay.hpp"
#include "Game/Task.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/TextBox.hpp"
#include "Graphics/UI.hpp"
#include "Math/Math.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Std.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"
#include "VS/VSStage.hpp"

#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA

#define FILE_TILES 0x75F
#define FILE_PALETTES 0x760
#define FILE_SCREEN_MAIN 0x761
#define FILE_SCREEN 0x762
#define FILE_SPRITE_PALETTES 0x763
#define FILE_SPRITE_TILES 0x78F
#define FILE_MODE_BOXES 0x790
#define FILE_MODE_LAYOUT 0x791
#define FILE_CHARACTER_BOXES 0x792              // also for the answers
#define FILE_CHARACTER_LAYOUT 0x793

#define WIFI_ICON_TILE 0x9C
#define WIFI_ICON_PALETTE 15

#define MUSIC_FADE_FRAMES 30
#define MENU_DELAY 30                           // frames in which the clicked button is seen
#define TRANSFER_DELAY 33
#define TRANSFER_FADE_DELAY 30
#define MESSAGE_FRAMES 120

#define PARENT_FRAMES 600
#define PARENT_PAUSE 60                         // of these, before the next parent is offered

#define CONNECT_TIMEOUT (30 * 60)               // frames
#define TRANSFER_TIMEOUT (15 * 60)
#define TOTAL_TIMEOUT (90 * 60)
#define LOAD_PRIORITY 20
#define LOAD_STACK_SIZE 0x1000

#define MARKER_LOADED 0

#define BUTTON_AWAY 256                         // pixels

enum TextID {
    TEXT_CHOOSE_CHARACTER = 2,
    TEXT_SEARCHING_LUIGI,
    TEXT_SEARCHING_MARIO,
    TEXT_LUIGI_APPEARED,
    TEXT_MARIO_APPEARED,
    TEXT_LUIGI_LEFT,
    TEXT_MARIO_LEFT,
    TEXT_PLEASE_WAIT,
    TEXT_SEARCHING_OPPONENT = 14
};

enum { ERROR_TEXT_INTERRUPTED = 18 };

enum ButtonPicture {
    PICTURE_BACK,
    PICTURE_MARIO,
    PICTURE_LUIGI,
    PICTURE_YES,
    PICTURE_NO,
    PICTURE_MODE,
    PICTURE_DOT,
    PICTURE_COUNT
};

enum ModeObject { OBJECT_MODE_BACK, OBJECT_MODE_1, OBJECT_MODE_2 };
enum CharacterObject { OBJECT_BACK, OBJECT_MARIO, OBJECT_LUIGI, OBJECT_YES, OBJECT_NO };

enum Box { BOX_NONE = -1, BOX_FIRST, BOX_SECOND, BOX_BACK };
enum Answer { ANSWER_YES, ANSWER_NO };

enum MenuStep { MENU_ENTERING, MENU_CHOOSING };         // of those with buttons
enum ConfirmStep { CONFIRM_ENTERING, CONFIRM_CHOOSING, CONFIRM_SENDING, CONFIRM_REFUSED, CONFIRM_PLAYER_LEFT };
enum SearchStep { SEARCH_STARTING, SEARCH_RUNNING };
enum WaitStep { WAIT_CONNECTING, WAIT_CONNECTED };
enum InterruptedStep { INTERRUPTED_SHOWN, INTERRUPTED_LEAVING };
enum LoadStep {
    LOAD_SENDING_PROGRAM,
    LOAD_CONNECTING,
    LOAD_STARTING,
    LOAD_RUNNING,
    LOAD_SENDING_OPTIONS,
    LOAD_AWAITING_OPTIONS,
    LOAD_AWAITING_OTHER,
    LOAD_DONE
};

const s32 VSConnectScene::searchTexts[3] = { TEXT_SEARCHING_OPPONENT, TEXT_SEARCHING_LUIGI, TEXT_SEARCHING_MARIO };

GXOamAttr* VSConnectScene::buttonOamAttrs[PICTURE_COUNT] = {
    backPicture, marioPicture, luigiPicture, yesPicture, noPicture, modePicture, dotPicture
};

VSConnectScene::SubMenu VSConnectScene::selectModeSM(&VSConnectScene::createSelectModeSM,
                                                     &VSConnectScene::updateSelectModeSM,
                                                     &VSConnectScene::renderSelectModeSM);
VSConnectScene::SubMenu VSConnectScene::charSelectSM(&VSConnectScene::createCharSelectSM,
                                                     &VSConnectScene::updateCharSelectSM,
                                                     &VSConnectScene::renderCharSelectSM);
VSConnectScene::SubMenu VSConnectScene::searchSM(&VSConnectScene::createSearchSM,
                                                 &VSConnectScene::updateSearchSM,
                                                 &VSConnectScene::renderSearchSM);
VSConnectScene::SubMenu VSConnectScene::confirmSM(&VSConnectScene::createConfirmSM,
                                                  &VSConnectScene::updateConfirmSM,
                                                  &VSConnectScene::renderConfirmSM);
VSConnectScene::SubMenu VSConnectScene::waitHostConfirmSM(&VSConnectScene::createWaitHostConfirmSM,
                                                          &VSConnectScene::updateWaitHostConfirmSM,
                                                          &VSConnectScene::renderWaitHostConfirmSM);
VSConnectScene::SubMenu VSConnectScene::playerLeftSM(&VSConnectScene::createPlayerLeftSM,
                                                     &VSConnectScene::updatePlayerLeftSM,
                                                     &VSConnectScene::renderPlayerLeftSM);
VSConnectScene::SubMenu VSConnectScene::loadGameSM(&VSConnectScene::createLoadGameSM,
                                                   &VSConnectScene::updateLoadGameSM,
                                                   &VSConnectScene::renderLoadGameSM);
VSConnectScene::SubMenu VSConnectScene::connectionInterruptedSM(&VSConnectScene::createConnectionInterruptedSM,
                                                                &VSConnectScene::updateConnectionInterruptedSM,
                                                                &VSConnectScene::renderConnectionInterruptedSM);

static inline void drawTextBox()
{
    OAM::draw(opaqueBoxOAM, 128, 96, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

static inline void showLowerScreen()
{
    GXS_SetVisiblePlane(GX_PLANE_BG3 | GX_PLANE_OBJ);
}

// The box that was chosen, with the buttons or on the screen, or BOX_NONE.
static inline s32 getChoice(s32 selected, s32 back)
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_BUTTON_A)
        return selected;
    if (keys & PAD_BUTTON_B)
        return back;
    if (Touch::isPlayerPressed(0)) {
#ifdef NSMB_PC
        if (Touch::playerY[0] < 160)
            return Touch::playerY[0] < BUTTONS_LOWER ? BOX_NONE : UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0] - BUTTONS_LOWER);
#endif
        return UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
    }
    return BOX_NONE;
}

// The two buttons are one above the other.
static inline void moveCursor(u8& selected)
{
    if (selected == BOX_FIRST) {
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_KEY_DOWN)
            selected = BOX_SECOND;
    }
    else {
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_KEY_UP)
            selected = BOX_FIRST;
    }
}

VSConnectScene::~VSConnectScene()
{
}

VSConnectScene::Button::~Button()
{
}

VSConnectScene::TextButton::~TextButton()
{
}

void VSConnectScene::TextButton::setup(s32 x, s32 y, VSConnectScene* owner)
{
    Button::setup(x, y);
    this->owner = owner;
}

void VSConnectScene::TextButton::render()
{
    UI::drawSub(bnclRectID, buttonOamAttrs[oamAttrID], OAM::PRIORITY_3, palette, 0, NULL, 0, NULL, OAM::SETTINGS_NONE,
                position.x >> 12, position.y >> 12);
}

void VSConnectScene::TextButton::update()
{
    Button::update();
    if (owner != NULL)
        owner->updateTextButtonText();
}

void VSConnectScene::Button::click()
{
    palette = PALETTE_CLICKED;
    animFrame = 0;
    animType = SlightMove;
}

void VSConnectScene::Button::setup(s32 x, s32 y)
{
    endPosition.x = x << 12;
    endPosition.y = y << 12;
    animType = Lerp;
}

void VSConnectScene::Button::move(s32 x, s32 y)
{
    position.x = x << 12;
    position.y = y << 12;
}

void VSConnectScene::Button::create(s32 bnclRectID, s32 x, s32 y, s32 oamAttrID)
{
    position.x = x << 12;
    position.y = y << 12;
    this->bnclRectID = bnclRectID;
    this->oamAttrID = oamAttrID;
    palette = PALETTE_SELECTED;
}

void VSConnectScene::Button::render()
{
    s32 y = position.y >> 12;
#ifdef NSMB_PC
    if (bnclRectID != OBJECT_BACK)
        y += BUTTONS_LOWER;
#endif
    UI::drawSub(bnclRectID, buttonOamAttrs[oamAttrID], palette, position.x >> 12, y);
}

void VSConnectScene::Button::update()
{
    if (!Game::fader.fadedIn())
        return;
    switch (animType) {
    case Lerp:
        Math::lerp(position, endPosition, FX32(0.25), FX32(48), FX32(0.5));
        if (position.x >> 12 == 0)
            animType = Static;
        break;
    case SlightMove:
        animFrame++;
        switch (animFrame) {
        case 1:
        case 3:
            move((position.x >> 12) + 1, (position.y >> 12) + 1);
            break;
        case 7:
            animType = Static;
            // fall through
        case 5:
            move((position.x >> 12) - 1, (position.y >> 12) - 1);
            break;
        }
        break;
    }
}

void VSConnectScene::syncInputScheme(int aid)
{
    MultiBootScene::Options* received = (MultiBootScene::Options*)optionsBuffer.buffers[aid];
    // Who plays by download play has none of its own.
    if (connection == DOWNLOAD_PLAY_PARENT && aid != 0)
        Game::controls[aid] = Game::controls[0];
    else
        Game::controls[aid] = received->controls;
#ifdef NSMB_PC
    PC_setMatchOptions(aid, received);
#endif
    receivedMask |= 1 << aid;
}

MBUserInfo* VSConnectScene::getOpponentNickname()
{
    if (connection == CHILD) {
        for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
            MBUserInfo* info = Net::getParentGameInfo(i);
            if (info == NULL)
                continue;
            u8* bssid = Net::getParentBssid(i);
            if (parentKnown && strncmp((char*)bssid, (char*)parentBssid, BSSID_SIZE) == 0)
                continue;
            parentIndex = i;
            MI_CpuCopy8(bssid, parentBssid, BSSID_SIZE);
            parentKnown = true;
            parentTimer = PARENT_FRAMES;
            return info;
        }
    }
    else if (Net::connectedConsoleCount == 2) {
        for (s32 i = 1; i < NET_CONSOLE_COUNT; i++) {
            Net::ConsoleInfo* info = Net::getConsoleGameInfo(i);
            if (info != NULL)
                return &info->user;
        }
    }
    return NULL;
}

BOOL VSConnectScene::startConsoleSearch()
{
    BOOL started = false;
    switch (connection) {
    case DOWNLOAD_PLAY_PARENT:
        started = Net::startMultiBootParent(character);
        break;
    case PARENT:
        started = Net::startParentBroadcast();
        break;
    case CHILD:
        started = Net::startChildScan();
        break;
    }
    return started;
}

void VSConnectScene::updateTextButtonText()
{
    text.x = textButtons[0].position.x >> 12;
    text.y = textButtons[0].position.y >> 12;
    text.x2 = textButtons[1].position.x >> 12;
    text.y2 = textButtons[1].position.y >> 12;
}

void VSConnectScene::loadSelectModeText()
{
    text.setModeTexts(mode == MODE_WITH_GAMES, true);
}

void VSConnectScene::selectButton(int id)
{
    if (!goesBack && subMenuDelay == 0)
        shownButtons[id]->palette = PALETTE_SELECTED;
    shownButtons[id ^ 1]->palette = PALETTE_NOT_SELECTED;
}

void VSConnectScene::renderConnectionInterruptedSM()
{
    drawTextBox();
}

void VSConnectScene::updateConnectionInterruptedSM()
{
    if (step == INTERRUPTED_SHOWN) {
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) {
            Game::fader.prepareFadeOut();
            step = INTERRUPTED_LEAVING;
        }
    }
    else if (Game::fader.fadedOut()) {
        App::reset(APP_RESET_PARAM(App::BOOT_GAME, App::BOOT_TITLE, 1));
    }
}

void VSConnectScene::createConnectionInterruptedSM()
{
    errorText.setPlayerText(ERROR_TEXT_INTERRUPTED);
#ifdef NSMB_PC
    PC_message = PC_MESSAGE_INTERRUPTED;
#endif
    timer = MESSAGE_FRAMES;
    showLowerScreen();
}

void VSConnectScene::renderLoadGameSM()
{
    drawTextBox();
    if (connection == DOWNLOAD_PLAY_PARENT)
        animation.draw();
}

void VSConnectScene::updateLoadGameSM()
{
    if (Game::fader.fadedIn())
        Game::fader.enableMainScreenFading();

    switch (step) {
    case LOAD_SENDING_PROGRAM:
        if (Net::connectionState == Net::NET_PARENT_MULTIBOOT) {
            timer++;
            if (timer >= CONNECT_TIMEOUT)
                Net::signalTimeout();
        }
        else {
            step = LOAD_CONNECTING;
            timer = 0;
        }
        break;
    case LOAD_CONNECTING:
        if (Net::isTransferStable()) {
            if (Net::connectedConsoleCount != 2) {
                Net::signalTimeout();
            }
            else {
                if (Wifi::isParent())
                    Wifi::disableChildEntry();
                if (Net::hasMultiBootChildren())
                    Game::vsMode = Game::VS_ONE_CARD;
                else
                    Game::vsMode = Game::VS_TWO_CARDS;
                step = LOAD_STARTING;
                timer = 0;
            }
        }
        else {
            timer++;
            if (timer >= TRANSFER_TIMEOUT)
                Net::signalTimeout();
        }
        break;
    case LOAD_STARTING:
        if (!Net::hasMultiBootChildren() || Wifi::isFastTransferEnabled()) {
            Game::runTask(loadMvsLFilesThread, NULL, LOAD_PRIORITY, NULL, LOAD_STACK_SIZE);
            step = LOAD_RUNNING;
        }
        break;
    case LOAD_RUNNING:
        if (!Net::isTransferStable() || !Game::taskCleanup())
            break;
        step = LOAD_SENDING_OPTIONS;
        // fall through
    case LOAD_SENDING_OPTIONS:
#ifdef NSMB_PC
        if (optionsBuffer.send(PC_getMatchOptions(options.controls, options.soundMode)))
#else
        if (optionsBuffer.send((u8*)&options))
#endif
            step = LOAD_AWAITING_OPTIONS;
        break;
    case LOAD_AWAITING_OPTIONS: {
        bool allReceived = true;
        for (s32 i = 0; i < 2; i++) {
            if (!(receivedMask & 1 << i)) {
                allReceived = false;
                break;
            }
        }
        if (allReceived) {
            Net::setMarker(MARKER_LOADED);
            step = LOAD_AWAITING_OTHER;
        }
        break;
    }
    case LOAD_AWAITING_OTHER:
        if (Net::checkMarker(MARKER_LOADED)) {
            Net::clearMarker(MARKER_LOADED);
            Net::syncRandomFast();
            Entrance::resetVSMusic();
            if (!Net::hasMultiBootChildren()) {
                switchScene(SCENE_VS_MENU, 1);
                SND::stopBGM(MUSIC_FADE_FRAMES);
            }
            else {
                switchScene(SCENE_VS_MENU, 0);
            }
            step = LOAD_DONE;
        }
        break;
    }

    if (step >= LOAD_STARTING && step < LOAD_DONE) {
        timer++;
        if (timer >= TOTAL_TIMEOUT)
            Net::signalTimeout();
    }
    if (connection == DOWNLOAD_PLAY_PARENT)
        animation.update();
}

void VSConnectScene::createLoadGameSM()
{
    SET_TEXT(TEXT_PLEASE_WAIT);
    showLowerScreen();
    if (connection == DOWNLOAD_PLAY_PARENT && character == LUIGI) {
        vsCharacters[0] = LUIGI;
        vsCharacters[1] = MARIO;
    }
    else {
        vsCharacters[0] = MARIO;
        vsCharacters[1] = LUIGI;
    }
    if (connection == DOWNLOAD_PLAY_PARENT) {
        animation.create();
        Game::fader.prepareFadeIn();
        step = LOAD_SENDING_PROGRAM;
    }
    else {
        step = LOAD_CONNECTING;
    }
    timer = 0;
}

void VSConnectScene::renderPlayerLeftSM()
{
    drawTextBox();
}

void VSConnectScene::updatePlayerLeftSM()
{
    timer--;
    if (timer > 0)
        return;
    goesBack = true;
    scheduleSubMenuChange(&searchSM, MENU_DELAY, true);
}

void VSConnectScene::createPlayerLeftSM()
{
    if (character == LUIGI)
        SET_TEXT(TEXT_MARIO_LEFT);
    else
        SET_TEXT(TEXT_LUIGI_LEFT);
    timer = MESSAGE_FRAMES;
    showLowerScreen();
}

void VSConnectScene::renderWaitHostConfirmSM()
{
    drawTextBox();
}

void VSConnectScene::updateWaitHostConfirmSM()
{
    text.updateLoadingIcon();
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if ((Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_B)
        || (Touch::isPressed(touch) && UI::bnbl->getBox(touch.x, touch.y) == BOX_BACK)) {
        goesBack = true;
        buttons[BUTTON_BACK].click();
        scheduleSubMenuChange(&searchSM, MENU_DELAY, true);
        Net::stopConnection();
        softResetEnabled = true;
        text.hideLoadingIcon();
        return;
    }

    if (step == WAIT_CONNECTING) {
        if (Net::connectToParent(parentIndex)) {
            step = WAIT_CONNECTED;
            return;
        }
    }
    else {
        if (Net::isTransferStable()) {
            scheduleSubMenuChange(&loadGameSM, MENU_DELAY, true);
            text.hideLoadingIcon();
            return;
        }
        if (!(Net::errorState & Net::ERROR_CONNECTION_FAILED))
            return;
    }
    Net::stopConnection();
    scheduleSubMenuChange(&playerLeftSM, 1, true);
    softResetEnabled = true;
    text.hideLoadingIcon();
}

void VSConnectScene::createWaitHostConfirmSM()
{
    step = WAIT_CONNECTING;
    SET_TEXT(TEXT_PLEASE_WAIT);
    text.showLoadingIcon();
    showLowerScreen();
    buttons[BUTTON_BACK].palette = PALETTE_SELECTED;
    shownButtons[BUTTON_BACK] = &buttons[BUTTON_BACK];
}

void VSConnectScene::renderConfirmSM()
{
    drawTextBox();
}

void VSConnectScene::updateConfirmSM()
{
    switch (step) {
    case CONFIRM_ENTERING:
        if (buttons[0].isStill() && buttons[1].isStill())
            step = CONFIRM_CHOOSING;
        break;
    case CONFIRM_CHOOSING: {
        if (Wifi::isParent() && Net::connectedConsoleCount < 2) {
            SND::playSFX(SFX_ACCEPT);
            step = CONFIRM_PLAYER_LEFT;
            return;
        }
        u8 oldAnswer = answer;
        s32 choice = getChoice(oldAnswer, ANSWER_NO);
        switch (choice) {
        case ANSWER_YES:
            answer = choice;
            buttons[answer].click();
            buttons[answer ^ 1].palette = PALETTE_NOT_SELECTED;
            if (connection == DOWNLOAD_PLAY_PARENT) {
                Net::startMultiBootTransfer();
                timer = TRANSFER_FADE_DELAY;
                step = CONFIRM_SENDING;
                SND::playSFX(SFX_ACCEPT);
            }
            else if (connection == PARENT) {
                Net::acceptChildren();
                scheduleSubMenuChange(&loadGameSM, MENU_DELAY, true);
            }
            else {
                scheduleSubMenuChange(&waitHostConfirmSM, MENU_DELAY, true);
            }
            softResetEnabled = false;
            return;
        case ANSWER_NO:
            answer = choice;
            buttons[answer].click();
            buttons[answer ^ 1].palette = PALETTE_NOT_SELECTED;
            SND::playSFX(SFX_ACCEPT);
            step = CONFIRM_REFUSED;
            return;
        }
        moveCursor(answer);
        if (answer != oldAnswer) {
            shownButtons[answer]->palette = PALETTE_SELECTED;
            shownButtons[answer ^ 1]->palette = PALETTE_NOT_SELECTED;
            SND::playSFX(SFX_CURSOR);
        }
        break;
    }
    case CONFIRM_SENDING:
        timer--;
        if (timer <= 0) {
            Game::fader.disableMainScreenFading();
            Game::fader.prepareFadeOut();
            SND::stopBGM(MUSIC_FADE_FRAMES);
            scheduleSubMenuChange(&loadGameSM, TRANSFER_DELAY, false);
        }
        break;
    case CONFIRM_REFUSED:
        Net::stopConnection();
        scheduleSubMenuChange(&searchSM, MENU_DELAY, false);
        break;
    case CONFIRM_PLAYER_LEFT:
        Net::stopConnection();
        scheduleSubMenuChange(&playerLeftSM, MENU_DELAY, false);
        break;
    }
}

void VSConnectScene::createConfirmSM()
{
    answer = ANSWER_YES;
    if (character == LUIGI)
        SET_TEXT(TEXT_MARIO_APPEARED);
    else
        SET_TEXT(TEXT_LUIGI_APPEARED);
    showLowerScreen();
    buttons[0].create(OBJECT_YES, -BUTTON_AWAY, 0, PICTURE_YES);
    buttons[0].setup(0, 0);
    shownButtons[0] = &buttons[0];
    buttons[1].create(OBJECT_NO, BUTTON_AWAY, 0, PICTURE_NO);
    buttons[1].setup(0, 0);
    shownButtons[1] = &buttons[1];
    selectButton(answer);
    step = CONFIRM_ENTERING;
}

void VSConnectScene::renderSearchSM()
{
    drawTextBox();
}

void VSConnectScene::updateSearchSM()
{
    text.updateLoadingIcon();
    if (parentTimer > 0)
        parentTimer--;
    else
        parentKnown = false;

    if ((Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_B)
        || (Touch::isPlayerPressed(0) && UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]) == BOX_BACK)) {
        goesBack = true;
        buttons[BUTTON_BACK].click();
        scheduleSubMenuChange(&charSelectSM, MENU_DELAY, true);
        connection = NOT_CONNECTED;
        parentKnown = false;
        parentTimer = 0;
        Net::stopConnection();
        text.hideLoadingIcon();
        return;
    }

    if (step == SEARCH_STARTING) {
        if (Net::isConnected())
            return;
        if (startConsoleSearch()) {
            Net::uploadSignalStrengthPalette(wifiIconOBJIndex, wifiIconOBJPalette, false);
            step = SEARCH_RUNNING;
            text.showLoadingIcon();
        }
        else {
            scheduleSubMenuChange(&connectionInterruptedSM, 1, true);
        }
        return;
    }

    if (parentTimer >= PARENT_FRAMES - PARENT_PAUSE)
        return;
    MBUserInfo* opponent = getOpponentNickname();
    if (opponent == NULL)
        return;
    scheduleSubMenuChange(&confirmSM, 1, true);
    otherPlayerName.stringifyOtherName(opponent->name, opponent->nameLength);
    text.hideLoadingIcon();
}

void VSConnectScene::createSearchSM()
{
    if (connection == NOT_CONNECTED) {
        if (mode != MODE_WITH_GAMES)
            connection = DOWNLOAD_PLAY_PARENT;
        else if (character != MARIO)
            connection = CHILD;
        else
            connection = PARENT;
    }
    SET_TEXT(searchTexts[connection]);
    showLowerScreen();
    buttons[BUTTON_BACK].palette = PALETTE_SELECTED;
    shownButtons[BUTTON_BACK] = &buttons[BUTTON_BACK];
    step = SEARCH_STARTING;
}

void VSConnectScene::renderCharSelectSM()
{
    drawTextBox();
}

void VSConnectScene::updateCharSelectSM()
{
    if (step == MENU_ENTERING) {
        if (buttons[0].isStill() && buttons[1].isStill())
            step = MENU_CHOOSING;
        return;
    }

    u8 oldCharacter = character;
    s32 choice = getChoice(oldCharacter, BOX_BACK);
    switch (choice) {
    case MARIO:
    case LUIGI:
        character = choice;
        buttons[character].click();
        scheduleSubMenuChange(&searchSM, MENU_DELAY, true);
        break;
    case BOX_BACK:
        goesBack = true;
        buttons[BUTTON_BACK].click();
#ifdef NSMB_PC
        scheduleSubMenuChange(NULL, MENU_DELAY, true);
#else
        scheduleSubMenuChange(&selectModeSM, MENU_DELAY, true);
#endif
        break;
    default:
        moveCursor(character);
        if (character != oldCharacter)
            SND::playSFX(SFX_CURSOR);
        break;
    }
    if (character != oldCharacter || subMenuDelay != 0)
        selectButton(character);
}

void VSConnectScene::createCharSelectSM()
{
    BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_CHARACTER_BOXES, false);
    UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_CHARACTER_LAYOUT, false), boxes);
    GX_SetVisiblePlane(Game::visiblePlaneMain);
    showLowerScreen();
    text.setPlayerText(TEXT_CHOOSE_CHARACTER);
#ifdef NSMB_PC
    PC_message = 0;
#endif
    Net::initializeWireless();
    buttons[0].create(OBJECT_MARIO, -BUTTON_AWAY, 0, PICTURE_MARIO);
    buttons[0].setup(0, 0);
    shownButtons[0] = &buttons[0];
    buttons[1].create(OBJECT_LUIGI, BUTTON_AWAY, 0, PICTURE_LUIGI);
    buttons[1].setup(0, 0);
    shownButtons[1] = &buttons[1];
    buttons[BUTTON_BACK].palette = PALETTE_SELECTED;
    shownButtons[BUTTON_BACK] = &buttons[BUTTON_BACK];
    selectButton(character);
    step = MENU_ENTERING;
}

void VSConnectScene::renderSelectModeSM()
{
}

void VSConnectScene::updateSelectModeSM()
{
    if (step == MENU_ENTERING) {
        if (textButtons[0].isStill() && textButtons[1].isStill())
            step = MENU_CHOOSING;
        return;
    }

    u8 oldMode = mode;
    s32 choice = getChoice(oldMode, BOX_BACK);
    switch (choice) {
    case MODE_WITH_GAMES:
    case MODE_DOWNLOAD_PLAY:
        mode = choice;
        character = MARIO;
        textButtons[mode].click();
        scheduleSubMenuChange(&charSelectSM, MENU_DELAY, true);
        break;
    case BOX_BACK:
        goesBack = true;
        buttons[BUTTON_BACK].click();
        scheduleSubMenuChange(NULL, MENU_DELAY, true);
        break;
    default:
        moveCursor(mode);
        if (mode != oldMode)
            SND::playSFX(SFX_CURSOR);
        break;
    }
    if (mode != oldMode || subMenuDelay != 0) {
        selectButton(mode);
        loadSelectModeText();
    }
}

void VSConnectScene::createSelectModeSM()
{
    BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_MODE_BOXES, false);
    UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_MODE_LAYOUT, false), boxes);
    GX_SetVisiblePlane(Game::visiblePlaneMain);
    showLowerScreen();
    loadSelectModeText();
    Net::initializeWireless();
    textButtons[0].create(OBJECT_MODE_1, -BUTTON_AWAY, 0, PICTURE_MODE);
    textButtons[0].setup(0, 0, this);
    shownButtons[0] = &textButtons[0];
    textButtons[1].create(OBJECT_MODE_2, BUTTON_AWAY, 0, PICTURE_MODE);
    textButtons[1].setup(0, 0, this);
    shownButtons[1] = &textButtons[1];
    text.x = -BUTTON_AWAY;
    text.y = 0;
    text.x2 = BUTTON_AWAY;
    text.y2 = 0;
    buttons[BUTTON_BACK].palette = PALETTE_SELECTED;
    shownButtons[BUTTON_BACK] = &buttons[BUTTON_BACK];
    selectButton(mode);
    step = MENU_ENTERING;
}

void VSConnectScene::changeSubMenu(SubMenu* subMenu)
{
    if (subMenu == NULL) {
        switchScene(SCENE_TITLE, 0);
        SND::stopBGM(MUSIC_FADE_FRAMES);
        return;
    }
    this->subMenu = *subMenu;
    goesBack = false;
    for (s32 i = 0; i < SHOWN_BUTTON_COUNT; i++)
        shownButtons[i] = NULL;
    if (isSet(this->subMenu.create))
        (this->*this->subMenu.create)();
}

void VSConnectScene::scheduleSubMenuChange(SubMenu* subMenu, s32 delay, bool playSound)
{
    nextSubMenu = subMenu;
    subMenuDelay = delay;
    if (!playSound)
        return;
    if (goesBack)
        SND::playSFX(SFX_BACK);
    else
        SND::playSFX(SFX_ACCEPT);
}

s32 VSConnectScene::onDestroy()
{
    text.unloadFile();
    errorText.unloadFile();
    FS::Overlay::untrack(OVERLAY_STAGE_COMMON);
    FS::Overlay::untrack(OVERLAY_PLAYER);
    FS::Overlay::untrack(OVERLAY_STAGE_VS);
    if (nextSceneID == SCENE_VS_MENU) {
        FS::Archive::unmount(FS::Archive::ARCHIVE_INIT);
        FS::Archive::mountFront(FS::Archive::ARCHIVE_MENU_TITLE, NULL);
    }
    else {
        FS::Archive::unmount(FS::Archive::ARCHIVE_INIT);
        FS::setReadModeSafe();
    }
    Net::shutdownWireless();
    SND::stopBGM(0);
    return 1;
}

s32 VSConnectScene::onRender()
{
#ifdef NSMB_PC
    if (PC_message != 0) {
        PCHud piece(PC_HUD_MESSAGE);
        text.draw();
        errorText.draw();
    }
#else
    text.draw();
    errorText.draw();
#endif
    if (isSet(subMenu.render))
        (this->*subMenu.render)();
    for (s32 i = 0; i < SHOWN_BUTTON_COUNT; i++) {
        if (shownButtons[i] != NULL)
            shownButtons[i]->render();
    }
    return 1;
}

s32 VSConnectScene::onUpdate()
{
    Touch::updatePlayers();
    for (s32 i = 0; i < SHOWN_BUTTON_COUNT; i++) {
        if (shownButtons[i] != NULL)
            shownButtons[i]->update();
    }
    if (subMenuDelay > 0) {
        subMenuDelay--;
        if (subMenuDelay <= 0)
            changeSubMenu(nextSubMenu);
    }
    else if (isSet(subMenu.update)) {
        (this->*subMenu.update)();
    }
    return 1;
}

s32 VSConnectScene::onCreate()
{
    FS::Overlay::load(OVERLAY_STAGE_COMMON);
    FS::Overlay::load(OVERLAY_PLAYER);
    FS::Overlay::load(OVERLAY_STAGE_VS);
    FS::Archive::mountFront(FS::Archive::ARCHIVE_INIT, NULL);

    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    GX_SetDispSelect(true);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    G2_SetBG3Control(GX_BGCNT(0, 0, 1, 2, 0));
    FS::loadFileLZ77(FILE_TILES, G2_GetBG3CharPtr());
    FS::loadFileLZ77(FILE_SCREEN_MAIN, G2_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_PALETTES, (void*)GX_PLTT);
    OAM::setFilesUnloaded();
    OAM::curTileOffset = 0;
    OAM::loadFilesToVRAM((u32)0);
    FS::loadFileLZ77(FILE_SPRITE_PALETTES, (void*)GX_OBJ_PLTT);
    Game::visiblePlaneMain = GX_PLANE_BG3 | GX_PLANE_OBJ;
    G2_SetBG3Priority(3);
    G2_SetBG3Offset(0, 0);
    G2_BG3Mosaic(false);

    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GXS_SetGraphicsMode(0);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 13, 0, 0));
    FS::loadFileLZ77(FILE_TILES, G2S_GetBG3CharPtr());
    FS::loadFileLZ77(FILE_SCREEN, G2S_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_PALETTES, (void*)GXS_PLTT);
    FS::loadFileLZ77(FILE_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    BottomScreen::loadMenuPictures();
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    FS::loadFileLZ77(FILE_SPRITE_PALETTES, (void*)GXS_OBJ_PLTT);
    G2S_SetBG3Priority(3);
    G2S_SetBG3Offset(0, 0);
    G2S_BG3Mosaic(false);

    wifiIconOBJIndex = WIFI_ICON_TILE;
    wifiIconOBJPalette = WIFI_ICON_PALETTE;
    nextSubMenu = NULL;
    connection = NOT_CONNECTED;
    step = 0;
    timer = 0;
    mode = MODE_WITH_GAMES;
    character = MARIO;
    answer = ANSWER_YES;
    goesBack = false;
    parentKnown = false;
    parentTimer = 0;
    for (s32 i = 0; i < BSSID_SIZE; i++)
        parentBssid[i] = 0;
    parentIndex = 0;
#ifdef NSMB_PC
    optionsBuffer.create(sizeof(PCMatchOptions), syncInputSchemeWrapper, this);
#else
    optionsBuffer.create(sizeof(options), syncInputSchemeWrapper, this);
#endif
    options.controls = Game::controls[0];
    options.soundMode = Save::optionSave.soundMode;
    receivedMask = 0;
    for (s32 i = 0; i < SHOWN_BUTTON_COUNT; i++)
        shownButtons[i] = NULL;
    buttons[BUTTON_BACK].create(OBJECT_BACK, 0, 0, PICTURE_BACK);
    text.loadFile(Font::SCRIPT_VS);
    errorText.loadFile(Font::SCRIPT_ERROR);
#ifdef NSMB_PC
    changeSubMenu(&charSelectSM);       // each console has the game: there is no download play
#else
    changeSubMenu(&selectModeSM);
#endif
    subMenuDelay = 0;
    Game::setFrameLength(1);
    SND::loadSoundGroup(GROUP_VS_PREDOWNLOAD);
    SND::loadVSSoundEffects();
    SND::playBGM(BGM_VS_SELECT, false);
    FS::setReadModeFast();
    return 1;
}

void VSConnectScene::loadMvsLFilesThread(void*)
{
    VSStage::loadFiles();
    VSStage::filesLoaded = true;
}

void VSConnectScene::syncInputSchemeWrapper(u16 aid, void* scene)
{
    ((VSConnectScene*)scene)->syncInputScheme(aid);
}

Object* VSConnectScene::construct()
{
    return new VSConnectScene;
}

VSConnectScene::TextButton::TextButton() :
    owner(NULL)
{
}

VSConnectScene::Button::Button() :
    animType(Static)
{
}

ObjectProfile VSConnectScene::profile = { construct, SCENE_VS_CONNECT, 14 };
