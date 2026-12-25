// ov019
#include "Actors/BulletBill.hpp"
#include "Actors/MontyTank.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Sound/SND.hpp"

enum {
    SFX_SHOT = 0x1B9,
    SFX_TURN = 0x1BB,
    SFX_BODY_APPEARS = 0x1BC
};

enum BossParticle {
    PARTICLE_SHOT_LEFT = 0x16,
    PARTICLE_SMOKE_LEFT = 0x17,             // two
    PARTICLE_SHOT_LEFT_2 = 0x19,
    PARTICLE_AFTER_SMOKE_LEFT = 0x1A,
    PARTICLE_SHOT_RIGHT = 0x1B,
    PARTICLE_SMOKE_RIGHT = 0x1C,            // two
    PARTICLE_SHOT_RIGHT_2 = 0x1E,
    PARTICLE_AFTER_SMOKE_RIGHT = 0x1F
};

enum {
    SHAKE_BODY_APPEARS = 2,
    SHAKE_SHOT = 4
};

#define ANIMATION_SPEED FX32(0.5)
#define SHOT_DISTANCE FX32(13)              // from the cannon's middle to where the Bullet Bill comes out
#define ANGLE_TOLERANCE 0x280

MontyTank::BodyFunction MontyTank::bodyFunctions[BODY_STATE_COUNT] = {
    &MontyTank::bodyIdleState, &MontyTank::bodyHiddenState, &MontyTank::bodyTurnState, &MontyTank::bodyShootState,
    &MontyTank::bodySpinState, &MontyTank::bodySpunState, &MontyTank::bodyAppearState, &MontyTank::bodyBlownOffState
};
const s16 MontyTank::spinSpeedLimits[2] = { 0x200, -0x200 };
const fx32 MontyTank::bulletVelocities[2] = { FX32(0.875), FX32(-0.875) };
const s32 MontyTank::fireAnimations[BODY_COUNT] = { 2, 3, 4 };
const s32 MontyTank::appearAnimations[BODY_COUNT] = { 2, 0, 1 };
const s32 MontyTank::muzzleDistances[BODY_COUNT] = { 40, 34, 31 };
const s32 MontyTank::quakeAnimations[BODY_COUNT] = { 5, 6, 7 };
const s16 MontyTank::spinAccelerations[BODY_COUNT][2] = { { -6, 6 }, { -5, 5 }, { -4, 4 } };
const s16 MontyTank::spinStartSpeeds[BODY_COUNT][2] = { { 0x280, -0x280 }, { 0x200, -0x200 }, { 0x180, -0x180 } };
const fx32 MontyTank::blownOffBodyVelocitiesX[BODY_COUNT] = { FX32(2), FX32(0.75), FX32(-1.5) };
const fx32 MontyTank::blownOffBodyVelocitiesY[BODY_COUNT] = { FX32(4), FX32(8), FX32(5) };
const fx32 MontyTank::megaBodyVelocitiesX[BODY_COUNT] = { FX32(1.25), FX32(2), FX32(2.5) };
const fx32 MontyTank::megaBodyVelocitiesY[BODY_COUNT] = { FX32(5), FX32(5), FX32(5) };
const s32 MontyTank::blownOffSpinsX[BODY_COUNT] = { 0x1C0, -0x180, 0x200 };
const s32 MontyTank::blownOffSpinsZ[BODY_COUNT] = { 0x380, -0x300, -0x400 };
const fx32 MontyTank::newBodySizes[BODY_COUNT - 1][2] = { { FX32(16), FX32(13.5) }, { FX32(12), FX32(13.5) } };
const fx32 MontyTank::newCannonSizes[BODY_COUNT - 1][2] = { { FX32(12), FX32(10) }, { FX32(11), FX32(10) } };
const s16 MontyTank::turnSpeeds[5][2] = {
    { 0x380, -0x380 }, { 0x300, -0x300 }, { 0x280, -0x280 }, { 0x200, -0x200 }, { 0x180, -0x180 }
};

