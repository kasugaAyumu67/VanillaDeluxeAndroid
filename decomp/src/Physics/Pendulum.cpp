#include "Physics/Pendulum.hpp"
#include "Game/Game.hpp"
#include "Game/StageActor.hpp"

#define REACH FX32(4)
#define GRAB_STEP FX32(8)
#define DETACHED_FRAMES 30

Pendulum* Pendulum::listHead;
Pendulum* Pendulum::listTail;

s16 RopePendulum::getAngle()
{
    return angles[0];
}

s16 StraightPendulum::getAngle()
{
    return angle;
}

s16 Pendulum::getAngle()
{
    return 0;
}

void RopePendulum::moveControllers()
{
    for (PendulumController* holder = activeController; holder != NULL; holder = holder->nextController) {
        u8 segment = holder->grabbedSegment;
        fx32 distance = holder->segmentRestore;
        while (lengths[segment] == 0 && segment != 0) {
            segment--;
            distance = holder->grabHeight;
        }
        s16 angle = getSegmentAngle(segment);
        Vec3& position = holder->owner->position;
        position.x = joints[segment].x + FX_Mul(distance, FX_Sin(angle));
        position.y = joints[segment].y - FX_Mul(distance, FX_Cos(angle));
    }
}

bool RopePendulum::update()
{
    joints[0].x = owner->position.x;
    joints[0].y = owner->position.y;
    for (s32 i = 0; i < SEGMENT_COUNT; i++) {
        joints[i + 1].x = joints[i].x + FX_Mul(FX_Sin(angles[i]), lengths[i]);
        joints[i + 1].y = joints[i].y - FX_Mul(FX_Cos(angles[i]), lengths[i]);
    }
    moveControllers();
    dirFlags = 0;
    return false;
}

s16 RopePendulum::getSegmentAngle(s32 segment)
{
    return angles[segment];
}

void RopePendulum::setAngles(s16 angle0, s16 angle1, s16 angle2)
{
    angles[0] = angle0;
    angles[1] = angle1;
    angles[2] = angle2;
}

void RopePendulum::setLengths(fx32 length0, fx32 length1, fx32 length2, const Vec3* scale)
{
    if (scale == NULL) {
        lengths[0] = length0;
        lengths[1] = length1;
        lengths[2] = length2;
    } else {
        lengths[0] = FX_Mul(length0, scale->y);
        lengths[1] = FX_Mul(length1, scale->y);
        lengths[2] = FX_Mul(length2, scale->y);
    }
    length = 0;
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        length += lengths[i];
}

void RopePendulum::init(StageActor* owner_, fx32 length0, fx32 length1, fx32 length2, s16 angle0, s16 angle1,
                        s16 angle2, u8 filterID_, const Vec3* scale, u8 flags_, u8 unk25_)
{
    type = ROPE;
    setLengths(length0, length1, length2, scale);
    setAngles(angle0, angle1, angle2);
    owner = owner_;
    filterID = filterID_;
    flags = flags_;
    unk25 = unk25_;
    update();
}

void StraightPendulum::setAngle(s16 angle_)
{
    angleDiff = angle_ - angle;
    angle = angle_;
}

void StraightPendulum::moveController(PendulumController* controller)
{
    Vec3& position = controller->owner->position;
    position.x = end.x - FX_Mul(controller->grabHeight, FX_Sin(angle));
    position.y = end.y + FX_Mul(controller->grabHeight, FX_Cos(angle));
}

void StraightPendulum::moveControllers()
{
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    for (PendulumController* holder = activeController; holder != NULL; holder = holder->nextController) {
        Vec3& position = holder->owner->position;
        fx32 x = end.x - FX_Mul(holder->grabHeight, sin);
        position.x = (position.x & ~Game::wrapX) + (x & Game::wrapX);           // on the round of the stage where it is
        position.y = end.y + FX_Mul(holder->grabHeight, cos);
    }
}

bool StraightPendulum::update()
{
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    top.x = offset.x + owner->position.x - FX_Mul(topHeight, sin);
    top.y = offset.y + owner->position.y + FX_Mul(topHeight, cos);
    end.x = offset.x + owner->position.x - FX_Mul(endHeight, sin);
    end.y = offset.y + owner->position.y + FX_Mul(endHeight, cos);
    moveControllers();
    dirFlags = 0;
    return false;
}

