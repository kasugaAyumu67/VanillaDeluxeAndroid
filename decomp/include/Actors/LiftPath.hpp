#pragma once

#include "Game/Stage.hpp"
#include "Physics/CollisionMgr.hpp"

// How the lifts of both kinds go back and forth between two places, slower near both of them.
namespace LiftPath {

enum Setting {
    SETTING_DISTANCE = 0xF00,           // tiles
    SETTING_BACKWARD = 0x10000,         // down or to the left first
    SETTING_SLOW = 0x1000000,
    SETTING_EVENT = 0x10000000          // it is only there while its event is on
};

inline s32 getDistance(u32 settings) { return (settings & SETTING_DISTANCE) >> 8; }
inline u8 isBackward(u32 settings) { return (settings & SETTING_BACKWARD) >> 16; }
inline u32 isSlow(u32 settings) { return (settings & SETTING_SLOW) >> 24; }

// ends[0] is the lower or the left one.
inline void setEnds(fx32* ends, u32 settings)
{
    if (isBackward(settings)) {
        ends[0] = -getDistance(settings) * TILE_SIZE;
        ends[1] = 0;
    } else {
        ends[0] = 0;
        ends[1] = getDistance(settings) * TILE_SIZE;
    }
}

// The next place. backward changes when it gets to an end; step is how far it goes.
inline fx32 move(fx32 place, const fx32* ends, u8& backward, s16 speed, fx32& step)
{
    s32 from = backward & 1;
    s32 to = (from + 1) & 1;
    fx32 start = ends[from];
    fx32 end = ends[to];
    if (from) {
        place = -place;
        start = -start;
        end = -end;
    }
    step = ((place - start) >> 4) + FX32(0.125);
    fx32 brake = ((end - place) >> 4) + FX32(0.125);
    if (step >= brake)
        step = brake;
    if (step > speed)
        step = speed;
    place += step;
    if (place >= end) {
        step = 0;
        place = end;
        backward = to;
    }
    if (from) {
        step = -step;
        place = -place;
    }
    return place;
}

}