inline void MontyTank::playBodyAnimation(s32 body, u32 animation)
{
    bodies[body].init(animation, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
    bodies[body].setFrame(0);
}

void MontyTank::updateBodies()
{
    for (s32 i = 0; i < BODY_COUNT; i++) {
        (this->*bodyFunctions[bodyStates[i]])(i);
        updateAfterSmoke(i);
    }
}

void MontyTank::bodyBlownOffState(s32 body)
{
    if (bodySteps[body] == 0) {
        if (beatenByMega) {
            bodyVelocities[body].x = unitDirection[collisionDirection] * megaBodyVelocitiesX[body];
            bodyVelocities[body].y = megaBodyVelocitiesY[body];
        } else {
            bodyVelocities[body].x = blownOffBodyVelocitiesX[body];
            bodyVelocities[body].y = blownOffBodyVelocitiesY[body];
        }
        bodyVelocities[body].z = 0;
        bodyColliders[body].unlink();
        cannonColliders[body].unlink();
        bodyPositions[body] = position;
        bodyPositions[body].y += bodyHeights[body];
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1 || goneParts() & GONE_BODY << body)
        return;
    bodyVelocities[body].y -= FX32(0.1875);
    bodyPositions[body] += bodyVelocities[body];
    bodyRotations[body].x += blownOffSpinsX[body];
    bodyRotations[body].z += blownOffSpinsZ[body];
    if (bodyPositions[body].y < getLowestY()) {
        bodyPositions[body].y = getLowestY();
        goneParts() |= GONE_BODY << body;
    }
}

void MontyTank::bodyAppearState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, appearAnimations[body]);
        bodyDirections[body] = bodyDirections[body - 1] ^ 1;
        bodyRotations[body].x = 0;
        bodyRotations[body].y = bodyAngles[bodyDirections[body]];
        bodyRotations[body].z = 0;
        bodyAppears = true;
        bodySizes[body].x = newBodySizes[body - 1][0];
        bodySizes[body].y = newBodySizes[body - 1][1];
        setBox(bodyInfos[body], bodyPositions[body].x, bodyPositions[body].y, bodySizes[body]);
        bodyInfos[body].topCallback = topCallback;
        bodyInfos[body].bottomCallback = bottomCallback;
        bodyInfos[body].sideCallback = bodySideCallbacks[body];
        bodyColliders[body].init(this, bodyInfos[body], 0, LAYER_FRONT, &scale);
        bodyColliders[body].link();
        cannonSizes[body].x = newCannonSizes[body - 1][0];
        cannonSizes[body].y = newCannonSizes[body - 1][1];
        setBox(cannonInfos[body], cannonPositions[body].x, cannonPositions[body].y, cannonSizes[body]);
        cannonInfos[body].topCallback = topCallback;
        cannonInfos[body].bottomCallback = bottomCallback;
        cannonInfos[body].sideCallback = cannonSideCallbacks[body];
        cannonColliders[body].init(this, cannonInfos[body], 0, LAYER_FRONT, &scale);
        cannonColliders[body].link();
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1) {
        bodyAppears = false;
        bodiesToAdd--;
        return;
    }
    bodies[body].update();
    if (bodies[body].finished()) {
        switchBodyState(body, BODY_IDLE);
    } else if (bodies[body].frameController.currentFrame == FX32(5)) {
        ViewShaker::start(SHAKE_BODY_APPEARS, viewID);
        SND::playSFX(SFX_BODY_APPEARS, &position);
    }
}

void MontyTank::bodySpunState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, fireAnimations[body]);
        if (topBody < BODY_COUNT - 1)
            addsBody = true;
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1)
        return;
    if (!bodyAppears)
        switchBodyState(body, BODY_IDLE);
}

inline Vec3 MontyTank::getShotPosition(s32 body, u8 side) const
{
    return Vec3(position.x + cannonPositions[body].x + unitDirection[side] * SHOT_DISTANCE,
                position.y + cannonPositions[body].y, 0);
}

inline bool MontyTank::isAt(s32 body, s16 angle) const
{
    s16 y = bodyRotations[body].y;
    return angle - ANGLE_TOLERANCE < y && y < angle + ANGLE_TOLERANCE;
}

