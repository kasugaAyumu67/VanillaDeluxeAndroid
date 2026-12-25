// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Physics/ActiveCollider.hpp"

ActiveCollider::CheckFunction ActiveCollider::checkFuncRect[3] = {
    &ActiveCollider::checkRectRect,
    &ActiveCollider::checkRectRectWrap,
    &ActiveCollider::checkRectRectWrap
};

ActiveCollider* ActiveCollider::listHead;
ActiveCollider* ActiveCollider::listTail;
ActiveCollider::CheckFunction ActiveCollider::checkFuncTable[SHAPE_COUNT * SHAPE_COUNT];

bool ActiveCollider::checkRectIntersection(ActiveCollider& other) const
{
    const FxRect& box = config.rect;
    const FxRect& otherBox = other.config.rect;
    fx32 x = getX();
    fx32 otherX = other.getX();
    if (x + box.halfWidth < otherX + otherBox.halfWidth || x - box.halfWidth > otherX - otherBox.halfWidth)
        return false;

    fx32 y = getY();
    fx32 otherY = other.getY();
    return y + box.halfHeight >= otherY + otherBox.halfHeight && y - box.halfHeight <= otherY - otherBox.halfHeight;
}

Player* ActiveCollider::getPlayer() const
{
    return Game::getPlayer(collidedPlayerID);
}

void ActiveCollider::initFunctions(u32 wrapType)
{
    checkFuncTable[RECTANGLE * SHAPE_COUNT + RECTANGLE] = checkFuncRect[wrapType];
    checkFuncTable[RECTANGLE * SHAPE_COUNT + ROUND] = &checkRoundRound;
    checkFuncTable[RECTANGLE * SHAPE_COUNT + TRAPEZOID_H] = &checkTrapHOther;
    checkFuncTable[RECTANGLE * SHAPE_COUNT + TRAPEZOID_V] = &checkTrapVOther;
    checkFuncTable[ROUND * SHAPE_COUNT + RECTANGLE] = &checkRoundRound;
    checkFuncTable[ROUND * SHAPE_COUNT + ROUND] = &checkRoundRound;
    checkFuncTable[ROUND * SHAPE_COUNT + TRAPEZOID_H] = &checkTrapHOther;
    checkFuncTable[ROUND * SHAPE_COUNT + TRAPEZOID_V] = &checkTrapVOther;
    checkFuncTable[TRAPEZOID_H * SHAPE_COUNT + RECTANGLE] = &checkOtherTrapH;
    checkFuncTable[TRAPEZOID_H * SHAPE_COUNT + ROUND] = &checkOtherTrapH;
    checkFuncTable[TRAPEZOID_H * SHAPE_COUNT + TRAPEZOID_H] = &checkOtherTrapH;
    checkFuncTable[TRAPEZOID_H * SHAPE_COUNT + TRAPEZOID_V] = &checkOtherTrapH;
    checkFuncTable[TRAPEZOID_V * SHAPE_COUNT + RECTANGLE] = &checkOtherTrapV;
    checkFuncTable[TRAPEZOID_V * SHAPE_COUNT + ROUND] = &checkOtherTrapV;
    checkFuncTable[TRAPEZOID_V * SHAPE_COUNT + TRAPEZOID_H] = &checkOtherTrapV;
    checkFuncTable[TRAPEZOID_V * SHAPE_COUNT + TRAPEZOID_V] = &checkOtherTrapV;
}

