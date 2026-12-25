// ov000
#include "Physics/TileSensor.hpp"
#include "Physics/Collider.hpp"
#include "Player/Player.hpp"

// The colliders of other actors as ground, ceiling and walls. They work like tiles, with a tile's type; the sensors go
// through all of them, the newest first. Where a level is closed in a ring, once more a round further left and right.

#define COLLIDER_REACH FX32(16)     // how deep something can be in a collider's side

// Not farther than this in a frame.
#define MAX_PUSH FX32(8)

CollisionMgr::Solver CollisionMgr::bottomSensorSolver;
CollisionMgr::UnusedSideSolver CollisionMgr::unusedSideSolver;
CollisionMgr::SideSolver CollisionMgr::sideSensorSolver;
CollisionMgr::Solver CollisionMgr::topSensorSolver;

CollisionMgr::Solver CollisionMgr::colliderSolversTop[3] = {
    &CollisionMgr::updateColliderTop,
    &CollisionMgr::updateColliderTopWrap,
    &CollisionMgr::updateColliderTopWrap
};

CollisionMgr::SideSolver CollisionMgr::colliderSolversSide[3] = {
    &CollisionMgr::updateColliderSide,
    &CollisionMgr::updateColliderSideWrap,
    &CollisionMgr::updateColliderSideWrap
};

CollisionMgr::Solver CollisionMgr::colliderSolversBottom[3] = {
    &CollisionMgr::updateColliderBottom,
    &CollisionMgr::updateColliderBottomWrap,
    &CollisionMgr::updateColliderBottomWrap
};

CollisionMgr::UnusedSideSolver CollisionMgr::colliderSolversUnusedSide[3] = {
    &CollisionMgr::updateColliderSideUnused,
    &CollisionMgr::updateColliderSideWrapUnused,
    &CollisionMgr::updateColliderSideWrapUnused
};

void CollisionMgr::acquireColliders()
{
    for (s32 side = 0; side < Collider::SIDE_COUNT; side++) {
        Collider* collider = colliders[side];
        if (collider == NULL)
            continue;

        bool isNew = true;
        for (CollisionMgr* manager = collider->managers[side]; manager != NULL; manager = manager->next[side]) {
            if (manager == this) {
                isNew = false;
                break;
            }
        }
        if (isNew) {
            if (side == Collider::SIDE_TOP)
                heldColliderOffsetX = colliderOffsetX;
            head[side] = collider;
            next[side] = collider->managers[side];
            collider->managers[side] = this;
        }
    }
}

void CollisionMgr::releaseColliders()
{
    for (s32 side = 0; side < Collider::SIDE_COUNT; side++)
        colliders[side] = NULL;
}

enum WallEnds {                     // how a side sensor is at a collider's side
    END_BOTTOM = 1,                 // this end touches it
    END_TOP = 2,
    ENDS_BOTH = END_BOTTOM | END_TOP,
    ENDS_AROUND = 4                 // the sensor is longer
};

static inline u32 getWallEnds(const Collider& collider, fx32 bottom, fx32 top)
{
    u32 ends = 0;
    if (bottom <= collider.originPointAbs.y && bottom >= collider.endPointAbs.y)
        ends |= END_BOTTOM;
    if (top <= collider.originPointAbs.y && top >= collider.endPointAbs.y)
        ends |= END_TOP;
    if (ends == 0 && bottom <= collider.endPointAbs.y && top >= collider.originPointAbs.y)
        ends = ENDS_AROUND;
    return ends;
}

