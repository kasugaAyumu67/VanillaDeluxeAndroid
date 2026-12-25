#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/ActiveCollider.hpp"

// How far two that are this far apart are in each other: half of it, away from the other one.
static inline fx32 getIntersection(fx32 distance, fx32 reach)
{
    fx32 half = (reach - MATH_ABS(distance)) / 2;
    return distance < 0 ? -half : half;
}

static inline bool checkBoxes(ActiveCollider& a, ActiveCollider& b, fx32 ax, fx32 bx)
{
    fx32 ay = a.getY();
    fx32 by = b.getY();
    fx32 distanceX = ax - bx;
    fx32 distanceY = ay - by;
    fx32 reachX = a.config.rect.halfWidth + b.config.rect.halfWidth;
    fx32 reachY = a.config.rect.halfHeight + b.config.rect.halfHeight;

    if (MATH_ABS(distanceX) - reachX >= 0 || MATH_ABS(distanceY) - reachY >= 0)
        return false;

    if ((a.config.options & AC_NO_DISTANCE) == 0 && (b.config.options & AC_NO_DISTANCE) == 0) {
        fx32 x = getIntersection(distanceX, reachX);
        fx32 y = getIntersection(distanceY, reachY);
        a.intersectionDistX[b.config.group] = x;
        b.intersectionDistX[a.config.group] = -x;
        a.intersectionDistY[b.config.group] = y;
        b.intersectionDistY[a.config.group] = -y;
        a.intersectionCenter.x = ax;
        a.intersectionCenter.y = ay;
        b.intersectionCenter.x = bx;
        b.intersectionCenter.y = by;
    }
    return true;
}

bool ActiveCollider::checkRectRectWrapCore(ActiveCollider& a, ActiveCollider& b, fx32 ax, fx32 bx)
{
    return checkBoxes(a, b, ax, bx);
}

bool ActiveCollider::checkRectRectWrap(ActiveCollider& a, ActiveCollider& b)
{
    if (a.owner == b.owner)
        return false;

    fx32 ax = a.getX() & Game::wrapX;
    fx32 bx = b.getX() & Game::wrapX;
    if (checkRectRectWrapCore(a, b, ax, bx))
        return true;

    // Once more over the end of the stage.
    if (ax < bx)
        ax += Game::wrapX + 1;
    else
        bx += Game::wrapX + 1;
    return checkRectRectWrapCore(a, b, ax, bx);
}

bool ActiveCollider::checkRectRect(ActiveCollider& a, ActiveCollider& b)
{
    if (a.owner == b.owner)
        return false;
    return checkBoxes(a, b, a.getX(), b.getX());
}

void ActiveCollider::processAll()
{
    for (ActiveCollider* a = listTail; a != NULL; a = a->prev) {
        u8 attackID = a->config.attack;
        u16 groupBit = AC_BIT(a->config.group);
        u16 attackBit = AC_BIT(attackID);
        u16 detectGroups = a->config.detectGroups;
        u16 detectAttacks = a->config.detectAttacks;

        for (ActiveCollider* b = a->prev; b != NULL; b = b->prev) {
            if (a->isOff() || b->isOff())
                continue;
            u16 otherGroupBit = AC_BIT(b->config.group);
            if ((detectGroups & otherGroupBit) == 0 || (b->config.detectGroups & groupBit) == 0)
                continue;
            if (!isSameLayer(a->layerID, b->layerID) || !a->check(*b))
                continue;

            a->meet(*b, groupBit, otherGroupBit);
            if (attackID != ATTACK_NONE)
                a->attack(*b, attackBit, b->config.detectAttacks);
            if (b->config.attack != ATTACK_NONE)
                b->attack(*a, AC_BIT(b->config.attack), detectAttacks);
            a->callBack(*b);
            b->callBack(*a);
        }
    }
}
