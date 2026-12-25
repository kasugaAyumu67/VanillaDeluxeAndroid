// ov047
#include "Actors/Dorrie.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { OBJECT_DORRIE = 0x4F };
enum { FILE_DORRIE_ANIMATIONS = 0x4F4, FILE_DORRIE = 0x4F5 };
enum { SFX_DORRIE_SWIM = 0xF1 };

enum { NODE_HEAD = 4 };
enum { PATH_ALWAYS = 0xFF };                // of SETTING_NODE

enum { ANIMATION_HEAD_UP, ANIMATION_RAISE, ANIMATION_LOWER, ANIMATION_HEAD_DOWN };
enum { BLEND_TIME = 10 };                   // frames, also of the next one

enum { POUND_TIME = 300 };
enum { BOB_STEP = 0x200, SWAY_STEP = 0x200, SWAY_ANGLE = 0x800, TAIL_SLOPE = 0x1800 };

const s16 Dorrie::sideAngles[2] = { 0x4000, -0x4000 };
const u32 Dorrie::wakeParticles[SIZE_COUNT] = { 27, 26, 26, 26 };
const fx32 Dorrie::scales[SIZE_COUNT] = { FX32(0.625), FX32(1), FX32(1.125), FX32(1.5) };

const RotatingPlatformInfo Dorrie::backPlatforms[2] = {
    { 0, 0, FX32(36.5), FX32(44), FX32(-16), 0, 0 },
    { 0, 0, FX32(36.5), FX32(16), FX32(-44), 0, 0 }
};

const Dorrie::StateFunction Dorrie::stateFunctions[STATE_COUNT] = {
    &Dorrie::waitForEventState,
    &Dorrie::turnState,
    &Dorrie::waitForPlayerState,
    &Dorrie::swimState
};

const ActorProfile Dorrie::profile = { construct, OBJECT_DORRIE, 0x5E, loadResources };

Dorrie::~Dorrie()
{
}

void Dorrie::Path::updateVelocity(const fx32* speedFactor)
{
    fx32 factor = FX32(1);
    if (speedFactor != NULL)
        factor = *speedFactor;
    if (nodes == NULL)
        return;
    const StagePathNode& node = nodes[lastNode];
    fx32 wantedSpeed = node.speed;
    fx32 step = node.accel;
    if (factor != FX32(1)) {
        wantedSpeed = FX_Mul(wantedSpeed, factor);
        step = FX32(0.0625);
    }
    if (step == 0)
        *speed = wantedSpeed;
    else if (*speed < wantedSpeed)
        *speed = MATH_MIN(*speed + step, wantedSpeed);
    else
        *speed = MATH_MAX(*speed - step, wantedSpeed);
    velocity->x = FX_Mul(*speed, FX_Cos(angle));
    velocity->y = FX_Mul(*speed, FX_Sin(angle));
    velocity->z = 0;
}

void Dorrie::placeNeckAndTail()
{
    const Platform& back = turningPlatforms[BACK];
    const Platform& head = turningPlatforms[HEAD];
    Vec2 left;
    Vec2 right;
    Vec2 way;

    // The neck goes from the head to the back, and an eighth farther into the back.
    if (direction != 0) {
        left.x = head.pointEnd.x - position.x - FX32(1);
        left.y = head.pointEnd.y - position.y;
        right.x = back.pointStart.x - position.x;
        right.y = back.pointStart.y - position.y;
        way.x = FX_Mul(right.x - left.x, FX32(1.125));
        way.y = FX_Mul(right.y - left.y, FX32(1.125));
        right.x = left.x + way.x;
        right.y = left.y + way.y;
    } else {
        left.x = back.pointEnd.x - position.x;
        left.y = back.pointEnd.y - position.y;
        right.x = head.pointStart.x - position.x + FX32(1);
        right.y = head.pointStart.y - position.y;
        way.x = FX_Mul(left.x - right.x, FX32(1.125));
        way.y = FX_Mul(left.y - right.y, FX32(1.125));
        left.x = right.x + way.x;
        left.y = right.y + way.y;
    }
    segmentPlatforms[NECK].setPoints(&left, &right);

    // The tail goes down from the back.
    if (direction != 0) {
        left.x = back.pointEnd.x - position.x;
        left.y = back.pointEnd.y - position.y;
        way = rotate(FX_Mul(scale.x, FX32(64)), 0, -TAIL_SLOPE);
        right.x = way.x + left.x;
        right.y = way.y + left.y;
    } else {
        right.x = back.pointStart.x - position.x;
        right.y = back.pointStart.y - position.y;
        way = rotate(FX_Mul(scale.x, FX32(-64)), 0, TAIL_SLOPE);
        left.x = way.x + right.x;
        left.y = way.y + right.y;
    }
    segmentPlatforms[TAIL].setPoints(&left, &right);
}

