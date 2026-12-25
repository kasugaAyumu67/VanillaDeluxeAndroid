#pragma once

#include "Game/StageEntity.hpp"

// Takes the camera along with a boss: it goes to a place next to it at a speed of its own and stays there. The players
// can't leave the picture.
class BossCamera {
public:
    StageEntity* boss;
    fx32 x;                                 // the left side of the picture
    fx32 targetX;
    fx32 offset;                            // from the boss
    fx32 velocity;                          // besides the boss's
    fx32 targetVelocity;
    fx32 acceleration;
    s8 playerID;
    bool arrived;
    bool stopped;

    BossCamera();
    void init(StageEntity* boss, fx32 offset, fx32 velocity, fx32 targetVelocity, fx32 acceleration, s8 playerID);
    void setOffset(fx32 offset);            // and goes there
    void setSpeed(fx32 targetVelocity, fx32 acceleration);
    void stop();
    void start();
    void updateVelocity();
    bool update();                          // whether it has arrived

private:
    void apply();
};
CHECK_SIZEOF(BossCamera, 0x20);