CollisionMgr::Result CollisionMgr::updateColliderSideUnused(const Collider* collider, u8 direction, fx32 wrapOffset)
{
    Result result = NOTHING;
    Vec3 size;
    if (!getSideSensorSize(size, direction))
        return result;

    Vec3 position(*linkedPosition);
    position.x &= Game::wrapX;

    if (isSameLayer(layerID, collider->layerID) && !(collider->updateFlag & (Collider::IGNORED | Collider::COLLECTED))
        && owner != collider->owner) {
        fx32 x = size.x + position.x;
        fx32 left = wrapOffset + collider->originPointAbs.x;
        fx32 right = wrapOffset + collider->endPointAbs.x;
        u32 ends = getWallEnds(*collider, size.y + position.y, size.z + position.y);
        if (ends != 0 && x >= left && x <= right) {
            fx32 push = x - (direction != 0 ? right : left);
            result = (Result)(WALL_RIGHT << direction);
            if (ends == ENDS_BOTH)
                result |= getFullWall(direction);
            if (push != 0) {
                result |= (Result)(WALL_CLIP_RIGHT << direction);
                position.x -= push;
            }
        }
    }

    if (result != NOTHING) {
        fx32 lastX = linkedPosition->x & Game::wrapX;
        position.x = MATH_MIN(position.x, lastX + MAX_PUSH);
        position.x = MATH_MAX(position.x, lastX - MAX_PUSH);
        *linkedPosition = position;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateColliderSideWrapUnused(const Collider* collider, u8 direction, fx32 wrapOffset)
{
    Result result = updateColliderSideUnused(collider, direction, 0);
    if (result == NOTHING)
        result = updateColliderSideUnused(collider, direction, Game::wrapX + 1);
    if (result != NOTHING)
        return result;
    return updateColliderSideUnused(collider, direction, -(Game::wrapX + 1));
}

inline bool CollisionMgr::canTouch(const Collider& collider, SensorFlags flags, u8 skipFlag) const
{
    if (collider.optionFlag & Collider::NO_DESTRUCTION && flags & SENSOR_DESTROY_BLOCKS)
        return false;
    if (collider.updateFlag & (skipFlag | Collider::IGNORED | Collider::COLLECTED))
        return false;
    return isSameLayer(layerID, collider.layerID) && owner != collider.owner;
}

inline CollisionMgr::Result CollisionMgr::touchColliderCoin(Collider& collider, fx32 left)
{
    if (collider.tileType != TILE_COIN_ACTOR)
        collectCoin(0, 0, TILE_EMPTY, Vec3(left, collider.originPointAbs.y, 0));
    collider.updateFlag |= Collider::COLLECTED;
    return COLLECTED;
}

inline CollisionMgr::Result CollisionMgr::breakCollider(const Collider& collider, fx32 left, fx32 right, u8 from) const
{
    if (!(collider.optionFlag & Collider::NO_BREAK_PARTICLES)) {
        Block::spawnDebris((left + right) >> 1, (collider.originPointAbs.y + collider.endPointAbs.y) >> 1, from,
                           getBlockKind((TileType)collider.tileType), getOwnerType(), *linkedPlayerID, 0);
    }
    return BLOCK_DESTROYED;
}

inline CollisionMgr::Result CollisionMgr::hitColliderBrick(const Collider& collider, SensorFlags flags)
{
    if (collider.tileType & TILE_BRICK) {
        if (flags & SENSOR_BRICKS)
            return BRICK_HIT;
        if (flags & SENSOR_BRICKS_SMALL)
            return BRICK_HIT_SMALL;
    }
    return NOTHING;
}

CollisionMgr::Result CollisionMgr::updateColliderSide(SensorFlags flags, u8 direction, fx32 wrapOffset)
{
    Result result = NOTHING;
    Result found = NOTHING;     // a coin that can't be collected leaves it as it was for the collider before
    Vec3 size;
    if (!getSideSensorSize(size, direction))
        return NOTHING;

    Vec3 position(*linkedPosition);
    position.x &= Game::wrapX;
    head[Collider::SIDE_SIDES] = NULL;
    next[Collider::SIDE_SIDES] = NULL;
    colliders[Collider::SIDE_SIDES] = NULL;

    for (Collider* collider = Collider::listTail; collider != NULL; collider = collider->prev) {
        u32 type = collider->tileType;
        if (!canTouch(*collider, flags, Collider::SKIP_SIDES) || (ignoreBlocks && type & TILE_ANY_BLOCK))
            continue;

        fx32 x = size.x + position.x;
        fx32 left = wrapOffset + collider->originPointAbs.x;
        fx32 right = wrapOffset + collider->endPointAbs.x;
        if (direction != 0 ? x > right || x < right - COLLIDER_REACH : x < left || x > left + COLLIDER_REACH)
            continue;
        u32 ends = getWallEnds(*collider, size.y + position.y, size.z + position.y);
        if (ends == 0)
            continue;

        if (type & TILE_COIN) {
            if (flags & SENSOR_COINS)
                found = touchColliderCoin(*collider, left);
        } else {
            fx32 push = x - (direction != 0 ? right : left);
            found = (Result)(WALL_RIGHT << direction);
            if (ends == ENDS_BOTH)
                found |= getFullWall(direction);
            if (push != 0) {
                if (flags & SENSOR_DESTROY_BLOCKS && type & TILE_ANY_BLOCK) {
                    found = breakCollider(*collider, left, right, direction);
                } else {
                    found |= hitColliderBrick(*collider, flags);
                    if (!(flags & SENSOR_DONT_MOVE) && !(collider->optionFlag & (Collider::PUSHABLE_LEFT << direction)))
                        position.x -= push;
                    found |= (Result)(WALL_CLIP_RIGHT << direction);
                }
            }
            if (owner != NULL)
                colliders[Collider::SIDE_SIDES] = collider;
        }

        collider->collisionResult |= found;
        result |= found & ~COLLECTED;
        collider->updateFlag &= ~Collider::TOUCHED_FROM_RIGHT;
        if (direction != 0)
            collider->updateFlag |= Collider::TOUCHED_FROM_RIGHT;
        if (collider->sideCallback != NULL && owner != NULL)
            collider->sideCallback(*collider->owner, *owner);
    }

    if (result != NOTHING) {
        fx32 lastX = linkedPosition->x & Game::wrapX;
        position.x = MATH_MIN(position.x, lastX + MAX_PUSH);
        position.x = MATH_MAX(position.x, lastX - MAX_PUSH);
        *linkedPosition = position;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateColliderSideWrap(SensorFlags flags, u8 direction, fx32 wrapOffset)
{
    Result result = updateColliderSide(flags, direction, 0);
    if (result == NOTHING)
        result = updateColliderSide(flags, direction, Game::wrapX + 1);
    if (result != NOTHING)
        return result;
    return updateColliderSide(flags, direction, -(Game::wrapX + 1));
}

CollisionMgr::Result CollisionMgr::updateColliderBottom(SensorFlags flags, fx32 wrapOffset)
{
    Result result = NOTHING;
    Result found = NOTHING;     // as in updateColliderSide()
    Vec3 size;
    if (!getTopSensorSize(size))
        return NOTHING;

    if (owner != NULL && owner->actorType == ACTOR_PLAYER
        && static_cast<Player*>(owner)->mainState == &Player::shootCannonState) {
        // Out of a cannon it is as wide as its side sensors reach.
        Vec3 side;
        if (getSideSensorSize(side, 0)) {
            size.y = side.x - FX32(1);
            size.x = -size.y;
        }
    }

    Vec3 position(*linkedPosition);
    position.x &= Game::wrapX;
    head[Collider::SIDE_BOTTOM] = NULL;
    next[Collider::SIDE_BOTTOM] = NULL;
    colliders[Collider::SIDE_BOTTOM] = NULL;

    for (Collider* collider = Collider::listTail; collider != NULL; collider = collider->prev) {
        u32 type = collider->tileType;
        if (!canTouch(*collider, flags, Collider::SKIP_BOTTOM) || (ignoreBlocks && type & TILE_ANY_BLOCK))
            continue;

        fx32 y = size.z + position.y;
        fx32 left = wrapOffset + collider->originPointAbs.x;
        fx32 right = wrapOffset + collider->endPointAbs.x;
        if (size.x + position.x > right || size.y + position.x < left || y > collider->originPointAbs.y
            || y < collider->endPointAbs.y)
            continue;

        if (type & TILE_COIN) {
            if (flags & SENSOR_COINS)
                found = touchColliderCoin(*collider, left);
        } else {
            fx32 bottom = collider->endPointAbs.y;
            if (flags & SENSOR_DESTROY_BLOCKS && type & TILE_ANY_BLOCK) {
                found = breakCollider(*collider, left, right, Block::UPWARDS);
            } else {
                found = CEILING_TILE | hitColliderBrick(*collider, flags);
                if (!(flags & SENSOR_DONT_MOVE))
                    position.y -= y - bottom;
            }
            if (owner != NULL)
                colliders[Collider::SIDE_BOTTOM] = collider;
        }

        if (type == TILE_QUESTION_BLOCK_2F)
            found |= BLOCK_HIT;
        collider->collisionResult |= found;
        result |= found & ~(BLOCK_HIT | COLLECTED);
        if (collider->optionFlag & Collider::NO_DESTRUCTION)
            result |= CEILING_DESTROYED;
        if (collider->bottomCallback != NULL && owner != NULL)
            collider->bottomCallback(*collider->owner, *owner);
    }

    if (result != NOTHING) {
        position.y = MATH_MAX(position.y, linkedPosition->y - MAX_PUSH);
        *linkedPosition = position;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateColliderBottomWrap(SensorFlags flags, fx32 wrapOffset)
{
    Result result = updateColliderBottom(flags, 0);
    if (result == NOTHING)
        result = updateColliderBottom(flags, Game::wrapX + 1);
    if (result != NOTHING)
        return result;
    return updateColliderBottom(flags, -(Game::wrapX + 1));
}

CollisionMgr::Result CollisionMgr::updateColliderTop(SensorFlags flags, fx32 wrapOffset)
{
    bool touched = false;
    Result result = NOTHING;
    Result found = NOTHING;     // as in updateColliderSide()
    Vec3 size;
    if (!getBottomSensorSize(size))
        return NOTHING;

    Vec3 position(*linkedPosition);
    position.x &= Game::wrapX;
    head[Collider::SIDE_TOP] = NULL;
    next[Collider::SIDE_TOP] = NULL;
    colliders[Collider::SIDE_TOP] = NULL;

    for (Collider* collider = Collider::listTail; collider != NULL; collider = collider->prev) {
        if (!canTouch(*collider, flags, Collider::SKIP_TOP))
            continue;
        if (collider->updateFlag & Collider::TILES_FIRST && collisionResult & GROUND_TILE)
            continue;

        fx32 y = size.z + position.y;
        fx32 left = wrapOffset + collider->originPointAbs.x;
        fx32 right = wrapOffset + collider->endPointAbs.x;
        fx32 top = collider->originPointAbs.y;
        if (size.x + position.x > right || size.y + position.x < left || y > top || y < collider->endPointAbs.y)
            continue;

        u32 type = collider->tileType;
        if (type & TILE_COIN) {
            if (flags & SENSOR_COINS)
                found = touchColliderCoin(*collider, left);
        } else {
            found = GROUND_COLLIDER;
            if (collider->optionFlag & Collider::FLAT_GROUND)
                found |= GROUND_COLLIDER_FLAT;
            if ((flags & SENSOR_STOMP_BLOCKS) == SENSOR_STOMP_BLOCKS && type & TILE_ANY_BLOCK) {
                found = breakCollider(*collider, left, right, Block::DOWNWARDS);
            } else {
                if (type & TILE_QUESTION_BLOCK && flags & SENSOR_QUESTION_BLOCKS)
                    found |= BLOCK_HIT;
                else
                    found |= hitColliderBrick(*collider, flags);

                if (!(flags & SENSOR_DONT_MOVE)) {
                    if (type & TILE_ENTRANCE && owner != NULL && owner->actorType == ACTOR_PLAYER) {
                        // The collider gives way, and a ground pound goes on.
                        collider->owner->position.y += y - top;
                        if (static_cast<Player*>(owner)->actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
                            found = NOTHING;
                    } else {
                        position.y = top - size.z;
                    }
                }
            }
            if (owner != NULL) {
                colliders[Collider::SIDE_TOP] = collider;
                colliderOffsetX = position.x - colliders[Collider::SIDE_TOP]->originPointAbs.x;
            }
        }

        if (found & ~COLLECTED)
            touched = true;
        if (collider->optionFlag & Collider::NOT_GROUND)
            found &= ~(GROUND_COLLIDER | GROUND_COLLIDER_FLAT);
        collider->collisionResult |= found;
        result |= found & ~COLLECTED;
        if (collider->topCallback != NULL && owner != NULL)
            collider->topCallback(*collider->owner, *owner);
    }

    if (touched) {
        position.y = MATH_MIN(position.y, linkedPosition->y + MAX_PUSH);
        *linkedPosition = position;
    }
    return result;
}

CollisionMgr::Result CollisionMgr::updateColliderTopWrap(SensorFlags flags, fx32 wrapOffset)
{
    Result result = updateColliderTop(flags, 0);
    if (result == NOTHING)
        result = updateColliderTop(flags, Game::wrapX + 1);
    if (result != NOTHING)
        return result;
    return updateColliderTop(flags, -(Game::wrapX + 1));
}

void CollisionMgr::setupColliderInterworking(Game::WrapType wrapType)
{
    bottomSensorSolver = colliderSolversTop[wrapType];
    sideSensorSolver = colliderSolversSide[wrapType];
    unusedSideSolver = colliderSolversUnusedSide[wrapType];
    topSensorSolver = colliderSolversBottom[wrapType];
}
