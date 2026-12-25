#pragma once

#include "Game/Block.hpp"
#include "Game/Game.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Math.hpp"
#include "Sound/SND.hpp"

// What the ground, ceiling and wall sensors of a CollisionMgr have in common when they look at a tile.

enum {
    SFX_COIN = 0x16C,
    SFX_BREAK_BLOCK = 0x178
};

inline fx32 getTileLeft(u16 x) { return TILE_CORNER(x) << 12; }
inline fx32 getTileTop(u16 y) { return -(TILE_CORNER(y) << 12); }

inline bool isCoinOutline(TileType type)
{
    return (u32)type >= TILE_COIN_OUTLINE_FIRST && (u32)type <= TILE_COIN_OUTLINE_LAST;
}

inline TileType applyIgnoreBlocks(TileType type)
{
    if (CollisionMgr::ignoreBlocks) {
        if (type & TILE_QUESTION_BLOCK)
            type &= ~TILE_SOLID;
        type &= ~TILE_ANY_BLOCK;
    }
    return type;
}

// A block that is no question block or brick is a TILE_BREAKABLE.
inline Block::Kind getBlockKind(TileType type)
{
    Block::Kind kind = Block::BRICK;
    if (type & TILE_QUESTION_BLOCK)
        kind = Block::QUESTION;
    if (type & TILE_BREAKABLE)
        kind = Block::BREAKABLE;
    return kind;
}

inline bool isBrickHit(TileType type, CollisionMgr::SensorFlags flags)
{
    if (!(type & TILE_BRICK) || !(flags & CollisionMgr::SENSOR_BRICKS))
        return false;
    return !(type & TILE_EMPTY_BRICK) || flags & CollisionMgr::SENSOR_BREAK_EMPTY_BRICKS;
}

inline void CollisionMgr::destroyBlock(fx32 x, fx32 y, TileType type, u8 from, SensorFlags flags, const Vec3& soundPosition)
{
    Block::destroy(x, y, type & TILE_ID, getBlockKind(type), from, playerID, getOwnerType());
    if (getOwnerType() == ACTOR_PLAYER)
        Game::addMegaDestructionScore(playerID, 10);
    if (flags & SENSOR_BREAK_SOUND)
        SND::playSFX(SFX_BREAK_BLOCK, &soundPosition);
}

inline bool CollisionMgr::hitBlock(fx32 x, fx32 y, u32 id, u32 kind, u8 from, bool small)
{
    return Block::hit(x, y, id, kind, from, small, playerID, getOwnerType());
}

inline void CollisionMgr::hitWaitingBlock(const BlockTrigger& trigger, u8 from)
{
    if (trigger.tileType & TILE_QUESTION_BLOCK)
        hitBlock(trigger.x, trigger.y, trigger.tileType & 0xC3F, Block::QUESTION, from, false);
}

inline void CollisionMgr::touchHarmfulTile(TileType type, u32 side)
{
    damageFlags |= side;
    s8 damage = (s8)type;
    if (damageTileType < damage)
        damageTileType = damage;
}

// Every tile along a vertical line, and its end. Top and bottom may be the other way around.
inline CollisionMgr::Result CollisionMgr::scanWall(fx32 x, fx32 top, fx32 bottom, SensorFlags flags, u8 direction,
                                                   u8 moveDirection)
{
    fx32 first = MATH_MIN(top, bottom);
    fx32 last = MATH_MAX(top, bottom);

    Result result = NOTHING;
    s32 count = 0;
    s32 walls = 0;
    for (fx32 y = first; y < last; y += TILE_SIZE) {
        Result found = sideSensorScan(x, y, flags, direction, moveDirection);
        result |= found;
        if (found & (WALL_RIGHT | WALL_LEFT))
            walls++;
        count++;
    }
    Result found = sideSensorScan(x, last, flags, direction, moveDirection);
    result |= found;
    if (found & (WALL_RIGHT | WALL_LEFT))
        walls++;
    count++;

    if (count == walls)
        result |= getFullWall(direction);
    return result;
}