void Dorrie::placeHead()
{
    Vec3 place(Vec3::sub(headPosition, position));
    RotatingPlatform& head = turningPlatforms[HEAD];
    fx32 right;
    fx32 left;
    if (direction != 0) {
        right = place.x + FX_Mul(scale.x, FX32(6));
        left = place.x - FX_Mul(scale.x, FX32(34));
    } else {
        right = place.x + FX_Mul(scale.x, FX32(34));
        left = place.x - FX_Mul(scale.x, FX32(6));
    }
    head.height = place.y + FX_Mul(scale.x, FX32(8.952));
    head.setRight(right);
    head.setLeft(left);
}

bool Dorrie::loadResources()
{
    FS::Cache::loadFile(FILE_DORRIE, false);
    FS::Cache::loadFile(FILE_DORRIE_ANIMATIONS, false);
    return true;
}

void Dorrie::swimState()
{
    path.update(&speedFactor);
    if (!(path.flags & PathFollower::WAITS)) {
        SND::playSFXContinuous(SFX_DORRIE_SWIM, &position);
        Vec3 place(position);
        if (noWakeY < pathPosition.y) {
            place.y = Stage::liquidPosition[Game::localPlayerID] + FX32(8);
            wakeEmitter = Particle::Handler::runEmitter(wakeEmitter, wakeParticles[size], place, NULL, NULL, NULL,
                                                        NULL);
        }
    }

    if (poundTimer != 0) {
        poundTimer--;
        if (poundTimer == 0) {
            speedFactor = FX32(1);
            headRequests |= RAISE_AFTER_POUND;
        }
    } else {
        for (s32 i = 0; i < PLATFORM_COUNT; i++) {
            if (platforms[i]->status & Platform::GROUND_POUNDED) {
                unk710 = 0x8000;
                unk722 = 0x8000;
                headRequests |= LOWER_BY_POUND;
                speedFactor = FX32(2);
                poundTimer = POUND_TIME;
                break;
            }
        }
    }

    if (path.nodeFlags & PATH_NODE_LOWERS_HEAD) {
        headRequests |= LOWER_BY_PATH;
        pathLowersHead = true;
    } else if (path.nodeFlags & PATH_NODE_RAISES_HEAD) {
        headRequests |= RAISE_BY_PATH;
        pathLowersHead = false;
    }

    if (headRequests & (LOWER_BY_PATH | LOWER_BY_POUND)) {
        if (headDown != true) {
            // Halfway up it goes back the way it came.
            if (headState == HEAD_RAISING) {
                model.pushAnimation(ANIMATION_RAISE, BLEND_TIME, FrameCtrl::ONCE, FX32(-0.5),
                                    model.frameController.getFrame());
            } else {
                model.pushAnimation(ANIMATION_LOWER, BLEND_TIME, FrameCtrl::ONCE, FX32(0.5), 0);
            }
            headState = HEAD_LOWERING;
            headDown = true;
        }
        headRequests &= ~(LOWER_BY_PATH | LOWER_BY_POUND);
    }
    if (headRequests & (RAISE_BY_PATH | RAISE_AFTER_POUND)) {
        if (headDown) {
            // Only when neither the path nor a ground pound keeps it down.
            bool raises = false;
            if ((headRequests & RAISE_BY_PATH) && poundTimer == 0)
                raises = true;
            if ((headRequests & RAISE_AFTER_POUND) && !pathLowersHead)
                raises = true;
            if (raises) {
                if (headState == HEAD_LOWERING) {
                    model.pushAnimation(ANIMATION_LOWER, BLEND_TIME, FrameCtrl::ONCE, FX32(-0.5),
                                        model.frameController.getFrame());
                } else {
                    model.pushAnimation(ANIMATION_RAISE, BLEND_TIME, FrameCtrl::ONCE, FX32(0.5), 0);
                }
                headState = HEAD_RAISING;
                headDown = false;
            }
        }
        headRequests &= ~(RAISE_BY_PATH | RAISE_AFTER_POUND);
    }

    model.update();
    if (!model.finished())
        return;
    if (headState == HEAD_LOWERING) {
        headState = HEAD_IS_DOWN;
        model.pushAnimation(ANIMATION_HEAD_DOWN, BLEND_TIME, FrameCtrl::LOOPING, FX32(0.5), 0);
    } else if (headState == HEAD_RAISING) {
        headState = HEAD_IS_UP;
        model.pushAnimation(ANIMATION_HEAD_UP, BLEND_TIME, FrameCtrl::LOOPING, FX32(0.5), 0);
    }
}

void Dorrie::waitForPlayerState()
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++) {
        for (PlatformMgr* manager = platforms[i]->managers; manager != NULL; manager = manager->next) {
            if (manager->owner->actorType == ACTOR_PLAYER)
                state = STATE_SWIM;
        }
    }
}

