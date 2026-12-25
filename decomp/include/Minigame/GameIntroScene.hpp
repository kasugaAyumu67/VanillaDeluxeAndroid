#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// Next to the star points. Only the player who chooses has them.
class StarPointsArrow : public SlidingSprite {
public:
    enum Direction { LESS, MORE };

    s32 direction;
    u8 picture;                         // MenuSprite

    StarPointsArrow();
    virtual ~StarPointsArrow();
    virtual void draw();

    void setup(s32 direction);
};
CHECK_SIZEOF(StarPointsArrow, 0x48);

class StartButton : public SlidingSprite {
public:
    Vec2 place;                         // where it slides to
    s32 unk4C;

    StartButton();
    virtual ~StartButton();
    virtual void draw();                // gray if it is another console's

    void setup();
    void slideIn();
    bool isPressed(s32 console);        // only once
};
CHECK_SIZEOF(StartButton, 0x50);

// Shows the difficulty or the number of rounds, and goes on to the next one when it is touched.
class LevelButton : public SlidingSprite {
public:
    Vec2 place;
    s32 kind;                           // Levels - 1

    LevelButton();
    virtual ~LevelButton();

    void drawLevel(s32 level);
    void setup(s32 kind);
    void slideIn();
};
CHECK_SIZEOF(LevelButton, 0x50);

class LevelArrow : public SlidingSprite {
public:
    enum Direction { LESS, MORE };

    Vec2 place;
    s32 direction;

    LevelArrow();
    virtual ~LevelArrow();
    virtual void draw();

    void setup(s32 direction);
    void slideIn();
};
CHECK_SIZEOF(LevelArrow, 0x50);

// What the game is worth: a star and the number.
class StarPointsNumber : public SlidingSprite {
public:
    s32 stake;                          // see starStake

    StarPointsNumber();
    virtual ~StarPointsNumber();
    virtual void draw();

    void setup(s32 stake);
};
CHECK_SIZEOF(StarPointsNumber, 0x44);

class StarPointsStar : public SlidingSprite {
public:
    StarPointsStar();
    virtual ~StarPointsStar();
    virtual void draw();

    void setup(s32 stake);
};
CHECK_SIZEOF(StarPointsStar, 0x40);

// This console's player with the place in the match. It is set up in Shuffle, but never drawn.
class PlayerRank : public SlidingSprite {
public:
    s32 player;
    s32 place;

    PlayerRank();
    virtual ~PlayerRank();
    virtual void draw();

    void setup(s32 player, s32 place);
};
CHECK_SIZEOF(PlayerRank, 0x48);

// At the bottom of the upper screen, in the order of the places.
class PlayerPoints : public SlidingSprite {
public:
    s32 player;
    s32 place;
    s32 points;
    s32 isLocal;                        // blinks
    s32 blinkTimer;

    PlayerPoints();
    virtual ~PlayerPoints();
    virtual void draw();

    void setup(s32 player, s32 place, s32 points);
};
CHECK_SIZEOF(PlayerPoints, 0x54);

// The rules of the chosen game, while its archives are loaded. In multiplayer what it is worth can still be changed,
// for one player the records are shown.
class GameIntroScene : public Scene {
public:
    BackButton backButton;
    PlayerPoints playerPoints[4];
    PlayerRank rank;
    StarPointsStar star;
    StarPointsNumber starPoints;
    LevelArrow moreArrow;
    LevelArrow lessArrow;
    LevelButton levelButton;
    StartButton startButton;
    StarPointsArrow morePointsArrow;
    StarPointsArrow lessPointsArrow;
    s32 blinkTimer;
    BOOL archivesMounted;
    BOOL loaded;                        // on all consoles
    BOOL ready;                         // the buttons are there
    s32 unk4C0;
    u16 timer;                          // until the buttons come
    s16 timeout;
    u8 level;                           // 0 to 2
    u8 unk4C9;                          // these two are only set, when the level changes: 8, and 1 for more or 2 for less
    u8 unk4CA;
    bool created;                       // the scene can be created twice, when its files had to wait
    s8 startDelay;
    u8 stake;                           // 2 to 9, see starStake
    bool backButtonShown;
    u8 digits[5][6];                    // of the records

    GameIntroScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~GameIntroScene();

    void drawRecords();
    void readRecords();
    void drawTouchHint();
};
CHECK_SIZEOF(GameIntroScene, 0x4F0);

Object* createGameIntroScene();
extern ObjectProfile gameIntroSceneProfile;

}
