// ov000
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/TileSensor.hpp"

// Questions about single tiles, without sensors.

const CollisionMgr::RaycastStep CollisionMgr::raycastSteps[4] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };

const CollisionMgr::RaycastFilter CollisionMgr::raycastFilters[4] = {
    { TILE_ANY_GROUND, TILE_ANY_SOLID },
    { TILE_ANY_CEILING, TILE_ANY_CEILING },
    { TILE_ANY_SOLID, TILE_ANY_SOLID },
    { TILE_ANY_SOLID, TILE_ANY_SOLID }
};

CollisionMgr::Result CollisionMgr::getGroundSlopeCollision() const
{
    return collisionResult & GROUND_SLOPE;
}

bool CollisionMgr::isGroundSteep() const
{
    if (!(collisionResult & GROUND_SLOPE))
        return false;
    return getGroundSteepness() != STEEPNESS_FLAT;
}

bool CollisionMgr::isSlopeSteep() const
{
    if (!(collisionResult & GROUND_SLOPE))
        return false;
    return getGroundSteepness() != STEEPNESS_FLAT;
}

CollisionMgr::Result CollisionMgr::getActorGroundCollision() const
{
    return collisionResult & GROUND_ANY_COLLIDER;
}

ActorType CollisionMgr::getOwnerType() const
{
    return owner != NULL ? (ActorType)owner->actorType : ACTOR_NORMAL;
}

fx32 CollisionMgr::getSlopeHeight(fx32 length, u32 steepness)
{
    return FX_Mul(length, steepnessSlope[steepness]);
}

bool CollisionMgr::compareTileModifier(fx32 x, fx32 y, TileType surface)
{
    return (getTileTypeAbs(TILE_PIXEL(x), TILE_PIXEL(-y)) & TILE_SURFACE) == surface;
}

TileType CollisionMgr::getTileType(fx32 x, fx32 y)
{
    return getTileTypeAbs(TILE_PIXEL(x), TILE_PIXEL_UP(y));
}

// Finds the ground below a position, up to 16 tiles down.
bool CollisionMgr::raycastSolidTileDown(const Vec3& position, Vec3& target)
{
    u16 tileX = TILE_PIXEL(position.x);
    u16 tileY = TILE_PIXEL(-position.y);
    for (s32 i = 0; i < 16; i++) {
        TileType type = getTileTypeAbs(tileX, tileY);
        if (type & TILE_SLOPE) {
            const SlopeLine& line = groundLines[type & TILE_ID];
            fx32 height = line.base + FX_Mul(position.x & 0xFFFF, line.slope);
            target.x = position.x;
            target.y = -((tileY << 12 & ~0xFFFF) + height);
            target.z = position.z;
            return true;
        }
        if (type & TILE_ANY_GROUND) {
            target.x = position.x;
            target.y = -TILE_CORNER(tileY) << 12;
            target.z = position.z;
            return true;
        }
        tileY += 16;
    }
    return false;
}

// surfaceY gets the height of the liquid's surface. A stage's own liquid covers everything below its surface, tiles of
// water are only looked at above that.
LiquidType CollisionMgr::getLiquidCollision(fx32 x, fx32 y, fx32* surfaceY, s32 playerID)
{
    fx32 stageLiquidY = Stage::liquidPosition[Game::localPlayerID];
    if (surfaceY != NULL)
        *surfaceY = stageLiquidY;
    if (stageLiquidY >= y)
        return playerID == -1 ? LIQUID_WATER : (LiquidType)Stage::liquidType[playerID];

    u16 tileX = TILE_PIXEL(x);
    u16 tileY = TILE_PIXEL(-y);
    if (!(getTileTypeAbs(tileX, tileY) & TILE_WATER))
        return LIQUID_NONE;
    if (surfaceY != NULL) {
        tileY = TILE_CORNER(tileY);
        while (tileY != 0) {
            tileY -= 16;
            if (!(getTileTypeAbs(tileX, tileY) & TILE_WATER)) {
                tileY += 16;
                break;
            }
        }
        *surfaceY = -tileY << 12;
    }
    return LIQUID_WATER;
}

// The first tile that stops something on its way, or TILE_EMPTY; of a TILE_PARTIAL only the quarter's bit.
TileType CollisionMgr::raycastSolidTiles(fx32 x, fx32 y, fx32 length, RaycastDirection direction)
{
    const RaycastStep& step = raycastSteps[direction];
    fx32 downY = -y;
    fx32 rayX = x;
    fx32 rayY = downY;
    u32 filter = raycastFilters[direction].first;

    for (fx32 distance = 0; distance < length; distance += TILE_SIZE) {
        u16 tileX = TILE_PIXEL(rayX);
        u16 tileY = TILE_PIXEL(rayY);
        TileType type = getTileTypeAbs(tileX, tileY);
        if (type & TILE_PARTIAL) {
            TileType quarter = getSolidQuarter(type, tileX, tileY);
            if (quarter)
                return quarter;
        } else if (type & filter) {
            return type;
        }
        rayY += step.y * TILE_SIZE;
        rayX += step.x * TILE_SIZE;
        filter = raycastFilters[direction].next;
    }

    u16 tileX = TILE_PIXEL(x + length * step.x);
    u16 tileY = TILE_PIXEL(downY + length * step.y);
    TileType type = getTileTypeAbs(tileX, tileY);
    if (type & TILE_PARTIAL)
        return getSolidQuarter(type, tileX, tileY);
    return type & filter ? type : TILE_EMPTY;
}

