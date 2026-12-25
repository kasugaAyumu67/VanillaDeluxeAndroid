#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// Shoots Bullet Bills, or Banzai Bills: objects 0xF8 and 0xF9. Mega Mario knocks the smaller one to pieces.
class BulletBillBlaster : public StageEntity {
public:
    typedef bool (BulletBillBlaster::*StateFunction)();

    enum ObjectID {
        BULLET_BILL_BLASTER = 0xF8,
        BANZAI_BILL_BLASTER = 0xF9
    };

    enum ShootDirection {
        SHOOTS_TO_PLAYER,
        SHOOTS_LEFT,
        SHOOTS_RIGHT
    };

    enum Setting {
        SETTING_UNK0 = 0xF,
        SETTING_HEIGHT_SHIFT = 4,           // blocks below the stand
        SETTING_DIRECTION_SHIFT = 8         // ShootDirection
    };

    enum ShotStep {                         // how the cannon swells after a shot
        SHOT_NONE,
        SHOT_SWELLS,
        SHOT_TREMBLES
    };

    enum { BODY_COUNT = 16, SHARD_VELOCITY_COUNT = 4 };

    // Of the small one. The Banzai Bill's has its own cannon, and its stand in bodyModel.
    Model cannonModel;
    Model standModel;
    Model bodyModel;
    ModelAnm banzaiCannonModel;
    ColliderInfo colliderInfo;
    Collider collider;
    Vec3 colliderScale;

    // Of the pieces, once it is broken.
    Vec3 cannonPosition;
    Vec3 standPosition;
    Vec3 bodyPositions[BODY_COUNT];
    Vec3 cannonVelocity;
    Vec3 standVelocity;
    Vec3 bodyVelocities[BODY_COUNT];
    Vec3s cannonRotation;
    Vec3s standRotation;
    Vec3s bodyRotations[BODY_COUNT];

    const StateFunction* updateFunction;
    Vec3 cannonScale;
    fx32 cannonScaleValue;                  // when it rests
    fx32 cannonScaleTarget;
    fx32 cannonScaleStep;
    fx32 shardAcceleration;                 // slows the pieces down sideways
    u32 unkA20;
    u32 shootsBulletBills;
    s32 shootCooldown;
    u32 height;                             // blocks below the stand
    u32 shootDirection;                     // ShootDirection
    u16 banzaiBillShot;
    u16 shardDestroyTimer;
    bool megaCollided;
    bool broken;
    u8 trembleCount;
    u8 shotStep;                            // ShotStep
    u8 cannonShrinks;
    u8 unkA3D;
    u8 megaCollisionDirection;
    s8 megaPlayerIDs[2];                    // who ran into it in this frame, by player; -1: not
    s8 updateStep;                          // -1: the state ends

    BulletBillBlaster();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BulletBillBlaster();
    virtual bool updateDefeated();          // the state it is broken in

    bool updateShoot();                     // true: it shot
    void updateBulletShotScale();

    void updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static void sideCollision(StageActor& self, StageActor& other);
    static void topCollision(StageActor& self, StageActor& other);

    static bool loadResources();
    static Object* construct();

    static const StateFunction sMain;
    static const StateFunction sDestroyed;
    // By shootsBulletBills.
    static const u32 resourceHeapSizes[2];
    static const fx32 verticalShootOffsets[2];
    static const fx32 shardAccelerationsX[2];               // by direction
    static const fx32 shardVelocitiesY[SHARD_VELOCITY_COUNT];
    static const fx32 shardVelocitiesX[SHARD_VELOCITY_COUNT][2];        // by direction
    static const ActorProfile profile;

private:
    void drawPiece(Model& model, const Vec3& position, const Vec3s& rotation, const Vec3& scale);
    void slowDown(fx32& velocityX);         // of a piece
    fx32 getRandomShardVelocityX() const;
    static fx32 getRandomShardVelocityY();
    void collideWithMega(StageActor& other);
    void setCannonScale(fx32 target);
};
CHECK_SIZEOF(BulletBillBlaster, 0xA44);

class BanzaiBillBlaster : public BulletBillBlaster {
public:
    virtual ~BanzaiBillBlaster();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BanzaiBillBlaster, 0xA44);
