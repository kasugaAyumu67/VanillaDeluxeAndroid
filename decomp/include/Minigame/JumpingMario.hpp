#pragma once

#include "Minigame/Model.hpp"
#include "Minigame/Stomper.hpp"

namespace Minigame {

// ov127: Mario in Bounce and Trounce. He falls from the upper screen to the lower one; a touch throws him up again, away from
// the stylus, and so does a stomped Fly Guy. The player has up to three.
class JumpingMario : public Stomper {
public:
    typedef void (JumpingMario::*StateFunction)();

    enum Jump { JUMP_1, JUMP_2, WALL_JUMP, JUMP_COUNT };        // the animation and the voice

    Vec3 position;
    Vec3 velocity;
    Vec3s rotation;
    s16 timer;
    u8 unk46;
    bool visible;
    Vec2s screenPosition;               // on the lower screen, in pixels
    StateFunction updateFunction;
    s32 jump;                           // Jump
    s32 unk58;
    ModelAnm model;
    u32 unk108[2];

    JumpingMario();
    ~JumpingMario();

    virtual const Vec3* getPosition();
    virtual const Vec3* getVelocity();
    virtual bool canStomp();

    bool create();
    void update();
    void draw();
    void updateMatrix();

    // What he does next.
    void hide();
    void startJump(s16 delay);          // the first one, from below the lower screen
    void waitToFall();                  // the next one of the player's
    void fall();
    void rise();
    void bounce();                      // off a Fly Guy, or the first jump
    void beHurt();                      // the stylus can't help him for a moment
    void miss();                        // below the screen: one less
    void leave();                       // a last jump at the end of the game

    // States.
    void updateHidden();
    void updateStart();
    void updateWaitToFall();
    void updateFall();
    void updateRise();
    void updateHurt();
    void updateMiss();
    void updateLeave();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }
};
CHECK_SIZEOF(JumpingMario, 0x110);

// All of the player's; the game has the objects.
namespace JumpingMarios {

extern JumpingMario* marios;
extern s32 count;
extern s32 leftCount;                   // that haven't fallen down yet; the game is over at 0

bool create(JumpingMario* marios, s32 count);   // also makes them the Fly Guys' Stompers
void start(s32 level, s32 formation);   // gets faster with the level
void startJumps();                      // the formation's, 0 to 14
void update();                          // also the marks for the misses
void draw();
void leaveAll();
bool areAllHidden();

void setSpeed(fx32 speed);              // 1 is the slowest, 3 the fastest
void showArrows();                      // above each: "touch him"
void hideArrows();

}
}
