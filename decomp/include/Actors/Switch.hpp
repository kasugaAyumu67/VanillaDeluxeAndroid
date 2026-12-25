#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/Collider.hpp"
#include "Physics/CollisionMgr.hpp"

// A switch that players press with their feet, or with their heads when it hangs from a ceiling. The ? switch, object
// 0xF2, turns an event on; the others below turn StageLayout::switches on. Three of them come out of a brick.
class Switch : public StageEntity3DAnm {
public:
    enum ObjectID {
        QUESTION_SWITCH = 0xF2,
        BRICK_QUESTION_SWITCH = 0xF3,
        P_SWITCH = 0xF4,
        BRICK_P_SWITCH = 0xF5,
        EXCLAMATION_SWITCH = 0xF6,
        BRICK_EXCLAMATION_SWITCH = 0xF7
    };

    enum Setting {                          // four bits each
        SETTING_SIDE_SHIFT = 0,             // Side; of a brick: bothWays
        SETTING_HALF_TILE_SHIFT = 4,        // eight pixels to the right
        SETTING_COMES_BACK_SHIFT = 8,
        SETTING_TURNS_OFF_SHIFT = 12,       // the event, instead of on
        SETTING_LASTS_SHIFT = 20,           // it stays pressed, and what it does has no end
        SETTING_RETURN_TIME_SHIFT = 24,     // of ? switches: an index of returnTimes
        SETTING_OTHER_SWITCH_SHIFT = 24,    // of ! switches: SWITCH_4 instead of SWITCH_2
        SETTING_FALLS_SHIFT = 28            // when there is no ground below it
    };

    enum Kind {
        KIND_QUESTION,
        KIND_P,
        KIND_EXCLAMATION,
        KIND_BRICK_QUESTION,                // from here on in a brick
        KIND_BRICK_P,
        KIND_BRICK_EXCLAMATION
    };

    enum Look {
        LOOK_P,
        LOOK_EXCLAMATION,
        LOOK_QUESTION,
        LOOK_COUNT
    };

    enum Side {
        ON_FLOOR,
        ON_CEILING,
        SIDE_COUNT
    };

    enum Frame {
        FRAME_UP,
        FRAME_HALF,
        FRAME_DOWN,
        FRAME_COUNT
    };

    enum Hit {
        HIT_NONE,
        HIT_FROM_BELOW,
        HIT_FROM_ABOVE
    };

    typedef bool (Switch::*StateFunction)();

    ColliderInfo colliderInfo;
    FxRect box;                             // of the active collider
    Collider collider;
    Vec3 colliderScale;
    const StateFunction* updateFunction;
    BOOL ticks;                             // the event's time can be heard
    Vec2 startPosition;                     // for ObjectMemory
    fx32 unk578;
    BOOL fromBrick;
    s32 side;                               // Side
    u32 unk584;
    u32 comesBack;                          // when its time is over; else it is gone, also when the player returns
    s32 duration;                           // 10 frames; 0: for good
    u32 turnsOff;
    u32 lasts;
    u32 switches;                           // the bit of StageLayout::switches; 0 for an event
    u32 falls;
    u32 kind;                               // Kind
    u32 returnTime;                         // an index of returnTimes
    u16 unk5A8;
    u16 playersTouching[Game::PLAYER_MAX];  // while it comes up again
    u16 touched;                            // by one of them, in this frame
    u16 eventID;                            // from 0
    u16 pressed;                            // somebody stands on it or jumps against it
    u16 pressedFrames;
    u16 inBrick;                            // still
    u16 pressDelay;                         // frames until it can be pressed
    u16 frame;                              // Frame
    u16 frameTimer;
    u16 returnTimer;
    u16 look;                               // Look
    bool staysInBrick;                      // the hit only makes the brick jump
    s8 updateStep;                          // -1: the state ends
    Vec2 brickScale;
    u32 bothWays;                           // of a brick: it can come out below, too, and only a big hit gets it out
    fx32 restY;                             // of the brick
    // By player: the player's number when it touches the switch or the brick there, else -1.
    s8 playersOnTop[Game::PLAYER_MAX];
    s8 playersBelow[Game::PLAYER_MAX];
    u8 unk5DC;
    bool pushedDown;                        // the brick was hit from above
    u16 unk5DE;
    bool knocksOff;                         // the brick was hit from below: what stands on it flies off
    u8 hit;                                 // HitBlockBase::Hit; never read
    s8 playersAtSide[Game::PLAYER_MAX];
    u16 unk5E4;
    u8 spriteFlags;                         // OAM::Flags; never read
    u8 unk5E7;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~Switch() {}
    virtual bool updateMain();
    virtual void onBlockHit();

    bool beginInBrick();
    bool begin();                           // false when it was pressed for good
    void initBrickCollider();
    void initSwitchCollider();

    bool fallOutState();
    bool bumpDownState();
    bool bumpUpState();
    void endBump();
    void comeOut(fx32 smokeOffsetY);
    bool inBrickState();
    bool returnState();
    bool pressedState();
    bool hiddenState();
    bool vanishState();
    bool goDownState();
    bool waitState();

    void updateFall();
    void updatePressFromBelow();
    void updatePressFromAbove();
    void resetCollider();
    bool updateState();
    bool switchState(const StateFunction& function);
    void updateBrick();
    void throwPlayers();

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static void brickBottomCallback(StageActor& self, StageActor& other);
    static void brickTopCallback(StageActor& self, StageActor& other);
    static void brickSideCallback(StageActor& self, StageActor& other);
    static void pressCallback(StageActor& self, StageActor& other);
    static Object* construct();

    static const StateFunction hiddenFunction;
    static const StateFunction vanishFunction;
    static const StateFunction pressedFunction;
    static const StateFunction goDownFunction;
    static const StateFunction waitFunction;
    static const StateFunction returnFunction;
    static const StateFunction fallOutFunction;
    static const StateFunction bumpDownFunction;
    static const StateFunction bumpUpFunction;
    static const StateFunction inBrickFunction;

    static const ColliderCallback bottomCallbacks[SIDE_COUNT];      // by side, as the next one
    static const ColliderCallback topCallbacks[SIDE_COUNT];
    static const u16 brickPictures[4];      // of Stage::anmTilesOamTable, by AnimatedTiles::brickFrame
    static const CollisionMgr::PointSensor bottomSensor;
    static const u16 returnTimes[9];        // frames
    static const u16 pictureIndices[LOOK_COUNT][4];                 // of pictures, by look and frame
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static GXOamAttr* pictures[(LOOK_COUNT + 1) * FRAME_COUNT];     // the last three are BossSwitch's

private:
    void forgetPlayersOnTop();
    void forgetBrickHits();
    void stretchBrick(bool grows);
    void startReturn();
    void setEvent(bool on);                 // when it has one
    void fall();
    void scoreKnock(StageEntity& entity);
};
CHECK_SIZEOF(Switch, 0x5E8);

class BrickQuestionSwitch : public Switch {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class PSwitch : public Switch {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class BrickPSwitch : public Switch {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class ExclamationSwitch : public Switch {
public:
    static Object* construct();
    static const ActorProfile profile;
};

class BrickExclamationSwitch : public Switch {
public:
    static Object* construct();
    static const ActorProfile profile;
};
