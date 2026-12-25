#pragma once

#include "Actors/Toadsworth.hpp"
#include "Entity/Process.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"

// A powerup and what else comes out of blocks and enemies: object 0x1F. Its settings are the SpawnItem and bits.
class Item : public StageEntity {
public:
    typedef bool (Item::*StateFunction)();

    enum ItemType {                 // what it looks like and does
        TYPE_MUSHROOM,
        TYPE_FLOWER,
        TYPE_STAR,
        TYPE_COIN,
        TYPE_MEGA_MUSHROOM,
        TYPE_ONE_UP = 6,
        TYPE_VINE,
        TYPE_BLUE_SHELL,
        TYPE_MINI_MUSHROOM = 13,
        TYPE_CARD_ONE_UP,           // cards of Toadsworth's games
        TYPE_CARD_THREE_UP,
        TYPE_CARD_DOUBLE,
        TYPE_CARD_BOWSER,
        TYPE_CARD_MUSHROOM,         // these are won at once
        TYPE_CARD_FLOWER,
        TYPE_CARD_BLUE_SHELL,
        TYPE_CARD_MINI_MUSHROOM,
        TYPE_CARD_MEGA_MUSHROOM
    };

    enum Setting {                  // next to ITEM_IN_FRONT and the shifts of ItemSetting
        SETTING_ITEM = 0x1F,        // SpawnItem
        SETTING_OUT_MODE_SHIFT = 5, // OutMode
        SETTING_DROP = 0x80,        // falls into the picture from above; a vine: stands still
        SETTING_FROM_ENEMY = 0x200,
        SETTING_FALL = 0x400,
        SETTING_FIXED_DROP = 0x800, // it falls where it is, not where the player is
        SETTING_HIT_DIRECTION_SHIFT = 18,   // Block::HitDirection
        SETTING_SPECIAL_DROP_SHIFT = 24,
        SETTING_BEHAVIOR_SHIFT = 28         // SpawnBehavior
    };

    enum OutMode {
        OUT_THEN_STOP = 3           // doesn't move to the side before it has touched the ground
    };

    enum SpawnBehavior {            // how it appears
        SPAWN_OUT_OF_BLOCK,         // slides out
        SPAWN_BOUNCE,
        SPAWN_WAITING,              // stays until it is triggered
        SPAWN_THROWN,               // nobody can take it before it falls
        SPAWN_BIG_BOUNCE,
        SPAWN_THROWN_UP,            // through everything for a moment
        SPAWN_THROWN_DOWN
    };

    enum { DROPPED_STILL = 1 };     // a specialDrop: straight up

    enum MovementState {            // of what isn't to move to the side at first
        MOVES,
        WAITS_FOR_GROUND,
        MOVES_AFTER_GROUND
    };

    enum DropState {
        DROP_ABOVE_SCREEN,
        DROP_FIRST_LOOK,            // it may begin inside of something solid
        DROP_THROUGH,               // and goes on until it is out of it
        DROP_LANDING
    };

    enum MegaPhase {
        MEGA_GROWING,
        MEGA_GROWN,
        MEGA_MOVING
    };

    enum VineStep {                 // of updateStep
        VINE_BEGINS,
        VINE_GROWS,
        VINE_STANDS,                // never grew
        VINE_COMPLETE
    };

    enum StoredPowerup {            // as Game::playerInventoryPowerup has it, in another order than PowerupState
        STORED_NONE,
        STORED_MUSHROOM,
        STORED_FLOWER,
        STORED_BLUE_SHELL,
        STORED_MINI_MUSHROOM,
        STORED_MEGA_MUSHROOM
    };

    enum { DESPAWN_TIME = 600, DESPAWN_BLINK_TIME = 120 };      // in Mario vs. Luigi

    enum Animation {                // of itemModel
        ANIM_GROW,
        ANIM_WALK
    };