inline void MontyTank::shootSpinning(s32 body, u8 side, fx32 speed)
{
    Vec3 place(position.x + cannonPositions[body].x + (side == LEFT ? -SHOT_DISTANCE : SHOT_DISTANCE),
               position.y + cannonPositions[body].y, 0);
    BulletBill* bullet = BulletBill::spawnBulletBill(
        place, BulletBill::FIXED | side << BulletBill::SETTING_DIRECTION_SHIFT | BulletBill::SETTING_PLAYS_SFX, 0);
    bullet->velocity.x = speed;
    spinShotTimers[body] = 6;
    createMuzzleParticles(body);
    smokeTimers[body] = 6;
    ViewShaker::start(SHAKE_SHOT, viewID);
    shotCooldown = 16;
}

// Slower and slower, until it looks the way it did before.
inline void MontyTank::stopSpin(s32 body)
{
    u8 side = bodySpins[body] < 0;
    bodySpins[body] += spinAccelerations[body][side];
    s16 limit = spinSpeedLimits[side];
    if ((bodySpins[body] > 0 && bodySpins[body] < limit) || (bodySpins[body] < 0 && bodySpins[body] > limit))
        bodySpins[body] = limit;
    s16 angle = bodyAngles[bodyDirections[body]];
    s32 distance = bodyRotations[body].y - angle;
    if (MATH_ABS(distance) > ANGLE_TOLERANCE)
        return;
    bodyRotations[body].y = angle;
    if (shakesPlayerOff) {
        bodyAppears = false;
        switchBodyState(body, BODY_IDLE);
    } else {
        switchBodyState(body, BODY_SPUN);
    }
}

void MontyTank::bodySpinState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, fireAnimations[body]);
        smokeTimers[body] = 0;
        bodySpins[body] = spinStartSpeeds[body][bodyDirections[body]];
        bodyColliders[body].optionFlag = Collider::NO_CARRY_SIDEWAYS;
        spinShotTimers[body] = 0;
        shotCooldown = 0;
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1) {
        bodyColliders[body].optionFlag = 0;
        return;
    }
    bodyRotations[body].y += bodySpins[body];
    if (rushTimer == 0) {
        stopSpin(body);
        return;
    }
    if (shotCooldown != 0) {
        shotCooldown--;
    } else if (spinShotTimers[body] != 0) {
        spinShotTimers[body]--;
    } else if (isAt(body, bodyAngles[LEFT])) {
        shootSpinning(body, LEFT, FX32(-2.5));
    } else if (isAt(body, bodyAngles[RIGHT])) {
        shootSpinning(body, RIGHT, FX32(2));
    }
    updateSmoke(body);
}

void MontyTank::bodyShootState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, quakeAnimations[body]);
        smokeTimers[body] = 0;
        afterSmokeTimers[body] = 0;
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1)
        return;
    if (shootDelays[body] != 0) {
        shootDelays[body]--;
        if (bodiesToAdd != 0 || shakesPlayerOff)
            switchBodyState(body, BODY_IDLE);
        return;
    }
    bodies[body].update();
    if (bodies[body].animID == (u32)quakeAnimations[body]) {
        if (bodies[body].finished()) {
            playBodyAnimation(body, fireAnimations[body]);
            Vec3 place = getShotPosition(body, bodyDirections[body]);
            SND::playSFX(SFX_SHOT, &place);
        }
        return;
    }
    if (bodies[body].finished()) {
        switchBodyState(body, BODY_IDLE);
        return;
    }
    if (bodies[body].frameController.currentFrame == FX32(7)) {
        BulletBill* bullet = BulletBill::spawnBulletBill(
            getShotPosition(body, bodyDirections[body]),
            BulletBill::FIXED | bodyDirections[body] << BulletBill::SETTING_DIRECTION_SHIFT
                | 1 << BulletBill::SETTING_FOLLOWS_CAMERA_SHIFT, 0);
        bullet->velocity.x = bulletVelocities[bodyDirections[body]];
        ViewShaker::start(SHAKE_SHOT, viewID);
        createMuzzleParticles(body);
        smokeTimers[body] = 6;
        afterSmokeTimers[body] = 65;
        ViewShaker::start(SHAKE_SHOT, viewID);
    }
    updateSmoke(body);
}

