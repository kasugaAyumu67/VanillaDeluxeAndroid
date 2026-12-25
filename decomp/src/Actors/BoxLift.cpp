// ov010
#include "Actors/BoxLift.hpp"
#include "Actors/LiftPath.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const s16 VerticalBoxLift::speeds[2] = { FX32(1), FX32(0.5) };
const s16 HorizontalBoxLift::speeds[2] = { FX32(1), FX32(0.5) };

const ActorProfile VerticalBoxLift::profile = { VerticalBoxLift::construct, 0xA5, 0xCC, BoxLiftBase::loadResources };
const ActorProfile HorizontalBoxLift::profile167 = {
    HorizontalBoxLift::construct167, 0xA7, 0xCE, BoxLiftBase::loadResources
};
const ActorProfile HorizontalBoxLift::profile = {
    HorizontalBoxLift::construct, 0xA6, 0xCD, BoxLiftBase::loadResources
};

void BoxLiftBase::setSize(u32 width, u32 height)
{
    // The corners are a tile wide and half a tile high.
    picture.setup(width - 2, height - 1, 0);
}

s32 BoxLiftBase::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = 0;
    return 1;
}

bool BoxLiftBase::onPrepareResources()
{
    return picture.load();
}

bool BoxLiftBase::loadResources()
{
    BoxPicture::loadFiles();
    return true;
}

s32 BoxLift::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 BoxLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool BoxLift::updateMain()
{
    collider.updatePosition();
    destroyInactive(0);
    return true;
}

s32 BoxLift::onCreate()
{
    if (!BoxLiftBase::onCreate())
        return 0;
    renderFunction = &BoxLift::renderBox;
    u32 bits = settings;
    u32 tilesX = (bits & SETTING_WIDTH) + 1;
    s32 tilesY = 1 << ((bits & SETTING_HEIGHT) >> 12);
    if (tilesX < 2)
        tilesX = 2;
    setSize(tilesX, tilesY);

    fx32 width = tilesX * TILE_SIZE;
    fx32 halfHeight = tilesY * (TILE_SIZE / 2);
    halfWidth = width >> 1;
    position.y -= halfHeight;
    centerOffset.x = halfWidth;
    centerOffset.y = 0;
    centerOffset.z = 0;
    collider.initEx(this, FX32(1), halfHeight, width - FX32(2), FX32(1) - halfHeight, topCallback, bottomCallback,
                    sideCallback, 0, LAYER_ANY, NULL);
    collider.link();
    return 1;
}

void BoxLift::renderBox()
{
    Vec3 place = position;
    place.x = toWholePixels(place.x + halfWidth);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place);
}

void BoxLift::renderNothing()
{
}

void BoxLift::sideCallback(StageActor& self, StageActor& other)
{
    BoxLift& lift = (BoxLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType != ACTOR_STAGE_ENTITY)
        return;
    if (other.position.x < lift.position.x + lift.halfWidth)
        other.sidesPushed |= StageActor::PUSHED_FROM_RIGHT;
    else
        other.sidesPushed |= StageActor::PUSHED_FROM_LEFT;
}

void BoxLift::bottomCallback(StageActor& self, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= StageActor::PUSHED_FROM_ABOVE;
    } else if (other.actorType == ACTOR_PLAYER) {
        if (self.velocity.y < 0)
            ((Player&)other).sidesPushed |= Player::PUSHED_DOWN;
    }
}

void BoxLift::topCallback(StageActor& self, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= StageActor::PUSHED_FROM_BELOW;
    } else if (other.actorType == ACTOR_PLAYER) {
        if (self.velocity.y > 0)
            ((Player&)other).sidesPushed |= Player::PUSHED_UP;
    }
}

bool VerticalBoxLift::updateMain()
{
    updateState(NULL);
    BoxLift::updateMain();
    return true;
}

s32 VerticalBoxLift::onCreate()
{
    if (!BoxLift::onCreate())
        return 0;
    spawnY = position.y;
    u32 bits = settings;
    s32 distance = LiftPath::getDistance(bits);
    viewOffset.x = 64;
    viewOffset.y = 0;
    activeSize.x = 128;
    activeSize.y = distance * 32 + 128;
    renderSize.x = 128;
    renderSize.y = distance * 32 + 128;
    startsBackward = LiftPath::isBackward(bits);
    backward = LiftPath::isBackward(bits);
    LiftPath::setEnds(ends, bits);
    ends[0] += position.y;
    ends[1] += position.y;
    speed = speeds[LiftPath::isSlow(bits)];
    updateFunction = NULL;
    needsEvent = bits & LiftPath::SETTING_EVENT;
    if (needsEvent)
        switchState(&VerticalBoxLift::hiddenState, NULL);
    else
        switchState(&VerticalBoxLift::moveState, NULL);
    return 1;
}

bool VerticalBoxLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &BoxLift::renderBox;
        collider.link();
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep == -1) {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else {
        fx32 step;
        position.y = LiftPath::move(position.y, ends, backward, speed, step);
        velocity.y = step;
        if (needsEvent && !(Stage::events & eventMask))
            switchState(&VerticalBoxLift::hiddenState, NULL);
    }
    return true;
}

