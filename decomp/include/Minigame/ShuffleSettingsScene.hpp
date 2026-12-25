#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/OptionsMenu.hpp"
#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

class ShuffleSettingsMenu : public OptionsMenu {
public:
    s16 savedMessageID;                 // what the upper screen showed before

    ShuffleSettingsMenu();
    virtual ~ShuffleSettingsMenu();
    virtual void onOpen(s32 page);
    virtual bool onClose(s32 page);
    virtual void showTopMessage(s16 messageID);
    virtual void showBottomMessage(s16 messageID);
    virtual void hideTopMessage();
    virtual void hideBottomMessage();
};
CHECK_SIZEOF(ShuffleSettingsMenu, 0x214);

class GenreButton : public SlidingSprite {
public:
    Vec2 place;                         // where it slides to
    s32 genre;                          // Genre

    GenreButton();
    virtual ~GenreButton();
    virtual void draw();

    void setup(s32 genre);
    void slideIn();
    bool isInPlace();
    bool isPressed();                   // by the parent. Only for a moment if it can't be chosen
};
CHECK_SIZEOF(GenreButton, 0x50);

// Next to the number of rounds.
class RoundCountArrow : public SlidingSprite {
public:
    enum Direction { LESS, MORE };

    Vec2 place;
    s32 direction;

    RoundCountArrow();
    virtual ~RoundCountArrow();
    virtual void draw();

    void setup(s32 direction);
    void slideIn();
};
CHECK_SIZEOF(RoundCountArrow, 0x50);

// The parent chooses the genre and the number of rounds for Shuffle.
class ShuffleSettingsScene : public Scene {
public:
    enum Step { FADE_IN, SHOW_GENRES, SHOW_ROUNDS, SHOW_BUTTONS, CHOOSE, DONE };

    ShuffleSettingsMenu menu;
    ScorePlate plates[4];
    GenreButton genreButtons[5];
    RoundCountArrow moreArrow;
    RoundCountArrow lessArrow;
    BackButton backButton;
    StartOptionsSign startOptions;
    u16 messageTimer;                   // until the help goes on
    u16 timer;
    u8 step;                            // Step
    u8 shownCount;                      // of the genres
    u8 roundCount;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~ShuffleSettingsScene();
};
CHECK_SIZEOF(ShuffleSettingsScene, 0x6A4);

Object* createShuffleSettingsScene();
extern ObjectProfile shuffleSettingsSceneProfile;

}
