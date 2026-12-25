// ov000
#include "Game/StageItems.hpp"
#include "Actors/HitBlock.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Physics/TileSensor.hpp"
#include "Player/Player.hpp"

const fx32 Block::itemDirectionOffset[2] = { FX32(2), FX32(-2) };
const u16 Block::breakablePieces[8] = { 6, 1, 2, 5, 5 };
const u16 Block::brickUsedTiles[16] = {
    0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48
};
const s32 Block::brickItems[16] = {
    ITEM_NONE, ITEM_MUSHROOM_FLOWER, ITEM_STAR, ITEM_ONE_UP, ITEM_COIN, ITEM_MULTI_COIN, ITEM_VINE, ITEM_BRICK_NONE,
    ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE
};
const s32 StageEntity::droppedItems[16] = {
    ITEM_COIN, ITEM_MUSHROOM_FLOWER, ITEM_STAR, ITEM_ONE_UP, ITEM_FLOWER, ITEM_MINI_MUSHROOM, ITEM_BLUE_SHELL,
    ITEM_MEGA_MUSHROOM, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE
};
const u16 Block::questionUsedTiles[56] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x09, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x19, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20,
    0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x29, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30,
    0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38
};
const s32 Block::questionItems[54] = {
    ITEM_MUSHROOM_FLOWER, ITEM_STAR, ITEM_CONDITIONAL_STAR, ITEM_ONE_UP, ITEM_SPRINGBOARD, ITEM_MINI_MUSHROOM,
    ITEM_FLYING_COINS, ITEM_COIN, ITEM_VINE, ITEM_UNK21, ITEM_UNK24, ITEM_EMPTY, ITEM_BOO, ITEM_MEGA_MUSHROOM, ITEM_NONE,
    ITEM_NONE,
    ITEM_MUSHROOM_FLOWER, ITEM_THROWN_COIN, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE,
    ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE,
    ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE,
    ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE,
    ITEM_MUSHROOM_FLOWER, ITEM_STAR, ITEM_ONE_UP, ITEM_COIN, ITEM_VINE, ITEM_UNK24
};

const u8 Stage::actorEffects[5] = { 10, 11, 12, 13, 14 };

Block::MultiCoinBlock Block::multiCoinBlocks[MULTI_COIN_BLOCKS];

static inline void changeTileAt(fx32 x, fx32 y, u32 id)
{
    Stage::stageLayout->changeTile((u32)x >> 12 & 0xFFFF, (u16)-(y >> 12), id);
}

void Stage::spawnMegaDrop()
{
    if (Game::isVS())
        return;
    u8 kind;
    if (stageBlocks.header->megaDropChance == MEGA_DROP_ONE_IN_THREE) {
        kind = Net::getRandomBelow(3);
        if (kind == 2)
            return;
    } else if (stageBlocks.header->megaDropChance == MEGA_DROP_ONE_IN_TWO) {
        kind = Net::getRandomBelow(2);
        if (kind == 1)
            return;
    } else {
        return;
    }
    Vec3 place = Game::getLocalPlayer()->position;
    Actor::spawnActor(0x3E, (kind & 3) << 24 | 0x10000000, &place, NULL, NULL, NULL);
}

void Stage::dropBattleStars(Player& player, BOOL died, BOOL most)
{
    if (!Game::isVS())
        return;
    u8 playerID = player.linkedPlayerID;
    s32 left = Game::getPlayerBattleStars(playerID);
    if (left == 0)
        return;
    s32 dropped = 1;
    if (most)
        dropped = left >= 3 ? 3 : left;
    Game::setPlayerBattleStars(playerID, left - dropped);

    Vec3 place;
    place.x = player.position.x & Game::wrapX;
    place.y = player.position.y;
    place.z = FX32(128);
    if (player.isMini() || player.currentPowerup == POWERUP_SMALL)
        place.y -= FX32(16);
    u32 settings = player.direction << 31 | 2 | (died ? 0x10 : 0) | playerID << 8 | dropped << 12;
    Actor::spawnActor(0x22, settings, &place, NULL, NULL, NULL);
}

void Stage::spawnActorEffect(const Actor& actor, fx32 x, fx32 y, u32 kind)
{
    Vec3 place(0, 0, 0);
    place.x = x + actor.position.x;
    place.y = y + actor.position.y;
    Effects::spawn(actorEffects[kind], place, -1);
}

void Block::dropDonut(fx32 x, fx32 y, s32 id)
{
    Vec3 place(x & Game::wrapX, y, 0);
    if (id == 0) {
        changeTileAt(place.x, place.y, 0);
        Actor::spawnActor(0x47, 0, &place, NULL, NULL, NULL);
        return;
    }
    if (id == 2)                        // the right half
        place.x -= FX32(16);
    changeTileAt(place.x, place.y, 0);
    changeTileAt(place.x + FX32(16), place.y, 0);
    Actor::spawnActor(0x48, 0, &place, NULL, NULL, NULL);
}

