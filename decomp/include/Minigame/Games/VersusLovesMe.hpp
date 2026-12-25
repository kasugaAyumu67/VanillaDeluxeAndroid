#pragma once

#include "Minigame/FlowerYoshi.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/SpriteAnimation.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Object 364, ov129: Loves Me...? for several players. In turn they pick one to three petals of the same flower, which says
// "Loves me" and "Loves me not" by turns. Who picks the last petal gets a point if it says "Loves me!" and loses one if not.
// 3, 5 or 7 rounds. Yoshi on the upper screen picks his own flower.
class VersusLovesMe : public VersusGame3D {
public:
    typedef void (VersusLovesMe::*StateFunction)();

    enum { MIN_PETALS = 12, MAX_PETALS = 20, PETAL_COUNT = 21, MOST_PICKS = 3 };

    enum Face { LOVES, LOVES_A_LITTLE, WAITS, LOVES_NOT, HATES, FACE_COUNT };   // the middle of the flower

    enum Answer { NO_ANSWER = -1, LOVES_ME, LOVES_ME_NOT };

    struct Petal {
        u8 exists;                      // these four: true or false
        u8 picked;
        u8 held;
        u8 counted;                     // as a picked one
        s32 player;                     // -1, and nothing sets another
        Vec2 position;
        Vec2 velocity;
        Vec2 grip;                      // where it was touched; not used
        s16 angle;
    };
    CHECK_SIZEOF(Petal, 0x30);

    Petal petals[PETAL_COUNT];
    VersusScoreboard scoreboard;
    SpriteAnimation lovesMeAnimation;   // the petals blink after an answer
    SpriteAnimation lovesMeNotAnimation;
    FlowerYoshi yoshi;
    s32 unk23C8;
    StarterRoulette starterRoulette;
    Vec2 touch;                         // of the player whose turn it is
    Vec2 lastTouch;                     // a frame ago
    s32 heldPetal;                      // -1: none
    bool lovesMe;
    bool petalsGone;                    // all of them have been picked and have fallen off the screen
    bool canPass;                       // the button is lit
    bool showsResult;                   // who gets the point
    bool playing;                       // it is somebody's turn
    bool showsRound;
    s32 round;                          // from 0, for the text
    s32 faceTimer;                      // until it waits again
    s32 banner;                         // Banner::Kind of the answer, or -1
    s32 timer;
    s32 petalsLeft;
    s32 face;                           // Face
    s32 answer;                         // Answer
    s32 player;                         // whose turn it is; -1 before the first one
    s32 pickCount;                      // the player's petals
    s32 turnTimer;                      // until the next turn, after the third petal
    u16 backgroundAngle;                // it moves to and fro
    s16 roundCount;
    u8 unk2430;                         // 2 or 3 at the end of a round; nobody reads it
    s32 winners[Touch::CONSOLE_COUNT];  // 1: everybody but the one who loses a point, or only the one who gets one; nobody
    u8 unk2444[Touch::CONSOLE_COUNT];   // reads it
    StateFunction updateFunction;

    VersusLovesMe() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusLovesMe();
    virtual void restart(s32 step);

    // The states.
    void updateRoundStart();
    void updateStarterChoice();
    void startTurn();
    void updateTurn();
    void startResult();
    void updateResult();
    void startGameEnd();
    void updateGameEnd();               // nothing: the end sequence goes on

    bool hasMoreRounds() const;
    bool isPassTouched();
    bool isPetalTouched(s32 index);
    void holdPetal(s32 index);
    void countPetal();                  // the next answer
    void updatePetals();                // those that fall down
    void showAnswer(s32 kind);          // Banner::Kind in the place of the last one; -1: none

    static Object* create();

    static const u32 archives[];
    static GXOamAttr* facePictures[FACE_COUNT];
    static GXOamAttr* pickCountPictures[MOST_PICKS + 1];
    static GXOamAttr* passPictures[2];  // lit and gray
    static const SpriteAnimation::Data lovesMeData;
    static const SpriteAnimation::Data lovesMeNotData;
};
CHECK_SIZEOF(VersusLovesMe, 0x2450);

inline bool isSet(const VersusLovesMe::StateFunction& function) { return *(const u32*)&function != 0; }

extern GameProfile versusLovesMeProfile;

}
