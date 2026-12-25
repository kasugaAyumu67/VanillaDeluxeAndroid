#pragma once

#include "Minigame/Model.hpp"
#include "Minigame/TrampolineJumper.hpp"

namespace Minigame {

// ov129: Mario in Trampoline Time for two players (VersusTrampoline). He falls down on the lower screen and up on the upper
// one, where he is upside down; each player keeps him away from one end. On the console of player 1 everything is turned
// around, so the sounds come from the other side there.
class VersusTrampolineMario : public TrampolineJumper {
public:
    typedef void (VersusTrampolineMario::*StateFunction)();

    enum Jump { JUMP_1, JUMP_2, WALL_JUMP, JUMP_COUNT, SUPER_JUMP = 4 };    // the animation and the voice

    Vec3 position;                      // a pixel is FX32(1), (0, 0) the middle between the players
    Vec3 lastPosition;
    Vec3 velocity;
    fx32 fallSpeed;                     // the highest; < 0. These depend on speed
    s32 unk54;
    fx32 jumpSpeed;                     // off a trampoline
    fx32 superJumpSpeed;
    fx32 sideSpeed;
    fx32 speed;                         // 1 to 3
    fx32 gravity;
    fx32 superJumpStart;                // velocity.y of the last one
    Vec3s rotation;
    Vec2s screenPosition;               // on the lower screen, in pixels
    u32 emitterID;                      // the trail of a super jump
    s32 jump;                           // Jump
    s32 wallCount;                      // jumps off the walls since the last trampoline, 5 at most
    s32 unk8C;
    s16 timer;
    s16 visible;
    StateFunction updateFunction;
    ModelAnm model;

    VersusTrampolineMario();
    ~VersusTrampolineMario();

    virtual const Vec3* getPosition();
    virtual const Vec3* getLastPosition();
    virtual const Vec3* getVelocity();
    virtual bool canBounce();

    bool create();
    void update();
    void draw();
    void move();
    void updateMatrix();
    Vec2 getScreenPosition();

    void setSpeed(fx32 speed);          // 3 at most
    void speedUp(fx32 difference);

    // What he does next.
    void hide();
    void startAfter(s16 delay);
    void throwIn();                     // by turns to the one and the other player
    void waitToFall();                  // after a miss
    void fall();
    void bounce();                      // off a trampoline
    void superBounce();
    void miss();
    void leave();                       // at the end of the game

    // States.
    void updateHidden();
    void updateStart();
    void updateWaitToFall();
    void updateFall();
    void updateRise();
    void updateSuperRise();
    void updateMiss();
    void updateLeave();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }

private:
    void playVoice(s32 jump, fx32 x);
    void playSFX(s32 sfxID, fx32 x);
    void playWallSFX();
};
CHECK_SIZEOF(VersusTrampolineMario, 0x148);

inline bool isSet(const VersusTrampolineMario::StateFunction& function) { return *(const u32*)&function != 0; }

// All of them; the game has the objects.
namespace VersusTrampolineMarios {

#define TRAMPOLINE_MARIO_MISSES 3

extern VersusTrampolineMario* marios;
extern s32 count;                       // that are in the game
extern s32 maxCount;
extern s32 missesLeft[2];               // on the lower and the upper screen: the player there has lost at 0

bool create(VersusTrampolineMario* marios, s32 count);  // also gives them to the trampolines
void reset();                           // before each game
void start();                           // three, one after the other
void startNext();                       // a hidden one, if there is one
void update();
void draw();                            // sets the light
void leaveAll();
bool areAllHidden();

}
}