bool ActiveCollider::checkTrapVOther(ActiveCollider& a, ActiveCollider& b)
{
    if (a.owner == b.owner)
        return false;

    fx32 y = a.getY();
    fx32 otherY = b.getY();
    fx32 halfHeight = a.config.rect.halfHeight;
    fx32 otherHalfHeight = b.config.rect.halfHeight;
    if (MATH_ABS(y - otherY) - (halfHeight + otherHalfHeight) >= 0)
        return false;

    fx32 x = a.getX();
    fx32 topLeft = x + a.trapV.topLeft;
    fx32 topRight = x + a.trapV.topRight;
    fx32 bottomLeft = x + a.trapV.bottomLeft;
    fx32 bottomRight = x + a.trapV.bottomRight;
    fx32 top = y + halfHeight;
    fx32 bottom = y - halfHeight;
    fx32 otherLeft = b.getX() - b.config.rect.halfWidth;
    fx32 otherRight = b.getX() + b.config.rect.halfWidth;
    fx32 otherTop = otherY + otherHalfHeight;
    fx32 otherBottom = otherY - otherHalfHeight;

    if (topLeft >= otherRight && bottomLeft >= otherRight)
        return false;
    if (topRight <= otherLeft && bottomRight <= otherLeft)
        return false;
    if (checkTrapVerticallyInside(top, bottom, otherTop, otherBottom))
        return true;
    if (checkTrapVerticalSlope(topLeft, top, bottomLeft, bottom, otherRight, otherTop) != AFTER_SLOPE
        && checkTrapVerticalSlope(topLeft, top, bottomLeft, bottom, otherRight, otherBottom) != AFTER_SLOPE)
        return false;
    if (checkTrapVerticalSlope(topRight, top, bottomRight, bottom, otherLeft, otherTop) != BEFORE_SLOPE
        && checkTrapVerticalSlope(topRight, top, bottomRight, bottom, otherLeft, otherBottom) != BEFORE_SLOPE)
        return false;
    return true;
}

bool ActiveCollider::checkOtherTrapV(ActiveCollider& a, ActiveCollider& b)
{
    return checkTrapVOther(b, a);
}

u32 ActiveCollider::checkTrapVerticalSlope(fx32 topX, fx32 top, fx32 bottomX, fx32 bottom, fx32 x, fx32 y)
{
    if (top < y || bottom > y)
        return BEYOND_SLOPE;

    Vec2 side(topX - bottomX, top - bottom);
    Vec2 point;
    point.y = y - bottom;
    point.x = FX_Div(FX_Mul(point.y, side.x), side.y);
    return point.x + bottomX < x ? AFTER_SLOPE : BEFORE_SLOPE;
}

bool ActiveCollider::checkTrapVerticallyInside(fx32 top, fx32 bottom, fx32 otherTop, fx32 otherBottom)
{
    return top <= otherTop && bottom >= otherBottom;
}

bool ActiveCollider::checkTrapHOther(ActiveCollider& a, ActiveCollider& b)
{
    if (a.owner == b.owner)
        return false;

    fx32 x = a.getX();
    fx32 otherX = b.getX();
    fx32 halfWidth = a.config.rect.halfWidth;
    fx32 otherHalfWidth = b.config.rect.halfWidth;
    if (MATH_ABS(x - otherX) - (halfWidth + otherHalfWidth) >= 0)
        return false;

    fx32 y = a.getY();
    fx32 leftTop = y + a.trapH.leftTop;
    fx32 leftBottom = y + a.trapH.leftBottom;
    fx32 rightTop = y + a.trapH.rightTop;
    fx32 rightBottom = y + a.trapH.rightBottom;
    fx32 left = x - halfWidth;
    fx32 right = x + halfWidth;
    fx32 otherLeft = otherX - otherHalfWidth;
    fx32 otherRight = otherX + otherHalfWidth;
    fx32 otherTop = b.getY() + b.config.rect.halfHeight;
    fx32 otherBottom = b.getY() - b.config.rect.halfHeight;

    if (leftTop <= otherBottom && rightTop <= otherBottom)
        return false;
    if (leftBottom >= otherTop && rightBottom >= otherTop)
        return false;
    if (checkTrapHorizontallyInside(left, right, otherLeft, otherRight))
        return true;
    if (checkTrapHorizontalSlope(left, leftTop, right, rightTop, otherLeft, otherBottom) != BEFORE_SLOPE
        && checkTrapHorizontalSlope(left, leftTop, right, rightTop, otherRight, otherBottom) != BEFORE_SLOPE)
        return false;
    if (checkTrapHorizontalSlope(left, leftBottom, right, rightBottom, otherLeft, otherTop) != AFTER_SLOPE
        && checkTrapHorizontalSlope(left, leftBottom, right, rightBottom, otherRight, otherTop) != AFTER_SLOPE)
        return false;
    return true;
}

bool ActiveCollider::checkOtherTrapH(ActiveCollider& a, ActiveCollider& b)
{
    return checkTrapHOther(b, a);
}

