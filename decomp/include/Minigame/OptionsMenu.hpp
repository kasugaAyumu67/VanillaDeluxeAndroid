#pragma once

#include "Minigame/TouchSprite.hpp"

namespace Minigame {

// "Continue", "Quit" and so on.
class OptionsButton : public SlidingSprite {
public:
    enum Kind { CONTINUE, QUIT, SETTINGS, ERASE_DATA };

    s32 picture;                        // MenuSprite
    s32 page;                           // where it leads to

    OptionsButton();
    virtual ~OptionsButton();
    virtual void draw();

    void setup(s32 index, s32 kind, s32 page, s32 player);      // gray if it isn't this console's
    void slideIn(s32 index);            // every second one from the right
    bool isPressed(s32 player);
};
CHECK_SIZEOF(OptionsButton, 0x48);

// On the page with the sound settings.
class SoundSettingButton : public TouchSprite {
public:
    enum Kind { KIND_LEFT = 3, KIND_RIGHT, KIND_OK };           // before them the sound modes, OptionSave::Sound

    s32 picture;                        // MenuSprite

    SoundSettingButton();
    virtual ~SoundSettingButton();
    virtual void draw();

    void setup(s32 kind, s16 x, s16 y);
    void setKind(s32 kind);
    bool isPressed();
};
CHECK_SIZEOF(SoundSettingButton, 0x24);

// "Yes" and "No".
class AnswerButton : public SlidingSprite {
public:
    s32 picture;                        // MenuSprite

    AnswerButton();
    virtual ~AnswerButton();
    virtual void draw();

    void setup(s32 index, s32 player);  // gray if it isn't this console's
    void setupSingle();                 // in the middle
    void slideIn(s32 index);
    bool isPressed(s32 player);         // < 0: this console's
};
CHECK_SIZEOF(AnswerButton, 0x44);

// Opens over a menu or a game: its buttons, and messages that the derived classes show in their way.
class OptionsMenu {
public:
    enum Page {
        CLOSED,
        MAIN,
        SOUND,
        DISCONNECT,                     // a question
        LEAVE,                          // does it
        LEFT,                           // a console without the game's card can only be turned off then
        POWER_OFF,                      // does it
        ERASE,                          // a question
        PICTOCHAT,                      // a question
        QUESTION,                       // the derived class's
        CONFIRMED                       // does what ERASE or PICTOCHAT asked for
    };

    enum Wait { WAIT_NONE, WAIT_FRAMES, WAIT_CONSOLES };

    s32 answer;                         // to QUESTION: 0 yes, 1 no
    OptionsButton buttons[3];
    SoundSettingButton soundButtons[4]; // the mode, left, right, OK
    AnswerButton answerButtons[2];
    TouchSprite* shownButtons[4];
    u16 timer;
    u8 page;                            // Page
    u8 nextPage;                        // after wait
    u8 wait;                            // Wait
    u8 shownCount;
    u8 player;                          // who uses it; the others only watch

    OptionsMenu();
    virtual ~OptionsMenu();
    virtual void onOpen(s32 page);
    virtual bool onClose(s32 page);     // the one it was on. false: not yet
    virtual void showTopMessage(s16 messageID);
    virtual void showBottomMessage(s16 messageID);
    virtual void hideTopMessage();
    virtual void hideBottomMessage();
    virtual void onAnswer(s32 answer);  // to QUESTION

    void setup(s32 player);
    void open(s32 page);
    void close();
    s32 update();                       // these two return the page
    s32 draw();

    void setPage(s32 page);
    void setPageAfter(s32 page, s32 frames);        // and once all consoles are there
    void setupPage(s32 page);
    void updateMain();
    void updateSound();
    void updateDisconnect();
    void updateLeft();
    void updateErase();
    void updatePictochat();
    void updateQuestion();
};
CHECK_SIZEOF(OptionsMenu, 0x210);

}
