#pragma once

#include "Minigame/TrampolineJumper.hpp"

namespace Minigame {

#define TRAMPOLINE_POINTS 4             // of the cloth, along and across
#define TRAMPOLINE_JUMPERS 5
#define DRAWN_TRAMPOLINES 3             // at the same time
#define FLOOR_TRAMPOLINE 3              // the one below all, which is there from the start of a game
#define TRAMPOLINE_COUNT 4

// ov128: a trampoline of Trampoline Time, drawn by the player as a line. ov129 has another version for the versus game, with
// sides. In the 3D picture (0, 0) is the middle of the upper edge of the lower screen, y goes up; a pixel is FX32(1).
class Trampoline {
public:
    typedef void (Trampoline::*StateFunction)();

    enum State {                        // state
        UNUSED,
        IN_PLAY,
        GOING = 3                       // nobody hits it anymore
    };

    StateFunction updateState;
    Vec3 position;                      // the middle
    Vec3 normal;                        // upwards
    Vec3 direction;                     // from its left end to the right one
    Vec3 scale;
    Vec3 hitPosition;                   // the jumper's, from the middle
    Vec3 hitVelocity;
    Vec2s start;                        // the line as it was drawn, on the screen
    Vec2s end;
    fx32 halfWidth;
    VecFx32 points[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS];       // from the middle; the second index goes along the line
    VecFx32 restPoints[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS];
    VecFx32 normals[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS];
    fx32 swings[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS];          // how far each point goes up and down
    u32 packedNormals[TRAMPOLINE_POINTS][TRAMPOLINE_POINTS];    // for the 3D engine
    s16 timer;                          // until it goes away by itself
    s16 number;                         // in trampolines[]
    u16 swingAngle;
    u16 swingSpeed;
    s16 bouncesLeft;
    u16 color;                          // counts the bounces
    u8 state;                           // State
    u8 alpha;

    Trampoline();
    ~Trampoline();

    void swing(const Vec3& position, const Vec3& velocity);     // somebody hits it there
    void updateNormals();
    void draw();
    void update();
    bool bounceJumpers();               // true: that was the last bounce
    void setup(Vec2s& start, Vec2s& end);       // changes both

    void waitForJumper();
    void updateWaiting();
    void swingOut();
    void updateSwingingOut();
    void vanish();
    void updateVanishing();

    static void placeFloor();
    static Trampoline* place(Vec2s& start, Vec2s& end);         // NULL: too short or steep, crosses another one, or no room
    static void drawAll();
    static void updateAll();
    static void removeAll();            // but the floor's
    static void loadTexture();

    static TrampolineJumper* jumpers[TRAMPOLINE_JUMPERS];
    static Trampoline trampolines[TRAMPOLINE_COUNT];
    static u32 textureAddress;
    static u32 paletteAddress;

private:
    void applySwing();
};
CHECK_SIZEOF(Trampoline, 0x344);

}
