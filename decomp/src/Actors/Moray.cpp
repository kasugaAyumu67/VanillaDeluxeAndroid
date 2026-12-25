// ov079
#include "Actors/Moray.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x592,
    FILE_MODEL = 0x593,
    FILE_BIG_ANIMATION = 0x594,
    FILE_BIG_MODEL = 0x595
};

enum ModelAnimation {
    ANIMATION_SEARCH,
    ANIMATION_SWIM,
    ANIMATION_SWIM_START,
    ANIMATION_ATTACK_LEFT,
    ANIMATION_ATTACK_RIGHT,
    ANIMATION_WAIT
};
enum { ANIMATION_SWIM_BIG = 0 };

enum {                                      // of the models
    NODE_SMALL_HEAD = 5,
    NODE_FIN_1 = 2,
    NODE_FIN_2,
    NODE_FIN_3,
    NODE_FIN_4,
    NODE_FIN_5,
    NODE_NECK,
    NODE_HEAD_1,
    NODE_HEAD_3,
    NODE_HEAD_2,
    NODE_MOUTH_1,
    NODE_MOUTH_3,
    NODE_MOUTH_2
};

enum {
    SFX_SWIM_BIG = 0x92,
    SFX_BITE = 0x95
};

enum {                                      // the big one's ActiveCollider::sharedData
    PART_HEAD,
    PART_BODY
};

#define DETECTED_GROUPS (AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL))
#define DETECTED_ATTACKS (AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL))

#define SCALE FX32(0.84375)
#define SCALE_Z FX32(0.5625)

#define ANIMATION_SPEED FX32(0.5)
#define HURT_COOLDOWN 120                   // frames
#define BITE_PAUSE 128
#define BITE_DISTANCE_X FX32(112)
#define BITE_DISTANCE_Y FX32(64)

#define CHASE_DISTANCE FX32(256)
#define NEAR_DISTANCE FX32(32)
#define CHASE_ACCEL_Y FX32(0.0625)
#define CHASE_SPEED_Y FX32(0.5)
#define KEEP_DISTANCE_Y 256                 // pixels

#define DEFEAT_ACCEL FX32(-0.0625)
#define DEFEAT_SPEED FX32(-1)

const s16 Moray::rotationsY[2] = { 0x4000, -0x4000 };
const fx32 Moray::startOffsetsX[2] = { FX32(64), FX32(64) };
const fx32 Moray::sensorsX[2] = { FX32(144), FX32(144) };
const fx32 Moray::hitboxOffsetsX[2] = { FX32(2), FX32(-2) };
const fx32 Moray::defeatVelocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 Moray::farSpeeds[2] = { FX32(2.125), FX32(-2.125) };
const fx32 Moray::slowFarSpeeds[2] = { FX32(1.375), FX32(-1.375) };
const fx32 Moray::nearSpeeds[2] = { FX32(0.375), FX32(-0.375) };
const fx32 Moray::slowNearSpeeds[2] = { FX32(0.25), FX32(-0.25) };
const fx32 Moray::chaseSpeeds[2] = { FX32(1), FX32(-1) };
const fx32 Moray::slowChaseSpeeds[2] = { FX32(0.75), FX32(-0.75) };
const fx32 Moray::swimSpeeds[2] = { FX32(0.5), FX32(-0.5) };
const fx32 Moray::bigStartOffsetsX[2] = { FX32(-256), FX32(256) };
const fx32 Moray::bumpVelocitiesX[2] = { FX32(2), FX32(-2) };
const AcConfig Moray::acConfig = {
    { FX32(2), FX32(2), FX32(92), FX32(8) }, GROUP_ENTITY, ATTACK_NONE, DETECTED_GROUPS, DETECTED_ATTACKS, 0,
    StageEntity::damagePlayerCallback
};
const AcConfig Moray::partAcConfig = {
    { 0, 0, 0, 0 }, GROUP_ENTITY, ATTACK_NONE, DETECTED_GROUPS, DETECTED_ATTACKS, 0, StageEntity::damagePlayerCallback
};

const ActorProfile Moray::profile = { Moray::construct, 0x4B, 0x57, Moray::loadResources };
const ActorProfile BigMoray::profile = { BigMoray::construct, 0x4C, 0x58, Moray::loadResources };