void StraightPendulum::init(StageActor* owner_, fx32 offsetX, fx32 offsetY, fx32 topHeight_, fx32 endHeight_,
                            s16 angle_, u8 filterID_, const Vec3* scale, u8 flags_, u8 unk25_)
{
    type = STRAIGHT;
    if (scale == NULL) {
        offset.x = offsetX;
        offset.y = offsetY;
        topHeight = topHeight_;
        endHeight = endHeight_;
    } else {
        offset.x = FX_Mul(offsetX, scale->x);
        offset.y = FX_Mul(offsetY, scale->y);
        topHeight = FX_Mul(topHeight_, scale->y);
        endHeight = FX_Mul(endHeight_, scale->y);
    }
    owner = owner_;
    length = topHeight - endHeight;
    angle = angle_;
    filterID = filterID_;
    flags = flags_;
    unk25 = unk25_;
    update();
}

void Pendulum::unlink()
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
    clearLinks();
}

void Pendulum::link()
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

void Pendulum::clearLinks()
{
    prev = NULL;
    next = NULL;
    activeController = NULL;
    linked = false;
    dirFlags = 0;
}

Pendulum::~Pendulum()
{
    unlink();
}

Pendulum::Pendulum()
{
    clearLinks();
}

s16 PendulumController::getAngle()
{
    if (grabbedPendulum == NULL)
        return 0;
    switch (grabbedPendulum->type) {
    case Pendulum::STRAIGHT:
        return grabbedPendulum->getAngle();
    case Pendulum::ROPE: {
        RopePendulum* rope = (RopePendulum*)grabbedPendulum;
        s32 segment = grabbedSegment;
        while (rope->lengths[segment] == 0 && segment != 0)
            segment--;
        return rope->getSegmentAngle(segment);
    }
    }
    return 0;
}

void PendulumController::letGo()
{
    if (grabbedPendulum == NULL)
        return;
    PendulumController* controller = grabbedPendulum->activeController;
    if (controller == this) {
        grabbedPendulum->activeController = nextController;
        grabbedPendulum = NULL;
        return;
    }
    for (; controller != NULL; controller = controller->nextController) {
        if (controller->nextController == this) {
            controller->nextController = nextController;
            grabbedPendulum = NULL;
            return;
        }
    }
}

u32 PendulumController::climbRope(fx32 distance)
{
    RopePendulum* rope = (RopePendulum*)grabbedPendulum;
    grabHeight -= distance;
    u32 result = CLIMBING;
    fx32 height = owner->centerOffset.y * 2;
    fx32 end = rope->length;
    if (!(rope->flags & Pendulum::HELD_AT_END))
        end += owner->centerOffset.y;
    if (grabHeight <= height) {
        grabHeight = height;
        result = rope->flags & Pendulum::FLAG_1 ? AT_TOP_2 : AT_TOP;
    } else if (grabHeight >= end) {
        if (rope->flags & Pendulum::HELD_AT_END) {
            grabHeight = end;
            result = AT_END;
        } else {
            letGo();
            result = LET_GO;
        }
    }

    fx32 rest = grabHeight;
    u8 segment = 0;
    while (segment < RopePendulum::SEGMENT_COUNT - 1 && rest > rope->lengths[segment]) {
        rest -= rope->lengths[segment];
        segment++;
    }
    grabbedSegment = segment;
    segmentRestore = rest;
    return result;
}

u32 PendulumController::climbStraight(fx32 distance)
{
    StraightPendulum* pendulum = (StraightPendulum*)grabbedPendulum;
    grabHeight += distance;
    fx32 top = pendulum->length - owner->centerOffset.y * 2;
    fx32 end = pendulum->flags & Pendulum::HELD_AT_END ? 0 : -owner->centerOffset.y;
    if (grabHeight >= top) {
        grabHeight = top;
        return pendulum->flags & Pendulum::FLAG_1 ? AT_TOP_2 : AT_TOP;
    }
    if (grabHeight <= end) {
        if (pendulum->flags & Pendulum::HELD_AT_END) {
            grabHeight = end;
            return AT_END;
        }
        pendulum->moveController(this);
        letGo();
        return LET_GO;
    }
    return CLIMBING;
}

u32 PendulumController::climb(fx32 distance)
{
    if (grabbedPendulum == NULL)
        return LET_GO;
    static ClimbFunction functions[] = {
        &PendulumController::climbStraight,
        &PendulumController::climbRope
    };
    detachedTimer = DETACHED_FRAMES;
    return (this->*functions[grabbedPendulum->type])(distance);
}

static inline bool inReach(fx32 difference)
{
    return difference <= REACH && difference >= -REACH;
}

