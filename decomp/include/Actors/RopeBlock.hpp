#pragma once

#include "Actors/HitBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/JumpingBlock.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity3D.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"

// What the "?" blocks at the end of a rope have in common, SwingingBlock and HangingBlock. They stay where they are when
// somebody hits them; the rope moves instead.

#define ROPE_BLOCK_ITEM_SPEED FX32(0.3125)
#define ROPE_BLOCK_SIZE FX32(16)

enum {
    ROPE_BLOCK_FILE = 0x529,
    ROPE_BLOCK_USED_FILE = 0x528,
    ROPE_BLOCK_USED_FILE_VS = 0xC50B            // instead of it in Mario vs. Luigi
};

enum {
    ROPE_BLOCK_ONLY_ONCE = 3,                   // an index of StageEntity::droppedItems
    ROPE_BLOCK_SPAWN_FLAG_USED = 2,             // in the flags of its place in the stage
    ROPE_BLOCK_MEGA_SCORE = 10,
    OBJECT_SWINGING_BLOCK = 0xFA
};

inline void prepareRopeBlockModel(Model& model)
{
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
}

inline bool createRopeBlockModels(StageEntity3D& block, Model& usedModel)
{
    if (!block.model.create(FS::Cache::getFile(ROPE_BLOCK_FILE), 0, 0))
        return false;
    return usedModel.create(FS::Cache::getFile(ROPE_BLOCK_USED_FILE_VS << 16 | ROPE_BLOCK_USED_FILE), 0, 0);
}

inline bool loadRopeBlockFiles()
{
    FS::Cache::loadFile(ROPE_BLOCK_FILE, false);
    FS::Cache::loadFile(ROPE_BLOCK_USED_FILE_VS << 16 | ROPE_BLOCK_USED_FILE, false);
    return true;
}

inline void drawRopeBlock(StageEntity3D& block, Model& usedModel, bool used)
{
    Vec3 place = block.position;
    Vec3s angles = block.rotation;
    if (!used) {
        place.y += FX32(8) - FX_Cos(angles.x) * 8;
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        block.model.drawAt(Game::modelMatrix, &block.scale);
    } else {
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        usedModel.drawAt(Game::modelMatrix, &block.scale);
    }
}

template <class RopeBlock> inline void initRopeBlockCollider(RopeBlock& block, const ColliderInfo& info)
{
    block.colliderScale.x = block.scale.x;
    block.colliderScale.y = block.scale.y;
    block.colliderScale.z = block.scale.z;
    block.collider.init(&block, info, 0, 0, &block.colliderScale);
    block.collider.tileType = TILE_BREAKABLE;
    block.collider.optionFlag = Collider::NO_BREAK_PARTICLES;
    block.collider.link();
}

// The direction of the last mega player that touches it; its number goes into playerID.
template <class RopeBlock> inline u8 noteMegaHit(RopeBlock& block)
{
    u8 direction;                               // the game doesn't set it: there is always one after megaHit
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (block.megaPlayers[i] != -1) {
            block.playerID = block.megaPlayers[i];
            direction = block.megaDirections[i];
        }
    }
    return direction;
}

inline void breakRopeBlock(const StageActor& block, u8 direction, s8 playerID, u16 pieces)
{
    Block::spawnDebris(block.position.x, block.position.y, direction, Block::QUESTION, ACTOR_PLAYER, playerID, pieces);
    Game::addMegaDestructionScore(playerID, ROPE_BLOCK_MEGA_SCORE);
}

// Its item comes out, waiting until updateRopeBlockItem() lets it go.
template <class RopeBlock> inline void dropRopeBlockItem(RopeBlock& block)
{
    Vec3 place(block.position.x, block.position.y, 0);
    u32 direction = block.hit == HitBlockBase::HIT_FROM_BELOW ? Block::UPWARDS : Block::DOWNWARDS;
    u32 behavior = block.itemIndex != 0 ? Item::SPAWN_WAITING << Item::SETTING_BEHAVIOR_SHIFT : 0;
    block.itemGUID = block.dropItem(place, block.itemIndex, block.playerID,
                                    behavior | direction << Item::SETTING_HIT_DIRECTION_SHIFT, false, false)->guid;
}

template <class RopeBlock> inline void clearRopeBlockTile(const RopeBlock& block)
{
    if (block.itemIndex == ROPE_BLOCK_ONLY_ONCE)
        Stage::stageLayout->setTileCleared((u16)block.tile.x, (u16)block.tile.y);
}

