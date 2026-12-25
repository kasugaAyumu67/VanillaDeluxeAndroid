#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/OAM.hpp"

// Object 0x53. The ones with wings and the little ones derive from it and run its code.
class Goomba : public StageEntity {
public:
    typedef bool (Goomba::*StateFunction)(void* arg);

    enum ObjectID {
        GOOMBA = 0x53,
        PARAGOOMBA = 0x54,
        MINI_GOOMBA = 0x55
    };

    enum Setting {                  // of a mini Goomba only: the first of the next two groups
        SETTING_DOWN = 1,           // half a tile further down
        SETTING_RIGHT = 0x10,

        SETTING_ORIGIN = 0xF,       // Origin
        SETTING_PIPE_SHIFT = 4      // PipeDirection
    };

    enum Origin {
        ORIGIN_STAGE,
        ORIGIN_MEGA_DROP,           // falls from above after a mega ground pound
        ORIGIN_PIPE
    };

    enum PipeDirection {            // the way it comes out
        PIPE_UP,
        PIPE_DOWN,
        PIPE_LEFT,
        PIPE_RIGHT
    };

    enum AnimationType {
        ANIMATION_WALK,
        ANIMATION_STOMPED,
        ANIMATION_TURN,
        ANIMATION_WINGS,            // on the ground
        ANIMATION_WINGS_JUMP,
        ANIMATION_WINGS_TURN
    };

    enum MegaDropStep {
        DROP_ABOVE_SCREEN,
        DROP_FIRST_LOOK,            // it may begin inside of something solid
        DROP_THROUGH,               // and goes on until it is out of it
        DROP_LANDING
    };

    enum { PICTURE_STUNNED = 13, WINGED_PICTURES = 14 };     // the ones with wings come after the others

    StateFunction updateFunction;
    FxRect hitboxRect;              // of a mini Goomba
    CollisionMgr::PointSensor droppedBottomSensor;
    u32 unk418;
    fx32 pipeTargetX;
    fx32 pipeTargetY;
    u32 unk424;
    u32 musicTriggered;             // it hops to the music
    s16 stompCooldown;              // how long a stomped one still lies there
    u16 unk42E[3];
    u16 wingedFlag;
    u16 unk436[3];
    u16 unk43C;                     // counts down
    u16 unk43E;
    u16 animationType;              // AnimationType
    u16 animationFrameID;
    u16 spriteFrameID;              // the picture
    u16 animationFrameTimer;
    u16 stunnedTrigger;             // nothing sets it: it stops and loses its wings
    u16 stunnedTimer;
    u16 stunnedCooldown;
    u16 paraTurnTimer;
    u16 paraJumpCounter;
    u16 miniGoombaFlag;
    u16 stationaryFlag;             // it stays where it is
    u16 pipeDirection;              // PipeDirection
    u8 megaDropStep;                // MegaDropStep
    u8 invisibleFlag;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
#ifdef NSMB_PC
    bool drawModel();
#endif
    virtual void onCleanupResources();
    virtual ~Goomba();
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onStomped();
    virtual void onMegaWalkShockwave();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void doPlayerJump(Player& player, fx32 velocity);

    static Object* construct();

    void updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool pipeExitState(void* arg);
    bool pipeFallState(void* arg);
    bool megaDroppedState(void* arg);
    bool walkState(void* arg);
    bool turnState(void* arg);
    bool paraWalkState(void* arg);
    bool paraTurnState(void* arg);
    bool stompedState(void* arg);

    bool updateSpriteAnimation();   // true when it is over
    void updateMegaDropped();
    bool updateMusicEvents(fx32 jumpVelocity);

    static const u16 stompedFrameIDs[2];
    static const u16 stompedFrameLengths[2];
    static const u16 turnWingsFrameIDs[3];
    static const u16 turnFrameIDs[3];
    static const u16 walkWingsFrameIDs[8];
    static const fx32 velocitiesX[2];               // by direction
    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const fx32 pipeVelocitiesX[4];           // these four by PipeDirection
    static const fx32 pipeVelocitiesY[4];
    static const fx32 pipeTargetsX[4];
    static const fx32 pipeTargetsY[4];
    static const AcConfig acConfig;
    static GXOamAttr* const pictures[];             // by spriteFrameID
    static const ActorProfile profile;

private:
    bool advanceFrame(u32 duration);                // true when the next one begins
    void startAnimation(AnimationType type);
};
CHECK_SIZEOF(Goomba, 0x45C);

inline bool isSet(const Goomba::StateFunction& function) { return *(const u32*)&function != 0; }

class Paragoomba : public Goomba {
public:
    virtual ~Paragoomba();

    static Object* construct();

    static const CollisionMgr::PointSensor topSensor;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Paragoomba, 0x45C);

class MiniGoomba : public Goomba {
public:
    virtual ~MiniGoomba();

    static Object* construct();

    static const fx32 velocitiesX[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const ActorProfile profile;
};
CHECK_SIZEOF(MiniGoomba, 0x45C);
