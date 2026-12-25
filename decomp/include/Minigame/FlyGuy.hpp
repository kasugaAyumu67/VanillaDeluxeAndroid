#pragma once

#include "Graphics/FrameCtrl.hpp"
#include "Math/Vec.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/Stomper.hpp"

namespace Minigame {

// ov127: the Fly Guys that Mario stomps in Bounce and Trounce and in the versus games with the same rules. The world is in
// pixels, y goes up: the lower screen is around y = -100, the upper one around y = 130.
class FlyGuy {
public:
    typedef void (FlyGuy::*StateFunction)();

    enum Motion {
        HOVER,
        SIDE_TO_SIDE,                   // over the whole screen, a little up and down
        UP_AND_DOWN,                    // between the bounds minY and maxY, from its place
        DIAGONAL_BOX,                   // bounces around in a fixed box above its place
        TRIANGLE,                       // the bounds' two upper corners and the middle of the lower edge
        DIAGONAL_BOUNDS,                // bounces around between the bounds, from its place
        FALLING_LINE,                   // from the bounds' upper left corner to the lower right one and back
        RISING_LINE,                    // from the lower left corner to the upper right one and back
        AROUND_TOP_SCREEN,              // clockwise
        AROUND_BOTTOM_SCREEN,           // counterclockwise
        EVADE                           // waits, then moves away from the nearest Stomper
    };

    struct Setup {
        fx32 scale;
        VecFx32 velocity;
        fx32 minX;                      // the motion's bounds
        fx32 maxX;
        fx32 minY;
        fx32 maxY;
        VecFx32 place;                  // where it flies to first
        s32 motion;                     // Motion
    };
    CHECK_SIZEOF(Setup, 0x30);

    Setup setup;
    StateFunction updateFunction;
    ModelAnm model;
    Vec3 position;
    Vec3 velocity;
    Vec3 target;
    Vec3 unk114;
    Vec3 modelScale;                    // times scale
    fx32 scale;
    fx32 speed;                         // of the motions along lines
    BOOL pushed;                        // in this frame, by another one
    Vec3s rotation;                     // y: into the direction it flies
    s16 phase;                          // an angle, for the ups and downs and for popping
    s16 timer;                          // EVADE's wait; also until its sound when it comes
    s16 stomper;                        // the player who got it

    FlyGuy();
    ~FlyGuy();

    bool create();
    void start(const Setup* setup);     // before the game: nobody can touch it on its way
    void enter(const Setup* setup);     // during the game: it can be stomped as soon as it comes
    void leave();                       // to the side, at the end of the game
    void hide();
    void pop();                         // stomped: it swells and is gone
    void vanish();                      // with its smoke; counts it

    void update();
    void draw();
    void updateMatrix();
    void checkStompers();               // once it is at its place
    void checkStompersOnEntry();        // a Stomper isn't hurt by one that is still coming
    bool canBePushed();

    // The motions: they begin at its place.
    void startHover();
    void startSideToSide();
    void startUpAndDown();
    void startDiagonalBox();
    void startTriangle();
    void startDiagonalBounds();
    void startFallingLine();
    void startRisingLine();
    void startAroundTopScreen();
    void startAroundBottomScreen();
    void startEvade();

    // States.
    void updateHidden();
    void updateStart();
    void updateEnter();
    void updateHover();
    void updateSideToSide();
    void updateUpAndDown();
    void updateDiagonalBox();
    void updateTriangle();
    void updateDiagonalBounds();
    void updateFallingLine();
    void updateRisingLine();
    void updateAroundTopScreen();
    void updateAroundBottomScreen();
    void updateEvade();
    void updateLeave();
    void updatePop();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }
};
CHECK_SIZEOF(FlyGuy, 0x154);

// All of a game's Fly Guys; the game has the objects.
namespace FlyGuys {

#define STOMPER_COUNT 4

extern FlyGuy* flyGuys;
extern s32 count;                       // how many of them take part: the game raises it with the score
extern s32 flyingCount;                 // that aren't stomped
extern s32 score;                       // how many have been stomped, up to 9999
extern BOOL showScore;                  // the game shows a number where one was stomped

extern s32 stomperCount;
extern Stomper* stompers[STOMPER_COUNT];

bool create(FlyGuy* flyGuys, s32 count);        // also forgets the Stompers; false: a file is missing
void start(s32 unused, s32 formation);          // 0 to 14: how the first three stand, more than three choose their places
void update();
void draw();
void enterSlow();                       // the next one comes, with one of the simple motions
void enterFast();                       // ... with one of the difficult ones
void leaveAll();
bool areAllHidden();

inline void addStomper(s32 index, Stomper* stomper)
{
    if (index < STOMPER_COUNT)
        stompers[index] = stomper;
    stomperCount++;
}

}
}
