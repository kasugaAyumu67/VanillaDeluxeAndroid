#pragma once

#include "Minigame/DataFile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/Stomper.hpp"

namespace Minigame {

// ov129: a player's Mario or Luigi in the versus games with the rules of Bounce and Trounce (Jumping Sudden Death, Jumping
// Brothers). Like JumpingMario, but each belongs to a player, and they can stomp each other.
class VersusJumper : public Stomper {
public:
    typedef void (VersusJumper::*StateFunction)();

    enum Jump { JUMP_1, JUMP_2, WALL_JUMP, JUMP_COUNT };        // the animation and the voice

    enum JumperContact {                // the two others for contact
        STOMPED_JUMPER = 3,             // it jumped on another player's
        STOMPED_BY_JUMPER = 4
    };

    Vec3 position;                      // a pixel is FX32(1), (0, 0) the middle of the upper edge of the lower screen
    Vec3 velocity;
    Vec3s rotation;
    s16 timer;
    u8 unk46;
    bool visible;
    Vec2s screenPosition;               // on the lower screen, in pixels
    StateFunction updateFunction;
    ModelFile* modelFile;
    s32 player;
    s32 jump;                           // Jump
    s32 unk60;
    ModelAnm model;
    u32 unk110[2];

    VersusJumper();
    ~VersusJumper();

    virtual const Vec3* getPosition();
    virtual const Vec3* getVelocity();
    virtual bool canStomp();
    virtual s32 getPlayer();

    bool create(s32 player);
    void update();
    void draw();
    void updateMatrix();
    Vec2 getScreenPosition();

    // What he does next.
    void hide();
    void startJump(s16 delay);          // the first one, from below the lower screen
    void waitToFall();                  // the next one of the player's
    void fall();
    void rise();
    void bounce();                      // off a Fly Guy or another player's, or the first jump
    void beHurt();                      // the stylus can't help him for a moment
    void stompJumper();
    void beStomped();                   // the same as beHurt(), but straight down
    void miss();                        // below the screen: one less
    void burn();                        // the same with VersusJumpers::burning: he jumps up and is gone
    void leave();                       // a last jump at the end of the game, for the winners
    void lose();                        // for the others

    // States.
    void updateHidden();
    void updateStart();
    void updateWaitToFall();
    void updateFall();
    void updateRise();
    void updateHurt();
    void updateMiss();
    void updateBurn();
    void updateLeave();
    void updateLose();

    void setState(StateFunction function) { updateFunction = function; }
    bool isInState(StateFunction function) const { return updateFunction == function; }
};
CHECK_SIZEOF(VersusJumper, 0x118);

// All of them; the game has the objects.
namespace VersusJumpers {

typedef void (*OnMiss)(VersusJumper* jumper);
typedef void (*OnStomp)(VersusJumper* jumper, VersusJumper* stomped);

extern VersusJumper* jumpers;
extern s32 count;
extern s32 leftCount;                   // that haven't fallen down yet
extern s32 goneCount;                   // winners that have left the screen
extern const s32* players;              // whose each is
extern OnMiss onMiss;                   // the game's, or NULL
extern OnStomp onStomp;

// What the game may change after reset().
extern u8 burning;                      // the ground is hot
extern s32 groundY;                     // on the lower screen, in pixels
extern fx32 baseGravity;                // for setSpeed()
extern GXOamAttr* arrowPicture;

bool create(VersusJumper* jumpers, s32 playerCount);     // with two players each has two. Also makes them the Fly Guys' Stompers
void reset();                           // before each game
void startJumps();
void update();
void draw();
void leaveAll(const u8* winners);       // for each player whether it has won
bool areAllHidden();

void setSpeed(fx32 speed);              // 1 to 4
void showArrows();                      // above this console's: "touch him"
void hideArrows();

}
}