static inline s16 absAngle(s16 angle) { return angle < 0 ? -angle : angle; }

bool Moray::skipRender()
{
    if (type == TYPE_BIG) {
        isOutsideCamera = false;
        FxRect box = getBoxAround(activeSize);
        if (Stage::isOutsideCamera(position, box, Game::localPlayerID))
            isOutsideCamera = true;
        return false;
    }
    return StageEntity::skipRender();
}

s32 Moray::onDestroy()
{
    if (type == TYPE_BIG) {
        head1Collider.unlink();
        head2Collider.unlink();
        head3Collider.unlink();
        mouth1Collider.unlink();
        mouth2Collider.unlink();
        mouth3Collider.unlink();
        neckCollider.unlink();
        body1Collider.unlink();
        body2Collider.unlink();
        body3Collider.unlink();
        body4Collider.unlink();
    }
    return 1;
}

void Moray::onCleanupResources()
{
}

void Moray::postRender3D()
{
    if (type == TYPE_BIG) {
        model.getNodePosition(NODE_FIN_1, fin1Position);
        model.getNodePosition(NODE_FIN_2, fin2Position);
        model.getNodePosition(NODE_FIN_3, fin3Position);
        model.getNodePosition(NODE_FIN_4, fin4Position);
        model.getNodePosition(NODE_FIN_5, fin5Position);
        model.getNodePosition(NODE_NECK, neckPosition);
        model.getNodePosition(NODE_HEAD_1, head1Position);
        model.getNodePosition(NODE_HEAD_2, head2Position);
        model.getNodePosition(NODE_HEAD_3, head3Position);
        model.getNodePosition(NODE_MOUTH_1, mouth1Position);
        model.getNodePosition(NODE_MOUTH_2, mouth2Position);
        model.getNodePosition(NODE_MOUTH_3, mouth3Position);
    } else {
        model.getNodePosition(NODE_SMALL_HEAD, smallHeadPosition);
    }
}

// The big one's nodes are needed even when it isn't in the picture.
void Moray::preRender3D()
{
    if (type != TYPE_BIG)
        return;
    if (isOutsideCamera & 1)
        model.renderObj.flag |= NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW;
    else
        model.renderObj.flag &= ~NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW;
}

bool Moray::updateMain()
{
    updateState();
    if (type == TYPE_BIG) {
        if (!hasZone) {
            destroyInactive(0);
        } else {
            s32 distanceX;
            s32 distanceY;
            getClosestPlayer(&distanceX, &distanceY);
            if (MATH_ABS(distanceY) >= KEEP_DISTANCE_Y)
                destroyInactive(0);
        }
        head1Collider.clearCollision();
        head2Collider.clearCollision();
        head3Collider.clearCollision();
        mouth1Collider.clearCollision();
        mouth2Collider.clearCollision();
        mouth3Collider.clearCollision();
        neckCollider.clearCollision();
        body1Collider.clearCollision();
        body2Collider.clearCollision();
        body3Collider.clearCollision();
        body4Collider.clearCollision();
    } else {
        destroyInactive(0);
    }
    return true;
}

inline void Moray::initHeadCollider(ActiveCollider& collider, FxRect& box, fx32 radius)
{
    box.x = 0;
    box.y = 0;
    box.halfWidth = radius;
    box.halfHeight = radius;
    collider.init(this, partAcConfig, 0);
    collider.config.rect = box;
    collider.shape = ActiveCollider::ROUND;
    collider.sharedData = PART_HEAD;
    collider.link();
}

inline void Moray::initBodyCollider(ActiveCollider& collider)
{
    collider.init(this, partAcConfig, 0);
    collider.shape = ActiveCollider::TRAPEZOID_H;
    collider.trapH.leftTop = segmentCorners.leftTop;
    collider.trapH.leftBottom = segmentCorners.leftBottom;
    collider.trapH.rightTop = segmentCorners.rightTop;
    collider.trapH.rightBottom = segmentCorners.rightBottom;
    collider.sharedData = PART_BODY;
    collider.link();
}