void Dorrie::turnState()
{
    if (Math::lerp(rotation.y, sideAngles[direction], 8, 0x100, 0x10) != 0)
        return;
    for (s32 i = 0; i < 2; i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            player->leaveTransition();
    }
    state = STATE_SWIM;
    for (s32 i = 0; i < PLATFORM_COUNT; i++)
        platforms[i]->link();
}

void Dorrie::waitForEventState()
{
    if ((Stage::events & eventMask) != 0)
        state = STATE_TURN;
}

bool Dorrie::updateMain()
{
    offset.y = FX_Mul(FX_Sin(bobAngle), FX32(2));
    bobAngle += BOB_STEP;

    // It sways while it swims, and to the end of that when it stops.
    if ((swayAngle & 0x7FFF) != 0 || (state == STATE_SWIM && !(path.flags & PathFollower::WAITS))) {
        rotation.y = sideAngles[direction] + FX_Mul(FX_Sin(swayAngle), SWAY_ANGLE);
        swayAngle += SWAY_STEP;
    }
    (this->*stateFunctions[state])();

    position = Vec3::add(pathPosition, offset);
    placeHead();
    for (s32 i = 0; i < TURNING_COUNT; i++)
        turningPlatforms[i].follow();
    placeNeckAndTail();                     // from where those two are now
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        segmentPlatforms[i].follow();
    destroyInactive(2);
    return true;
}

s32 Dorrie::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    place.y += FX32(8);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::rotateY(Game::modelMatrix, angle.y);
    model.drawAt(Game::modelMatrix, &scale);
    model.getNodePosition(NODE_HEAD, headPosition);
    model.getNodePosition(3, unk6C8);
    model.getNodePosition(8, unk6D8);
    return 1;
}

void Dorrie::onCleanupResources()
{
}

s32 Dorrie::onDestroy()
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++) {
        if (platforms[i] != NULL)
            platforms[i]->unlink();
    }
    return 1;
}

bool Dorrie::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_DORRIE);
    return model.create(modelFile, FS::Cache::getFile(FILE_DORRIE_ANIMATIONS), 0, 0, 0);
}

s32 Dorrie::onCreate()
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++)
        platforms[i] = NULL;
    u32 startNode = settings & SETTING_NODE;
    if (startNode != PATH_ALWAYS && Game::checkpointCollected == (startNode == 0))
        return 0;
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;

    model.pushAnimation(ANIMATION_HEAD_UP, BLEND_TIME, FrameCtrl::LOOPING, FX32(0.5), 0);
    direction = (settings & SETTING_DIRECTION) >> 24;
    size = (settings & SETTING_SIZE) >> 20;
    scale.x = scale.y = scale.z = scales[size];
    headPosition = position;
    pathPosition = headPosition;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    bobAngle = 0;
    swayAngle = 0;
    headState = HEAD_IS_UP;
    headDown = false;
    headRequests = 0;
    pathLowersHead = false;
    speedFactor = FX32(1);
    poundTimer = 0;
    wakeEmitter = 0;
    path.init((settings & SETTING_PATH) >> 28, &pathPosition, &velocity, &velH, startNode, false);
    position = pathPosition;
    noWakeY = position.y - FX32(8);

    turningPlatforms[BACK].init(this, backPlatforms[direction], &scale);
    turningPlatforms[HEAD].init(this, 0, 0, 0, 0, 0, 0, 0, NULL);
    for (s32 i = 0; i < SEGMENT_COUNT; i++)
        segmentPlatforms[i].init(this, 0, 0, 0, 0);
    segmentPlatforms[NECK].type = PLATFORM_SEGMENT_STEEP;
    segmentPlatforms[NECK].flags = Platform::CATCH_RISING;
    segmentPlatforms[TAIL].carryMode = Platform::CARRY_BY_STEP;
    placeHead();
    placeNeckAndTail();
    platforms[0] = &turningPlatforms[BACK];
    platforms[1] = &turningPlatforms[HEAD];
    platforms[2] = &segmentPlatforms[NECK];
    platforms[3] = &segmentPlatforms[TAIL];
    platforms[0]->flags |= Platform::EXACT_LEFT | Platform::EXACT_RIGHT;
    platforms[1]->flags |= Platform::EXACT_LEFT;
    platforms[2]->flags |= Platform::EXACT_LEFT | Platform::EXACT_RIGHT;
    platforms[3]->flags |= Platform::EXACT_RIGHT;
    for (s32 i = 0; i < PLATFORM_COUNT; i++)
        platforms[i]->modifier = TILE_MODIFIER_NO_SLIDING;

    if (Stage::spawningEvents == 0 || (Stage::events & Stage::spawningEvents) != 0) {
        rotation.y = sideAngles[direction];
        state = STATE_WAIT_FOR_PLAYER;
        for (s32 i = 0; i < PLATFORM_COUNT; i++)
            platforms[i]->link();
    } else {
        rotation.y = 0;
        state = STATE_WAIT_FOR_EVENT;
    }
    return 1;
}

Object* Dorrie::construct()
{
    return new Dorrie;
}
