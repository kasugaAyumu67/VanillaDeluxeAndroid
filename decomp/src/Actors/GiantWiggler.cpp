// ov119
#include "Actors/GiantWiggler.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BODY_1 = 0x5DA,
    FILE_BODY_2 = 0x5DB,
    FILE_BODY_3 = 0x5DC,
    FILE_BODY_4 = 0x5DD,
    FILE_BLINK = 0x5E0,
    FILE_HEAD_ANIMATION = 0x5E2,
    FILE_HEAD = 0x5E3
};

enum { BLINK_DELAY = 96 };

#define PART_Z_DISTANCE FX32(32)            // each part is drawn behind the one before
#define NOSE_X FX32(46)
#define NOSE_Y FX32(-2)
#define NOSE_RADIUS FX32(18)
#define CAMERA_DISTANCE FX32(80)            // how far in front of the head the picture ends

const u8 GiantWiggler::humpCooldowns[HUMP_KIND_COUNT] = { 48, 48, 48, 48 };
const s8 GiantWiggler::jumpDurations[HUMP_KIND_COUNT] = { 0, 0, 16, 0 };
const s16 GiantWiggler::humpAngleSteps[HUMP_KIND_COUNT] = { 0x400, 0x480, 0x300, 0 };
const s16 GiantWiggler::launchVelocities[HUMP_KIND_COUNT] = { 0, 0, FX32(5), 0 };
const s16 GiantWiggler::jumpVelocities[HUMP_KIND_COUNT] = { 0, 0, FX32(2), 0 };
const fx32 GiantWiggler::humpHeights[HUMP_KIND_COUNT] = { FX32(14), FX32(38), FX32(62), 0 };
const u32 GiantWiggler::modelFiles[KIND_COUNT] = { FILE_HEAD, FILE_BODY_1, FILE_BODY_2, FILE_BODY_3, FILE_BODY_4 };
const fx32 GiantWiggler::partLengths[KIND_COUNT] = { FX32(50), FX32(48), FX32(46), FX32(46), FX32(46) };
const fx32 GiantWiggler::partRadii[KIND_COUNT] = { FX32(40), FX32(34), FX32(38), FX32(34), FX32(38) };
const AcConfig GiantWiggler::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), 0, 0, activeCallback
};

const ActorProfile GiantWiggler::profile = { GiantWiggler::construct, 0xE0, 0xB2, GiantWiggler::loadResources };

// It is solid from the sides.
void GiantWiggler::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageActor& actor = *other.owner;
    if (actor.actorType != ACTOR_PLAYER)
        return;
    fx32 distance = self.intersectionDistX[GROUP_PLAYER] << 1;
    fx32 width = other.config.rect.halfWidth;
    if (MATH_ABS(distance) <= width)
        return;
    if (distance > 0)
        distance -= width;
    else
        distance += width;
    actor.position.x -= distance;
    if (getDirectionOf(distance) == actor.direction)
        actor.velH = 0;
}

inline FxRect GiantWiggler::getPartBox(s32 part) const
{
    FxRect box;
    if (part == 0) {
        box.x = partOffsets[0].x + FX32(16);
        box.y = partOffsets[0].y + FX32(24);
        box.halfWidth = partRadii[KIND_HEAD] + FX32(16);
        box.halfHeight = partRadii[KIND_HEAD] + FX32(24);
    } else {
        box.x = partOffsets[part].x;
        box.y = partOffsets[part].y;
        box.halfWidth = partRadii[partKinds[part]] + FX32(6);
        box.halfHeight = partRadii[partKinds[part]] + FX32(6);
    }
    return box;
}

bool GiantWiggler::skipRender()
{
    for (s32 i = 0; i < PART_COUNT; i++) {
        partOutsideCamera[i] = false;
        Vec3 place = Vec3::add(partPositions[i], partOffsets[i]);       // nothing uses it, here and below
        if (Stage::isOutsideCamera(position, getPartBox(i), Game::localPlayerID))
            partOutsideCamera[i] = true;
    }
    return false;
}

bool GiantWiggler::isPartFar(s32 part)
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    Vec3 place = Vec3::add(partPositions[part], partOffsets[part]);
    FxRect box = getPartBox(part);
    return Stage::isOutsidePlayerRange(position, box, viewID) || isOutOfView(position, box, viewID);
}

s32 GiantWiggler::onDestroy()
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++)
        platforms[i].unlink();
    StageLayout::backgroundStreams[0] = true;
    return 1;
}

void GiantWiggler::onCleanupResources()
{
}

