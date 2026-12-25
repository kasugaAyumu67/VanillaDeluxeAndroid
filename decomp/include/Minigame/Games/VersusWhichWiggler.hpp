#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/PlayerCursors.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "Minigame/VersusWiggler.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Object 358, ov129: Which Wiggler? for several players. All look for the Wiggler that the upper screen shows. The first one
// who touches it gets a point, a wrong one costs a point and the player has to wait a second. Then the next Wigglers come,
// for as long as the 30 seconds last.
class VersusWhichWiggler : public VersusGame {
public:
    typedef void (VersusWhichWiggler::*StateFunction)();

    enum {
        GAME_SECONDS = 30,
        LEVEL_COUNT = 8                 // that are always the same; then come random ones
    };

    // "P1 +1" where the player has found it. The point counts when it goes away.
    class PlusPoint : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        PlusPoint() {}
        ~PlusPoint() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(PlusPoint, 0x30);

    // "P1 -1" at a wrong one.
    class MinusPoint : public PooledPlayerSprite {
    public:
        s16 player;
        Vec2 target;

        MinusPoint() {}
        ~MinusPoint() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player);
    };
    CHECK_SIZEOF(MinusPoint, 0x30);

    StateFunction updateFunction;
    s32 startTimer;
    s32 timer;
    s32 secondsLeft;
    s32 frames;                         // of the second
    s32 waitTimers[Touch::CONSOLE_COUNT];  // after a wrong one, for each player
    VersusWiggler wigglers[MAX_PUZZLE_WIGGLERS];
    VersusWiggler* wanted;
    bool found;
    PlusPoint plusPoints[4];
    MinusPoint minusPoints[8];
    SpritePool plusPool;
    SpritePool minusPool;
    VersusScoreboard scoreboard;
    PlayerCursors cursors;              // not used

    VersusWhichWiggler() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusWhichWiggler();
    virtual void restart(s32 step);

    // The states.
    void updateGameEnd();               // these two do nothing: the end sequence goes on
    void endGame();
    void updateLevelEnd();
    void endLevel();
    void updateResult();                // found or not
    void startResult();
    void updateSearch();
    void startSearch();
    void updateStart();

    bool checkTouch(s32 player);        // true: found
    void setupLevel();
    void drawWigglers();

    static void loadBackgrounds();
    static Object* create();

    static const u32 archives[];
    static const s16 arrangements[LEVEL_COUNT];
    static const s32 wigglerCounts[LEVEL_COUNT];
    static u16 unusedAngle;
};
CHECK_SIZEOF(VersusWhichWiggler, 0x1098);

extern GameProfile versusWhichWigglerProfile;

}
