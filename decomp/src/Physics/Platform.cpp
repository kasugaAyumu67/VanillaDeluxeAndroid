#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Physics/Platform.hpp"
#include "Physics/PlatformMgr.hpp"

Platform* Platform::listHead;
Platform* Platform::listTail;

void RoundPlatform::func5()
{
}

void RoundPlatform::resolveCollision()
{
    Vec2 step;
    if (carryMode == CARRY_BY_STEP) {
        step.x = owner->position.x - owner->lastPosition.x;
        step.y = owner->position.y - owner->lastPosition.y;
        for (PlatformMgr* manager = managers; manager != NULL; manager = manager->next) {
            if ((manager->flags & PlatformMgr::NOT_CARRIED) != 0)
                continue;
            Vec3* position = manager->linkedPosition;
            position->x += step.x;
            if ((flags & MOVE_SIDEWAYS_ONLY) == 0)
                position->y += step.y;
        }
    } else {
        s16 turned = angle - lastAngle;
        for (PlatformMgr* manager = managers; manager != NULL; manager = manager->next) {
            if ((manager->flags & PlatformMgr::NOT_CARRIED) != 0)
                continue;
            Vec3* position = manager->linkedPosition;
            step = rotate(manager->roundOffset.x, manager->roundOffset.y, turned);
            position->x = step.x + middle.x;
            if ((flags & MOVE_SIDEWAYS_ONLY) == 0)
                position->y = step.y + middle.y;
        }
    }
}

void RoundPlatform::update()
{
    const Vec3& position = owner->position;
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    lastStart = middle;
    middle.x = position.x + center.x + FX_Mul(centerFromPivot.x, cos) - FX_Mul(centerFromPivot.y, sin);
    middle.y = position.y + center.y + FX_Mul(centerFromPivot.x, sin) + FX_Mul(centerFromPivot.y, cos);

    s16 rightAngle = angle - arcRight;
    pointEnd.x = middle.x + FX_Mul(radius, FX_Cos(rightAngle));
    pointEnd.y = middle.y + FX_Mul(radius, FX_Sin(rightAngle));
    s16 leftAngle = rightAngle + arcLength;
    pointStart.x = middle.x + FX_Mul(radius, FX_Cos(leftAngle));
    pointStart.y = middle.y + FX_Mul(radius, FX_Sin(leftAngle));

    resolveCollision();
    managers = NULL;
    status = 0;
    lastAngle = angle;
}

void RoundPlatform::init(StageActor* owner, fx32 radius, fx32 centerX, fx32 centerY, fx32 pivotX, fx32 pivotY, s16 angle,
                         s32 arcRight, s32 arcLeft, bool outside)
{
    this->owner = owner;
    this->radius = radius;
    center.x = centerX;
    center.y = centerY;
    centerFromPivot.x = centerX - pivotX;
    centerFromPivot.y = centerY - pivotY;
    this->angle = angle;
    this->arcRight = arcRight;
    arcLength = arcRight + arcLeft;
    if (arcLength > 0x10000)
        arcLength = 0x10000;
    this->outside = outside;
    if (!outside)
        type = PLATFORM_ROUND_INSIDE;
    hasPivot = false;
    if (centerFromPivot.x != 0 || centerFromPivot.y != 0)
        hasPivot = true;
    lastAngle = angle;
    update();
}

RoundPlatform::RoundPlatform()
{
    type = PLATFORM_ROUND;
}

void DeformingPlatform::func5()
{
}

void DeformingPlatform::update()
{
    const Vec3& position = owner->position;
    lastStart = pointStart;
    pointStart.x = start.x + position.x;
    pointStart.y = start.y + position.y;
    pointEnd.x = end.x + position.x;
    pointEnd.y = end.y + position.y;
    pointStep.x = pointEnd.x - pointStart.x;
    pointStep.y = pointEnd.y - pointStart.y;
    angle = FX_Atan2Idx(pointStep.y, pointStep.x);

    bendPoint1Abs.x = pointStart.x + bendPoint1.x;
    bendPoint1Abs.y = pointStart.y + bendPoint1.y + FX_Div(FX_Mul(bendPoint1.x, pointStep.y), pointStep.x);
    fx32 middle = bendPoint2.x - bendPoint1.x;
    bendPoint2Abs.x = bendPoint1Abs.x + middle;
    bendPoint2Abs.y = bendPoint1Abs.y + bendPoint2.y - bendPoint1.y + FX_Div(FX_Mul(middle, pointStep.y), pointStep.x);

    managers = NULL;
    status = 0;
    rise = pointStart.y - lastStart.y;
}

void DeformingPlatform::setPoints(const Vec2& a, const Vec2& b)
{
    if (a.x < b.x) {
        start = a;
        end = b;
    } else {
        start = b;
        end = a;
    }
}

void DeformingPlatform::init(StageActor* owner, const Vec2& a, const Vec2& b, const Vec2& bendPoint1,
                             const Vec2& bendPoint2)
{
    this->owner = owner;
    setPoints(Vec2(a), Vec2(b));
    this->bendPoint1 = bendPoint1;
    this->bendPoint2 = bendPoint2;
    update();
    length = pointStep.length();
}

DeformingPlatform::DeformingPlatform()
{
    type = PLATFORM_DEFORMING;
}

void SegmentPlatform::update()
{
    const Vec3& position = owner->position;
    lastStart = pointStart;
    fx32 x = position.x & Game::wrapX;
    pointStart.x = start.x + x;
    pointStart.y = start.y + position.y;
    pointEnd.x = end.x + x;
    pointEnd.y = end.y + position.y;
    pointStep.x = pointEnd.x - pointStart.x;
    pointStep.y = pointEnd.y - pointStart.y;
    angle = FX_Atan2Idx(pointStep.y, pointStep.x);

    resolveCollision();
    managers = NULL;
    status = 0;
    rise = pointStart.y - lastStart.y;
}

