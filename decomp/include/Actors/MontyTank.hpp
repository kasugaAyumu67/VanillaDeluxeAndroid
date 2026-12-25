#pragma once

#include "Actors/BossCamera.hpp"
#include "Actors/BossFlash.hpp"
#include "Entity/Process.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Collider.hpp"
#include "Sound/SND.hpp"

class BobOmb;
class BulletBill;

// The boss of world 6's castle, object 0x2B: a Monty Mole in a tank. It drives, shoots Bullet Bills to both sides and
// throws Bob-ombs. Each time the mole has taken enough damage the tank gets one more body, up to three.
class MontyTank : public StageEntity {
public:
    typedef void (MontyTank::*StateFunction)();
    typedef void (MontyTank::*BodyFunction)(s32 body);

    enum { BODY_COUNT = 3 };                // each has its cannon

    enum {
        SFX_RUSH = 0x1BA,
        SFX_DRIVE = 0x1BE
    };

    enum BodyState {                        // the index in bodyFunctions
        BODY_IDLE,
        BODY_HIDDEN,                        // not there yet
        BODY_TURNS,
        BODY_SHOOTS,
        BODY_SPINS,
        BODY_SPUN,                          // waits for the new one
        BODY_APPEARS,
        BODY_BLOWN_OFF,
        BODY_STATE_COUNT
    };

    enum MoleAnimation {
        MOLE_APPEAR_START,
        MOLE_APPEAR_END,
        MOLE_HIDE_START,
        MOLE_HIDE_END,
        MOLE_WAIT,
        MOLE_SEARCH,
        MOLE_THROW,
        MOLE_DAMAGE,
        MOLE_DEAD
    };

    enum GonePart {                         // out of the picture after the explosion
        GONE_BODY = 1,                      // and the next two bits
        GONE_MOLE = 8,
        GONE_WHEELS = 0x10,
        GONE_ALL = 0x1F
    };

    BossCamera camera;
    Model wheels;
    ModelAnm bodies[BODY_COUNT];
    ModelAnm mole;
    StateFunction tankFunction;
    StateFunction moleFunction;
    StateFunction lastMoleFunction;
    StateFunction lastTankFunction;
    Collider wheelCollider;
    ColliderInfo wheelInfo;
    u32 bobOmbGUID;                         // the one the mole holds
    Vec2 wheelSize;                         // half of it, as the bodies' and cannons'
    Vec3 wheelPosition;                     // from its own position, until it explodes
    Vec3 molePosition;                      // in the stage
    Vec3 moleVelocity;
    Vec3 moleVelocityLimit;
    Vec3 moleHeadPosition;
    Vec3s moleRotation;
    Vec3 wheelVelocity;                     // after the explosion
    fx32 moleGravity;
    fx32 groundY;
    fx32 damage;                            // the whole part: how many bodies it should have besides the first
    s32 playerDistance;                     // in pixels
    u32 dustRightEmitterIDs[4];             // when it drives to the right
    u32 dustLeftEmitterIDs[4];
    u32 burnEmitterIDs[2];
    u16 bobAngle;                           // of the wheels, up and down
    u16 rushTimer;                          // while all bodies spin
    s16 moleSpin;
    u16 throwTimer;
    u8 attackTimer;
    bool playerIsFar;
    u8 shootsNext;                          // with more than one body: they shoot and turn by turns
    bool drivingHeard;
    u8 introTimer;                          // the player can't do anything until then
    u8 introStep;                           // it has run into the player
    u8 waitTimer;
    u8 unk8AF;
    s8 tankStep;                            // -1: the state ends
    s8 moleStep;
    u8 topBody;                             // the index of the highest one
    bool addsBody;
    bool playerOnTop;                       // in this frame
    u8 bodiesToAdd;
    u8 playerOnTopTimer;
    bool shakesPlayerOff;                   // by spinning
    u8 pauseTimer;
    bool bodyAppears;                       // or there is no other to wait for
    u8 idleBodies;                          // bits
    u8 moleDirection;
    u8 moleTurnTimer;
    u8 hitFlashTimer;
    bool beaten;
    bool burnsStill;                        // it hasn't exploded yet
    u8 shotCooldown;                        // of all bodies while they spin
    bool beatenByMega;
    u8 endTimer;
    u8 flashStep;                           // BossFlash::Step, or 4 when that is over
    u8 flashDelay;
    u8 flashTimer;
    bool burning;
    u8 flashCount;
    u8 fogDensity;
    u32 fogTable[BossFlash::TABLE_WORDS];
    // These are for each cannon. Right: while it looks there.
    u32 smokeRightEmitterIDs[BODY_COUNT];
    u32 smokeRightEmitterIDs2[BODY_COUNT];
    u32 afterSmokeRightEmitterIDs[BODY_COUNT];
    u32 smokeLeftEmitterIDs[BODY_COUNT];
    u32 smokeLeftEmitterIDs2[BODY_COUNT];
    u32 afterSmokeLeftEmitterIDs[BODY_COUNT];
    u8 smokeTimers[BODY_COUNT];
    u8 afterSmokeTimers[BODY_COUNT];
    u8 spinShotTimers[BODY_COUNT];
    s8 bodyStates[BODY_COUNT];              // BodyState
    s8 bodySteps[BODY_COUNT];               // -1: the state ends
    s16 bodySpins[BODY_COUNT];
    u8 unk94A[BODY_COUNT];
    u8 shootDelays[BODY_COUNT];
    u8 bodyDirections[BODY_COUNT];
    Vec2 bodySizes[BODY_COUNT];
    Vec2 cannonSizes[BODY_COUNT];
    Collider bodyColliders[BODY_COUNT];
    Collider cannonColliders[BODY_COUNT];
    ColliderInfo bodyInfos[BODY_COUNT];
    ColliderInfo cannonInfos[BODY_COUNT];
    VecFx32 wheelOffsets[BODY_COUNT];       // there are as many wheels
    Vec3s wheelRotations[BODY_COUNT];
    Vec3 cannonPositions[BODY_COUNT];       // both from its own position, until it explodes
    Vec3 bodyPositions[BODY_COUNT];
    Vec3s bodyRotations[BODY_COUNT];
    Vec3 bodyVelocities[BODY_COUNT];        // after the explosion