// What an attack or somebody big does to all tiles in a box: as flags say, coins are collected, blocks and pipes broken.
void CollisionMgr::hitTilesInside(ActiveCollider& collider, SensorFlags flags, u8 from, s32 playerID, u8 actorType)
{
    StageActor* owner = collider.owner;
    fx32 halfWidth = collider.config.rect.halfWidth;
    fx32 halfHeight = collider.config.rect.halfHeight;
    u16 left = TILE_PIXEL(owner->position.x + collider.config.rect.x - halfWidth);
    u16 tileY = TILE_PIXEL(-(owner->position.y + collider.config.rect.y + halfHeight));
    u16 width = TILE_PIXEL(halfWidth * 2);
    u16 height = TILE_PIXEL(halfHeight * 2);
    bool pipeHit = false;

    u16 offsetY = 0;
    do {
        u16 tileX = left;
        u16 offsetX = 0;
        do {
            TileType type = getTileTypeAbs(tileX, tileY);
            fx32 blockX = getTileLeft(tileX);
            fx32 blockY = getTileTop(tileY);
            Vec3 center(blockX + HALF_TILE, blockY - HALF_TILE, 0);

            if ((type & TILE_PIPE) == TILE_PIPE && flags & SENSOR_PIPES && !pipeHit) {
                pipeHit = true;
                Pipe::hit(type, tileX, tileY, from, playerID);
            }

            if (flags & SENSOR_DESTROY_BLOCKS && type & TILE_ANY_BLOCK) {
                Block::destroy(blockX, blockY, type & TILE_ID, getBlockKind(type), from, playerID, actorType);
                if (actorType == ACTOR_PLAYER)
                    Game::addMegaDestructionScore(playerID, 10);
                if (flags & SENSOR_BREAK_SOUND)
                    SND::playSFX(SFX_BREAK_BLOCK, &center);
            } else if (isCoinOutline(type)) {
                if (flags & SENSOR_COIN_OUTLINES)
                    Stage::stageLayout->fillCoinOutline(type, tileX, tileY);
            } else if (type & TILE_COIN) {
                if (flags & SENSOR_COINS) {
                    s8 collector = owner->linkedPlayerID;
                    if (Game::isVS())
                        StageEntity::spawnRedCoinNumber(center, Game::getPlayerCoins(collector), collector);
                    Game::addPlayerCoin(collector);
                    Game::addPlayerScore(owner->linkedPlayerID, 100);
                    Stage::stageLayout->changeTile(tileX, tileY, 0);
                    spawnCoinParticles(center, type);
                    SND::playSFX(SFX_COIN, &center);
                }
            } else if (type & TILE_QUESTION_BLOCK) {
                if (flags & SENSOR_QUESTION_BLOCKS)
                    Block::hit(blockX, blockY, type & TILE_ID, Block::QUESTION, from, false, playerID, actorType);
            } else if (isBrickHit(type, flags)) {
                Block::destroy(blockX, blockY, type & TILE_ID, Block::BRICK, from, playerID, actorType);
                if (flags & SENSOR_BREAK_SOUND)
                    SND::playSFX(SFX_BREAK_BLOCK, &center);
            } else if (type & TILE_BREAKABLE && flags & SENSOR_BRICKS) {
                Block::hit(blockX, blockY, type & TILE_ID, Block::BREAKABLE, from, false, playerID, actorType);
                if (flags & SENSOR_BREAK_SOUND)
                    SND::playSFX(SFX_BREAK_BLOCK, &center);
            }

            tileX += 16;
            offsetX += 16;
        } while (offsetX <= width);
        tileY += 16;
        offsetY += 16;
    } while (offsetY <= height);
}

TileType CollisionMgr::scanTileRow(fx32 x, fx32 y, fx32 width, TileType filter)
{
    s32 count = width / TILE_SIZE;
    fx32 tileX = x;
    for (s32 i = 0; i < count; i++) {
        TileType type = getFilteredTileType(tileX, y, filter);
        if (type)
            return type;
        tileX += TILE_SIZE;
    }
    return getFilteredTileType(x + width, y, filter);
}

TileType CollisionMgr::scanSolidTile(fx32 x, fx32 y)
{
    u16 tileX = TILE_PIXEL(x);
    u16 tileY = TILE_PIXEL(-y);
    TileType type = applyIgnoreBlocks(getTileTypeAbs(tileX, tileY));
    if (type & TILE_PARTIAL)
        return getSolidQuarter(type, tileX, tileY);
    return type & TILE_ANY_SOLID;
}

TileType CollisionMgr::getFilteredTileType(fx32 x, fx32 y, TileType filter)
{
    return getTileTypeAbs(TILE_PIXEL(x & Game::wrapX), TILE_PIXEL(-y)) & filter;
}

bool CollisionMgr::scanPointSolid(fx32 x, fx32 y)
{
    if (getFilteredTileType(x, y, TILE_ANY_SOLID))
        return true;
    return Collider::isInside(x, y, LAYER_FRONT);
}

TileType CollisionMgr::getSolidTileType(fx32 x, fx32 y)
{
    return getFilteredTileType(x, y, TILE_ANY_SOLID);
}

void CollisionMgr::onOpenArea()
{
}
