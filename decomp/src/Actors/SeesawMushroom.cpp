// ov090
#include "Actors/SeesawMushroom.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum { SFX_TURN = 0x12F };

#define SURFACE_HEIGHT FX32(62)         // from the middle, around which it turns
#define EDGE_WIDTH FX32(14)
#define SLOPE_WIDTH 0x14330
#define SLOPE_ANGLE 0x12E4
#define NO_SLOPE_ANGLE 0x1800           // when it is that steep its lower slope isn't any steeper

#define LEVEL_WIDTH FX32(4)             // to each side of the middle, where players don't turn it
#define MAX_TURN_ACCEL 0xC0
#define MAX_TURN_SPEED 0x180
#define MAX_ANGLE 0x3000
#define STEEPEST_ANGLE 0x2C00           // where it goes back to at once
#define STEEP_ANGLE 0x2000              // of a platform, for PLATFORM_ROTATING_STEEP
#define SOUND_ANGLE 0x100               // it only makes a sound when it is turned farther

enum {
    WALL_STOP_TIME = 4,
    STEEPEST_STOP_TIME = 0
};

const ActorProfile SeesawMushroom::profile = { SeesawMushroom::construct, 0xBE, 0xEC, SeesawMushroom::loadResources };

s32 SeesawMushroom::onDestroy()
{
    platforms.unlink();
    return 1;
}

s32 SeesawMushroom::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(pictureOrigin, angle);
    return 1;
}

bool SeesawMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    s32 accel = getTorque();
    s32 returnTorque = getReturnTorque();
    if (accel == 0)
        accel = returnTorque;
    else if ((accel ^ returnTorque) >= 0)       // the same direction
        accel += returnTorque;
    if (accel < -MAX_TURN_ACCEL)
        accel = -MAX_TURN_ACCEL;
    else if (accel > MAX_TURN_ACCEL)
        accel = MAX_TURN_ACCEL;
    turnSpeed += accel;
    if (angle > -1 && angle < 1 && turnSpeed > -1 && turnSpeed < 1) {
        turnSpeed = 0;
        angle = 0;
    }
    if (stopTimer != 0) {
        turnSpeed = 0;
        stopTimer--;
    }
    if (turnSpeed > MAX_TURN_SPEED)
        turnSpeed = MAX_TURN_SPEED;
    else if (turnSpeed < -MAX_TURN_SPEED)
        turnSpeed = -MAX_TURN_SPEED;
    angle += turnSpeed;
    if (angle < -MAX_ANGLE)
        angle = -MAX_ANGLE;
    else if (angle > MAX_ANGLE)
        angle = MAX_ANGLE;
    placePlatforms(angle);
    platforms.follow();
    if ((angle < -SOUND_ANGLE && turnSpeed < 0) || (angle > SOUND_ANGLE && turnSpeed > 0))
        SND::playSFXContinuous(SFX_TURN, &position);
    return true;
}

s32 SeesawMushroom::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    u32 middles = (settings & SETTING_WIDTH) >> 4;
    picture.setup(middles);
    position.y -= SeesawMushroomPicture::LENGTH;
    pictureOrigin.x = position.x;
    pictureOrigin.y = position.y;
    pictureOrigin.z = position.z;
    pictureOrigin.y += SeesawMushroomPicture::LENGTH / 2;
    halfWidth = middles * FX32(16) + EDGE_WIDTH;
    platforms.init(this, SeesawMushroomPicture::LENGTH / 2, SURFACE_HEIGHT, halfWidth, SLOPE_WIDTH, 0);
    platforms.platforms[MushroomPlatforms::TOP].type = PLATFORM_ROTATING_STEEP;
    platforms.platforms[MushroomPlatforms::RIGHT].type = PLATFORM_ROTATING_STEEP;
    platforms.platforms[MushroomPlatforms::LEFT].type = PLATFORM_ROTATING_STEEP;
    center.x = 0;
    center.y = SeesawMushroomPicture::LENGTH / 2;
    placePlatforms(0);
    platforms.link();
    turnSpeed = 0;
    angle = 0;
    stopTimer = 0;
    return 1;
}

