#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Collider.hpp"

// A coin that isn't one of the stage's tiles. Object 0x42.
class Coin : public StageEntity {
public:
    typedef bool (Coin::*StateFunction)();

    enum CoinType {                         // the lowest four bits of its settings
        TYPE_NORMAL,
        TYPE_BUBBLE,
        TYPE_THREE_BUBBLES,                 // makes the other two
        TYPE_JUMPING,
        TYPE_FALLING,
        TYPE_JUMPING_UP,                    // not to the side
        TYPE_FLOATING,
        TYPE_BLOCK_FLOATING,                // from a block in water: waits until that is gone
        TYPE_CHEEP_CHEEP_TRAIL,
        TYPE_COLLECTED,                     // flies up and counts
        TYPE_BLOCK_JUMPING,
        TYPE_JUMPING_HIGH
    };

    enum Setting {
        SETTING_SPEED_SHIFT = 4,            // how fast one that falls can be; which way from a block in water
        SETTING_FENCE_LAYER_SHIFT = 8,      // TYPE_NORMAL
        SETTING_BUBBLE_SHIFT = 8,           // its number among the three
        SETTING_PLAYER_SHIFT = 12,          // TYPE_COLLECTED: whose it is
        SETTING_HALF_TILE_DOWN = 0xF00000,
        SETTING_HALF_TILE_RIGHT = 0xF000000,
        SETTING_DIRECTION_SHIFT = 28
    };

    enum { LIFE_TIME = 450, BLINK_LIFE_TIME = 120 };
    enum { BOUNCE_COUNT = 3 };

    u32 blockGUID;
    Vec3 bubbleSpawnPosition;               // for the other two
    Vec3 spawnPosition;
    Vec2 liquidScale;                       // it seems to be squeezed in water
    Vec2 bubbleScale;
    const StateFunction* updateFunction;
    Vec3 unk434;
    Collider collider;
    fx32 bubbleScaleSpeed;
    u32 speedMask;                          // a speed to the side by chance: these bits
    u32 speedExcess;                        // less this
    u32 speedLimit;                         // if it isn't below this
    u32 type;                               // CoinType
    u32 fenceLayer;                         // index of StageEntity::layerFlag
    u16 floatTimer;                         // until it can be taken
    u16 lifeTimer;
    u16 blinkTimer;
    u16 hidden;
    u16 bounces;
    u16 collectedTimer;
    u16 throughTimer;                       // it still goes through everything
    u16 isSolid;
    bool inBubble;
    u8 bubbleFrame;
    u8 bubblesLeft;                         // to be made
    u8 bubbleNumber;
    bool ignoresBlocks;
    u8 liquidScaleStep;
    u8 bubbleScaleStep;
    bool inLiquid;                          // it is drawn as if
    u8 frame;
    u8 frameTimer;
    u8 unk4E2;
    u8 collectingPlayerID;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~Coin() {}
    virtual bool updateMain();
    virtual void updateAnimation();
    virtual void onBlockHit();
    virtual void onStageBeaten(Player& player);

    void detach(s32 direction);             // from who carried it
    void setOwnerBlock(u32 guid);

    void updateState();
    bool switchState(const StateFunction* function);
    bool defaultState();
    bool jumpState();
    bool fallState();
    bool detachedState();
    bool floatState();
    bool bubbleState();
    bool blockFloatWaitState();
    bool blockFloatState();
    bool collectedState();
    bool blockJumpState();

    void prepareBubble();
    void updateBubbleScale();
    void updateLiquidScale();
    void updateFrames();
    void updateLifeTime();
    bool updateCollider();                  // true when somebody took it
    void renderBubble() const;
    bool bounce();
    void bounceOffWalls();
    void bounceOffCeiling();
    void startFalling();
    fx32 getRandomSpeed(u32 random) const;

    static void bottomCallback(StageActor& self, StageActor& other);
    static Object* construct();

    static const StateFunction defaultFunction;
    static const StateFunction jumpFunction;
    static const StateFunction fallFunction;
    static const StateFunction detachedFunction;
    static const StateFunction floatFunction;
    static const StateFunction bubbleFunction;
    static const StateFunction blockFloatWaitFunction;
    static const StateFunction blockFloatFunction;
    static const StateFunction collectedFunction;
    static const StateFunction blockJumpFunction;

    static const s16 bubbleAngles[3];               // by bubbleNumber
    static const fx32 bubbleSpawnOffsetsX[3];       // by bubblesLeft
    static const fx32 bubbleSpawnOffsetsY[3];
    static const fx32 detachedVelocitiesX[2];       // by direction
    static const fx32 blockJumpVelocitiesX[2];
    static const fx32 floatingVelocitiesX[2];
    static const u32 fallSpeedLimits[3];            // by the settings' speed
    static const u32 fallSpeedExcess[3];
    static const u32 fallSpeedMasks[3];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const fx32 bounceVelocitiesY[BOUNCE_COUNT + 1];      // by bounces
    static const fx32 blockFloatVelocitiesX[5];     // by the settings' way
    static const fx32 blockFloatVelocitiesY[5];
    static const fx32 slopeVelocitiesX[5];          // from the steepest slope on
    static const fx32 jumpVelocitiesY[8];           // one of them by chance
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Coin, 0x4E8);
