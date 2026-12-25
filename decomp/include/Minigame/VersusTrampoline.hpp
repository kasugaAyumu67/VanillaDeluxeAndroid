#pragma once

#include "Minigame/TrampolineJumper.hpp"

namespace Minigame {

#define VERSUS_TRAMPOLINE_POINTS 4              // of the cloth, along and across
#define VERSUS_TRAMPOLINE_JUMPERS 5
#define VERSUS_TRAMPOLINES 6
#define MAX_TRAMPOLINES_PER_SIDE 3              // at the same time

// ov129: a trampoline that a player draws as a line, in Trampoline Time and Bob-omb Trampoline against each other. Like
// ov128's Trampoline, but it belongs to one of two sides: those of the other side hang upside down. In the 3D picture (0, 0)
// is the middle of the upper edge of the lower screen, y goes up; a pixel is FX32(1).
class VersusTrampoline {
public:
    typedef void (VersusTrampoline::*StateFunction)();

    enum State {                        // state
        UNUSED,
        IN_PLAY,
        GOING = 3                       // nobody hits it anymore
    };

    enum Side { UPRIGHT, UPSIDE_DOWN };

    StateFunction updateState;
    Vec3 position;                      // the middle
    Vec3 normal;                        // to where it throws
    Vec3 direction;                     // from its left end to the right one
    Vec3 scale;
    Vec3 hitPosition;                   // the jumper's, from the middle
    Vec3 hitVelocity;
    Vec2s start;                        // the line as it was drawn, on the screen
    Vec2s end;
    fx32 halfWidth;
    VecFx32 points[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS];     // from the middle; the second index goes along
    VecFx32 restPoints[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS]; // the line
    VecFx32 normals[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS];
    fx32 swings[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS];        // how far each point goes up and down
    u32 packedNormals[VERSUS_TRAMPOLINE_POINTS][VERSUS_TRAMPOLINE_POINTS];  // for the 3D engine
    s32 side;                           // Side
    s16 timer;                          // until it goes away by itself
    s16 number;                         // in trampolines[]
    u16 swingAngle;
    u16 swingSpeed;
    u16 bouncesLeft;
    u16 color;                          // counts the bounces
    u8 state;                           // State
    u8 alpha;                           // 62 at most

    VersusTrampoline() { state = UNUSED; }
    ~VersusTrampoline() {}

    void swing(const Vec3& position, const Vec3& velocity);     // somebody hits it there
    void updateNormals();
    void draw();
    void update();
    bool bounceJumpers();               // true: that was the last bounce
    void setup(Vec2s* start, Vec2s* end, s32 side);     // changes both points

    void waitForJumper();
    void updateWaiting();
    void swingOut();
    void updateSwingingOut();
    void vanish();
    void updateVanishing();

    // NULL: too short or steep, crosses another one of the side, or there are enough. A short line gets longer; the points
    // are then those of the new one.
    static VersusTrampoline* place(Vec2s* start, Vec2s* end, s32 side);
    static void drawAll();
    static void updateAll();
    static void removeAll();
    static void init(VersusTrampoline* trampolines, s32 count);     // and loads the texture

    static s32 count;
    static s32 uprightCount;            // in use
    static s32 upsideDownCount;
    static u32 textureAddress;
    static u32 paletteAddress;
    static TrampolineJumper* jumpers[VERSUS_TRAMPOLINE_JUMPERS];
    static VersusTrampoline* trampolines[VERSUS_TRAMPOLINES];

private:
    void growBack();
    void applySwing();
    void free();
    void play(TrampolineJumper* jumper, fx32 offset);
};
CHECK_SIZEOF(VersusTrampoline, 0x348);

}