s32 Moray::onCreate()
{
    u32 bits = settings;
    isSlow = bits >> SETTING_SLOW_SHIFT & 0xF;
    direction = bits >> SETTING_LEFTWARDS_SHIFT & 1;
    hasZone = bits >> SETTING_HAS_ZONE_SHIFT & 0xF;
    type = id == OBJECT_BIG ? TYPE_BIG : bits & SETTING_TYPE;
    if ((type == TYPE_SWIMS || type == TYPE_BIG) && !hasZone && direction == RIGHT)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;

    if (direction != RIGHT)
        position.z = FX32(64);
    if (type == TYPE_BIG) {
        position.z = FX32(192);
        scale.x = FX32(0.25);
        scale.y = FX32(3.9375);
        scale.z = FX32(2.6015625);
        activeSize.x = 720;
        activeSize.y = 128;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 0;
        renderSize.y = 0;
        position.x += bigStartOffsetsX[direction];
        zoneID = bits >> SETTING_ZONE_ID_SHIFT;
        hasZone = bits >> SETTING_HAS_ZONE_SHIFT & 0xF;
        sideSensor.flags = CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_THROUGH_BROKEN
            | CollisionMgr::SENSOR_BREAK_SOUND | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_LINE;
        sideSensor.top = FX32(-36);
        sideSensor.bottom = FX32(60);
        sideSensor.x = sensorsX[direction];
        collisionMgr.init(this, NULL, NULL, &sideSensor, NULL);
    } else {
        if (type == TYPE_SWIMS)
            position.x += startOffsetsX[direction];
        scale.x = SCALE;
        scale.y = SCALE;
        scale.z = SCALE_Z;
        activeSize.x = 160;
        activeSize.y = 64;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 0;
        renderSize.y = 0;
    }

    activeCollider.init(this, acConfig, 0);
    hitbox.x = FX_Mul(scale.x, FX32(2));
    hitbox.y = FX_Mul(scale.y, FX32(2));
    hitbox.halfWidth = FX_Mul(scale.x, FX32(92));
    hitbox.halfHeight = FX_Mul(scale.y, FX32(8));
    hitboxShift = -FX_Mul(scale.z, 6);
    hitboxWidening = FX_Mul(scale.z, 22);
    unkE08 = 0;
    baseHalfWidth = 0;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(6);
    renderOffset.x = 0;
    renderOffset.y = 0;
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    unkE20 = 0;
    startX = position.x;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    isInvincible = false;

    if (type == TYPE_SWIMS || type == TYPE_BIG) {
        rotation.y = rotationsY[direction];
        if (type == TYPE_BIG) {
            if (hasZone)
                switchState(&Moray::waitState);
            else
                switchState(&Moray::chaseState);
            forceRender = true;
            initHeadCollider(head1Collider, head1Box, FX32(46));
            initHeadCollider(head2Collider, head2Box, FX32(24));
            initHeadCollider(head3Collider, head3Box, FX32(46));
            initHeadCollider(mouth1Collider, mouth1Box, FX32(24));
            initHeadCollider(mouth2Collider, mouth2Box, FX32(24));
            initHeadCollider(mouth3Collider, mouth3Box, FX32(24));
            segmentCorners.leftTop = 0;
            segmentCorners.leftBottom = 0;
            segmentCorners.rightTop = 0;
            segmentCorners.rightBottom = 0;
            initBodyCollider(neckCollider);
            initBodyCollider(body1Collider);
            initBodyCollider(body2Collider);
            initBodyCollider(body3Collider);
            initBodyCollider(body4Collider);
            isInvincible = true;
        } else {
            switchState(&Moray::swimState);
            activeCollider.link();
        }
    } else {
        baseHalfWidth = FX32(12);
        rotation.y = 0;
        hitboxShift = -FX_Mul(scale.z, 5);
        hitbox.y = FX_Mul(scale.y, FX32(-2));
        hitbox.halfHeight = FX_Mul(scale.y, FX32(12));
        switchState(&Moray::lurkState);
        activeCollider.link();
    }
    hitbox.x = FX_Mul(hitboxShift, rotation.y << 12);
    hitbox.halfWidth = baseHalfWidth + FX_Mul(hitboxWidening, absAngle(rotation.y) << 12);
    activeCollider.config.rect = hitbox;
    return 1;
}