    MontyTank();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~MontyTank();
    virtual bool updateMain();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void onMegaWalkShockwave();
    virtual void onMegaGroundPoundShockwave();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void doPlayerJump(Player& player, fx32 velocity);

    void startFlash();
    void takeDamage(fx32 amount);
    void defeatByMega();

    static void topCannonSideCallback(StageActor& self, StageActor& other);
    static void middleCannonSideCallback(StageActor& self, StageActor& other);
    static void bottomCannonSideCallback(StageActor& self, StageActor& other);
    static void topBodySideCallback(StageActor& self, StageActor& other);
    static void middleBodySideCallback(StageActor& self, StageActor& other);
    static void bottomBodySideCallback(StageActor& self, StageActor& other);
    static void wheelSideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);

    static void wheelsCallback(NNSG3dRS* rs);
    static void setWheelRotation(NNSG3dJntAnmResult* joint, const Vec3s& rotation);
    static void setWheelPosition(NNSG3dJntAnmResult* joint, const VecFx32& position);
    void updateMoleHeadPosition();
    void updateCannonPosition(s32 body);

    void updateMole();
    void switchMoleState(StateFunction function);
    void moleBeatenState();
    void moleHiddenState();                 // down after damage
    void moleDuckState();
    void moleBlownOffState();
    void moleHurtState();
    void moleHurtMoreState();               // the tank grows
    void moleHideEndState();
    void moleHideState();
    void moleThrowState();
    void moleWaitState();
    void moleLandState();
    void moleJumpOutState();
    void moleAppearState();
    void moleSearchState();
    void throwBobOmb(BobOmb* bobOmb);
    void updateMoleGravity();

    void updateBodies();
    void switchBodyState(s32 body, s32 state);
    void bodyBlownOffState(s32 body);
    void bodyAppearState(s32 body);
    void bodySpunState(s32 body);
    void bodySpinState(s32 body);
    void bodyShootState(s32 body);
    void bodyTurnState(s32 body);
    void bodyHiddenState(s32 body);
    void bodyIdleState(s32 body);
    void updateAfterSmoke(s32 body);
    void updateSmoke(s32 body);
    void createMuzzleParticles(s32 body);

    void updateWheels();
    void updateTank();
    void switchTankState(StateFunction function);
    void explodeState();
    void beatenState();
    void slowDownState();                   // after a rush
    void rushState();
    void stopState();                       // before it
    void driveState();
    void introState();
    void waitForEventState();

    static bool loadResources();
    static Object* construct();

    static BodyFunction bodyFunctions[BODY_STATE_COUNT];
    // By how many bodies there are besides the first.
    static const u8 allIdle[BODY_COUNT];
    static const fx32 moleHeights[BODY_COUNT];              // above the lowest body's middle
    static const fx32 moleJumpVelocities[BODY_COUNT];
    // By direction.
    static const s16 moleHiddenRotations[2];
    static const s16 bodyAngles[2];
    static const s16 spinSpeedLimits[2];
    static const fx32 pushVelocities[2];                    // of the player
    static const fx32 blownOffVelocitiesX[2];               // of the mole
    static const fx32 throwExtraVelocities[2];
    static const fx32 cameraOffsets[2];
    static const fx32 rushVelocities[2];
    static const fx32 bulletVelocities[2];
    static const u16 fuseTimes[4];
    // By body.
    static const s32 quakeAnimations[BODY_COUNT];
    static const s32 appearAnimations[BODY_COUNT];
    static const s32 fireAnimations[BODY_COUNT];
    static const s32 muzzleDistances[BODY_COUNT];           // in pixels
    static const s16 spinAccelerations[BODY_COUNT][2];      // and direction
    static const s16 spinStartSpeeds[BODY_COUNT][2];
    static const fx32 blownOffBodyVelocitiesX[BODY_COUNT];
    static const fx32 blownOffBodyVelocitiesY[BODY_COUNT];
    static const fx32 megaBodyVelocitiesX[BODY_COUNT];
    static const fx32 megaBodyVelocitiesY[BODY_COUNT];
    static const s32 blownOffSpinsX[BODY_COUNT];
    static const s32 blownOffSpinsZ[BODY_COUNT];
    static const fx32 cannonOffsets[BODY_COUNT];
    static const fx32 bodyHeights[BODY_COUNT];
    static const VecFx32 moleHeadOffset;                    // from its node
    static const fx32 newBodySizes[BODY_COUNT - 1][2];      // x and y, without the first
    static const fx32 newCannonSizes[BODY_COUNT - 1][2];
    static const CollisionMgr::LineSensorH bottomSensor;
    static const s32 hitPoints[4];
    static const s16 turnSpeeds[5][2];                      // by the body's index plus that of the highest one
    static const AcConfig acConfig;
    static const VecFx32 wheelStartOffsets[BODY_COUNT];
    static const ColliderCallback bodySideCallbacks[BODY_COUNT];
    static const ColliderCallback cannonSideCallbacks[BODY_COUNT];
    static const ActorProfile profile;

