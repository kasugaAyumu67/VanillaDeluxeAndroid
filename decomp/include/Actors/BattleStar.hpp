#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageProgress.hpp"
#include "Nitro/Gx.hpp"

// The stars two players fight for in Mario vs. Luigi. Object 0x21 makes one at a random point of the stage and the next
// one some time after that is gone. Object 0x22 is a star: placed by it, or dropped by a player that was hit.
class BattleStar : public StageEntity {
public:
    typedef bool (BattleStar::*StateFunction)();

    enum Setting {
        SETTING_TYPE = 0xF,                 // Type
        SETTING_DIED = 0xF0,                // its player died: it comes from below the screen
        SETTING_PLAYER_SHIFT = 8,           // who dropped it
        SETTING_DROPPED_SHIFT = 12,         // how many: the first one makes the others
        SETTING_DIRECTION_SHIFT = 31
    };

    enum Type {
        TYPE_SPAWNER,
        TYPE_PLACED,
        TYPE_DROPPED,
        TYPE_DROPPED_MORE                   // by the first one
    };

    enum GrowStep {
        GROW_PAST_SIZE,
        GROW_BACK,
        GROW_DONE
    };

    enum PulseStep {
        PULSE_SHRINKS,
        PULSE_SHRINKS_FAST,
        PULSE_GROWS_FAST,
        PULSE_GROWS
    };

    enum { STAR_COUNT = 1, PICTURE_COUNT = 1 };

    u8 unk3F4[0x80];                        // nothing uses it
    u32 starIDs[STAR_COUNT];                // of the spawner's stars
    const StateFunction* updateFunction;
    ProgressBarObject progressBar;
    CollisionMgr::PointSensor bottomSensor;
    CollisionMgr::PointSensor topSensor;
    CollisionMgr::PointSensor sideSensor;
    u32 type;                               // Type
    u32 usedPoints;                         // bits
    u32 starsLeft;                          // to be made by this one
    s32 playerID;
    u16 unk4D0;
    u16 pulseStep;                          // PulseStep
    u16 collides;                           // bool: it starts out going through everything
    u16 timer;                              // of the spawner until the next star, of a dropped one until it's gone
    u16 cooldown;                           // until it can be taken
    u16 pointIDs[STAR_COUNT];               // where the spawner's stars are
    u16 unk4DC;
    u16 pointCount;
    u16 flickerTimer;
    u16 hidden;                             // bool
    u16 taken;                              // bool: in this frame
    u16 died;                               // bool: from a player that died, as long as it rises
    u16 growStep;                           // GrowStep
    u16 inWallTimer;
    bool bounced;
    s8 updateStep;

    BattleStar() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~BattleStar();
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool isDropped() const { return type == TYPE_DROPPED || type == TYPE_DROPPED_MORE; }

    void dropMore();
    bool droppedState();
    bool placedState();
    bool spawnerState();
    void spawnStar(bool playSFX);
    bool sortPoints();                      // false without any
    void updatePulse();
    void collect(Player& player, s32 playerID);
    bool updateState();
    bool switchState(const StateFunction& function);

    static Object* constructStar();
    static Object* construct();

    static const StateFunction droppedFunction;
    static const StateFunction placedFunction;
    static const StateFunction spawnerFunction;
    static const fx32 diedVelocitiesX[2];
    static const fx32 moreVelocitiesX[2];
    static const fx32 droppedVelocitiesX[2];
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static const ActorProfile starProfile;
    static GXOamAttr* const pictures[PICTURE_COUNT];
};
CHECK_SIZEOF(BattleStar, 0x4F0);
