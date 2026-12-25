#pragma once

#include "Math/Vec.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"

namespace Minigame {

#define WIGGLER_SEGMENTS 5                      // the first is the head
#define MAX_PUZZLE_WIGGLERS 15

// A Wiggler of Which Wiggler?, seen from above. Two of the four parts of its body tell it from the others; the one that is
// wanted is shown on the upper screen as well.
//
// The same code is in ov128 and in ov129. No two things can have one name here, so ov129's is called VersusWiggler: include
// Minigame/VersusWiggler.hpp there.
class PuzzleWiggler {
public:
    typedef void (PuzzleWiggler::*StateFunction)();

    enum Arrangement {
        ASLEEP_IN_ROWS,                         // curled up
        CROSSING,                               // each to the left or right at its own height
        WANDERING,
        IN_ROWS                                 // of three, which walk to the right and left by turns
    };

    enum Picture {                              // pictures[]
        EYES_CLOSED,
        FROWNING,
        CALM,
        ANGRY,
        FURIOUS,
        LAUGHING,
        SCREAMING,
        BODY                                    // four patterns
    };

    StateFunction updateFunction;
    StateFunction usualFunction;                // as it was before anybody touched it
    StateFunction nextFunction;                 // goes on while it gets angry, or comes after that
    Vec2 segments[WIGGLER_SEGMENTS];            // positions on the lower screen; [1] leads
    fx32 speed;
    fx32 targetSpeed;
    fx32 bubbleTime;                            // asleep: the bubble at its nose, at FX32(3); it bursts below, gone at 0
    fx32 distances[WIGGLER_SEGMENTS];           // between the segments, without what their number adds
    s32 timer;                                  // from laughing or screaming on
    s32 index;
    u32 soundID;
    s32 sfx;                                    // of its steps, 0: none
    BOOL silent;                                // all but the one that is wanted
    u16 pattern;                                // two bits for each part of the body
    s16 direction;                              // angle
    s16 turnTimer;                              // until it turns, or until it is awake
    s16 angles[WIGGLER_SEGMENTS];
    s16 swayAngle;
    s16 swaySpeed;
    s32 level;                                  // never used
    s16 disturbances;
    s16 furyTimer;
    s16 angerTimer;                             // until the fury
    bool moving;
    bool furious;
    bool asleep;
    u8 face;                                    // Picture

    PuzzleWiggler() {}
    ~PuzzleWiggler() {}

    void drawOnUpper();                         // stretched out, to show what it looks like
    void drawOnLower();

    // States.
    void updateLaughing();
    void updateScreaming();
    void updateWaking();
    void updateAnger();
    void updateDisturbed();                     // only in ov128: woken up, it goes back to sleep or walks around

    void updateSway();                          // these two every frame; with the snoring
    void update();
    bool isTouched(const Vec2& point);
    bool canBeTouched();
    void scream();                              // it wasn't found
    void laugh();                               // it was
    void calmDown();
    void disturb(fx32 distance);                // only in ov128: another one was touched, that far away; 0: this one
    s32 getPalette(s32 segment);
    s32 getPicture(s32 segment);

    static u16 makePattern(s32 index, u32 mask);        // another one for each, but some look alike in front
    static void chooseTwins(s32 count);                 // those
    static s32 getRandomArrangement();

    s32 stayInside();                           // Edge bits: where it is
    void follow();                              // the rest of the body follows [1]
    void followTail();
    void followAtOnce();

    void updateInRows();                        // comes back on the other side
    void setupInRows(s32 index);
    void updateWandering();
    void setupWandering(s32 index);
    void updateCrossing();
    void setupCrossing(s32 index);
    void updateAsleep();
    void setupAsleep(s32 index);
    void setup(s32 index, s32 level);           // in the current arrangement

    static s32 count;                           // how many there are
    static s16 arrangement;                     // Arrangement
    static u16 twinPattern;                     // what the front of the twins looks like
    static s16 twinCount;
    static u16 twins[4];
    static u16 usedPatterns[MAX_PUZZLE_WIGGLERS + 1];
    static GXOamAttr* const pictures[11];

private:
    enum Edge { RIGHT_EDGE = 1, LEFT_EDGE = 2, UPPER_EDGE = 4, LOWER_EDGE = 8 };

    s16 getTilt(s32 segment, s16 phase);
    void placeHead();
    void turnTo(fx32 x, fx32 y);
    void pullTogether();
    void comeBack();
    void start(StateFunction function);
};
CHECK_SIZEOF(PuzzleWiggler, 0xAC);

// 0 to end - 1, the same on all consoles.
inline s32 getRandomNumber(s32 end) { return (s32)(Net::getRandom12() * end) >> 12; }

inline bool isSet(const PuzzleWiggler::StateFunction& function) { return *(const u32*)&function != 0; }

}
