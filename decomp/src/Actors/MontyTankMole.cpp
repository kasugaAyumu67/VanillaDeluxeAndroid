// ov019
#include "Actors/BobOmb.hpp"
#include "Actors/MontyTank.hpp"
#include "Actors/Timer.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_BOB_OMB = 0x23 };

enum { SFX_THROW = 0x1B7 };

enum { BOB_OMB_MAX = 4 };                   // it throws no more while there are so many

#define ANIMATION_SPEED FX32(0.5)
#define INSIDE_HEIGHT FX32(-10)             // of the mole in the tank, from the lowest body's middle
#define FALL_Z FX32(448)                    // in front of the stage

const s16 MontyTank::moleHiddenRotations[2] = { 0x800, -0x800 };
const fx32 MontyTank::blownOffVelocitiesX[2] = { FX32(3), FX32(-3) };
const fx32 MontyTank::throwExtraVelocities[2] = { 0, FX32(0.25) };
const u16 MontyTank::fuseTimes[4] = { 176, 208, 240, 272 };
const fx32 MontyTank::moleHeights[BODY_COUNT] = { FX32(14.5), FX32(38), FX32(61.5) };
const fx32 MontyTank::moleJumpVelocities[BODY_COUNT] = { FX32(3.125), FX32(4.375), FX32(5.375) };
const AcConfig MontyTank::acConfig = {
    { 0, FX32(9), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_SLIDING), 0,
    damagePlayerCallback
};

inline void MontyTank::playMoleAnimation(u32 animation, fx32 speed)
{
    mole.init(animation, FrameCtrl::ONCE, speed, 0);
    mole.setFrame(0);
}

inline void MontyTank::placeMole(fx32 height)
{
    molePosition.x = position.x + bodyPositions[0].x;
    molePosition.y = position.y + bodyPositions[0].y + height;
    molePosition.z = position.z + bodyPositions[0].z;
}

inline void MontyTank::moveMole()
{
    molePosition.x = position.x + bodyPositions[0].x;
    molePosition.z = position.z + bodyPositions[0].z;
    updateMoleGravity();
    molePosition.y += moleVelocity.y;
}

inline bool MontyTank::landMole(fx32 height)
{
    fx32 floor = position.y + bodyPositions[0].y + height;
    if (molePosition.y > floor)
        return false;
    molePosition.y = floor;
    moleVelocity.y = 0;
    return true;
}

inline void MontyTank::turnMole(const s16* angles)
{
    Math::stepFx<s16>(moleRotation.y, angles[moleDirection], 0x100);
}

// Off the tank, until it is out of the picture.
inline void MontyTank::flyMole()
{
    molePosition += moleVelocity;
    if (molePosition.y < getLowestY()) {
        molePosition.y = getLowestY();
        moleVelocity.y = 0;
        goneParts() |= GONE_MOLE;
    }
}

void MontyTank::updateMole()
{
    countDown(hitFlashTimer);
    (this->*moleFunction)();
    if (!isInTankState(&MontyTank::waitForEventState)) {
        Vec3 target = molePosition;
        target.y += FX32(6);
        Game::setPlayerLookAtPosition(target);
        Game::setPlayerLookingAtTarget(true);
    }
    activeCollider.config.rect.x = molePosition.x - position.x;
    activeCollider.config.rect.y = molePosition.y - position.y;
}

void MontyTank::moleBeatenState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_DAMAGE, FX32(0.25));
        activeCollider.unlink();
        moleVelocity.x = 0;
        moleVelocity.y = FX32(3);
        moleVelocity.z = 0;
        moleGravity = FX32(-0.125);
        moleSpin = 0;
        hitFlashTimer = 40;
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    if (mole.animID == MOLE_DAMAGE) {
        mole.update();
        Math::stepFx<s16>(moleRotation.y, 0, 0x100);
        if (mole.finished()) {
            playMoleAnimation(MOLE_DEAD, ANIMATION_SPEED);
            moleRotation.y = 0;
            cooldownA = 24;
        }
        return;
    }
    if (burnsStill || goneParts() & GONE_MOLE)
        return;
    updateMoleGravity();
    if (moleVelocity.y < 0)
        molePosition.z = FALL_Z;
    flyMole();
    mole.update();
    if (mole.finished()) {
        moleSpin += 0x60;
        if (moleSpin > 0x800)
            moleSpin = 0x800;
        moleRotation.y += moleSpin;
    }
}

