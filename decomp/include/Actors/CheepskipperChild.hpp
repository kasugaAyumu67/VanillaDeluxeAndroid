#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

class Cheepskipper;

// A Cheep Cheep that swims at the surface and jumps out of the water: object 0x88. Three of them swim along with
// Cheepskipper; in levels one comes from the side when the player gets near and jumps twice.
class CheepskipperChild : public StageEntity {
public:
    typedef bool (CheepskipperChild::*StateFunction)(s32 arg);

    enum Setting {
        SETTING_NUMBER_MASK = 3,
        SETTING_HAS_BOSS_SHIFT = 4          // one bit
    };

    enum DefeatKind {                       // for defeatedState()
        DEFEAT_STOMPED,
        DEFEAT_HIT,
        DEFEAT_MEGA
    };

    struct JumpVelocity {
        u16 y;
        u16 x;
    };

    ModelAnm model;
    u32 bossGUID;                           // 0 in a level
    s32 number;                             // whose turn it is to jump goes by this
    u32 hasBoss;                            // bool
    fx32 viewLeft;                          // the picture's edges when it came; nothing reads them
    fx32 viewRight;
    fx32 swimVelocityX;                     // before the jump
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    u16 unk4BE;
    u16 bossStage;                          // how badly the boss is hurt, in thirds: they all get faster
    u16 jumpPhase;                          // not 0: it has jumped (frames since then) or splashed into the water, beaten
    u8 unk4C4;
    u8 unk4C5;
    u8 defeatKind;                          // DefeatKind

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~CheepskipperChild() {}
    virtual bool updateMain();
    virtual void onFireballHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool updateState(s32 arg);
    bool goneState(s32 arg);
    bool defeatedState(s32 arg);
    bool jumpState(s32 arg);
    bool diveState(s32 arg);                // to get up speed
    bool swimState(s32 arg);
    bool switchState(StateFunction function, s32 arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static bool loadResources();
    static Object* construct();

    static const s16 jumpRotationsY[2];             // these by direction
    static const fx32 swimVelocitiesX[2];           // in a level
    static const fx32 swimAccelerations[3];         // these by bossStage
    static const s32 turnSteps[3];
    static const CollisionMgr::PointSensor bottomSensor;
    static const fx32 diveAccelerations[3];
    static const JumpVelocity bossJumpVelocities[4];        // one of them
    static const JumpVelocity jumpVelocities[4];            // only the first one's y is used
    static const fx32 bossSwimVelocitiesX[3][2];    // by bossStage and direction
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    inline Cheepskipper* getBoss() const;
    inline fx32 getSurface() const;
    inline fx16 getSwimAngle() const;               // where its velocity goes, up and down
    inline void splash();
};
CHECK_SIZEOF(CheepskipperChild, 0x4C8);

inline bool isSet(const CheepskipperChild::StateFunction& function) { return *(const u32*)&function != 0; }
