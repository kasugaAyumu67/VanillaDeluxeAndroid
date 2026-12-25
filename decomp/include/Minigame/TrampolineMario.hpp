#pragma once

#include "Minigame/Model.hpp"
#include "Minigame/TrampolineJumper.hpp"

namespace Minigame {

// ov128: the Marios of Trampoline Time. Each comes in on the floor at the upper left, jumps off and has to get to the
// open one of the two doors on the right with the help of the trampolines; at the other one he turns around and jumps
// again. In the 3D picture (0, 0) is the middle of the upper edge of the lower screen, y goes up; a pixel is FX32(1).
class TrampolineMario : public TrampolineJumper {
public:
    typedef void (TrampolineMario::*StateFunction)();

    enum Jump { JUMP_1, JUMP_2, WALL_JUMP, JUMP_COUNT };        // the animation and the voice

    Vec3 position;
    Vec3 lastPosition;
    Vec3 velocity;
    fx32 gravity;
    fx32 superJumpStart;                // velocity.y of the last one
    Vec3s rotation;
    Vec2s screenPosition;               // on the lower screen, in pixels
    s16 floor;                          // TrampolineMarios::Floor: where he is or lands next
    u32 emitterID;                      // the trail of a super jump
    s32 jump;                           // Jump
    s32 unk74;
    s16 timer;
    StateFunction updateFunction;
    ModelAnm model;

    TrampolineMario();
    ~TrampolineMario();

    virtual const Vec3* getPosition();
    virtual const Vec3* getLastPosition();
    virtual const Vec3* getVelocity();
    virtual bool canBounce();

    bool create();
    void update();
    void draw();
    void move();
    void updateMatrix();
    bool isHidden();

    // What he does next.
    void hide();
    void enter();                       // comes in from the left, one more in play
    void landLeft();                    // back on the floor where he came from
    void landRight();                   // at the closed door
    void walkBack();                    // from there to the edge
    void jumpOff();
    void fall();
    void bounce();                      // off a trampoline
    void superBounce();
    void miss();
    void climb();                       // he has got hold of the floor's edge
    void dropOnFloor();                 // he is beside the screen's edge, above the floor
    void goal();                        // at the open door
    void leave();                       // at the end of the game

    // States.
    void updateHidden();
    void updateEnter();
    void updateLandLeft();
    void updateLandRight();
    void updateWalkBack();
    void updateFall();
    void updateRise();
    void updateSuperRise();
    void updateMiss();
    void updateClimb();
    void updateDropOnFloor();
    void updateGoal();
    void updateLeave();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }

private:
    void playJump();
    void runTrail();
    void turnBySpeed(s16 angle, fx32 leftSpeed);
    bool isAtSide() const;
    bool reachFloor();
};
CHECK_SIZEOF(TrampolineMario, 0x130);

inline bool isSet(const TrampolineMario::StateFunction& function) { return *(const u32*)&function != 0; }

// All of them; the game has the objects.
namespace TrampolineMarios {

enum Floor { UPPER_FLOOR, LOWER_FLOOR, FLOOR_COUNT };           // each has a door; the upper one is also at the left

extern TrampolineMario* marios;
extern s32 count;
extern s32 livesLeft;                   // the game is over at 0
extern s32 score;                       // who have got through the open door
extern s32 inPlayCount;
extern s32 atDoorCount;                 // on the floors at the right: then the doors don't change
extern s16 openDoor;                    // Floor

bool create(TrampolineMario* marios, s32 count);        // also makes them the trampolines' jumpers
void start(u32 level, s32 height);      // gets faster with the level; all hidden
void update();
void draw();                            // sets the light
void leaveAll();
bool areAllHidden();

void setSpeed(fx32 speed);              // 1 is the slowest, 2.5 the fastest
void setHeight(s32 height);             // the floors', in pixels

}
}
