// ov000
#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/Collider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/PlayerBase.hpp"

Collider* Collider::listHead;
Collider* Collider::listTail;

// A slow collider doesn't push a player who walks against a wall into it.
static inline bool isHeldByWall(const StageActor* actor, fx32 step)
{
    if (actor == NULL || actor->actorType != ACTOR_PLAYER || step == 0 || MATH_ABS(step) > FX32(0.5))
        return false;

    const PlayerBase* player = static_cast<const PlayerBase*>(actor);
    if (player->getRightKeyHeld() && (actor->collisionMgr.collisionResult & CollisionMgr::WALL_ANY_RIGHT) != 0
        && step < 0)
        return true;
    return player->getLeftKeyHeld() && (actor->collisionMgr.collisionResult & CollisionMgr::WALL_ANY_LEFT) != 0
        && step > 0;
}

void Collider::updatePlayerInteraction()
{
    Vec3 step = Vec3::sub(owner->position, owner->lastPosition);
    fx32 stepX = step.x + originPointDelta.x;
    for (CollisionMgr* manager = managers[SIDE_TOP]; manager != NULL; manager = manager->next[SIDE_TOP]) {
        Vec3* position = manager->linkedPosition;
        if ((optionFlag & NO_CARRY_SIDEWAYS) == 0 && !isHeldByWall(manager->owner, stepX))
            position->x += stepX;
        position->y += step.y + originPointDelta.y;
    }
    originPointDelta.x = 0;
    originPointDelta.y = 0;
}

void Collider::updatePosition()
{
    const Vec3& position = owner->position;
    fx32 x = position.x & Game::wrapX;
    originPointAbs.x = originPoint.x + x;
    originPointAbs.y = originPoint.y + position.y;
    endPointAbs.x = endPoint.x + x;
    endPointAbs.y = endPoint.y + position.y;
    updatePlayerInteraction();
    managers[SIDE_TOP] = NULL;
    managers[SIDE_BOTTOM] = NULL;
    managers[SIDE_SIDES] = NULL;
    updateFlag &= ~COLLECTED;
    collisionResult = 0;
}

void Collider::unlink()
{
    if (!registered)
        return;
    if (prev != NULL)
        prev->next = next;
    else
        listHead = next;
    if (next != NULL)
        next->prev = prev;
    else
        listTail = prev;
    reset();
}

void Collider::link()
{
    if (registered)
        return;
    prev = listTail;
    listTail = this;
    if (prev == NULL) {
        next = listHead;
        listHead = this;
    } else {
        next = prev->next;
        prev->next = this;
    }
    registered = true;
}

void Collider::initRect(const ColliderInfo& info, const Vec3* scale)
{
    if (scale == NULL) {
        if ((optionFlag & MOVE_WITH_SIZE) != 0) {
            originPointDelta.x = info.left - originPoint.x;
            originPointDelta.y = info.top - originPoint.y;
        }
        originPoint.x = info.left;
        originPoint.y = info.top;
        endPoint.x = info.right;
        endPoint.y = info.bottom;
        return;
    }

    Vec2 origin(FX_Mul(info.left, scale->x), FX_Mul(info.top, scale->y));
    if ((optionFlag & MOVE_WITH_SIZE) != 0)
        originPointDelta = origin.sub(originPoint);
    originPoint = origin;
    endPoint.x = FX_Mul(info.right, scale->x);
    endPoint.y = FX_Mul(info.bottom, scale->y);
}

void Collider::initRect(const Vec2& newOriginPoint, const Vec2& newEndPoint, const Vec3* scale)
{
    if (scale == NULL) {
        if ((optionFlag & MOVE_WITH_SIZE) != 0)
            originPointDelta = const_cast<Vec2&>(newOriginPoint).sub(originPoint);
        originPoint = newOriginPoint;
        endPoint = newEndPoint;
        return;
    }

    Vec2 origin(FX_Mul(newOriginPoint.x, scale->x), FX_Mul(newOriginPoint.y, scale->y));
    if ((optionFlag & MOVE_WITH_SIZE) != 0)
        originPointDelta = origin.sub(originPoint);
    originPoint = origin;
    endPoint.x = FX_Mul(newEndPoint.x, scale->x);
    endPoint.y = FX_Mul(newEndPoint.y, scale->y);
}

void Collider::initRectEx(fx32 left, fx32 top, fx32 right, fx32 bottom, const Vec3* scale)
{
    if (scale != NULL) {
        left = FX_Mul(left, scale->x);
        top = FX_Mul(top, scale->y);
        right = FX_Mul(right, scale->x);
        bottom = FX_Mul(bottom, scale->y);
    }
    if ((optionFlag & MOVE_WITH_SIZE) != 0) {
        originPointDelta.x = left - originPoint.x;
        originPointDelta.y = top - originPoint.y;
    }
    originPoint.x = left;
    originPoint.y = top;
    endPoint.x = right;
    endPoint.y = bottom;
}

void Collider::init(StageActor* owner, const ColliderInfo& info, u32 tileType, u8 layerID, const Vec3* scale)
{
    this->owner = owner;
    optionFlag = 0;
    initRect(info, scale);
    originPointDelta.x = 0;
    originPointDelta.y = 0;
    topCallback = info.topCallback;
    bottomCallback = info.bottomCallback;
    sideCallback = info.sideCallback;
    this->tileType = tileType;
    this->layerID = layerID;
    updatePosition();
}

void Collider::initEx(StageActor* owner, fx32 left, fx32 top, fx32 right, fx32 bottom, ColliderCallback topCallback,
                      ColliderCallback bottomCallback, ColliderCallback sideCallback, u32 tileType, u8 layerID,
                      const Vec3* scale)
{
    this->owner = owner;
    optionFlag = 0;
    initRectEx(left, top, right, bottom, scale);
    originPointDelta.x = 0;
    originPointDelta.y = 0;
    this->topCallback = topCallback;
    this->bottomCallback = bottomCallback;
    this->sideCallback = sideCallback;
    this->tileType = tileType;
    this->layerID = layerID;
    updatePosition();
}

void Collider::reset()
{
    prev = NULL;
    next = NULL;
    managers[SIDE_TOP] = NULL;
    managers[SIDE_BOTTOM] = NULL;
    managers[SIDE_SIDES] = NULL;
    registered = false;
}

Collider::~Collider()
{
    unlink();
}

Collider::Collider()
{
    reset();
}

bool Collider::isInside(fx32 x, fx32 y, u8 layerID)
{
    x &= Game::wrapX;
    for (Collider* collider = listTail; collider != NULL; collider = collider->prev) {
        if (layerID != collider->layerID || (collider->updateFlag & (IGNORED | COLLECTED)) != 0
            || (collider->tileType & TILE_COIN) != 0)
            continue;
        if (x >= collider->originPointAbs.x && y <= collider->originPointAbs.y && x < collider->endPointAbs.x
            && y > collider->endPointAbs.y)
            return true;
    }
    return false;
}