bool PendulumController::tryGrabRope(Pendulum* pendulum)
{
    if (filterID != pendulum->filterID)
        return false;
    RopePendulum* rope = (RopePendulum*)pendulum;
    fx32 ownerX = owner->position.x;
    fx32 ownerY = owner->position.y;
    fx32 centerX = owner->centerOffset.x;
    fx32 centerY = owner->centerOffset.y;
    fx32 rest = REACH;                          // in the segment
    fx32 segmentTop = 0;                        // from the top of the rope
    s32 segment = 0;
    for (fx32 distance = REACH; distance <= rope->length - REACH; distance += GRAB_STEP) {
        u16 angle = rope->angles[segment];
        if (rest >= rope->lengths[segment]) {
            rest -= rope->lengths[segment];
            segmentTop += rope->lengths[segment];
            segment++;
            angle += rope->angles[segment];
        }
        const Vec2& joint = rope->joints[segment];
        fx32 y = joint.y - FX_Mul(rest, FX_Cos(angle));
        fx32 differenceX = ownerX - (joint.x + FX_Mul(rest, FX_Sin(angle)));
        if (inReach(differenceX) && (inReach(ownerY + centerY * 2 - y) || inReach(ownerY - y))) {
            Vec2 place(centerX + (joint.x - owner->position.x), centerY + (joint.y - owner->position.y));
            place = rotate(place.x, place.y, -angle);
            grabHeight = segmentTop + (place.y - centerY);
            segmentRestore = place.y - centerY;
            fx32 end = rope->length;
            if (!(rope->flags & Pendulum::HELD_AT_END))
                end += centerY;
            if (grabHeight >= centerY * 2 && grabHeight <= end) {
                rope->addController(this);
                rope->dirFlags |= differenceX < 0 ? Pendulum::GRABBED_FROM_LEFT : Pendulum::GRABBED_FROM_RIGHT;
                grabbedSegment = segment;
                return true;
            }
        }
        rest += GRAB_STEP;
    }
    return false;
}

bool PendulumController::tryGrabStraight(Pendulum* pendulum_)
{
    if (filterID != pendulum_->filterID)
        return false;
    StraightPendulum* pendulum = (StraightPendulum*)pendulum_;
    u16 angle = pendulum->getAngle();
    fx32 ownerX = owner->position.x;
    fx32 ownerY = owner->position.y;
    fx32 centerX = owner->centerOffset.x;
    fx32 centerY = owner->centerOffset.y;
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    fx32 last = pendulum->length - REACH;
    for (fx32 distance = REACH; distance <= last; distance += GRAB_STEP) {
        fx32 y = pendulum->end.y + FX_Mul(distance, cos);
        fx32 differenceX = ownerX - (pendulum->end.x - FX_Mul(distance, sin));
        if (inReach(differenceX) && (inReach(ownerY + centerY * 2 - y) || inReach(ownerY - y))) {
            Vec2 place(centerX + owner->position.x - pendulum->end.x, centerY + owner->position.y - pendulum->end.y);
            place = rotate(place.x, place.y, -angle);
            grabHeight = place.y - centerY;
            fx32 top = pendulum->length - centerY * 2;
            fx32 end = pendulum->flags & Pendulum::HELD_AT_END ? 0 : -centerY;
            if (grabHeight <= top && grabHeight >= end) {
                pendulum->addController(this);
                pendulum->dirFlags |= differenceX < 0 ? Pendulum::GRABBED_FROM_LEFT : Pendulum::GRABBED_FROM_RIGHT;
                return true;
            }
        }
    }
    return false;
}

bool PendulumController::tryGrab(Pendulum* pendulum)
{
    static GrabFunction functions[] = {
        &PendulumController::tryGrabStraight,
        &PendulumController::tryGrabRope
    };
    return (this->*functions[pendulum->type])(pendulum);
}

void PendulumController::update()
{
    if (detachedTimer != 0)
        detachedTimer--;
    if (detachedTimer == 0)
        attachedPendulum = NULL;
}

bool PendulumController::grab()
{
    if (grabbedPendulum != NULL)
        return false;
    for (Pendulum* pendulum = Pendulum::listTail; pendulum != NULL; pendulum = pendulum->prev) {
        if (attachedPendulum != pendulum && tryGrab(pendulum)) {
            attachedPendulum = pendulum;
            grabbedPendulum = attachedPendulum;
            detachedTimer = DETACHED_FRAMES;
            pendulum->velocityX = owner->velH;
            return true;
        }
    }
    return false;
}

void PendulumController::init(StageActor* owner_, u8 filterID_)
{
    owner = owner_;
    filterID = filterID_;
}

void PendulumController::reset()
{
    grabbedPendulum = NULL;
}