template <class RopeBlock> inline void updateRopeBlockItem(RopeBlock& block)
{
    if (block.itemComesOut == HitBlockBase::HIT_NONE)
        return;
    block.item = static_cast<Item*>(ProcessManager::getObjectByID(block.itemGUID));
    if (block.item == NULL) {
        block.itemComesOut = HitBlockBase::HIT_NONE;
        return;
    }
    if (block.itemComesOut == HitBlockBase::HIT_FROM_BELOW) {
        block.itemOffset += ROPE_BLOCK_ITEM_SPEED;
        if (block.itemOffset >= ROPE_BLOCK_SIZE) {
            block.itemOffset = ROPE_BLOCK_SIZE;
            block.itemComesOut = HitBlockBase::HIT_NONE;
            block.item->triggered = true;
        }
    } else {
        block.itemOffset -= ROPE_BLOCK_ITEM_SPEED;
        if (block.itemOffset <= -ROPE_BLOCK_SIZE) {
            block.itemOffset = -ROPE_BLOCK_SIZE;
            block.itemComesOut = HitBlockBase::HIT_NONE;
            block.item->triggered = true;
        }
    }
    block.item->position.x = block.position.x;
    block.item->position.y = block.position.y - FX32(8) + block.itemOffset;
    block.item->position.z = 0;
}

// Off its top, away from its middle.
inline void bumpPlayerOffRopeBlock(const StageActor& block, s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    u8 side = getDirectionOf(player->position.x - block.position.x);
    Vec2 speed(StageEntity::unitDirection[side] * FX32(0.75), FX32(3));
    player->doPlayerBump(speed, false);
}

template <class RopeBlock> inline void noteMegaPlayer(RopeBlock& block, const Player& player, u8 direction)
{
    if (!player.isMega())
        return;
    s8 playerID = player.linkedPlayerID;
    block.megaPlayers[playerID] = playerID;
    block.megaDirections[playerID] = direction;
    block.megaHit = true;
}

// What its collider calls. The first one returns the player, if it was one.
template <class RopeBlock> inline const Player* touchRopeBlockSide(RopeBlock& block, const StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return NULL;
    const Player& player = static_cast<const Player&>(other);
    u8 side = getDirectionOf(player.position.x - block.position.x);
    block.side = side + 1;
    noteMegaPlayer(block, player, side ^ 1);
    return &player;
}

template <class RopeBlock> inline void touchRopeBlockBottom(RopeBlock& block, const StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    const Player& player = static_cast<const Player&>(other);
    noteMegaPlayer(block, player, Block::UPWARDS);
    block.playersBelow[player.linkedPlayerID] = player.linkedPlayerID;
    block.knocksOff = true;
    block.hit = HitBlockBase::HIT_FROM_BELOW;
}

template <class RopeBlock> inline void noteOnTopOfRopeBlock(RopeBlock& block, const Player& player)
{
    block.playersOnTop[player.linkedPlayerID] = player.linkedPlayerID;
    noteMegaPlayer(block, player, Block::DOWNWARDS);
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        block.hit = HitBlockBase::HIT_GROUND_POUND;
}

// As HitBlockBase::topKnockCallback: what stands on it when it is hit from below flies off, with points.
template <class RopeBlock> inline void knockOffRopeBlock(RopeBlock& block, StageActor& other)
{
    if (other.actorType != ACTOR_STAGE_ENTITY)
        return;
    StageEntity& entity = static_cast<StageEntity&>(other);
    if (entity.updateStateID == StageEntity::UPDATE_CARRIED || entity.id == OBJECT_SWINGING_BLOCK || !block.knocksOff)
        return;
    if (entity.properties & StageEntity::PROPERTY_1) {
        entity.properties &= ~StageEntity::PROPERTY_1;
        u8 combo = block.scoreCombo;
        if (entity.scoreType != StageEntity::SCORE_NONE) {
            if (entity.scoreType == StageEntity::SCORE_REGULAR)
                block.getScorePointsRegular(combo, 0, FX32(24), 0);
            else
                block.getScorePointsEnhanced(combo, 0, FX32(24), 0);
        }
        if (combo < 8)
            combo++;
        block.scoreCombo = combo;
    }
    entity.collisionType |= COLLISION_BLOCK;
    entity.blockHitDirection = getDirectionOf(entity.position.x - block.position.x);
}