bool Moray::onPrepareResources()
{
    if (id == OBJECT_BIG) {
        void* modelFile = FS::Cache::getFile(FILE_BIG_MODEL);
        return model.create(modelFile, FS::Cache::getFile(FILE_BIG_ANIMATION), 0, 0, 0);
    }
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Moray::updateDefeated()
{
    Math::stepFx<s16>(rotation.z, -0x8000, 0x400);
    if (velocity.y < 0)
        Math::stepFx<s16>(rotation.x, -0x1000, 0x2A);
    updateVerticalVelocity();
    applyVelocity();
    model.update();
    destroyInactive(0);
    return true;
}

bool Moray::biteState()
{
    if (updateStep == 0) {
        updateStep++;
        if (getHorizontalDirectionToPlayer(position) != RIGHT)
            model.init(ANIMATION_ATTACK_RIGHT, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        else
            model.init(ANIMATION_ATTACK_LEFT, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        SND::playSFX(SFX_BITE, &position);
    } else if (updateStep != -1) {
        fx32 reach = smallHeadPosition.x - startX;
        position.x = startX + (reach >> 2);
        hitbox.x = smallHeadPosition.x - position.x + (reach >> 2);
        if (model.finished() == true) {
            switchState(&Moray::lurkState);
            waitTimer = BITE_PAUSE;
        }
        activeCollider.config.rect = hitbox;
        model.update();
    }
    return true;
}

bool Moray::lurkState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        waitTimer = 0;
    } else if (updateStep != -1) {
        if (waitTimer != 0)
            waitTimer--;
        if (waitTimer == 0) {
            s32 unused[2];
            closestPlayer = getClosestPlayer(&unused[0], &unused[1]);
            Vec3 place(closestPlayer->position);
            fx32 distanceX = place.x - position.x;
            distanceX = MATH_ABS(distanceX);
            fx32 distanceY = place.y - position.y;
            distanceY = MATH_ABS(distanceY);
            if (distanceX <= BITE_DISTANCE_X && distanceY <= BITE_DISTANCE_Y) {
                direction = RIGHT;
                if (place.x - position.x < 0)
                    direction = LEFT;
                switchState(&Moray::biteState);
            }
        }
        model.update();
    }
    return true;
}

bool Moray::chaseState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SWIM_BIG, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = isSlow ? slowChaseSpeeds[direction] : chaseSpeeds[direction];
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        if (cooldownA == 0) {
            Vec3 place(Game::getLocalPlayer()->position);
            if (direction == RIGHT) {
                fx32 distance = place.x - head1Position.x;
                distance = MATH_ABS(distance);
                if (distance >= CHASE_DISTANCE) {
                    velocity.x = isSlow ? slowFarSpeeds[direction] : farSpeeds[direction];
                    velocity.y = 0;
                } else if (position.x + NEAR_DISTANCE >= place.x) {
                    velocity.x = isSlow ? slowNearSpeeds[direction] : nearSpeeds[direction];
                    if (neckPosition.y >= place.y) {
                        velocity.y -= CHASE_ACCEL_Y;
                        if (velocity.y <= -CHASE_SPEED_Y)
                            velocity.y = -CHASE_SPEED_Y;
                    } else {
                        velocity.y += CHASE_ACCEL_Y;
                        if (velocity.y >= CHASE_SPEED_Y)
                            velocity.y = CHASE_SPEED_Y;
                    }
                } else {
                    velocity.x = isSlow ? slowChaseSpeeds[direction] : chaseSpeeds[direction];
                    velocity.y = 0;
                }
            }
            applyVelocity();
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (hasZone)
            restartAfterZone();
        playSwimSound();
        placeColliders();
        model.update();
    }
    return true;
}

bool Moray::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SWIM_BIG, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
    } else if (updateStep != -1) {
        u8 playersInZone = 0;
        if (Game::getPlayerCount() == 1) {
            if (isPlayerInStartZone(Game::getLocalPlayer(), zoneID))
                playersInZone++;
        } else {
            if (isPlayerInStartZone(Game::getPlayer(0), zoneID))
                playersInZone++;
            if (isPlayerInStartZone(Game::getPlayer(1), zoneID))
                playersInZone++;
        }
        if (playersInZone != 0)
            switchState(&Moray::chaseState);
        placeColliders();
        model.update();
    }
    return true;
}

