#pragma once

#include "Actors/ChainChompChain.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Chain Chomp: object 0x2D. ChainChompLog, the post it is tied to, makes it and lets it go.
class ChainChomp : public StageEntity {
public:
    typedef bool (ChainChomp::*StateFunction)();

    enum Animation {
        ANIMATION_STAND,
        ANIMATION_BITE
    };

    enum { MEMORY_GONE = 0x10 };            // in ObjectMemory, next to what the post keeps there

    ChainChompChain chain;
    StateFunction updateFunction;
    ModelAnm model;
    Vec3 spawnPosition;
    Vec3 homePosition;                      // the chain's end at the post
    fx32 groundPosition;
    fx32 colliderOffset;                    // how far in front of it its collider is
    u16 aimRotation;                        // where rotation.x goes
    u16 aimTarget;                          // the way it jumps at a player: 0 right, 0x4000 up, 0x8000 left
    s8 updateStep;
    u8 attackTimer;
    bool chainTightFlag;
    bool restLandedFlag;                    // it came down after an attack
    bool aimingFlag;                        // it attacks to this side whatever the player does
    u8 jumpsLeft;                           // before it attacks
    u8 bumpCooldown;                        // until it can bump a player in a shell again

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~ChainChomp();
    virtual bool updateMain();
    virtual void onEntityHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateState();
    bool switchState(StateFunction function);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool defeatedState();
    bool releasedState();
    bool restState();                       // back to its post
    bool attackState();
    bool aimState();
    bool walkState();

    bool destroyOutOfRange();               // with its chain
    bool checkOutOfRange(const Vec3& position, const FxRect& rect);
    void updateColliderRotation();
    u16 calculateAimTarget() const;         // aimTarget for the closest player, never downward
    bool updateTurnRotation();              // true when it looks in its direction
    void flagDefeated() const;              // it doesn't come back

    // For its post.
    void despawn();
    void release();

    static bool loadResources();
    static Object* construct();

    static const s16 rotationStepsY[2];             // by direction, as all pairs here
    static const fx32 defaultVerticalOffset;
    static const fx32 defaultColliderOffset;
    static const fx32 defaultGroundOffset;
    static const s16 rotationsY[2];
    static const fx16 playerBumpVelocities[2];
    static const fx32 defaultScale;
    static const fx32 defaultHomeOffsetY;
    static const fx32 releasedVelocitiesX[2];
    static const fx32 accelerationsX[2];
    static const fx32 targetVelocitiesX[2];
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void startDefeated();
    void setWalkTarget();
    void walkTowards(u8 direction);
    void walk();                            // to and fro around its post
    void land();
};
CHECK_SIZEOF(ChainChomp, 0x8A8);

inline bool isSet(const ChainChomp::StateFunction& function) { return *(const u32*)&function != 0; }