s32 GiantWiggler::onRender()
{
    for (s32 i = 0; i < PART_COUNT; i++) {
        if (partOutsideCamera[i])
            continue;
        Vec3 place(partPositions[i]);
        place.z -= i * PART_Z_DISTANCE;
        Vec3s angles(rotation);
        wrapPosition(place, &angles, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
        Vec3 size(scale);
        fx32 larger = 0;
        if (partKinds[i] == KIND_HEAD)
            larger = FX32(0.25);
        else if (partKinds[i] & 1)
            larger = FX32(0.1875);
        size.x += larger;
        size.y += larger;
        size.z += larger;
        if (partKinds[i] == KIND_HEAD)
            headModel.drawAt(Game::modelMatrix, &size);
        else
            bodyModels[partKinds[i] - 1].drawAt(Game::modelMatrix, &size);
    }
    return 1;
}

inline void GiantWiggler::updateHump()
{
    if (!(follower.flags & PathFollower::STOPPED) && cooldownB == 0) {
        humpCount++;
        if (humpCount > 2) {
            humpCount = 0;
            humpKind = humpMode == MODE_THIRD_HIGHER ? HUMP_MIDDLE : HUMP_LOW;
        } else {
            humpKind = HUMP_LOW;
        }
        cooldownB = humpCooldowns[humpKind];
        humpAngleStep = humpAngleSteps[humpKind];
    }
    if (follower.update(NULL))
        humpMode = follower.nodeFlags & PATH_NODE_MODE_3 ? MODE_3 : MODE_THIRD_HIGHER;
    position.x = pathPosition.x;
    position.y = pathPosition.y;
    position.z = pathPosition.z;
    humpAngle += humpAngleStep;
    if (humpAngle < 0) {
        humpAngle = 0;
        humpAngleStep = 0;
    }
    if (humpAngle != 0) {
        heightHistory[historyFrame] = FX_Mul(humpHeights[humpKind], FX_Sin(humpAngle)) >> 12;
        humpHistory[historyFrame] = humpKind;
    } else {
        heightHistory[historyFrame] = 0;
        humpHistory[historyFrame] = HUMP_NONE;
    }
}

inline void GiantWiggler::movePart(s32 part, s32 frame)
{
    if (part != 0) {
        partPositions[part].x = partPositions[part - 1].x - partLengths[partKinds[part - 1]];
        partPositions[part].y = getGroundY() + (heightHistory[frame] << 12);
    } else {
        partPositions[0].x = position.x;
        partPositions[0].y = pathPosition.y + (heightHistory[frame] << 12);
    }
    if (swayTimers[part] & 16)
        partPositions[part].y += FX32(0.5);
    else
        partPositions[part].y -= FX32(0.5);
}

static inline void initPlatform(RoundPlatform& platform, StageActor* owner, fx32 radius, fx32 x, fx32 y)
{
    platform.init(owner, radius, x, y, x, y, -0x4000, 0, 0x10000, true);
    platform.modifier = TILE_MODIFIER_NO_SLIDING;
    platform.flags = Platform::CATCH_FROM_BELOW | Platform::KEEP_UPRIGHT;
    platform.link();
}

inline void GiantWiggler::updatePartNear(s32 part)
{
    partWasFar[part] = partFar[part];
    partFar[part] = isPartFar(part);
    if (!partWasFar[part] && partFar[part]) {
        partColliders[part].unlink();
        platforms[part].unlink();
        if (part == 0)
            platforms[PLATFORM_NOSE].unlink();
    } else if (partWasFar[part] && !partFar[part]) {
        const Vec3& offset = partOffsets[part];
        initPlatform(platforms[part], this, partRadii[partKinds[part]], offset.x, offset.y);
        if (part == 0)
            initPlatform(platforms[PLATFORM_NOSE], this, NOSE_RADIUS, offset.x + NOSE_X, offset.y + NOSE_Y);
        partColliders[part].init(this, acConfig, LAYER_FRONT);
        partColliders[part].link();
    }
}

inline void GiantWiggler::updatePlatform(RoundPlatform& platform, fx32 x, fx32 y, s32 frame)
{
    platform.center.x = x;
    platform.center.y = y;
    s32 frameBefore = frame - PART_DELAY;
    if (frameBefore < 0)
        frameBefore += HISTORY_LENGTH;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        StageActor* actor = manager->owner;
        if (actor == NULL)
            continue;
        platform.flags &= ~Platform::MOVE_SIDEWAYS_ONLY;
        u8 kind = humpHistory[frame];
        if (kind != HUMP_HIGH)
            continue;
        s16 height = heightHistory[frame];
        if (height > heightHistory[frameBefore] && height << 12 > humpHeights[kind] >> 1) {
            if (actor->actorType == ACTOR_PLAYER)
                ((Player*)actor)->doTallJump(jumpVelocities[kind], jumpDurations[kind], false, true, 0);
            else
                actor->velocity.y = launchVelocities[kind];
        }
        platform.flags |= Platform::MOVE_SIDEWAYS_ONLY;
    }
    platform.update();
    platform.resolveCollision();
}

