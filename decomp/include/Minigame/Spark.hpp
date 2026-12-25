#pragma once

#include "Math/Vec.hpp"

namespace Minigame {

#define MAX_SPARKS 64

// ov127: small pictures that fly over both screens: stars around a banner, and what the player gets for something, on its
// way to the counter.
class Spark {
public:
    typedef void (*ArrivalFunction)();
    typedef void (Spark::*Function)();

    enum Kind {
        STAR,                           // flies with velocity and acceleration, blinks
        PRIZE                           // from start to target: evenly to the side, slower and slower up or down
    };

    ArrivalFunction onArrival;          // PRIZE: called at the target; may be NULL
    Vec2 position;                      // for drawSpriteOn(ON_BOTH)
    Vec2 velocity;                      // PRIZE: the start
    Vec2 acceleration;                  // PRIZE: the target
    s16 unk28;
    s16 timer;                          // 0: free
    s16 duration;
    s16 kind;                           // Kind

    Spark();
    ~Spark();

    void setup(s32 kind, s16 duration, const Vec2* position, const Vec2* velocity, const Vec2* acceleration,
               ArrivalFunction onArrival);
    void update();
    void draw();

    void updateStar();
    void updatePrize();
    void drawStar();
    void drawPrize();
};
CHECK_SIZEOF(Spark, 0x30);

extern Spark sparks[MAX_SPARKS];

// velocity and acceleration as in the class; without a position nothing happens, the others may be NULL.
void startSpark(s32 kind, s16 duration, const Vec2* position, const Vec2* velocity, const Vec2* acceleration,
                Spark::ArrivalFunction onArrival);
void updateSparks();
void drawSparks();

}
