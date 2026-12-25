// ov019
#include "Actors/BossCamera.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Math.hpp"

// The picture ends at both sides of where the camera is, so it stays there.
inline void BossCamera::apply()
{
    Stage::stageLayout->stopCamera((s16)(x >> 12), CAMERA_LEFT);
    Stage::stageLayout->stopCamera((s16)((x + Stage::cameraWidth[playerID]) >> 12), CAMERA_RIGHT);
}

bool BossCamera::update()
{
    if (boss == NULL)
        return false;
    if (stopped)
        return arrived;
    targetX = offset + boss->position.x;
    if (!arrived) {
        if (MATH_ABS(targetX - x) < MATH_ABS(velocity)) {
            x = targetX;
            velocity = 0;
            arrived = true;
        } else {
            updateVelocity();
        }
    }
    x += velocity + boss->velocity.x;
    apply();
    return arrived;
}

void BossCamera::updateVelocity()
{
    if (targetX > x) {
        if (targetVelocity < 0)
            targetVelocity = -targetVelocity;
    } else if (targetX < x) {
        if (targetVelocity > 0)
            targetVelocity = -targetVelocity;
    }
    if (velocity < targetVelocity) {
        velocity += acceleration;
        if (velocity > targetVelocity)
            velocity = targetVelocity;
    } else if (velocity > targetVelocity) {
        velocity -= acceleration;
        if (velocity < targetVelocity)
            velocity = targetVelocity;
    }
}

void BossCamera::start()
{
    stopped = false;
}

void BossCamera::stop()
{
    stopped = true;
    velocity = 0;
}

void BossCamera::setSpeed(fx32 targetVelocity_, fx32 acceleration_)
{
    targetVelocity = targetVelocity_;
    acceleration = acceleration_;
}

void BossCamera::setOffset(fx32 offset_)
{
    offset = offset_;
    targetX = offset_ + boss->position.x;
    arrived = false;
}

// It doesn't touch `stopped`.
void BossCamera::init(StageEntity* boss_, fx32 offset_, fx32 velocity_, fx32 targetVelocity_, fx32 acceleration_,
                      s8 playerID_)
{
    if (boss_ == NULL)
        return;
    boss = boss_;
    playerID = playerID_;
    x = Stage::cameraX[playerID_];
    targetX = offset_ + boss_->position.x;
    offset = offset_;
    velocity = velocity_;
    targetVelocity = targetVelocity_;
    acceleration = acceleration_;
    arrived = false;
    apply();
}

BossCamera::BossCamera()
{
}