    Toadsworth* toadsworth;         // of a card
    ModelAnm itemModel;             // of the mega mushroom
    Model blockModel;               // the block it comes out of, drawn in front of it
    CollisionMgr::PointSensor dropSensor;
    StateFunction updateFunction;
    Player* collidedPlayer;         // who touched it in this frame
    Vec3 blockScale;
    Vec2 blockPosition;             // of an entrance's vine: y is where it ends
    fx32 targetX;
    fx32 targetY;                   // where it comes out or goes; of a vine: where the next tile ends
    u32 unk56C;
    fx32 fixedDropX;                // from the left edge of the screen
    SpawnItem spawnItem;
    u32 playerID;                   // who it is for
    u32 spawnBehavior;              // SpawnBehavior
    u32 hitDirection;               // Block::HitDirection
    u32 fromEnemy;
    u32 falls;
    u32 hasFixedDrop;
    u32 inFront;
    u32 specialDrop;
    u16 flowerTimer;                // until the flower stretches again
    u16 flowerStep;
    s16 cardAngle;
    u16 phase;                      // MegaPhase; of what falls into the picture: whether it does already
    u16 type;                       // ItemType
    u16 timer;
    u16 outMode;                    // OutMode
    u16 dropTimer;                  // until it falls
    u16 shrinks;                    // while it waits for that it grows and shrinks
    u16 bigBounceTimer;             // it goes through everything
    u16 bigBounces;
    u16 linkTimer;                  // until it can be taken; when it falls: 0 before that
    u16 sparkleTimer;
    u16 despawnTimer;
    u16 blinkTimer;
    u16 blinks;
    bool isEntranceVine;
    u8 cardShrinks;
    u8 spawnedOneUps;               // of the card with three
    u8 isDoubled;                   // not 0: a card that has got its second one, or is it
    u8 cardLayer;                   // of OAM
    u8 cardID;                      // its place among Toadsworth's
    u8 cardStep;
    bool touchedBlock;              // that jumps because it was hit
    bool isComingOut;
    u8 dropState;                   // DropState
    u8 movementState;               // MovementState
    u8 wobbleStep;                  // of a mushroom
    u8 starPalette;
    u8 starTimer;
    u8 frame;                       // of a vine or coin
    u8 frameTimer;
    bool renderBlock;
    u8 spriteFlags;                 // OAM::Flags
    bool triggered;
    u8 blockPalette;
    s8 collidedPlayerID;            // -1: nobody
    s8 updateStep;
    u8 prizeID;                     // of a card that is won at once: from the mushroom's
    u8 unk5CF;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Item() {}
    virtual void onBlockHit();

    static Actor* spawnEntranceVine(const Vec3& position);
    static Actor* spawnOneUp(const Vec3& position, const Vec2& velocity);
    static bool loadResources();
    static Object* construct();
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);

    // Object 0x20 is a card or what one becomes.
    void createPrizeCard();
    void createCard();

    bool updateState();
    bool switchState(StateFunction function);

    bool comeOutUpState();
    bool comeOutDownState();
    bool thrownDownState();
    bool thrownUpState();
    bool fallState();
    bool fallFromAboveState();
    bool waitState();
    bool mushroomState();
    bool starState();
    bool megaMushroomState();
    bool lyingState();              // flowers and shells stay where they are
    bool vineState();
    bool coinState();
    bool cardRiseState();
    bool cardState();
    bool cardThreeUpState();
    bool cardHideState();
    bool prizeCardState();

    void startMoving();             // it is out
    void updateDrop();
    void becomeOneUp();
    void spawnCardOneUp();
    void spawnDoubledCard();
    void spawnVineSmoke(s32 hitDirection);
    void crush();
    bool checkConsume();            // true when a player took it
    void checkInWall();             // it is gone when it is
    void updateBigBounce();
    void updateFlowerScale();
    void updateSparkles();
    void bounceToMusic();
    void startDespawnTimer();
    void updateDespawnTimer();
    u8 getItemFlags() const;

    // For a player that can't use it now. stored: what is there already, the better one stays. Both are a StoredPowerup.
    void storePowerup(s32 playerID, u8 powerup, u8 stored);

    void startMovingState();
    bool updateThrown();
    void updateFrame(u8 time);

    // Parts of onCreate.
    void prepareBlockModel();
    void setScale(fx32 value);
    void initCollision(const CollisionMgr::Sensor& top);
    void createEntranceVine();
    bool createVine();
    bool createMegaMushroom();
    void createOther();

    static void spawnSmoke(const Vec3& position)
    {
        Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, position);
        Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, position);
        Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, position);
    }

    bool isMushroom() const { return type == TYPE_MUSHROOM || type == TYPE_ONE_UP || type == TYPE_MINI_MUSHROOM; }

    // By direction.
    static const fx32 velocitiesX[2];
    static const fx32 bounceVelocitiesX[2];
    static const fx32 mushroomVelocitiesX[2];
    static const fx32 cardVelocitiesX[3][2];        // one of three by chance
    static const fx32 vineTipOffsets[4];            // by hitDirection
    static const u8 starPalettes[2];
    static const u16 vineTiles[2];
    static const u8 prizePowerups[5];               // StoredPowerup, by prizeID
    static const u16 vineFrames[4];
    static const u16 coinFrames[4];
    static const u16 typeFrames[23];
    static const u16 blockPaletteOffsets[4];
    static const fx32 sparkleOffsetsX[15];
    static const fx32 sparkleOffsetsY[15];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor tallTopSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor megaTopSensor;
    static const CollisionMgr::LineSensorV sideSensor;
    static const CollisionMgr::LineSensorV megaSideSensor;
    static const AcConfig acConfig;
    static u16 blockPaletteBase;                    // where the graphics card has the block's palettes
    static const ActorProfile profile;

    // By frame, one of typeFrames or vineFrames.
    static GXOamAttr* const pictures[];
    static GXOamAttr* const cardPictures[4];
    static GXOamAttr* const prizePictures[];        // five, then those of the blocks in Toad Houses
};
CHECK_SIZEOF(Item, 0x5D0);

inline bool isSet(const Item::StateFunction& function) { return *(const u32*)&function != 0; }

enum { SFX_ITEM_STORED = 0x17D };

// A card of a Toad House, or what comes out of one.
class CardItem : public Item {
public:
    virtual ~CardItem() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(CardItem, 0x5D0);
