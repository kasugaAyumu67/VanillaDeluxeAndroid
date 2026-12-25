// ov010
#include "Player/Player.hpp"
#include "Graphics/FrameCtrl.hpp"
#include "Net/Net.hpp"
#include "Player/PlayerAnimations.hpp"
#ifdef NSMB_PC
#include "PC/Port.hpp"
#include "PC/Values.hpp"
#endif

#define WALL_JUMP_VELOCITY FX32(3.5)
#define WALL_JUMP_VELOCITY_MINI FX32(2.84375)

const u32 Player::wallJumpSFXs[2][3] = {
    { SFX_WALL_KICK_MARIO, SFX_WALL_KICK_MARIO + 1, SFX_WALL_KICK_MARIO + 2 },
    { SFX_WALL_KICK_LUIGI, SFX_WALL_KICK_LUIGI + 1, SFX_WALL_KICK_LUIGI + 2 }
};

bool Player::wallJumpState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN: {
        mainStateStep++;
        subActionFlag |= SUB_ACTION_FIX_DIRECTION;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        actionFlag |= ACTION_WALL_SLIDE;
        setMiniWaterWalk();
        setAnimation(ANIM_WALL_JUMP, false, (FrameMode)FrameCtrl::ONCE, FX32(1), 0);    // not a FrameMode
        animDuration = 3;
        accelV = 0;
        velocity.y = 0;
        direction ^= 1;
        rotation.y = getDirectionalRotation(direction);
        targetVelH = 0;
        velH = 0;
        Vec3 wall(position.x - sensors.side.x * unitDirection[direction], position.y, position.z + FX32(64));
        spawnWallJumpParticles(wall, direction);
        scoreComboStandard = 0;
        actionFlag &= ~ACTION_BOUNCY_BRICKS_JUMP;
        physicsFlag &= ~PHYSICS_WATER_TALL_JUMP;
        subActionFlag &= ~(SUB_ACTION_MEGA_JUMP | SUB_ACTION_NO_GROUND_POUND);
        break;
    }

    case STEP_END:
        actionFlag &= ~ACTION_WALL_SLIDE;
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        accelV = jumpCurveAccel->jumpGravity;
        break;

    default: {
        velH = constants->wallJumpVelocity * unitDirection[direction];
        targetVelH = velH;
        actionFlag &= ~ACTION_WALL_SLIDE;
        actionFlag |= ACTION_WALL_JUMP;
        JumpState jump(isMini() ? WALL_JUMP_VELOCITY_MINI : WALL_JUMP_VELOCITY, false, true, false, 0);
        switchMainState(&Player::jumpState, &jump);
        playSFXUnique(wallJumpSFXs[characterID][Net::getRandomBelow(3)], &position);
#ifdef NSMB_PC
        if (PC_shared.values[PC_OWN_JUMP] != 0 && characterID == 0)
            playJumpSFX();
#endif
        wallSlideLeftTimer = 0;
        wallSlideRightTimer = 0;
        wallSlideLockTimer = 16;
        break;
    }
    }
    return true;
}

bool Player::wallSlideState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        mainStateStep++;
        setAnimation(ANIM_WALL_SLIDE, false, FRAME_RESTART, FX32(1), 0);
        subActionFlag |= SUB_ACTION_FIX_DIRECTION;
        subActionFlag |= SUB_ACTION_GROUND_POUNDING;
        actionFlag |= ACTION_WALL_SLIDE;
        animDuration = 20;
        accelV = jumpCurveAccel->jumpGravity;
        rotation.y = getDirectionalRotation(direction);
        break;

    case STEP_END:
        actionFlag &= ~ACTION_WALL_SLIDE;
        subActionFlag &= ~SUB_ACTION_FIX_DIRECTION;
        subActionFlag &= ~SUB_ACTION_GROUND_POUNDING;
        accelV = jumpCurveAccel->jumpGravity;
        break;

    default: {
        if (collisionFlag & TOUCHES_GROUND) {
            endCarrying();
            return true;
        }
        u32 timer = direction == 0 ? wallSlideRightTimer : wallSlideLeftTimer;
        if (timer == 0 || collisionFlag & TOUCHES_GROUND_SOON) {
            switchMainState(&Player::jumpState, NULL);
            return true;
        }
        if (getJumpKeyPressed()) {
            switchMainState(&Player::wallJumpState, NULL);
            return true;
        }
        Vec3 middle(position.x, position.y + centerOffset.y, position.z + FX32(64));
        updateWallSlideParticles(middle, direction);
        playSFXContinuous(SFX_SKID, &position);
        updateAnimation();
        break;
    }
    }
    return true;
}