bool VerticalBoxLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &BoxLift::renderNothing;
        position.y = spawnY;
        backward = startsBackward;
        collider.unlink();
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&VerticalBoxLift::moveState, NULL);
    }
    return true;
}

bool VerticalBoxLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool VerticalBoxLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* VerticalBoxLift::construct()
{
    return new VerticalBoxLift;
}

bool HorizontalBoxLift::skipRender()
{
    if (forceRender || updateStateID == UPDATE_CARRIED)
        return false;
    Vec3 place = position;
    place.x += offset;
    return Stage::isOutsideCamera(place, viewBox, Game::localPlayerID);
}

s32 HorizontalBoxLift::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 HorizontalBoxLift::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool HorizontalBoxLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    // The collider moves within the object.
    Vec2 origin = collider.originPoint;
    Vec2 end = collider.endPoint;
    origin.x = offset + FX32(1);
    end.x = offset + colliderRight;
    collider.initRect(origin, end, NULL);
    centerOffset.x = halfWidth + offset;
    centerOffset.y = 0;
    centerOffset.z = 0;
    collider.updatePosition();
    return true;
}

s32 HorizontalBoxLift::onCreate()
{
    if (!BoxLiftBase::onCreate())
        return 0;
    u32 bits = settings;
    u32 tilesX = (bits & SETTING_WIDTH) + 1;
    s32 tilesY = 1 << ((bits & SETTING_HEIGHT) >> 12);
    if (tilesX < 2)
        tilesX = 2;
    setSize(tilesX, tilesY);

    fx32 width = tilesX * TILE_SIZE;
    fx32 halfHeight = tilesY * (TILE_SIZE / 2);
    halfWidth = width >> 1;
    position.y -= halfHeight;
    viewBox.x = halfWidth;
    viewBox.y = 0;
    viewBox.halfWidth = halfWidth;
    viewBox.halfHeight = halfHeight;
    offset = 0;
    centerOffset.x = halfWidth;
    centerOffset.y = 0;
    centerOffset.z = 0;
    colliderRight = width - FX32(2);
    collider.initEx(this, FX32(1), halfHeight, colliderRight, FX32(1) - halfHeight, topCallback, bottomCallback,
                    sideCallback, 0, LAYER_ANY, NULL);
    collider.optionFlag = Collider::MOVE_WITH_SIZE;
    if (bits & SETTING_FLAT_GROUND)
        collider.optionFlag |= Collider::FLAT_GROUND;
    collider.link();

    startDirection = LiftPath::isBackward(bits);
    direction = LiftPath::isBackward(bits);
    LiftPath::setEnds(ends, bits);
    speed = speeds[LiftPath::isSlow(bits)];
    step = 0;
    renderFunction = &HorizontalBoxLift::renderBox;
    updateFunction = NULL;
    needsEvent = bits & LiftPath::SETTING_EVENT;
    if (needsEvent)
        switchState(&HorizontalBoxLift::hiddenState, NULL);
    else
        switchState(&HorizontalBoxLift::moveState, NULL);
    return 1;
}

bool HorizontalBoxLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &HorizontalBoxLift::renderBox;
        collider.link();
    } else if (updateStep != -1) {
        fx32 newStep;
        offset = LiftPath::move(offset, ends, direction, speed, newStep);
        step = newStep;
        if (needsEvent && !(Stage::events & eventMask))
            switchState(&HorizontalBoxLift::hiddenState, NULL);
    }
    return true;
}

bool HorizontalBoxLift::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &HorizontalBoxLift::renderNothing;
        offset = 0;
        step = 0;
        direction = startDirection;
        collider.unlink();
    } else if (updateStep != -1) {
        if (Stage::events & eventMask)
            switchState(&HorizontalBoxLift::moveState, NULL);
    }
    return true;
}

void HorizontalBoxLift::renderBox()
{
    Vec3 place = position;
    place.x += offset;
    place.x = toWholePixels(place.x + halfWidth);
    place.y = toWholePixels(place.y);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(place);
}

void HorizontalBoxLift::renderNothing()
{
}

void HorizontalBoxLift::sideCallback(StageActor& self, StageActor& other)
{
    HorizontalBoxLift& lift = (HorizontalBoxLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        if (other.position.x < lift.getMiddle())
            other.sidesPushed |= StageActor::PUSHED_FROM_RIGHT;
        else
            other.sidesPushed |= StageActor::PUSHED_FROM_LEFT;
    } else if (other.actorType == ACTOR_PLAYER) {
        if (other.position.x < lift.getMiddle()) {
            if (lift.step < 0)
                ((Player&)other).sidesPushed |= Player::PUSHED_LEFT;
        } else {
            if (lift.step > 0)
                ((Player&)other).sidesPushed |= Player::PUSHED_RIGHT;
        }
    }
}

void HorizontalBoxLift::bottomCallback(StageActor&, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY)
        other.sidesPushed |= StageActor::PUSHED_FROM_ABOVE;
}

void HorizontalBoxLift::topCallback(StageActor&, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY)
        other.sidesPushed |= StageActor::PUSHED_FROM_BELOW;
}

bool HorizontalBoxLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool HorizontalBoxLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* HorizontalBoxLift::construct167()
{
    return new HorizontalBoxLift;
}

Object* HorizontalBoxLift::construct()
{
    return new HorizontalBoxLift;
}