void SegmentPlatform::setPoints(fx32 ax, fx32 ay, fx32 bx, fx32 by)
{
    if (ax < bx) {
        start.x = ax;
        start.y = ay;
        end.x = bx;
        end.y = by;
    } else {
        start.x = bx;
        start.y = by;
        end.x = ax;
        end.y = ay;
    }
}

void SegmentPlatform::setPoints(Vec2* a, Vec2* b)
{
    if (a->x < b->x) {
        start = *a;
        end = *b;
    } else {
        start = *b;
        end = *a;
    }
}

void SegmentPlatform::init(StageActor* owner, fx32 ax, fx32 ay, fx32 bx, fx32 by)
{
    this->owner = owner;
    setPoints(ax, ay, bx, by);
    update();
    length = pointStep.length();
}

void SegmentPlatform::init(StageActor* owner, const Vec2& a, const Vec2& b)
{
    this->owner = owner;
    Vec2 pointA(a);
    Vec2 pointB(b);
    setPoints(&pointA, &pointB);
    update();
    length = pointStep.length();
}

SegmentPlatform::SegmentPlatform()
{
    type = PLATFORM_SEGMENT;
}

void RotatingPlatform::update()
{
    const Vec3& position = owner->position;
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    lastStart = pointStart;
    fx32 x = position.x & Game::wrapX;
    pointEnd.x = x + center.x + FX_Mul(right, cos) - FX_Mul(height, sin);
    pointEnd.y = position.y + center.y + FX_Mul(right, sin) + FX_Mul(height, cos);
    pointStart.x = x + center.x + FX_Mul(left, cos) - FX_Mul(height, sin);
    pointStart.y = position.y + center.y + FX_Mul(left, sin) + FX_Mul(height, cos);
    pointStep.x = pointEnd.x - pointStart.x;
    pointStep.y = pointEnd.y - pointStart.y;

    resolveCollision();
    managers = NULL;
    status = 0;
    rise = pointStart.y - lastStart.y;
}

void RotatingPlatform::setBase(fx32 left, fx32 right)
{
    this->left = left;
    this->right = right;
    length = this->right - this->left;
}

void RotatingPlatform::setLeft(fx32 left)
{
    this->left = left;
    length = right - this->left;
}

void RotatingPlatform::setRight(fx32 right)
{
    this->right = right;
    length = this->right - left;
}

void RotatingPlatform::setHeight(fx32 height, fx32 scale)
{
    this->height = FX_Mul(height, scale);
}

void RotatingPlatform::init(StageActor* owner, const RotatingPlatformInfo& info, const Vec3* scale)
{
    this->owner = owner;
    if (scale == NULL) {
        center.x = info.x;
        center.y = info.y;
        height = info.height;
        right = info.right;
        left = info.left;
    } else {
        center.x = FX_Mul(info.x, scale->x);
        center.y = FX_Mul(info.y, scale->y);
        height = FX_Mul(info.height, scale->y);
        right = FX_Mul(info.right, scale->x);
        left = FX_Mul(info.left, scale->x);
    }
    angle = info.angle;
    layerID = info.layerID;
    length = right - left;
    update();
}

void RotatingPlatform::init(StageActor* owner, fx32 x, fx32 y, fx32 height, fx32 right, fx32 left, s16 angle, u8 layerID,
                            const Vec3* scale)
{
    this->owner = owner;
    if (scale == NULL) {
        center.x = x;
        center.y = y;
        this->height = height;
        this->right = right;
        this->left = left;
    } else {
        center.x = FX_Mul(x, scale->x);
        center.y = FX_Mul(y, scale->y);
        this->height = FX_Mul(height, scale->y);
        this->right = FX_Mul(right, scale->x);
        this->left = FX_Mul(left, scale->x);
    }
    this->angle = angle;
    this->layerID = layerID;
    length = this->right - this->left;
    update();
}

RotatingPlatform::RotatingPlatform()
{
    type = PLATFORM_ROTATING;
}

void Platform::func5()
{
}

void Platform::resolveCollision()
{
    Vec2 step(pointStart.x - lastStart.x, pointStart.y - lastStart.y);
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    for (PlatformMgr* manager = managers; manager != NULL; manager = manager->next) {
        if ((manager->flags & PlatformMgr::NOT_CARRIED) != 0)
            continue;
        Vec3* position = manager->linkedPosition;
        if (carryMode == CARRY_BY_STEP) {
            if ((manager->flags & PlatformMgr::NOT_CARRIED_SIDEWAYS) == 0)
                position->x += step.x;
            if ((flags & MOVE_SIDEWAYS_ONLY) == 0)
                position->y += step.y;
        } else {
            fx32 x = pointStart.x + FX_Mul(manager->distance, cos);
            fx32 y = pointStart.y + FX_Mul(manager->distance, sin);
            if ((manager->flags & PlatformMgr::NOT_CARRIED_SIDEWAYS) == 0)
                position->x = (position->x & ~Game::wrapX) + (x & Game::wrapX);
            if ((flags & MOVE_SIDEWAYS_ONLY) == 0)
                position->y = y;
        }
    }
}

void Platform::update()
{
}

void Platform::unlink()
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
    reset();
}

void Platform::link()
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

void Platform::reset()
{
    prev = NULL;
    next = NULL;
    managers = NULL;
    carryMode = CARRY_ON_SURFACE;
    linked = false;
}

Platform::~Platform()
{
    unlink();
}

Platform::Platform()
{
    reset();
    flags = 0;
}