void MontyTank::moleHiddenState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_HIDE_END, ANIMATION_SPEED);
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    placeMole(INSIDE_HEIGHT);
    mole.update();
    if (mole.finished())
        switchMoleState(&MontyTank::moleSearchState);
}

void MontyTank::moleDuckState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_HIDE_START, ANIMATION_SPEED);
        moleVelocity.y = 0;
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    moveMole();
    if (landMole(INSIDE_HEIGHT) && mole.finished())
        switchMoleState(&MontyTank::moleHiddenState);
    mole.update();
}

void MontyTank::moleBlownOffState()
{
    if (moleStep == 0) {
        moleVelocity.x = blownOffVelocitiesX[collisionDirection];
        moleVelocity.y = FX32(5);
        moleVelocity.z = 0;
        activeCollider.unlink();
        moleStep++;
        return;
    }
    if (moleStep == -1 || goneParts() & GONE_MOLE)
        return;
    updateMoleGravity();
    flyMole();
}

void MontyTank::moleHurtState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_DAMAGE, ANIMATION_SPEED);
        hitFlashTimer = 40;
        activeCollider.config.detectAttacks = 0;
        moleVelocity.y = FX32(2);
        moleStep++;
        return;
    }
    if (moleStep == -1) {
        activeCollider.config.detectAttacks = AC_ALL_ATTACKS & ~AC_BIT(ATTACK_SLIDING);
        return;
    }
    moveMole();
    mole.update();
    if (!landMole(moleHeights[topBody]) || !mole.finished())
        return;
    if (cooldownB != 0)
        switchMoleState(&MontyTank::moleDuckState);
    else
        switchMoleState(lastMoleFunction);
}

void MontyTank::moleHurtMoreState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_DAMAGE, ANIMATION_SPEED);
        hitFlashTimer = 40;
        bodiesToAdd = (damage >> 12) - topBody;
        activeCollider.unlink();
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    molePosition.x = position.x + bodyPositions[0].x;
    molePosition.z = position.z + bodyPositions[0].z;
    mole.update();
    if (mole.finished())
        switchMoleState(&MontyTank::moleDuckState);
}

void MontyTank::moleHideEndState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_HIDE_END, ANIMATION_SPEED);
        activeCollider.unlink();
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    turnMole(moleHiddenRotations);
    placeMole(INSIDE_HEIGHT);
    mole.update();
    if (mole.finished())
        switchMoleState(&MontyTank::moleSearchState);
}

void MontyTank::moleHideState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_HIDE_START, ANIMATION_SPEED);
        moleVelocity.y = 0;
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    turnMole(moleHiddenRotations);
    moveMole();
    if (landMole(INSIDE_HEIGHT) && mole.finished()) {
        switchMoleState(&MontyTank::moleHideEndState);
        return;
    }
    mole.update();
}

void MontyTank::moleThrowState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_THROW, ANIMATION_SPEED);
        if (bobOmbGUID == 0) {
            BobOmb* bobOmb = BobOmb::spawnFromMontyTank(position, false);
            if (bobOmb != NULL) {
                bobOmb->montyTankGUID = guid;
                bobOmb->attachToMontyTank = true;
                bobOmb->direction = moleDirection;
                bobOmb->rotation.y = moleRotation.y;
                bobOmb->fuseTimer = fuseTimes[Net::getRandomBelow(4)];
                bobOmbGUID = bobOmb->guid;
            }
        }
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    placeMole(moleHeights[topBody]);
    mole.update();
    if (mole.finished()) {
        if (cooldownB != 0) {
            switchMoleState(&MontyTank::moleHideState);
        } else {
            throwTimer = 416;
            switchMoleState(&MontyTank::moleWaitState);
        }
        return;
    }
    if (mole.frameController.currentFrame == FX32(24) && bobOmbGUID != 0) {
        BobOmb* bobOmb = (BobOmb*)ProcessManager::getObjectByID(bobOmbGUID);
        if (bobOmb != NULL) {
            bobOmb->attachToMontyTank = false;
            throwBobOmb(bobOmb);
            SND::playSFX(SFX_THROW, &molePosition);
        }
        bobOmbGUID = 0;
    }
}