s32 SeesawMushroom::getTorque()
{
    s32 torque = 0;
    RotatingPlatform* end = platforms.platforms + MushroomPlatforms::COUNT;
    for (RotatingPlatform* platform = platforms.platforms; platform < end; platform++) {
        for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
            StageActor* rider = manager->owner;
            if (rider->actorType != ACTOR_PLAYER)
                continue;
            if (((Player*)rider)->collisionFlag & (Player::TOUCHES_WALL_LEFT | Player::TOUCHES_WALL_RIGHT)) {
                stopTimer = WALL_STOP_TIME;
                return 0;
            }
            fx32 distance = rider->position.x - position.x;
            if (distance < 0)
                distance = MATH_MIN(distance + LEVEL_WIDTH, 0);
            else
                distance = MATH_MAX(distance - LEVEL_WIDTH, 0);
            torque -= FX_Mul(distance, FX32(1)) >> 12;
        }
    }
    return torque;
}

s32 SeesawMushroom::getReturnTorque() const
{
    return ((s16)-angle >> 2) - turnSpeed;
}

static inline u8 getPlatformType(s16 angle)
{
    return angle < -STEEP_ANGLE || angle > STEEP_ANGLE ? PLATFORM_ROTATING_STEEP : PLATFORM_ROTATING;
}

void SeesawMushroom::placePlatforms(u16 newAngle)
{
    RotatingPlatform& top = platforms.platforms[MushroomPlatforms::TOP];
    RotatingPlatform& right = platforms.platforms[MushroomPlatforms::RIGHT];
    RotatingPlatform& left = platforms.platforms[MushroomPlatforms::LEFT];
    s16 slope = newAngle;
    bool canSlide = false;
    top.angle = slope;
    top.type = getPlatformType(slope);
    if (stopTimer == 0) {
        if (slope >= -STEEPEST_ANGLE && slope <= STEEPEST_ANGLE) {
            top.modifier = TILE_MODIFIER_NONE;
            canSlide = true;
        } else {
            stopTimer = STEEPEST_STOP_TIME;
            if (slope < -STEEPEST_ANGLE)
                angle = -STEEPEST_ANGLE;
            else if (slope > STEEPEST_ANGLE)
                angle = STEEPEST_ANGLE;
        }
    }

    fx16 sin = FX_Sin(newAngle);
    fx16 cos = FX_Cos(newAngle);
    fx32 upX = -FX_Mul(SURFACE_HEIGHT, sin);
    fx32 upY = FX_Mul(SURFACE_HEIGHT, cos);
    right.center.x = FX_Mul(halfWidth, cos) + upX + center.x;
    right.center.y = FX_Mul(halfWidth, sin) + upY + center.y;
    s16 rightAngle = slope >= -NO_SLOPE_ANGLE ? (s16)(newAngle - SLOPE_ANGLE) : slope;
    right.type = getPlatformType(rightAngle);
    right.angle = rightAngle;
    if (canSlide)
        right.modifier = TILE_MODIFIER_NONE;

    left.center.x = FX_Mul(-halfWidth, cos) + upX + center.x;
    left.center.y = FX_Mul(-halfWidth, sin) + upY + center.y;
    s16 leftAngle = slope <= NO_SLOPE_ANGLE ? (s16)(newAngle + SLOPE_ANGLE) : slope;
    left.type = getPlatformType(leftAngle);
    left.angle = leftAngle;
    if (canSlide)
        left.modifier = TILE_MODIFIER_NONE;
}

bool SeesawMushroom::onPrepareResources()
{
    return picture.load();
}

bool SeesawMushroom::loadResources()
{
    SeesawMushroomPicture::loadFiles();
    return resetDepth();
}

Object* SeesawMushroom::construct()
{
    return new SeesawMushroom;
}