bool GiantWiggler::updateMain()
{
    fx32 front = partPositions[0].x + CAMERA_DISTANCE;
    if (front < Stage::viewSides[0].right) {
        if (front > Stage::cameraX[0] + Stage::cameraWidth[0])
            Stage::stageLayout->stopCamera((s16)(front >> 12), CAMERA_RIGHT);
    } else {
        Stage::stageLayout->stopCamera(0, CAMERA_RIGHT);
    }
    updateHump();
    for (s32 i = 0; i < PART_COUNT; i++) {
        swayTimers[i]++;
        s16 frame = historyFrame - i * PART_DELAY;
        if (frame < 0)
            frame += HISTORY_LENGTH;
        movePart(i, frame);
        updatePartNear(i);
        Vec3& offset = partOffsets[i];
        offset = Vec3::sub(partPositions[i], position);
        if (!partFar[i]) {
            updatePlatform(platforms[i], offset.x, offset.y, frame);
            if (i == 0)
                updatePlatform(platforms[PLATFORM_NOSE], offset.x + NOSE_X, offset.y + NOSE_Y, frame);
            fx32 radius = partRadii[partKinds[i]];
            FxRect& box = partColliders[i].config.rect;
            box.x = offset.x;
            box.y = offset.y - radius + FX32(8);
            box.halfWidth = radius;
            box.halfHeight = radius;
            partColliders[i].clearCollision();
        }
        lastPartPositions[i] = partPositions[i];
    }
    headModel.update();
    if (blinkTimer != 0) {
        blinkTimer--;
    } else {
        blinkAnimation.update();
        if (blinkAnimation.finished()) {
            blinkAnimation.setFrame(0);
            blinkTimer = BLINK_DELAY;
        }
    }
    historyFrame++;
    if (historyFrame >= HISTORY_LENGTH)
        historyFrame -= HISTORY_LENGTH;
    return true;
}

s32 GiantWiggler::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    follower.init((u8)(settings & SETTING_PATH_MASK), &pathPosition, &velocity, &velH, 0, false);
    position.x = pathPosition.x;
    position.y = pathPosition.y;
    position.z = pathPosition.z;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.y = directionalRotationY[RIGHT];
    humpKind = HUMP_NONE;
    humpCount = 0;
    humpAngleStep = 0;
    cooldownB = 0;
    historyFrame = 0;
    Stage::stageLayout->stopCamera((s16)((Stage::cameraX[0] + Stage::cameraWidth[0]) >> 12), CAMERA_RIGHT);
    if (follower.nodeFlags & PATH_NODE_MODE_1)
        humpMode = MODE_1;
    else if (follower.nodeFlags & PATH_NODE_MODE_2)
        humpMode = MODE_2;
    else
        humpMode = MODE_THIRD_HIGHER;
    for (s32 i = 0; i < HISTORY_LENGTH; i++) {
        heightHistory[i] = 0;
        humpHistory[i] = HUMP_NONE;
    }
    for (s32 i = 0; i < PART_COUNT; i++) {
        partFar[i] = true;
        if (i % 4 != 0)
            partKinds[i] = i % 4;
        else if (i == 0)
            partKinds[i] = KIND_HEAD;
        else
            partKinds[i] = i == PART_COUNT - 1 ? KIND_TAIL : KIND_BODY_2;
        swayTimers[i] = Net::getRandomBelow(15);
        if (i != 0) {
            partPositions[i].x = partPositions[i - 1].x - partLengths[partKinds[i - 1]];
            partPositions[i].y = getGroundY();
            partPositions[i].z = position.z;
        } else {
            partPositions[i] = position;
            partPositions[i].x += FX32(2);
        }
        lastPartPositions[i] = partPositions[i];
        partOffsets[i] = Vec3::sub(partPositions[i], position);
    }
    collisionType = COLLISION_UNK1;
    return 1;
}

fx32 GiantWiggler::getGroundY()
{
    return -follower.nodes->y << 12;
}

bool GiantWiggler::onPrepareResources()
{
    void* headFile = FS::Cache::getFile(FILE_HEAD);
    if (!headModel.create(headFile, FS::Cache::getFile(FILE_HEAD_ANIMATION), 0, 0, 0))
        return false;
    headModel.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    if (!blinkAnimation.createCtrl(&headModel.renderObj, FS::Cache::getFile(FILE_BLINK), 0, headModel.texture))
        return false;
    blinkAnimation.init(0, FrameCtrl::ONCE, FX32(0.5), 0);
    blinkTimer = 0;
    for (s32 i = 0; i < BODY_MODEL_COUNT; i++) {
        if (!bodyModels[i].create(FS::Cache::getFile(modelFiles[KIND_BODY_1 + i]), 0, 0))
            return false;
    }
    return true;
}

bool GiantWiggler::loadResources()
{
    for (s32 i = 0; i < KIND_COUNT; i++)
        FS::Cache::loadFile(modelFiles[i], false);
    FS::Cache::loadFile(FILE_HEAD_ANIMATION, false);
    FS::Cache::loadFile(FILE_BLINK, false);
    return true;
}

Object* GiantWiggler::construct()
{
    return new GiantWiggler;
}
