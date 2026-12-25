#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// Lakitu on his cloud: object 0x27. He follows a player and throws Spiny eggs. Once he is hit he falls off, and a player can
// ride the cloud for a while; a stomp bursts the cloud too.
class Lakitu : public StageEntity {
public:
    typedef bool (Lakitu::*StateFunction)();

    enum Setting {
        SETTING_EGGS_STAY = 1,              // Spiny::SETTING_STAYS_EGG for what he throws
        SETTING_SPAWNED = 0x10,             // by a LakituSpawner: he leaves when it says so
        SETTING_APPEARS = 0x100,            // small, in the middle of the screen, and grows
        SETTING_TARGET = 0x3000,            // Target
        SETTING_TARGET_SHIFT = 12
    };

    enum Target { TARGET_PLAYER_0, TARGET_PLAYER_1, TARGET_CLOSEST };

    enum Part {                             // bits
        PART_CLOUD = 1,
        PART_LAKITU = 2
    };

    ModelAnm cloudModel;
    ModelAnm lakituModel;
    AnimationCtrl blinkAnimation;
    StateFunction updateFunction;
    StateFunction prevUpdateFunction;
    AcConfig currentAcConfig;
    Vec3 handPosition;                      // where the egg is until he throws it
    u32 spinyGUID;                          // the egg in his hand
    u32 spawnerGUID;
    Vec3 lakituPosition;                    // once he has fallen off
    Vec3s lakituRotation;                   // never read
    fx32 lakituVelocity;
    fx32 destroyCooldown;                   // how long the cloud lasts without him
    u16 commonCooldown;                     // until the next egg; until the empty cloud turns to the front
    u16 cloudBlinkingTimer;
    u16 target;                             // Target
    u8 skippedParts;                        // those out of the screen in this frame
    s8 updateStep;
    u8 lostParts;                           // the cloud has burst, he has fallen off
    u8 hiddenParts;                         // they don't come back
    s8 mountedPlayerID;                     // who rides the cloud, or -1
    u8 spawnTurns;                          // how often he turned around while he grew

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Lakitu();
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onStomped();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool updateVisibility();                // true when all of it is far away
    Player* getTargetPlayerDistance(Target target, s32* distanceX, s32* distanceY);     // in pixels
    bool updateDestroyCooldown();           // true when the cloud's time is over
    void detachLakitu();
    void throwSpiny(StageEntity* spiny);
    void updateTargetVelocity(s8 playerID);

    void updateState();
    bool switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool riddenState();
    bool idleState();                       // an empty cloud
    bool throwState();
    bool mainState();
    bool spawnState();
    bool inactiveState();                   // he flies away to the right

    static bool loadResources();
    static Object* construct();

    static const s16 rotationsY[2];         // by direction
    static const fx32 velocitiesX[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig defaultAcConfig;
    static const AcConfig cloudAcConfig;
    static const FxRect cloudBox;
    static const FxRect lakituBox;
    static const ActorProfile profile;

private:
    void initializeCloud();                 // when he has fallen off
    void burst();
    void setSize(fx32 size);
    void updateColliderSize();
    bool isPartOutOfRange(const Vec3& place, const FxRect& box) const;
    void moveWithCamera(s8 playerID);
    void turnToPlayer(s32 distanceX, s32 distanceY);
    void updateModels();
    void renderPart(ModelAnm& model, const Vec3& place, bool skipped);
};
CHECK_SIZEOF(Lakitu, 0x5E4);

inline bool isSet(const Lakitu::StateFunction& function) { return *(const u32*)&function != 0; }