bool Moray::swimState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = swimSpeeds[direction];
    } else if (updateStep != -1) {
        applyVelocity();
        if (hasZone)
            turnAtEdge(Game::getLocalPlayer()->linkedPlayerID);
        playSwimSound();
        model.update();
    }
    return true;
}

void Moray::playSwimSound()
{
    fx32 frame = (model.frameController.currentFrame + FX32(1)) & ~0xFFF;
    if (frame != FX32(6) && frame != FX32(25) && frame != FX32(46) && frame != FX32(66))
        return;
    if (lastSoundFrame == frame)
        return;
    if (isInvincible) {
        if (direction == RIGHT)
            SND::playSFX(SFX_SWIM_BIG, &head1Position);
        else
            SND::playSFX(SFX_SWIM_BIG, &position);
    }
    lastSoundFrame = frame;
}

bool Moray::isPlayerInStartZone(Player* player, u8 zone)
{
    if (isPlayerInZone(*player, zone))
        return true;
    Rectangle<fx32> rect;
    StageZone::get(zone, &rect);
    fx32 x = player->position.x;
    fx32 y = player->position.y;
    return rect.x <= x && x <= rect.x + rect.width && rect.y >= y && y >= rect.y - rect.height;
}

bool Moray::restartAfterZone()
{
    Rectangle<fx32> rect;
    StageZone::get(zoneID, &rect);
    fx32 right = rect.x + rect.width;
    fx32 halfWidth = activeSize.x << 11;
    bool isOut = false;
    if (direction != RIGHT) {
        if (position.x + halfWidth <= rect.x)
            isOut = true;
    } else {
        if (position.x - halfWidth >= right)
            isOut = true;
    }
    if (isOut) {
        position.x = startX;
        return true;
    }
    return false;
}

void Moray::turnAtEdge(s32 playerID)
{
    if (!isBehindEdge(playerID))
        return;
    direction ^= 1;
    rotation.y = rotationsY[direction];
    velocity.x = swimSpeeds[direction];
    position.z = direction != RIGHT ? 0 : FX32(128);
    updateHitbox();
}

bool Moray::isBehindEdge(s32 playerID)
{
    bool isOut = false;
    if (direction != RIGHT) {
        if (Stage::cameraX[playerID] >= position.x + (activeSize.x << 11))
            isOut = true;
    } else {
        if (Stage::cameraX[playerID] + Stage::cameraWidth[playerID] <= position.x - (activeSize.x << 11))
            isOut = true;
    }
    return isOut;
}

inline void Moray::placeHead(ActiveCollider& collider, FxRect& box, const Vec3& node)
{
    box.x = node.x - position.x;
    box.y = node.y - position.y;
    collider.config.rect = box;
}

inline void Moray::placeBody(ActiveCollider& collider)
{
    collider.config.rect = segmentBox;
    collider.trapH.leftTop = segmentCorners.leftTop;
    collider.trapH.leftBottom = segmentCorners.leftBottom;
    collider.trapH.rightTop = segmentCorners.rightTop;
    collider.trapH.rightBottom = segmentCorners.rightBottom;
}

void Moray::placeColliders()
{
    placeHead(head1Collider, head1Box, head1Position);
    placeHead(head2Collider, head2Box, head2Position);
    placeHead(head3Collider, head3Box, head3Position);
    placeHead(mouth1Collider, mouth1Box, mouth1Position);
    placeHead(mouth2Collider, mouth2Box, mouth2Position);
    placeHead(mouth3Collider, mouth3Box, mouth3Position);
    setSegment(neckPosition, fin1Position, FX32(38), FX32(36), FX32(30), FX32(28));
    placeBody(neckCollider);
    setSegment(fin1Position, fin2Position, FX32(30), FX32(28), FX32(26), FX32(28));
    placeBody(body1Collider);
    setSegment(fin2Position, fin3Position, FX32(26), FX32(28), FX32(24), FX32(28));
    placeBody(body2Collider);
    setSegment(fin3Position, fin4Position, FX32(24), FX32(28), FX32(24), FX32(28));
    placeBody(body3Collider);
    setSegment(fin4Position, fin5Position, FX32(24), FX32(28), FX32(18), FX32(16));
    placeBody(body4Collider);
}

