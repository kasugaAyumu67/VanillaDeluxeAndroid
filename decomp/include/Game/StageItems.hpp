#pragma once

#include "Entity/Process.hpp"
#include "Game/Block.hpp"
#include "Game/StageController.hpp"
#include "Game/StageEntity.hpp"

enum {
    SFX_ITEM = 0x176,                   // comes out of something
    SFX_ITEM_MEGA = 0x175,
    SFX_BLOCK_PIECES = 0x177
};

// What comes out of blocks and enemies.
enum SpawnItem {
    ITEM_MUSHROOM_FLOWER,               // a flower for a player that is big already
    ITEM_STAR,
    ITEM_COIN,
    ITEM_POOF,                          // nothing but an effect
    ITEM_MULTI_COIN,                    // coins for as long as the time lasts
    ITEM_MEGA_MUSHROOM,
    ITEM_ONE_UP = 7,
    ITEM_MULTI_COIN_MUSHROOM,           // what comes after enough of the coins
    ITEM_FLOWER,
    ITEM_VINE,
    ITEM_BLUE_SHELL,
    ITEM_SPRINGBOARD = 13,
    ITEM_NONE = 15,
    ITEM_AREA_CONTROLLER,
    ITEM_EMPTY,
    ITEM_ENTRANCE_VINE,
    ITEM_UNK19,                         // coins too
    ITEM_UNK20,
    ITEM_UNK21,
    ITEM_UNK24 = 24,
    ITEM_MINI_MUSHROOM = 25,
    ITEM_FLYING_COINS,
    ITEM_CONDITIONAL_STAR,              // a coin for a player that isn't invincible already
    ITEM_THROWN_COIN = 29,
    ITEM_BOO,
    ITEM_BRICK_NONE                     // nothing; the brick breaks without an object that hits what is on it
};

enum ItemSetting {                      // of object 0x1F: the SpawnItem and bits
    ITEM_IN_FRONT = 0x1000,             // drawn over everything
    ITEM_PLAYER_SHIFT = 16,
    ITEM_DIRECTION_SHIFT = 31
};

namespace Stage {

// After a ground pound of Mega Mario: maybe something falls down. Not in Mario vs. Luigi.
void spawnMegaDrop();

// In Mario vs. Luigi. most: three, else one.
void dropBattleStars(Player& player, BOOL died, BOOL most);

// One of five effects, around an actor's position: 2 is for a coin that was taken, 4 for a block without anything in it.
void spawnActorEffect(const Actor& actor, fx32 x, fx32 y, u32 kind);
extern const u8 actorEffects[5];

extern GXOamAttr* anmTilesOamTable[];                   // pictures of the blocks and coins that are objects

}

namespace Block {

enum { TILE_MINI_HIT = 0x13, TILE_4_BROKEN = 0xF };     // numbers for changeTile()

// Like spawnDebris(), but only pieces that fly around.
void spawnPieces(fx32 x, fx32 y, u32 direction, u32 unk, u32 actorType, s32 playerID, u16 pieces);

// Where the item of a block goes: away from the player that hit it. always: also for a player that hits it with its head.
u32 getItemDirection(const Player& player, fx32 blockX, fx32 playerX, u32 direction, u8 actorType, bool always);

// Counts a hit: 0, or once the block's time is over 0x8000 and how often it was hit before.
s32 hitMultiCoin(fx32 x, fx32 y);

struct MultiCoinBlock {                 // one that was hit
    u32 timerGUID;                      // 0 when free
    fx32 x;
    fx32 y;
    u16 hits;
};
CHECK_SIZEOF(MultiCoinBlock, 0x10);
enum { MULTI_COIN_BLOCKS = 10, MULTI_COIN_ENOUGH = 10, MULTI_COIN_OVER = 0x8000 };
extern MultiCoinBlock multiCoinBlocks[MULTI_COIN_BLOCKS];

// By the lowest six bits of a block's tile type.
extern const u16 brickUsedTiles[16];
extern const s32 brickItems[16];                        // SpawnItem
extern const u16 questionUsedTiles[56];
extern const s32 questionItems[54];                     // SpawnItem
extern const u16 breakablePieces[8];                    // what spawnDebris() shows
extern const fx32 itemDirectionOffset[2];               // by a small player's direction

}

// Runs out some time after the first hit of a block with many coins: object 0x13.
class MultiCoinTimer : public StageController {
public:
    enum Setting { SETTING_LONG = 0xF };        // any of these bits

    u32 unk124;
    u16 timeLeft;

    MultiCoinTimer() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~MultiCoinTimer();

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(MultiCoinTimer, 0x12C);
