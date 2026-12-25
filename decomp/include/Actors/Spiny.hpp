#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// A Spiny, or the egg that a Lakitu throws. Object 0x28.
class Spiny : public StageEntity {
public:
    typedef bool (Spiny::*StateFunction)();

    enum ObjectID {
        SPINY = 0x28,
        CEILING_SPINY = 0x7B
    };

    enum Form {
        FORM_WALKING,
        FORM_EGG,
        FORM_SHELL,
        FORM_SHELL_UPSIDE_DOWN,             // in the settings only
        FORM_CEILING                        // it walks along the ceiling
    };

    enum Setting {
        SETTING_FORM = 3,                   // Form
        SETTING_STAYS_EGG = 0x10,           // it doesn't open, but rolls on to the player
        SETTING_FAST = 0x100,
        SETTING_FAST_SHIFT = 8,
        SETTING_BOUNCY = 0x1000,            // as an egg
        SETTING_BOUNCY_SHIFT = 12,
        SETTING_UNK8000 = 0x8000
    };

    enum { SHELL_TIME = 511, SHELL_SHAKE_TIME = 96 };

    ModelAnm model;
    Model eggModel;
    Model shellModel;
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    AcConfig acConfig;
    u32 lakituGUID;                         // whose hand it is in
    u32 thunderLakituGUID;                  // or this one's
    CollisionMgr::PointSensor topSensor;
    CollisionMgr::PointSensor bottomSensor;
    CollisionMgr::PointSensor sideSensor;
    fx32 lastLiquidPosition;
    u16 carriedTimer;                       // before timer goes on: who picks it up has more time
    u16 unk61A;
    u32 timer;                              // until it comes out of its shell; or the angle left to turn
    u8 dives;                               // how often it goes below the surface before it floats
    bool eggRolls;
    bool staysOnCeiling;                    // it only turns around there
    u8 inLiquid;                            // LiquidType
    u8 wasInLiquid;
    u8 playerSide;                          // the Direction to the player when it landed
    bool upsideDown;
    bool held;                              // by a Lakitu
    u8 form;                                // Form
    s8 updateStep;                          // -1: the state ends
    bool notDrawn;
    bool onCeiling;                         // it has begun to walk there
    u8 danceTimer;                          // it stands for a moment after a hop to the music
    u8 unk62D[3];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Spiny() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual bool updateCarried();
    virtual bool updateDropped();
    virtual bool updateRolling();
    virtual void updateAnimation();
    virtual void thrown();
    virtual void thrownStop();
    virtual void grabbed();
    virtual void released();
    virtual void shellStarted(Player& player);
    virtual void shellKicked();
    virtual void shellStopped();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    static Spiny* spawn(const Vec3& position, u32 settings);
    bool hurtPlayer(Player& player);        // and goes towards it; false when the player isn't hurt
    void comeOut();                         // of its egg
    bool updateShellTimer();                // true when it is time to come out

    bool updateState();
    bool switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool openState();                       // the egg turns into a Spiny as it falls
    bool curlUpState();                     // in a liquid: into an egg
    bool turnState();
    bool ceilingState();
    bool inShellState();
    bool walkState();
    bool eggState();
    bool heldState();

    static bool loadResources();
    static Object* construct();

    // By direction.
    static const s16 shellExitRotationsX[2];                // it shakes between these
    static const s16 ceilingRotationsY[2];                  // the game has another one for turning
    static const fx16 rollVelocitiesX[2];
    static const fx16 eggVelocitiesX[2];
    static const s16 turnRotationSpeeds[2][2];              // by SETTING_FAST, then direction
    static const fx16 velocitiesX[2][2];
    static const fx32 eggBounceThresholds[2];               // by SETTING_BOUNCY
    static const fx32 eggBounces[2];
    static const CollisionMgr::PointSensor defaultTopSensor;
    static const CollisionMgr::PointSensor defaultBottomSensor;
    static const CollisionMgr::PointSensor defaultSideSensor;
    static const CollisionMgr::PointSensor eggTopSensor;
    static const CollisionMgr::PointSensor eggBottomSensor;
    static const CollisionMgr::PointSensor eggSideSensor;
    static const CollisionMgr::LineSensorH fallingBottomSensor;         // of one that comes down from the ceiling
    static const AcConfig defaultAcConfig;
    static const ActorProfile profile;

private:
    fx32 getWalkVelocity() const;
    void setScale(fx32 size);
    void setForm(Form newForm, fx32 size);
    void setDirection(u8 newDirection);     // and turns it there at once
    void setWalkingSensors();
    void setEggSensors();
    void initSensors();
    void linkCollider();
    void updateSensors();
    void setTileInteraction(u32 sideFlags, u32 bottomFlags);        // for the coins and blocks a shell hits
    void clearTileInteraction(u32 sideFlags, u32 bottomFlags);
    bool touchesLiquid() const;
    void floatOnLiquid(fx32 drag, fx32 fallSpeed);
    void reverse();
    void bounceOffWalls();
    void layShell();                        // on its back or its belly
    void walkToPlayer();
    bool isShakenOff() const;               // by a mega player's ground pound
    void releaseFromHands();
    void drawBody(const Vec3& place, const Vec3s& angle);
};
CHECK_SIZEOF(Spiny, 0x630);

inline bool isSet(const Spiny::StateFunction& function) { return *(const u32*)&function != 0; }

// The one that waits on the ceiling. Object 0x7B, which is made as a Spiny too.
class CeilingSpiny : public Spiny {
public:
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(CeilingSpiny, 0x630);