void Moray::setSegment(const Vec3& front, const Vec3& back, fx32 aboveFront, fx32 belowFront, fx32 aboveBack,
                       fx32 belowBack)
{
    fx32 frontX = front.x - position.x;
    fx32 frontY = front.y - position.y;
    fx32 backX = back.x - position.x;
    fx32 backY = back.y - position.y;
    fx32 halfWidth;
    fx32 halfHeight;
    if (direction == RIGHT) {
        halfHeight = (frontY - backY) >> 1;
        halfWidth = (frontX - backX) >> 1;
        segmentBox.x = backX + halfWidth;
        segmentBox.y = backY + halfHeight;
        segmentCorners.leftTop = aboveBack - halfHeight;
        segmentCorners.leftBottom = -(belowBack + halfHeight);
        segmentCorners.rightTop = frontY + aboveFront - segmentBox.y;
        segmentCorners.rightBottom = frontY - belowFront - segmentBox.y;
    } else {
        halfHeight = (backY - frontY) >> 1;
        halfWidth = (backX - frontX) >> 1;
        segmentBox.x = frontX + halfWidth;
        segmentBox.y = frontY + halfHeight;
        segmentCorners.leftTop = aboveFront - halfHeight;
        segmentCorners.leftBottom = -(belowFront + halfHeight);
        segmentCorners.rightTop = backY + aboveBack - segmentBox.y;
        segmentCorners.rightBottom = backY - belowBack - segmentBox.y;
    }
    segmentBox.halfWidth = MATH_ABS(halfWidth);
    segmentBox.halfHeight = MATH_ABS(halfHeight);
}

void Moray::updateHitbox()
{
    hitbox.x = hitboxOffsetsX[direction] + FX_Mul(hitboxShift, rotation.y << 12);
    hitbox.halfWidth = baseHalfWidth + FX_Mul(hitboxWidening, absAngle(rotation.y) << 12);
    activeCollider.config.rect = hitbox;
}

void Moray::onBlueShellHit()
{
    if (!isInvincible)
        knockOut();
}

void Moray::onStarmanHit()
{
    if (!isInvincible)
        knockOut();
}

void Moray::onBlockHit()
{
}

void Moray::onFireballHit()
{
}

void Moray::onMegaHit()
{
    if (!isInvincible) {
        knockOut();
        if (type == TYPE_BITES) {
            collisionDirection = direction;
            StageEntity::onStarmanHit();
            rotation.y = 0;
            accelV = DEFEAT_ACCEL;
            targetVelocity.y = DEFEAT_SPEED;
            velocity.x = 0;
            activeCollider.unlink();
        }
        Game::addMegaDestructionScore(linkedPlayerID, 10);
        return;
    }
    if (collisionData != PART_HEAD)
        return;
    bumpPlayer();
    cooldownA = HURT_COOLDOWN;
}

void Moray::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isUnhurtable())
        return;
    if (!isInvincible) {
        if (player.getShellState() == SHELL_IDLE)
            return;
        if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
            cooldownA = HURT_COOLDOWN;
        return;
    }
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        cooldownA = HURT_COOLDOWN;
}

void Moray::bumpPlayer()
{
    Vec2 bump(bumpVelocitiesX[getHorizontalDirectionToPlayer(position)], FX32(2));
    Game::getPlayer(Game::localPlayerID)->tryBump(bump);
}

void Moray::knockOut()
{
    if (type != TYPE_SWIMS)
        return;
    collisionDirection = direction;
    StageEntity::onStarmanHit();
    accelV = DEFEAT_ACCEL;
    targetVelocity.y = DEFEAT_SPEED;
    velocity.x = defeatVelocitiesX[direction ^ 1];
    activeCollider.unlink();
}

bool Moray::updateState()
{
    if (!isSet(updateFunction))
        switchState(&Moray::swimState);
    return (this->*updateFunction)();
}

bool Moray::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool Moray::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_BIG_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BIG_ANIMATION, false);
    return true;
}

Moray::~Moray()
{
}

Moray::Moray()
{
}

Object* BigMoray::construct()
{
    return new BigMoray;
}

Object* Moray::construct()
{
    return new Moray;
}