static inline void playItemSFX(const StageEntity& from, const Vec3& position, s32 item)
{
    if (item == ITEM_COIN)
        SND::playSFX(SFX_COIN, &from.position);
    else if (item == ITEM_MEGA_MUSHROOM)
        SND::playSFX(SFX_ITEM_MEGA, &position);
    else
        SND::playSFX(SFX_ITEM, &position);
}

Actor* StageEntity::dropItem(const Vec3& position, u32 index, s32 playerID, u32 settings, u8 direction)
{
    s32 item = droppedItems[index];
    settings |= item | direction << ITEM_DIRECTION_SHIFT | playerID << ITEM_PLAYER_SHIFT | ITEM_IN_FRONT;
    Actor* actor = Actor::spawnActor(0x1F, settings, &position, NULL, NULL, NULL);
    playItemSFX(*this, position, item);
    return actor;
}

Actor* StageEntity::dropItem(const Vec3& position, u32 index, s32 playerID, u32 settings, bool away, bool inFront)
{
    Vec3 player = Game::getPlayer(playerID)->position;
    u32 direction = away && player.x - position.x > 0 ? LEFT : RIGHT;
    s32 item = droppedItems[index];
    settings |= item | direction << ITEM_DIRECTION_SHIFT | playerID << ITEM_PLAYER_SHIFT;
    if (inFront)
        settings |= ITEM_IN_FRONT;
    Actor* actor = Actor::spawnActor(0x1F, settings, &position, NULL, NULL, NULL);
    playItemSFX(*this, position, item);
    return actor;
}

void Block::hitCoin(fx32 x, fx32 y, s32 playerID)
{
    y &= ~0xFFF;
    x = x & Game::wrapX & ~0xFFF;
    if (playerID == -1)
        playerID = 3;
    changeTileAt(x, y, 0);
    Vec3 place(x, y, 0);
    Actor::spawnActor(0x42, (playerID & 0xF) << 12 | 9, &place, NULL, NULL, NULL);
}

// The game also looks up the tile of the used block and hands it to changeTile(), which doesn't take it.
bool Block::destroy(fx32 x, fx32 y, s32 id, s32 kind, u8 direction, s32 playerID, u8 actorType)
{
    if (playerID == -1)
        playerID = 3;
    x &= Game::wrapX;
    u16 pieces = 0;
    bool leavesTile = false;
    if (kind == QUESTION) {
        pieces = 3;
    } else if (kind == BREAKABLE) {
        id &= 0x3F;
        pieces = breakablePieces[id];
        if (id == 4)
            leavesTile = true;
    }
    changeTileAt(x, y, leavesTile ? TILE_4_BROKEN : 0);
    if (direction != UPWARDS)
        spawnPieces(x, y, direction, 1, actorType, playerID, pieces);
    else
        spawnDebris(x, y, direction, 1, actorType, playerID, pieces);
    return true;
}

bool Block::hit(fx32 x, fx32 y, s32 id, s32 kind, u8 direction, u8 small, s32 playerID, u32 actorType)
{
    fx32 blockX = x & Game::wrapX;
    if (playerID == -1) {
        if (kind == BRICK || kind == BREAKABLE)
            destroy(blockX, y, id, kind, direction, playerID, actorType);
        return false;
    }
#ifdef NSMB_PC
    // A player who starts right below a block hits it before there is a player: the DS reads on from address 0.
    if (Game::getPlayer(playerID) == NULL)
        return false;
#endif
    Player& player = *Game::getPlayer(playerID);
    u32 itemDirection = getItemDirection(player, x + FX32(8), player.position.x, direction, actorType, false);
    u16 usedTile;
    s32 item;
    bool notUsedUp = false;
    u32 multiCoin = 0;
    u32 away = 0;
    if (kind == BRICK) {
        usedTile = brickUsedTiles[id & 0x3F];
        item = brickItems[id & 0x3F];
        if ((item == ITEM_NONE || item == ITEM_BRICK_NONE) && !small) {
            changeTileAt(blockX, y, 0);
            if (item == ITEM_NONE)
                spawnDebris(blockX, y, direction, 0, actorType, playerID, 0);
            else
                spawnPieces(blockX, y, direction, 0, actorType, playerID, 0);
            return false;
        }
        if (item == ITEM_MULTI_COIN) {
            s32 hits = hitMultiCoin(blockX, y);
            notUsedUp = true;
            if (hits != 0) {
                if ((u8)hits >= MULTI_COIN_ENOUGH) {
                    notUsedUp = false;
                    item = ITEM_MULTI_COIN_MUSHROOM;
                }
                multiCoin = MULTI_COIN_OVER;
            }
        }
    } else if (kind == BREAKABLE) {
        changeTileAt(blockX, y, 0);
        spawnDebris(blockX, y, direction, 1, actorType, playerID, 0);
        return false;
    } else {
        s32 content = id & 0x3F;
        item = questionItems[content];
        usedTile = questionUsedTiles[content];
        if (content == 0x10 || content == 0x11) {
            away = 0x100;
            itemDirection = getItemDirection(player, x + FX32(8), player.position.x, direction, actorType, true);
        } else if (item == ITEM_CONDITIONAL_STAR) {
            item = Game::playerStarmanTimer[player.linkedPlayerID] != 0 ? ITEM_STAR : ITEM_COIN;
        }
    }

    if (player.isMini() && !notUsedUp)
        changeTileAt(blockX, y, TILE_MINI_HIT);
    else
        changeTileAt(blockX, y, 0);
    Vec3 place(blockX, y, 0);
    u32 settings = (item & 0x1F) | (kind & 7) << 5 | away | multiCoin | playerID << 16 | direction << 18
        | (actorType & 3) << 24 | itemDirection << 31;
    if ((u32)id >= 0x30)
        settings |= 0x800000;
    HitBlock* block = static_cast<HitBlock*>(Actor::spawnActor(0xF0, settings, &place, NULL, NULL, NULL));
    if (block != NULL)
        block->usedTile = usedTile;
    return item != ITEM_POOF && item != ITEM_NONE;
}