private:
    u8& goneParts() { return *(u8*)&permanentDestroy; }     // GonePart: this boss uses the flag for its bits
    bool isInTankState(StateFunction function) const { return tankFunction == function; }
    void scoreDamage(fx32 oldDamage, s32 playerID);
    void takeHit(fx32 amount, s32 playerID);
    void bounceOff(Player& player);
    void stopDriveSFX()
    {
        SND::stopSFX(SFX_RUSH);
        SND::stopSFX(SFX_DRIVE);
    }
    inline void setBox(ColliderInfo& info, fx32 x, fx32 y, const Vec2& size);
    void drawPart(Model& model, const Vec3& place, const Vec3s& angles, const Vec3& size, bool white);
    void drawExploded();
    void drawBody(s32 body);
    void startBody(s32 body, s32 state);
    fx32 getLowestY() const;                // far enough below the picture
    void updateColliders();
    void move();
    bool areAllIdle() const { return idleBodies == allIdle[topBody]; }
    void checkPlayerDistance();
    void shootAll();
    void turnSome();
    void fadeToWhite();
    void playMoleAnimation(u32 animation, fx32 speed);
    void placeMole(fx32 height);            // at once; from the lowest body's middle
    void moveMole();                        // up and down on its own
    bool landMole(fx32 height);             // true when it is there
    void turnMole(const s16* angles);
    void flyMole();
    void playBodyAnimation(s32 body, u32 animation);
    Vec3 getMuzzlePosition(s32 body) const;
    Vec3 getShotPosition(s32 body, u8 side) const;
    void shootSpinning(s32 body, u8 side, fx32 speed);
    bool isAt(s32 body, s16 angle) const;   // about
    void stopSpin(s32 body);
    void setWhiteFog() { BossFlash::setDensity(fogTable, fogDensity); }
};
CHECK_SIZEOF(MontyTank, 0xDC8);

// The box around a point; size is half of its width and height.
inline void MontyTank::setBox(ColliderInfo& info, fx32 x, fx32 y, const Vec2& size)
{
    info.left = x - size.x;
    info.top = y + size.y;
    info.right = x + size.x;
    info.bottom = y - size.y;
}

inline fx32 MontyTank::getLowestY() const
{
    return FX32(-64) - (Stage::cameraY[0] + Stage::cameraHeight[0]);
}

inline bool isSet(const MontyTank::StateFunction& function) { return *(const u32*)&function != 0; }
