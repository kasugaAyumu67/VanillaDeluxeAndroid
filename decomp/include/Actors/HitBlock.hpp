#pragma once

#include "Entity/Process.hpp"
#include "Game/Block.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Collider.hpp"

class Player;

// A block that somebody can hit: who touches it from which side, and what happens to those who stand on it. The callbacks
// are for the collider that a class derived from it has.
class HitBlockBase : public StageEntity {
public:
    enum Hit {
        HIT_NONE,
        HIT_FROM_BELOW,
        HIT_GROUND_POUND
    };

    enum Side {
        SIDE_NONE,
        SIDE_RIGHT,                         // the player is to the right of it
        SIDE_LEFT
    };

    Vec2 spriteScale;
    fx32 restY;                             // where it is when nobody hits it
    bool itemOnTop;                         // a fire flower or a blue shell that has come out of a block
    // By player: the player's number when it touches the block there, else -1.
    s8 playersOnTop[Game::PLAYER_MAX];
    s8 playersBelow[Game::PLAYER_MAX];
    s8 playersAtSide[Game::PLAYER_MAX];
    bool playersThrown[Game::PLAYER_MAX];   // off the block already
    s8 megaPlayers[Game::PLAYER_MAX];       // the same for mega players, with Block::HitDirection
    u8 megaDirections[Game::PLAYER_MAX];
    bool megaHit;                           // one of them touches it
    bool knocksOff;                         // it moves up: what stands on it flies off
    u8 hit;                                 // Hit
    u8 playerSides[Game::PLAYER_MAX];       // Side
    bool playersStanding[Game::PLAYER_MAX];
    bool pushedDown;                        // it was hit from above: nobody flies off
    u16 usedTile;                           // what it is afterwards, for changeTile()

    HitBlockBase() {}
    virtual ~HitBlockBase() {}

    void reset();
    // While it moves up. The first is for blocks that a player hit, the second only does something in Mario vs. Luigi.
    void throwPlayers();
    void bumpPlayers();

    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    // For blocks that don't move by themselves: these knock things off at once.
    static void bottomKnockCallback(StageActor& self, StageActor& other);
    static void topKnockCallback(StageActor& self, StageActor& other);

private:
    void throwPlayer(s32 playerID);
    void bumpPlayer(s32 playerID);
    void noteMegaPlayer(const Player& player, Block::HitDirection direction);
    void notePlayerOnTop(const Player& player);
    void noteItemOnTop(const StageEntity& entity);

protected:
    void scoreKnock(StageEntity& entity);   // the points for something that got knocked off, higher each time
};
CHECK_SIZEOF(HitBlockBase, 0x41C);

// A block that jumps because it was hit, and then shows its item: object 0xF0.
class HitBlock : public HitBlockBase {
public:
    typedef bool (HitBlock::*StateFunction)();
    struct State {
        StateFunction update;
    };

    enum Setting {                          // next to Item's: SETTING_ITEM, SETTING_HIT_DIRECTION_SHIFT
        SETTING_KIND_SHIFT = 5,             // Block::Kind
        SETTING_SWINGS_SHIFT = 8,
        SETTING_PLAYER_SHIFT = 16,
        SETTING_OTHER_LOOK = 0x800000,
        SETTING_ACTOR_TYPE_SHIFT = 24,      // ActorType of what hit it
        SETTING_SIDE_SHIFT = 31             // Direction
    };

    enum { KIND_OTHER_LOOK = 8 };           // a kind that only says how it is drawn
    enum { ANIMATED = 0 };                  // instead of a frame: that of the question blocks

    enum Leftover {                         // what is there afterwards; the first ones are a Block::Kind
        LEFT_USED_BLOCK = 0,
        LEFT_COINS = 6,                     // a brick that has more of them
        LEFT_COIN,                          // a brick that became one in between
        LEFTOVER_COUNT = 9
    };

    Collider collider;
    ColliderInfo colliderInfo;
    u32 unk4A4[4];
    Vec3 colliderScale;
    Vec3 startPosition;                     // the top left corner
    Vec2 pivot;                             // what it swings around
    State* state;
    u32 unk4E4;
    u32 multiCoinOver;                      // Block::MULTI_COIN_OVER
    s32 item;                               // SpawnItem
    s32 kind;                               // Block::Kind, or KIND_OTHER_LOOK
    u32 swings;                             // 1: it swings to the side
    u16 coinsLeft;                          // that still fly out
    u16 unk4FA;
    u16 unk4FC;
    u16 multiCoinUsedUp;
    u16 itemReleased;
    u16 angle;
    u16 swingAngle;                         // where it is around the pivot
    s16 swing;                              // how far it has swung
    bool blocked;                           // something is in the way of the item
    bool playerToLeft;
    u8 swingStep;
    u8 unk50B;
    u8 switchesAtHit;                       // StageLayout::switches when it was hit
    u8 unk50D;
    u8 playerID;                            // who hit it; 3 for nobody
    u8 hitDirection;                        // Block::HitDirection
    s8 stateStep;                           // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~HitBlock();

    bool updateState();
    bool switchState(State* newState);

    bool swingState();
    bool unk020CFDF0State();
    bool downState();
    bool upState();

    static Object* construct();
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);

    static State swinging;
    static State unk02129358;               // does nothing; never used
    static State movesDown;
    static State movesUp;

    // By direction, or by whether it was hit from above.
    static const fx32 springboardEffectOffsets[2];
    static const fx32 springboardOffsets[2];
    static const fx32 booEffectOffsets[2];
    static const fx32 booOffsets[2];
    static const fx32 swingCoinOffsets[2];
    static const fx32 swingItemOffsets[2];
    static const fx32 swingRadii[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const u16 leftoverTiles[LEFTOVER_COUNT];     // StageLayout::Replacement
    static const AcConfig acConfig;
    static const s32 frames[LEFTOVER_COUNT];            // by kind
    static const u8 fallsOut[32];                       // by item: it comes out below, when the block is hit from above
    static const ActorProfile profile;

private:
    void placeOnCircle();
    void finish();
    bool spawnItem();
    bool spawnMultiCoin(u16 hitterID);
    void spawnSwingCoin();
    void spawnSwingItem();
    void spawnBoo();
    void spawnSpringboard();
    void spawnFlyingCoin();
    void openEmpty();                                   // does nothing
    bool updatePlayers();
};
CHECK_SIZEOF(HitBlock, 0x514);