u32 ActiveCollider::checkTrapHorizontalSlope(fx32 left, fx32 leftY, fx32 right, fx32 rightY, fx32 x, fx32 y)
{
    if (left > x || right < x)
        return BEYOND_SLOPE;

    Vec2 side(right - left, rightY - leftY);
    Vec2 point;
    point.x = x - left;
    point.y = FX_Div(FX_Mul(point.x, side.y), side.x);
    return point.y + leftY < y ? AFTER_SLOPE : BEFORE_SLOPE;
}

bool ActiveCollider::checkTrapHorizontallyInside(fx32 left, fx32 right, fx32 otherLeft, fx32 otherRight)
{
    return left >= otherLeft && right <= otherRight;
}

// A rectangle counts as round here, with its average radius.
bool ActiveCollider::checkRoundRound(ActiveCollider& a, ActiveCollider& b)
{
    if (a.owner == b.owner)
        return false;

    const FxRect& box = a.config.rect;
    const FxRect& otherBox = b.config.rect;
    Vec2 center(a.getX(), a.getY());
    Vec2 otherCenter(b.getX(), b.getY());
    Vec2 distance(otherCenter.x - center.x, otherCenter.y - center.y);
    return distance.length() <= (box.halfWidth + box.halfHeight + otherBox.halfWidth + otherBox.halfHeight) / 2;
}

void ActiveCollider::initSystem()
{
    listTail = NULL;
    listHead = NULL;
    initFunctions(0);
}

u16 ActiveCollider::processAnonymous(const Vec3& position, const AcConfig& config, u8 layerID)
{
    init(static_cast<StageActor*>(Stage::anonymousActor), config, layerID);
    Stage::anonymousActor->position = position;
    return processSingle();
}

u16 ActiveCollider::processSingle()
{
    ActiveCollider* other = listTail;
    collidedGroupsPrev = collidedGroups;
    if (!isOff()) {
        u8 attackID = config.attack;
        u16 groupBit = AC_BIT(config.group);
        u16 attackBit = AC_BIT(attackID);
        u16 detectGroups = config.detectGroups;

        for (; other != NULL; other = other->prev) {
            if (other == this || isOff() || other->isOff())
                continue;
            u16 otherGroupBit = AC_BIT(other->config.group);
            u16 detectAttacks = other->config.detectAttacks;
            if ((detectGroups & otherGroupBit) == 0 || (other->config.detectGroups & groupBit) == 0)
                continue;
            if (!isSameLayer(layerID, other->layerID) || !check(*other))
                continue;

            meet(*other, groupBit, otherGroupBit);
            if (attackID != ATTACK_NONE)
                attack(*other, attackBit, detectAttacks);
            callBack(*other);
            other->callBack(*this);
        }
    }
    return collidedGroups;
}

void ActiveCollider::unlink()
{
    if (!linked)
        return;
    if (prev != NULL)
        prev->next = next;
    else
        listHead = next;
    if (next != NULL)
        next->prev = prev;
    else
        listTail = prev;
    clearLink();
}

void ActiveCollider::link()
{
    if (linked)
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
    linked = true;
}

void ActiveCollider::clearCollision()
{
    collidedGroupsPrev = collidedGroups;
    collidedGroups = 0;
    collidedAttacks = 0;
    collisionFlags = 0;
    collisionState &= ~DONE;
    for (s32 i = 0; i < GROUP_COUNT; i++) {
        intersectionDistX[i] = 0;
        intersectionDistY[i] = 0;
    }
}

void ActiveCollider::rotatePosition(s16 angle, fx32 x, fx32 y)
{
    Vec2 center = rotate(x, y, angle);
    config.rect.x = center.x;
    config.rect.y = center.y;
}

void ActiveCollider::init(StageActor* owner, const AcConfig& config, u8 layerID)
{
    this->owner = owner;
    this->config = config;
    this->layerID = layerID;
    collisionFlags = 0;
    collisionState = 0;
}

void ActiveCollider::clearLink()
{
    prev = NULL;
    next = NULL;
    unkA9 = 0;
    linked = false;
}

ActiveCollider::~ActiveCollider()
{
}

ActiveCollider::ActiveCollider()
{
    clearLink();
    clearCollision();
}