inline Vec3 MontyTank::getMuzzlePosition(s32 body) const
{
    Vec3 place = Vec3::add(position, bodyPositions[body]);
    place.z += FX32(5);
    if (bodyRotations[body].y < 0)
        place.x -= muzzleDistances[body] << 12;
    else
        place.x += muzzleDistances[body] << 12;
    return place;
}

void MontyTank::updateAfterSmoke(s32 body)
{
    if (afterSmokeTimers[body] == 0)
        return;
    afterSmokeTimers[body]--;
    Vec3 place = getMuzzlePosition(body);
    if (bodyRotations[body].y < 0)
        afterSmokeLeftEmitterIDs[body] = Particle::Handler::runEmitterBoss(
            afterSmokeLeftEmitterIDs[body], PARTICLE_AFTER_SMOKE_LEFT, place, NULL, NULL, NULL, NULL);
    else
        afterSmokeRightEmitterIDs[body] = Particle::Handler::runEmitterBoss(
            afterSmokeRightEmitterIDs[body], PARTICLE_AFTER_SMOKE_RIGHT, place, NULL, NULL, NULL, NULL);
}

void MontyTank::updateSmoke(s32 body)
{
    if (smokeTimers[body] == 0)
        return;
    smokeTimers[body]--;
    Vec3 place = getMuzzlePosition(body);
    if (bodyRotations[body].y < 0) {
        smokeLeftEmitterIDs[body] = Particle::Handler::runEmitterBoss(
            smokeLeftEmitterIDs[body], PARTICLE_SMOKE_LEFT, place, NULL, NULL, NULL, NULL);
        smokeLeftEmitterIDs2[body] = Particle::Handler::runEmitterBoss(
            smokeLeftEmitterIDs2[body], PARTICLE_SMOKE_LEFT + 1, place, NULL, NULL, NULL, NULL);
    } else {
        smokeRightEmitterIDs[body] = Particle::Handler::runEmitterBoss(
            smokeRightEmitterIDs[body], PARTICLE_SMOKE_RIGHT, place, NULL, NULL, NULL, NULL);
        smokeRightEmitterIDs2[body] = Particle::Handler::runEmitterBoss(
            smokeRightEmitterIDs2[body], PARTICLE_SMOKE_RIGHT + 1, place, NULL, NULL, NULL, NULL);
    }
}

void MontyTank::createMuzzleParticles(s32 body)
{
    Vec3 place = getMuzzlePosition(body);
    if (bodyRotations[body].y < 0) {
        Particle::Handler::createParticleBoss(PARTICLE_SHOT_LEFT, place);
        Particle::Handler::createParticleBoss(PARTICLE_SHOT_LEFT_2, place);
    } else {
        Particle::Handler::createParticleBoss(PARTICLE_SHOT_RIGHT, place);
        Particle::Handler::createParticleBoss(PARTICLE_SHOT_RIGHT_2, place);
    }
}

void MontyTank::bodyTurnState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, fireAnimations[body]);
        bodyDirections[body] ^= 1;
        SND::playSFX(SFX_TURN, &position);
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1)
        return;
    u8 side = bodyDirections[body];
    bodyRotations[body].y += turnSpeeds[topBody + body][side];
    s16 angle = bodyAngles[side];
    if (side != RIGHT ? bodyRotations[body].y < angle : bodyRotations[body].y > angle) {
        bodyRotations[body].y = angle;
        switchBodyState(body, BODY_IDLE);
    }
}

void MontyTank::bodyHiddenState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, appearAnimations[body]);
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1 || !addsBody)
        return;
    addsBody = false;
    topBody++;
    if (body == topBody)
        switchBodyState(body, BODY_APPEARS);
}

void MontyTank::bodyIdleState(s32 body)
{
    if (bodySteps[body] == 0) {
        playBodyAnimation(body, fireAnimations[body]);
        idleBodies |= 1 << body;
        bodySteps[body]++;
        return;
    }
    if (bodySteps[body] == -1) {
        idleBodies &= ~(1 << body);
        return;
    }
    if ((bodiesToAdd != 0 || shakesPlayerOff) && isInTankState(&MontyTank::rushState))
        switchBodyState(body, BODY_SPINS);
}
