// ov130
#include "Minigame/OptionsMenu.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/Message.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/Save.hpp"
#include "Net/Net.hpp"
#include "Nitro/Pm.hpp"
#include "System/App.hpp"
#include "System/SoftReset.hpp"

namespace Minigame {

#define MIDDLE 128
#define OFF_SCREEN 384
#define LEFT_START -80                          // where the buttons come from
#define RIGHT_START 336

#define BUTTON_FRAMES 20                        // from a press to what it does
#define ACTION_FRAMES 120

// ---------------------------------------------------------------- AnswerButton

const u8 answerButtonY[2] = { 120, 164 };
const u16 answerPictures[2] = { MENU_YES, MENU_NO };
const u16 grayAnswerPictures[2] = { MENU_YES_DISABLED, MENU_NO_DISABLED };

void AnswerButton::setupSingle()
{
    picture = MENU_YES;
    SlidingSprite::setup(ON_TOUCH, MIDDLE, 136, 40, 16);
}

void AnswerButton::slideIn(s32 index)
{
    if (index & 1)
        x = RIGHT_START;
    else
        x = LEFT_START;
    slideTo(Vec2(FX32(MIDDLE), y << 12), FX32(16));
}

bool AnswerButton::isPressed(s32 player)
{
    bool touched = isTouched(player);
    if (touched)
        press();
    return touched;
}

void AnswerButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void AnswerButton::setup(s32 index, s32 player)
{
    if (player == Net::localAid)
        picture = answerPictures[index];
    else
        picture = grayAnswerPictures[index];
    SlidingSprite::setup(ON_TOUCH, OFF_SCREEN, answerButtonY[index], 40, 16);
}

AnswerButton::~AnswerButton()
{
}

AnswerButton::AnswerButton()
{
}

// ---------------------------------------------------------------- SoundSettingButton

struct ButtonSize {
    u8 halfWidth;
    u8 halfHeight;
};

const ButtonSize soundButtonSizes[6] = { { 80, 16 }, { 80, 16 }, { 80, 16 }, { 8, 12 }, { 8, 12 }, { 32, 16 } };
const u16 soundButtonPictures[6] = {
    MENU_SURROUND, MENU_HEADPHONES, MENU_STEREO, MENU_LEFT, MENU_RIGHT, MENU_OK
};

void SoundSettingButton::setKind(s32 kind)
{
    picture = soundButtonPictures[kind];
}

bool SoundSettingButton::isPressed()
{
    bool touched = isTouched(-1);
    if (touched) {
        if (picture == MENU_OK)
            press();
        else
            togglePressed();
    }
    return touched;
}

void SoundSettingButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void SoundSettingButton::setup(s32 kind, s16 x, s16 y)
{
    setKind(kind);
    TouchSprite::setup(ON_TOUCH, x, y, soundButtonSizes[kind].halfWidth, soundButtonSizes[kind].halfHeight);
}

SoundSettingButton::~SoundSettingButton()
{
}

SoundSettingButton::SoundSettingButton()
{
}

// ---------------------------------------------------------------- OptionsButton

const u16 grayOptionsPictures[4] = {
    MENU_CONTINUE_DISABLED, MENU_QUIT_DISABLED, MENU_SETTINGS_DISABLED, MENU_ERASE_DATA
};
const u16 optionsPictures[4] = { MENU_CONTINUE, MENU_QUIT, MENU_SETTINGS, MENU_ERASE_DATA };

void OptionsButton::slideIn(s32 index)
{
    if (index & 1)
        x = RIGHT_START;
    else
        x = LEFT_START;
    slideTo(Vec2(FX32(MIDDLE), y << 12), FX32(32));
}

bool OptionsButton::isPressed(s32 player)
{
    bool touched = isTouched(player);
    if (touched) {
        press();
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
    return touched;
}

void OptionsButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void OptionsButton::setup(s32 index, s32 kind, s32 page, s32 player)
{
    if (player == Net::localAid)
        picture = optionsPictures[kind];
    else
        picture = grayOptionsPictures[kind];
    this->page = page;
    SlidingSprite::setup(ON_TOUCH, OFF_SCREEN, (index + 1) * 48, 72, 16);
}

OptionsButton::~OptionsButton()
{
}

OptionsButton::OptionsButton()
{
}

// ---------------------------------------------------------------- OptionsMenu

void OptionsMenu::onAnswer(s32 answer)
{
}

void OptionsMenu::hideBottomMessage()
{
}

void OptionsMenu::hideTopMessage()
{
}

void OptionsMenu::showBottomMessage(s16 messageID)
{
}

void OptionsMenu::showTopMessage(s16 messageID)
{
}

void OptionsMenu::setupPage(s32 page)
{
    switch (page) {
    case MAIN:
        for (s32 i = 0; i < 3; i++) {
            buttons[i].pressed = false;
            buttons[i].slideIn(i);
            shownButtons[i] = &buttons[i];
        }
        shownCount = 3;
        break;
    case SOUND:
        soundButtons[3].pressed = false;
        getPlayMode();
        for (s32 i = 0; i < 4; i++)
            shownButtons[i] = &soundButtons[i];
        shownCount = 4;
        showTopMessage(MESSAGE_SOUND_SETTINGS);
        break;
    case LEFT:
        answerButtons[0].setupSingle();
        shownCount = 1;
        showBottomMessage(MESSAGE_POWER_OFF);
        break;
    case DISCONNECT:
    case ERASE:
    case PICTOCHAT:
    case QUESTION:
        if (page == DISCONNECT)
            showBottomMessage(MESSAGE_DISCONNECT);
        else if (page == ERASE)
            showBottomMessage(MESSAGE_ERASE);
        else if (page == PICTOCHAT)
            showBottomMessage(MESSAGE_PICTOCHAT);
        for (s32 i = 0; i < 2; i++) {
            answerButtons[i].pressed = false;
            answerButtons[i].slideIn(i);
            shownButtons[i] = &answerButtons[i];
        }
        shownCount = 2;
        break;
    }
}

void OptionsMenu::setPage(s32 page)
{
    switch (page) {
    case CLOSED:
        close();
        break;
    case POWER_OFF:
        PM_ForceToPowerOff();
        break;
    case CONFIRMED:
        if (this->page == ERASE) {
            showBottomMessage(MESSAGE_ERASED);
            if (!Save::createMGSave())
                stopWithMessage(MESSAGE_ERASE_ERROR, 0, true);
            writeDefaultScores();
            setPageAfter(CLOSED, 60);
            SoftReset::disabled = false;
            App::sleepControl &= ~App::WRITING_SAVE;
        } else if (this->page == PICTOCHAT) {
            showBottomMessage(MESSAGE_POWER_OFF);
            setPageAfter(POWER_OFF, ACTION_FRAMES);
            Sound::stopMusic(30);
        }
        this->page = CONFIRMED;
        return;
    case LEAVE:
        if (leaveMultiplayer())
            break;
        page = LEFT;
        // fall through
    default:
        hideTopMessage();
        hideBottomMessage();
        setupPage(page);
        break;
    }
    wait = WAIT_NONE;
    this->page = page;
}

void OptionsMenu::setPageAfter(s32 page, s32 frames)
{
    nextPage = page;
    wait = WAIT_FRAMES;
    timer = frames;
}

bool OptionsMenu::onClose(s32 page)
{
    return true;
}

void OptionsMenu::close()
{
    if (page != CLOSED && onClose(page)) {
        shownCount = 0;
        wait = WAIT_NONE;
        page = CLOSED;
    }
}

void OptionsMenu::onOpen(s32 page)
{
}

void OptionsMenu::open(s32 page)
{
    onOpen(page);
    setPage(page);
    if (page == MAIN)
        Sound::playSFX(Sound::SFX_SYS_PAUSE_OPTION);
    else if (page == PICTOCHAT)
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
}

s32 OptionsMenu::draw()
{
    for (s32 i = 0; i < shownCount; i++)
        shownButtons[i]->draw();
    if (page == SOUND) {
        drawBottomPicture(menuSprites[MENU_TITLE_SETTINGS], MIDDLE, 28);
        drawBottomPicture(menuSprites[MENU_TITLE_SOUND], 40, 56);
    }
    return page;
}

void OptionsMenu::updateQuestion()
{
    for (s32 i = 0; i < shownCount; i++) {
        if (answerButtons[i].isPressed(player)) {
            answer = i;
            onAnswer(i);
            setPageAfter(CLOSED, BUTTON_FRAMES);
            break;
        }
    }
}

void OptionsMenu::updatePictochat()
{
    if (answerButtons[0].isPressed(-1)) {
        setPageAfter(CONFIRMED, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
    } else if (answerButtons[1].isPressed(-1)) {
        setPageAfter(CLOSED, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
}

void OptionsMenu::updateErase()
{
    if (answerButtons[0].isPressed(-1)) {
        showBottomMessage(MESSAGE_ERASING);
        setPageAfter(CONFIRMED, ACTION_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
        SoftReset::disabled = true;
        App::sleepControl |= App::WRITING_SAVE;
    } else if (answerButtons[1].isPressed(-1)) {
        setPageAfter(MAIN, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
}

void OptionsMenu::updateLeft()
{
    if (answerButtons[0].isPressed(-1)) {
        setPageAfter(POWER_OFF, ACTION_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
        Sound::stopMusic(30);
    }
}

void OptionsMenu::updateDisconnect()
{
    if (answerButtons[0].isPressed(player)) {
        setPageAfter(LEAVE, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
        Sound::stopMusic(16);
    } else if (answerButtons[1].isPressed(player)) {
        setPageAfter(MAIN, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
}

void OptionsMenu::updateSound()
{
    if (soundButtons[0].pressTimer != 0 || soundButtons[1].pressTimer != 0 || soundButtons[2].pressTimer != 0)
        return;
    u8 mode = Save::optionSave.soundMode;
    if (soundButtons[0].isPressed() || soundButtons[2].isPressed()) {
        if (mode == OptionSave::STEREO)
            mode = OptionSave::SURROUND;
        else
            mode++;
    } else if (soundButtons[1].isPressed()) {
        if (mode == OptionSave::SURROUND)
            mode = OptionSave::STEREO;
        else
            mode--;
    }
    if (mode != Save::optionSave.soundMode) {
        setSoundMode(mode);
        soundButtons[0].setKind(mode);
        Sound::playSFX(Sound::SFX_SYS_OPTION_SOUNDMODE);
    }
}

void OptionsMenu::updateMain()
{
    s32 i;
    for (i = 0; i < 3; i++) {
        if (buttons[i].isPressed(player))
            break;
    }
    if (i < 3) {
        setPageAfter(buttons[i].page, BUTTON_FRAMES);
    } else if (isStartPressed(player)) {
        setPageAfter(CLOSED, BUTTON_FRAMES);
        Sound::playSFX(Sound::SFX_SYS_PAUSE_OPTION);
    }
}

s32 OptionsMenu::update()
{
    for (s32 i = 0; i < shownCount; i++)
        shownButtons[i]->update();
    if (page == CLOSED)
        return page;
    if (wait == WAIT_NONE) {
        switch (page) {
        case MAIN:
            updateMain();
            break;
        case SOUND:
            updateSound();
            if (soundButtons[3].isPressed()) {
                if (!Wifi::isMultiBootChild()) {
                    if (!Save::writeOptionSave(&Save::optionSave))
                        stopWithMessage(MESSAGE_WRITE_ERROR, 4, true);
                }
                setPageAfter(CLOSED, BUTTON_FRAMES);
                Sound::playSFX(Sound::SFX_SYS_OPTION_DECIDE);
            }
            break;
        case DISCONNECT:
            updateDisconnect();
            break;
        case LEFT:
            updateLeft();
            break;
        case ERASE:
            updateErase();
            break;
        case PICTOCHAT:
            updatePictochat();
            break;
        case QUESTION:
            updateQuestion();
            break;
        }
    } else if (wait == WAIT_FRAMES) {
        if (Math::tick(timer) == 0) {
            if (Net::isConnected()) {
                Net::setMarker(0);
                wait = WAIT_CONSOLES;
                if (page == SOUND)
                    showTopMessage(MESSAGE_WAIT_FOR_SELECTIONS);
            } else {
                setPage(nextPage);
            }
        }
    } else if (Net::checkMarker(0)) {
        Net::clearMarker(0);
        setPage(nextPage);
    }
    return page;
}

void OptionsMenu::setup(s32 player)
{
    this->player = player;
    if (getPlayMode() == PLAY_MULTIPLAYER) {
        buttons[0].setup(0, OptionsButton::CONTINUE, CLOSED, player);
        buttons[1].setup(1, OptionsButton::QUIT, DISCONNECT, player);
        buttons[2].setup(2, OptionsButton::SETTINGS, SOUND, player);
    } else {
        buttons[0].setup(0, OptionsButton::CONTINUE, CLOSED, player);
        buttons[1].setup(1, OptionsButton::SETTINGS, SOUND, player);
        buttons[2].setup(2, OptionsButton::ERASE_DATA, ERASE, player);
    }
    answerButtons[0].setup(0, player);
    answerButtons[1].setup(1, player);
}

OptionsMenu::~OptionsMenu()
{
}

extern const u8 soundButtonX[4] = { 128, 32, 224, 128 };
extern const u8 soundButtonY[4] = { 96, 96, 96, 172 };

OptionsMenu::OptionsMenu()
{
    page = CLOSED;
    wait = WAIT_NONE;
    player = Net::localAid;
    shownCount = 0;
    for (s32 i = 0; i < 4; i++)
        shownButtons[i] = NULL;
    soundButtons[0].setup((u8)Save::optionSave.soundMode, soundButtonX[0], soundButtonY[0]);
    soundButtons[1].setup(SoundSettingButton::KIND_LEFT, soundButtonX[1], soundButtonY[1]);
    soundButtons[2].setup(SoundSettingButton::KIND_RIGHT, soundButtonX[2], soundButtonY[2]);
    soundButtons[3].setup(SoundSettingButton::KIND_OK, soundButtonX[3], soundButtonY[3]);
}

}