void MontyTank::throwBobOmb(BobOmb* bobOmb)
{
    Game::getPlayer(0);
    Vec2 speed((s32)(Net::getRandomBelow(5) + 5) * unitDirection[moleDirection] * FX32(0.3125)
                   + throwExtraVelocities[moleDirection],
               FX32(3.5));
    bobOmb->direction = moleDirection;
    bobOmb->rotation.y = moleRotation.y;
    bobOmb->velocity.x = speed.x;
    bobOmb->velocity.y = speed.y;
    bobOmb->velocity.z = 0;
}

void MontyTank::moleWaitState()
{
    if (moleStep == 0) {
        mole.init(MOLE_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        moleTurnTimer = 0;
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    if (moleTurnTimer != 0) {
        moleTurnTimer--;
    } else {
        u8 playerDirection = getHorizontalDirectionToPlayer(position);
        if (Math::stepFx<s16>(moleRotation.y, directionalRotationY[playerDirection], 0x800)) {
            moleDirection = playerDirection;
            moleTurnTimer = 96;
        }
    }
    placeMole(moleHeights[topBody]);
    if (cooldownB != 0) {
        switchMoleState(&MontyTank::moleHideState);
        return;
    }
    if (throwTimer != 0) {
        throwTimer--;
    } else if (moleRotation.y == directionalRotationY[moleDirection]
               && (s32)getActorCount(OBJECT_BOB_OMB) < BOB_OMB_MAX) {
        switchMoleState(&MontyTank::moleThrowState);
        return;
    }
    mole.update();
}

void MontyTank::moleLandState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_APPEAR_END, ANIMATION_SPEED);
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    turnMole(directionalRotationY);
    placeMole(moleHeights[topBody]);
    mole.update();
    if (!mole.finished())
        return;
    if (cooldownB != 0) {
        switchMoleState(&MontyTank::moleHideState);
    } else {
        throwTimer = 0;
        switchMoleState(&MontyTank::moleWaitState);
    }
}

void MontyTank::moleJumpOutState()
{
    if (moleStep == 0) {
        activeCollider.init(this, acConfig, 0);
        activeCollider.link();
        moleVelocity.y = moleJumpVelocities[topBody];
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    turnMole(directionalRotationY);
    moveMole();
    if (moleVelocity.y < 0 && landMole(moleHeights[topBody]) && mole.finished())
        switchMoleState(&MontyTank::moleLandState);
    mole.update();
}

void MontyTank::moleAppearState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_APPEAR_START, ANIMATION_SPEED);
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    turnMole(directionalRotationY);
    placeMole(INSIDE_HEIGHT);
    mole.update();
    if (mole.frameController.currentFrame > FX32(10))
        switchMoleState(&MontyTank::moleJumpOutState);
}

void MontyTank::moleSearchState()
{
    if (moleStep == 0) {
        playMoleAnimation(MOLE_SEARCH, ANIMATION_SPEED);
        if (bobOmbGUID != 0) {
            BobOmb* bobOmb = (BobOmb*)ProcessManager::getObjectByID(bobOmbGUID);
            if (bobOmb != NULL) {
                bobOmb->attachToMontyTank = false;
                bobOmb->explode();
                bobOmbGUID = 0;
            }
        }
        moleStep++;
        return;
    }
    if (moleStep == -1)
        return;
    moleDirection = getHorizontalDirectionToPlayer(position);
    placeMole(INSIDE_HEIGHT);
    turnMole(moleHiddenRotations);
    mole.update();
    if (!mole.finished())
        return;
    if (!isInTankState(&MontyTank::waitForEventState) && !isInTankState(&MontyTank::introState) && cooldownB == 0
        && bodiesToAdd == 0 && !shakesPlayerOff) {
        switchMoleState(&MontyTank::moleAppearState);
        return;
    }
    mole.setFrame(0);
}

void MontyTank::updateMoleGravity()
{
    fx32 speed = moleVelocity.y + moleGravity;
    if (speed < moleVelocityLimit.y)
        speed = moleVelocityLimit.y;
    moleVelocity.y = speed;
}
