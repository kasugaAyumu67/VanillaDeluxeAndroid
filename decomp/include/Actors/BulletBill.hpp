#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

class BanzaiBill;

// A Bullet Bill, object 0x1B, and the Banzai Bill, object 0xEE: a player stands on its back for a moment, so it has a
// platform there and a second collider.
class BulletBill : public StageEntity {
public:
    typedef bool (BulletBill::*StateFunction)();

    enum ObjectID {
        BULLET_BILL = 0x1B,
        BANZAI_BILL = 0xEE
    };

    enum DirectionType {                    // where it flies: the lowest 4 bits of its settings
        TO_PLAYER,
        FIXED,                              // the Direction is in the settings too
        ROTATED,                            // from here on it is turned
        ROTATED_RIGHT = ROTATED,
        ROTATED_LEFT,
        ROTATED_DOWN,
        ROTATED_UP,
        ROTATED_DOWN_LEFT,
        ROTATED_DOWN_RIGHT,
        ROTATED_UP_RIGHT,
        ROTATED_UP_LEFT,
        ROTATED_END
    };

    enum Setting {
        SETTING_DIRECTION_TYPE = 0xF,
        SETTING_DIRECTION_SHIFT = 4,
        SETTING_FOLLOWS_CAMERA_SHIFT = 28,  // any of 4 bits: it moves along with the camera
        SETTING_FOLLOWS_CAMERA = 0xF0000000,
        SETTING_PLAYS_SFX = 0x20000000      // when it follows the camera: a shot is heard too
    };

    enum { SFX_SHOT = 0x68 };

    enum { ROLL_COUNT = 16 };

    Model model;
    SegmentPlatform banzaiPlatform;
    ActiveCollider banzaiCollider;          // its nose
    FxRect hitboxRect;
    FxRect unk5B4;
    const StateFunction* updateFunction;
    u32 isBulletBill;
    u32 smokeEmitterID;
    u32 followsCamera;
    u16 smokeSpawnCooldown;
    u16 smokePriorityTimer;                 // until then its smoke is behind it
    u16 rollsBack;
    u16 stretchCooldown;                    // until it rolls, or a Banzai Bill comes out of its blaster
    u16 playerDamageCooldown;               // it has no platform until then
    u16 hasBanzaiPhysics;
    u16 unk5E0;
    u8 rollIndex;                           // in rollSequence
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BulletBill() {}
    virtual bool updateMain();
    virtual void onEntityHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onGroundPound();
    virtual void onStageBeaten(Player& player);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void doPlayerJump(Player& player, fx32 velocity);

    static BanzaiBill* spawnBanzaiBill(const Vec3& position, u32 settings);
    static BulletBill* spawnBulletBill(const Vec3& position, u32 settings, u32 max);     // NULL when max fly already

    void updateBulletRoll();
    void updateBanzaiStretch();
    void setupBanzaiPlatform();
    bool updateBanzaiPlatform();            // true when a player or something else has hit it from above

    void updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction sMain;
    // By direction.
    static const s16 rotationsY[2];
    static const fx32 targetVelocitiesX[2];
    static const fx32 velocitiesX[2];
    static const fx32 bulletSmokeOffsets[2];
    static const fx32 banzaiSmokeOffsets[2];
    static const fx32 banzaiPlatformPoints[2][4];           // x and y of its ends
    // It rolls to and fro, by each value of the sequence.
    static const s16 bulletRollSteps[2];
    static const s16 bulletRollTargets[2];
    static const u8 bulletRollSequence[ROLL_COUNT];
    // By direction type, from ROTATED on.
    static const s16 rotationsX[8];
    static const fx32 rotatedVelocitiesX[8];
    static const fx32 rotatedVelocitiesY[8];
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void rollOn();
    void turnBanzaiPhysicsOff();
    void resetBulletScale();
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }
};
CHECK_SIZEOF(BulletBill, 0x5E4);

class BanzaiBill : public BulletBill {
public:
    virtual ~BanzaiBill() {}

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(BanzaiBill, 0x5E4);
