#pragma once

#include "Graphics/Model.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"

class FrameHeap;

// Something thrown that isn't an actor: hammers, bones and such.
class Projectile {
public:
    typedef bool (Projectile::*StateFunction)();

    enum Type {                             // also its model's number
        BOOMERANG,
        HAMMER,
        SLEDGEHAMMER,
        MUMMIPOKEY_STONE,
        DRY_BOWSER_BONE,
        TYPE_COUNT
    };

    enum CollisionSide { TOUCHES_NOTHING, TOUCHES_GROUND, TOUCHES_CEILING, TOUCHES_WALL };
    enum BoneHit { BONE_HITS_NOTHING, BONE_HURTS, BONE_BOUNCES };

    enum { NO_MODEL = -1 };

    StateFunction renderFunction;
    StateFunction updateFunction;
    u32 unk14[6];
    Vec3 position;
    Vec3 velocity;
    Vec3 scale;
    Vec3s rotation;
    u32 unk68[2];
    fx32 targetVelocityY;
    fx32 accelY;
    u32 unk78;
    u32 userWords[8];                       // for each kind something else
    u16 userShorts[4];
    u16 userTimers[2];                      // count down
    bool active;
    s8 type;
    s8 modelID;
    u8 direction;
    s32 param;                              // hammer: its direction; Mummipokey's stone: its angle
    u8 playerID;
    s8 renderStep;
    s8 updateStep;
    u8 viewID;

    Projectile();
    virtual ~Projectile();
    bool spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation);
    bool spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale);
    void destroy();
    void render();
    void update();
    bool switchRender(StateFunction function);
    bool switchUpdate(StateFunction function);
    void updateVerticalVelocity();
    void applyVelocity();

    bool createBoomerang();
    bool renderBoomerang();
    bool updateBoomerang();
    bool updateBoomerangCollider();         // true when it is gone, caught by the one who threw it
    static void boomerangActiveCallback(ActiveCollider& self, ActiveCollider& other);

    bool createHammer();
    bool renderHammer();
    bool updateHammer();
    bool updateHammerCollider();            // it always flies on

    bool createSledgehammer();
    bool renderSledgehammer();
    bool updateSledgehammer();
    bool updateSledgehammerCollider();

    bool createMummipokeyStone();
    bool renderMummipokeyStone();
    bool updateMummipokeyStone();
    bool updateMummipokeyStoneCollider();   // true when it breaks
    CollisionSide updateMummipokeyStoneCollisionMgr();

    bool createDryBowserBone();
    bool renderDryBowserBone();
    bool updateDryBowserBone();
    BoneHit updateDryBowserBoneCollider();

    static StateFunction createTable[TYPE_COUNT];
    static ActiveCollider activeCollider;       // for whichever is updated now
    static CollisionMgr collisionManager;
    static PlatformMgr platformManager;

    // [2]: by direction, the thrower's or the one it moves in
    static const fx32 boomerangAccelerationsY[2];
    static const fx32 boomerangVelocitiesY[2];
    static const fx32 boomerangVelocitiesX[2];
    static const fx32 boomerangAccelerationsX[2];
    static const u32 boomerangDirections[2];
    static const FxRect boomerangActiveBox;
    static const AcConfig boomerangAcConfigs[4];        // by quarters of a turn
    static const s16 hammerRotationsY[2];
    static const fx32 hammerVelocitiesX[2];
    static const FxRect hammerActiveBox;
    static const AcConfig hammerAcConfig;
    static const fx32 sledgehammerVelocitiesX[2];
    static const FxRect sledgehammerActiveBox;
    static const AcConfig sledgehammerAcConfigs[2];     // lying, standing
    static const CollisionMgr::PointSensor mummipokeyStoneSideSensor;
    static const CollisionMgr::PointSensor mummipokeyStoneTopSensor;
    static const CollisionMgr::PointSensor mummipokeyStoneBottomSensor;
    static const FxRect mummipokeyStoneActiveBox;
    static const AcConfig mummipokeyStoneAcConfig;
    static const FxRect dryBowserBoneActiveBox;
    static const AcConfig dryBowserBoneAcConfig;
};
CHECK_SIZEOF(Projectile, 0xB4);

inline bool isSet(const Projectile::StateFunction& function) { return *(const u32*)&function != 0; }

// One for all projectiles of a kind.
class ProjectileModel {
public:
    ProjectileModel();
    virtual ~ProjectileModel();
    virtual bool create();                  // false when there is nothing to draw it with
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(ProjectileModel, 4);

class BoomerangModel : public ProjectileModel {
public:
    Model model;

    BoomerangModel();
    virtual ~BoomerangModel();
    virtual bool create();
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(BoomerangModel, 0x94);

class HammerModel : public ProjectileModel {
public:
    Model model;

    HammerModel();
    virtual ~HammerModel();
    virtual bool create();
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(HammerModel, 0x94);

class SledgehammerModel : public ProjectileModel {
public:
    Model model;

    SledgehammerModel();
    virtual ~SledgehammerModel();
    virtual bool create();
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(SledgehammerModel, 0x94);

class MummipokeyStoneModel : public ProjectileModel {
public:
    Model model;

    MummipokeyStoneModel();
    virtual ~MummipokeyStoneModel();
    virtual bool create();
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(MummipokeyStoneModel, 0x94);

class DryBowserBoneModel : public ProjectileModel {
public:
    Model model;

    DryBowserBoneModel();
    virtual ~DryBowserBoneModel();
    virtual bool create();
    virtual void render(Projectile& projectile);
};
CHECK_SIZEOF(DryBowserBoneModel, 0x94);

// All of them, in the stage's scene.
class ProjectileHandler {
public:
    enum { PROJECTILE_COUNT = 32, MODEL_COUNT = Projectile::TYPE_COUNT };

    Projectile projectiles[PROJECTILE_COUNT];
    ProjectileModel* models[MODEL_COUNT];   // NULL when its file isn't loaded: then there are none of the kind
    FrameHeap* modelHeap;

    ProjectileHandler();
    virtual ~ProjectileHandler();
    bool init();
    void destroy();
    bool spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation);
    bool spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale);
    void update();
    void render();
    void renderSingle(Projectile& projectile);
};
CHECK_SIZEOF(ProjectileHandler, 0x169C);

namespace Projectiles {

bool init();
void destroy();
bool spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation);
bool spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale);
void update();
void render();
void renderSingle(Projectile& projectile);

extern ProjectileHandler* projectileHandler;

}