u32 Block::getItemDirection(const Player& player, fx32 blockX, fx32 playerX, u32 direction, u8 actorType, bool always)
{
    if (Game::wrapType == Game::WRAP_STATIC) {
        playerX &= Game::wrapX;
        blockX &= Game::wrapX;
    }
    if (actorType == ACTOR_STAGE_ENTITY) {
        if (direction == LEFTWARDS)
            return StageActor::LEFT;
        return direction == DOWNWARDS && blockX < playerX ? StageActor::LEFT : StageActor::RIGHT;
    }
    if (!always)
        return StageActor::RIGHT;
    if (player.currentPowerup == POWERUP_SMALL && direction == UPWARDS)
        return blockX < playerX + itemDirectionOffset[player.direction] ? StageActor::LEFT : StageActor::RIGHT;
    return blockX < playerX ? StageActor::LEFT : StageActor::RIGHT;
}

s32 Block::hitMultiCoin(fx32 x, fx32 y)
{
    for (u8 i = 0; i < MULTI_COIN_BLOCKS; i++) {
        MultiCoinBlock& block = multiCoinBlocks[i];
        if (block.timerGUID == 0 || block.x != x || block.y != y)
            continue;
        MultiCoinTimer* timer = static_cast<MultiCoinTimer*>(ProcessManager::getObjectByID(block.timerGUID));
        s32 result = 0;
        if (timer == NULL) {
            result = MULTI_COIN_OVER;
        } else if (timer->timeLeft == 0) {
            result = (u8)block.hits | MULTI_COIN_OVER;
            timer->destroy();
        }
        if (result == MULTI_COIN_OVER)
            block.timerGUID = 0;
        block.hits++;
        return result;
    }
    for (u8 i = 0; i < MULTI_COIN_BLOCKS; i++) {
        MultiCoinBlock& block = multiCoinBlocks[i];
        if (block.timerGUID != 0)
            continue;
        Vec3 place(0, 0, 0);
        block.timerGUID = Actor::spawnActor(0x13, 0, &place, NULL, NULL, NULL)->guid;
        block.x = x;
        block.y = y;
        block.hits = 1;
        return 0;
    }
    return 0;
}

void Block::spawnPieces(fx32 x, fx32 y, u32 direction, u32 unk, u32 actorType, s32 playerID, u16 pieces)
{
    Vec3 place(x + FX32(8), y - FX32(16), 0);
    if (playerID >= 0)
        Game::addPlayerScore(playerID, 10);
    else
        playerID = 0;
    Effects::spawn(Effects::EFFECT_BLOCK_PIECES, place, 0, 0, playerID, direction | pieces << 8);
    SND::playSFX(SFX_BLOCK_PIECES, &place);
}

void Block::spawnDebris(fx32 x, fx32 y, s32 direction, s32 kind, u32 actorType, s8 playerID, u16 pieces)
{
    Vec3 place(x, y, 0);
    s32 hitter = playerID & 3;          // 3 is nobody
    u32 settings = (actorType & 3) << 24 | direction << 4 | kind << 8 | hitter << 16 | pieces << 20;
    Actor::spawnActor(0xF1, settings, &place, NULL, NULL, NULL);
    if (hitter != 3)
        Game::addPlayerScore(playerID, 10);
    SND::playSFX(SFX_BLOCK_PIECES, &place);
}
