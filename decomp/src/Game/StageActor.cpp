// ov000
#include "Game/StageActor.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Player/Player.hpp"

StageActor::IsBehindTargetFunction StageActor::isBehindTargetFunction;
StageActor::GetClosestPlayerFunction StageActor::getClosestPlayerFunction;

const StageActor::GetClosestPlayerFunction StageActor::getClosestPlayerFunctions[3] = {
    getClosestPlayerNoWrap, getClosestPlayerWrap, getClosestPlayerWrap
};
const StageActor::IsBehindTargetFunction StageActor::isBehindTargetFunctions[3] = {
    isBehindTargetNoWrap, isBehindTargetWrap, isBehindTargetWrap
};

void StageActor::initWrapFunctions(u32 wrapType)
{
    setWrapPositionFunction(wrapType);
    setGetClosestPlayerFunction(wrapType);
    setIsBehindTargetFunction(wrapType);
}

void StageActor::setIsBehindTargetFunction(u32 wrapType)
{
    isBehindTargetFunction = isBehindTargetFunctions[wrapType];
}

bool StageActor::isBehindTargetWrap(fx32 x, fx32 target)
{
    fx32 half = (Game::wrapX + 1) / 2;
    fx32 distance = (x & Game::wrapX) - (target & Game::wrapX);
    if (distance < 0)
        return distance >= -half;
    return distance > half;
}

bool StageActor::isBehindTargetNoWrap(fx32 x, fx32 target)
{
    return x < target;
}

bool StageActor::isInFrontOfTarget(const StageActor& target) const
{
    return isBehindTargetFunction(target.getCenterX(), getCenterX());
}

bool StageActor::isBehindTarget(const StageActor& target) const
{
    return isBehindTargetFunction(getCenterX(), target.getCenterX());
}

void StageActor::setWrapPositionFunction(u32 wrapType)
{
    Game::setWrapType(wrapType);
}

void StageActor::wrapPosition(Vec3& position, Vec3s* rotation, bool wrapLeft)
{
    Game::wrapFunction(position, wrapLeft);
}

void StageActor::setGetClosestPlayerFunction(u32 wrapType)
{
    getClosestPlayerFunction = getClosestPlayerFunctions[wrapType];
}

Player* StageActor::getClosestPlayerWrap(u32 x, u32 y, s32* distanceX, s32* distanceY)
{
    Player* closest = NULL;
    s32 closestDistance = 0x7FFFFFFF;
    x &= Game::wrapX >> 12;
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player == NULL)
            continue;
        s32 half = (Game::wrapX + 1) / 2 >> 12;
        s32 dx = ((player->getCenterX() & Game::wrapX) >> 12) - x;
        if (dx < 0) {                   // the shorter way around
            if (dx < -half)
                dx += half * 2;
        } else if (dx > half) {
            dx -= half * 2;
        }
        s32 dy = (player->getCenterY() >> 12) - y;
        s32 distance = dx * dx + dy * dy;
        if (distance < closestDistance) {
            closest = player;
            closestDistance = distance;
            if (distanceX != NULL)
                *distanceX = dx;
            if (distanceY != NULL)
                *distanceY = dy;
        }
    }
    return closest;
}

Player* StageActor::getClosestPlayerNoWrap(u32 x, u32 y, s32* distanceX, s32* distanceY)
{
    Player* closest = NULL;
    s32 closestDistance = 0x7FFFFFFF;
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player == NULL)
            continue;
        s32 dx = (player->getCenterX() >> 12) - x;
        s32 dy = (player->getCenterY() >> 12) - y;
        s32 distance = dx * dx + dy * dy;
        if (distance < closestDistance) {
            closest = player;
            closestDistance = distance;
            if (distanceX != NULL)
                *distanceX = dx;
            if (distanceY != NULL)
                *distanceY = dy;
        }
    }
    return closest;
}

Player* StageActor::getClosestPlayer(s32* distanceX, s32* distanceY) const
{
    return getClosestPlayerFunction(getCenterX() >> 12, getCenterY() >> 12, distanceX, distanceY);
}

bool StageActor::isOutOfViewVertical(const FxRect& boundingBox, s32 playerID) const
{
    fx32 bottom = -(Stage::cameraY[playerID] + Stage::cameraHeight[playerID]);
    return position.y + boundingBox.y + FX32(24) + boundingBox.halfHeight < bottom;
}

bool StageActor::isInActiveView() const
{
    for (s32 i = 0; i < 2; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->viewID == viewID)
            return true;
    }
    return false;
}

void StageActor::postUpdate(BaseReturnState state)
{
    if (!(Stage::actorFreezeFlag & actorCategory)) {
        activeCollider.clearCollision();
        if (!destroyFlag) {
            collisionMgr.acquireColliders();
            platformMgr.acquirePlatform();
        }
    }
    Actor::postUpdate(state);
}

bool StageActor::preUpdate()
{
    updating = false;
    if (!Actor::preUpdate())
        return false;
    if (!Game::fader.fadedIn())
        return false;
    collisionMgr.releaseColliders();
    platformMgr.releasePlatform();
    updating = true;
    return true;
}

StageActor::~StageActor()
{
    activeCollider.unlink();
}

StageActor::StageActor()
{
    collisionMgr.linkedPlatformMgr = &platformMgr;
    platformMgr.init(this, LAYER_FRONT);
    platformMgr.linkedCollisionMgr = &collisionMgr;
    carryWeight = CARRY_NORMAL;
    sidesPushed = 0;
}
