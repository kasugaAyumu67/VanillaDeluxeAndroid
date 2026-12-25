#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/OAM.hpp"

// A Koopa Troopa, with or without wings: objects 0x5E and 0x5F.
class KoopaTroopa : public StageEntity {
public:
    typedef bool (KoopaTroopa::*StateFunction)();

    enum ObjectID {
        KOOPA_TROOPA = 0x5E,
        KOOPA_PARATROOPA = 0x5F
    };

    enum Type {
        GREEN,
        RED,                        // turns around at ledges
        BLUE,                       // gives its shell
        BLUE_2
    };

    enum Setting {
        SETTING_TYPE = 3,           // Type
        SETTING_IN_SHELL = 0x10,    // of a Koopa without wings: an empty shell
        SETTING_FLY_MODE_SHIFT = 4, // of one with wings: FlyMode
        SETTING_START_MIDDLE = 0x100,           // it starts in the middle of its way, standing still
        SETTING_START_DIRECTION_SHIFT = 12,     // 1 more than the direction; 0: to the player
        SETTING_DESPAWNS_SHIFT = 28             // the shell goes away after a while
    };

    enum FlyMode {
        FLY_JUMP,
        FLY_HORIZONTAL,
        FLY_VERTICAL
    };

    enum StateID {
        STATE_WALK,
        STATE_IN_SHELL,
        STATE_JUMP_FLY,
        STATE_HORIZONTAL_FLY,
        STATE_VERTICAL_FLY
    };

    enum Animation {
        ANIMATION_WALK,
        ANIMATION_SHELL,
        ANIMATION_TURN,
        ANIMATION_EXIT_SHELL,
        ANIMATION_FLY,
        ANIMATION_FLY_TURN,
        ANIMATION_DANCE
    };

    enum { DESPAWN_TIME = 1800, DESPAWN_BLINK_TIME = 120, SHELL_TIME = 511, SHELL_SHAKE_TIME = 96 };

    OAM::Anim spriteAnimation;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    AcConfig acConfig;
    CollisionMgr::PointSensor topSensor;
    CollisionMgr::PointSensor bottomSensor;
    CollisionMgr::LineSensorV sideSensor;
    u16 despawnTimer;
    u16 blinkTimer;
    u16 blinks;
    u16 carriedTimer;               // before timer goes on: who picks up a shell has more time
    u16 timer;                      // until it comes out of its shell; while it flies sideways: counts up
    u8 directionChangeCooldown;     // of one that flies to and fro
    u8 unk46B;
    u8 verticalDirection;           // 1: down
    bool onGround;
    bool shellDespawns;
    u8 flyFacing;                   // the direction it looks in while it flies sideways
    bool upsideDown;                // since a block below it was hit
    u8 stateID;                     // StateID
    u8 hurtFacing;                  // the direction it looks in while manualTimerA runs: to the player it hurt
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
#ifdef NSMB_PC
    bool drawModel(const Vec3& place, s16 angle, u8 facing);
#endif
    virtual void onCleanupResources();
    virtual ~KoopaTroopa();
    virtual bool updateMain();
    virtual bool updateCarried();
    virtual void updateAnimation();
    virtual void thrown();
    virtual void thrownStop();
    virtual void grabbed();
    virtual void released();
    virtual void shellKicked();
    virtual void shellStopped();
    virtual void onBlockHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual bool onDamageDealt(const Player& player);       // true when it turns to the player

    static bool loadResources();
    static Object* construct();

    // For Bowser Jr., who throws shells.
    void bowserJrThrow(u8 direction, u16 throwType);
    void enableACEntityDetection();

    bool checkDamaged(Player& player);                      // true when the player was hurt
    void startDespawnTimer();
    void updateDespawn();
    bool updateBeginShellExit();                            // true when it is time to come out
    void updateRotationAndState();

    bool switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool walkState();
    bool turnState();
    bool danceState();                                      // to the music
    bool inShellState();
    bool exitShellState();
    bool jumpFlyState();
    bool horizontalFlyState();
    bool verticalFlyState();
    bool flyTurnState();                                    // then goes on with what it did before

    bool isBlue() const { return (settings & SETTING_TYPE) >= BLUE; }
    bool turnsAtLedges() const { return settings & RED; }   // the bit

    static const u8 paletteOffsets[4];                      // by Type
    // By direction.
    static const fx16 flyVelocities[2];
    static const s16 shellExitRotationsX[2];                // it shakes between these
    static const fx16 velocitiesX[2];
    static const fx32 jumpFlyVelocitiesX[2];
    static const fx16 bowserJrThrowVelocitiesY[3];          // by throwType
    static const fx16 bowserJrThrowVelocitiesX[3][2];
    static const CollisionMgr::PointSensor defaultTopSensor;
    static const CollisionMgr::PointSensor defaultBottomSensor;
    static const CollisionMgr::LineSensorV defaultSideSensor;
    static const AcConfig defaultAcConfig;
    static GXOamAttr* const pictures[42];
    static const OAM::Anim::FrameEntry animations[7];       // by Animation
    static const ActorProfile profile;

private:
    void enableTileInteraction();                           // a rolling shell hits blocks and takes coins
    void disableTileInteraction();
    void layShell();                                        // the way it lies: on its back or its belly
    bool fliesToAndFro() const;
    bool hasWings() const;
    void setFlyingBox();
    void setWalkingBox();
    void updateSensors();
    void updateWalkMovement();
    void stand();
    void updateOnGround();
    void bounceInAir();
    void stompedBy(Player& player);
};
CHECK_SIZEOF(KoopaTroopa, 0x474);

inline bool isSet(const KoopaTroopa::StateFunction& function) { return *(const u32*)&function != 0; }

// Object 0x5F, which is made as a KoopaTroopa too.
class KoopaParatroopa : public KoopaTroopa {
public:
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(KoopaParatroopa, 0x474);
