// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/PlayerAnimations.hpp"

#define CONSECUTIVE_JUMP_TIME 8
#define CONSECUTIVE_JUMP_VELOCITY FX32(3)           // it has to run this fast for a double jump
#define TRIPLE_JUMP_FACTOR FX32(1.05078125)
#define DASH_JUMP_BONUS FX32(0.28125)
#define LEDGE_JUMP_VELOCITY FX32(3.001953125)

enum JumpStep { JUMP_RISES = 1, JUMP_FALLS, JUMP_LANDED };
enum { DOUBLE_JUMP = 1, TRIPLE_JUMP };              // consecutiveJumps
enum { VARIATION_LEDGE = 6 };                       // jumpVariation

const Player::Animation Player::jumpVariationAnimations[7] = {
    { ANIM_JUMP, FX32(0.5) },
    { ANIM_JUMP_B, FX32(0.5) },
    { ANIM_JUMP_C, FX32(0.5) },
    { ANIM_JUMP_D, FX32(0.5) },
    { ANIM_JUMP_E, FX32(0.5) },
    { ANIM_DOUBLE_JUMP_D_1, FX32(0.5) },
    { ANIM_WALL_JUMP_1, FX32(0.5) }
};
u32 Player::fallAnimations[7] = {
    ANIM_JUMP_2, ANIM_JUMP_2, ANIM_JUMP_2, ANIM_JUMP_2, ANIM_JUMP_2, ANIM_DOUBLE_JUMP_D_2, ANIM_WALL_JUMP_2
};
u32 Player::jumpEndAnimations[7] = {
    ANIM_JUMP_END, ANIM_JUMP_END, ANIM_JUMP_END, ANIM_JUMP_END, ANIM_JUMP_END, ANIM_JUMP_END, ANIM_WALL_JUMP_END
};
u32 Player::doubleJumpEndAnimations[5] = {
    ANIM_DOUBLE_JUMP_END, ANIM_DOUBLE_JUMP_END, ANIM_DOUBLE_JUMP_END, ANIM_DOUBLE_JUMP_END, ANIM_DOUBLE_JUMP_END
};
u32* Player::landAnimations[3] = { jumpEndAnimations, doubleJumpEndAnimations, doubleJumpEndAnimations };

const u32 Player::tripleJumpSFXs[2] = { SFX_VOICE_MARIO_TRIPLE_JUMP, SFX_VOICE_LUIGI_TRIPLE_JUMP };
const u32 Player::doubleJumpSFXs[2][2] = {
    { SFX_VOICE_MARIO_THROW, SFX_VOICE_MARIO_THROW + 1 },
    { SFX_VOICE_LUIGI_THROW, SFX_VOICE_LUIGI_THROW + 1 }
};

bool Player::jumpState(void* arg)
{
    switch (mainStateStep) {
    case STEP_BEGIN:
        physicsFlag |= PHYSICS_NOT_SHOOTING;
        targetVelocity.x = 0;
        edgeLanding = false;
        unkB56 = 0;
        if (subActionFlag & SUB_ACTION_CARRYING)
            holdingItemFlag = true;
        if (arg == NULL)
            beginFall();
        else
            startJumpState((const JumpState*)arg);
        break;

    case STEP_END:
        rotation.x = 0;
        jumpFromLedge = false;
        if (jumped) {
            consecutiveJumpTimer = CONSECUTIVE_JUMP_TIME;
            countConsecutiveJump();
        }
        actionFlag &= ~(ACTION_WALL_JUMP | ACTION_BOUNCY_BRICKS_JUMP);
        subActionFlag &= ~(SUB_ACTION_AIRBORNE | SUB_ACTION_MEGA_JUMP);
        physicsFlag &= ~(PHYSICS_NOT_SHOOTING | PHYSICS_HIT_CEILING | PHYSICS_WATER_TALL_JUMP);
        break;

    default:
        if (isMega())
            subActionFlag |= SUB_ACTION_MEGA_JUMP;
        if (tryThrow())
            return true;
        if (tryLandingJump())
            return true;
        if (subActionFlag & SUB_ACTION_CARRYING)
            holdingItemFlag = true;
        if (tryAirAction())
            return true;
        switch (mainStateStep) {
        case JUMP_RISES:
        case JUMP_FALLS:
            if (updateJump())
                return true;
            break;
        case JUMP_LANDED:
            if (updateJumpLanding())
                return true;
            break;
        }
        updateAnimation();
        break;
    }
    return true;
}

bool Player::updateJumpLanding()
{
    turnInAir();
    if (tryCrouchState(false))
        return true;
    bool over;
    if (edgeLanding) {
        velH = 0;
        if (getHorizontalKeysHeld())
            over = getBodyAnimationFrame() >= 10;
        else
            over = isBodyAnimationCompleted();
    } else if (velH != 0) {
        beginIdle(false);
        return true;
    } else {
        over = isBodyAnimationCompleted();
    }
    if (over) {
        beginIdle(false);
        return true;
    }
    return false;
}

bool Player::updateJump()
{
    turnInAir();
    if (collisionFlag & TOUCHES_GROUND) {
        if (collisionFlag & TOUCHES_LEDGE) {
            if (currentPowerup == POWERUP_MEGA) {
                const PlayerModel::NodeTransforms& nodes = model.nodeTransforms;
                Vec3 foot;
                foot.x = nodes.leftAnkle.m[3][0];
                foot.y = nodes.leftAnkle.m[3][1];
                foot.z = nodes.leftAnkle.m[3][2];
                Particle::Handler::createParticle(0x92, foot);
                foot.x = nodes.rightAnkle.m[3][0];
                foot.y = nodes.rightAnkle.m[3][1];
                foot.z = nodes.rightAnkle.m[3][2];
                Particle::Handler::createParticle(0x92, foot);
            } else if (currentPowerup != POWERUP_MINI) {
                Particle::Handler::createParticle(0x10C, position);
            }
            if (!jumpFromLedge) {
                playSFXUnique(holdLedgeSFXs[characterID], &position);
                switchMainState(&Player::ledgeHangState, (void*)true);
            } else {
                switchMainState(&Player::ledgeState, NULL);
            }
            return true;
        }
        if (tryCrouchState(false))
            return true;

        if (currentPowerup == POWERUP_MEGA) {
            if (collisionFlag & TOUCHES_LIQUID)
                trySpawnMegaWaterLandParticles();
        } else if (currentPowerup == POWERUP_MINI) {
            if (collisionFlag & TOUCHES_WATER && collisionFlag & TOUCHES_LIQUID)
                trySpawnWaterLandParticles();
        } else if (collisionFlag & TOUCHES_LIQUID) {
            trySpawnWaterLandParticles();
        }
        subActionFlag &= ~SUB_ACTION_AIRBORNE;
        rotation.x = 0;

        if (!isMini() && !isHoldingActor() && jumped && collisionFlag & TOUCHES_EDGE) {
            edgeLanding = true;
            velH = 0;
            mainStateStep = JUMP_LANDED;
            setAnimation(ANIM_DOUBLE_JUMP_END, false, FRAME_RESTART, FX32(2), 0);
        } else {
            if (consecutiveJumps == TRIPLE_JUMP && !getHorizontalKeysHeld())
                velH = 0;
            if (velH != 0) {
                if (isMega()) {
                    ViewShaker::start(ViewShaker::MEGA_LAND, viewID, linkedPlayerID);
                    spawnMegaLandParticles();
                }
                beginIdle(false);
                return true;
            }
            if (isMega()) {
                setAnimation(ANIM_MEGA_JUMP_END, false, FRAME_RESTART, FX32(1), 0);
                setVerticalVelocity(0);
                ViewShaker::start(ViewShaker::MEGA_LAND, viewID, linkedPlayerID);
                spawnMegaLandParticles();
            } else if (collisionFlag & TOUCHES_TIGHTROPE) {
                setAnimation(ANIM_ROPE_JUMP_END, false, FRAME_RESTART, FX32(1), 0);
            } else if (higherJumpFlag == 1) {
                setAnimation(ANIM_ZERO_G_JUMP_END, false, FRAME_RESTART, FX32(1), 0);
            } else {
                u32 variation;
                switch (consecutiveJumps) {
                case 0:
                    variation = jumpVariation;
                    break;
                case DOUBLE_JUMP:
                    variation = doubleJumpVariation;
                    break;
                default:
                    variation = 0;
                    break;
                }
                setAnimation(landAnimations[consecutiveJumps][variation], false, FRAME_RESTART, FX32(1), 0);
                if (consecutiveJumps == TRIPLE_JUMP)
                    spawnTripleJumpLandParticles();
            }
            mainStateStep = JUMP_LANDED;
        }
    } else {
        if (groundPoundRotateTimer == 0)
            subActionFlag |= SUB_ACTION_AIRBORNE;
        if (higherJumpFlag == 1) {
            if (getRunKeyHeld())
                setBodyAnimationSpeed(FX32(2));
            else
                setBodyAnimationSpeed(FX32(1));
        }
    }
    updateJumpAnimation();
    return false;
}

inline u32 Player::getFallAnimation() const
{
    switch (consecutiveJumps) {
    case 0:
        return fallAnimations[jumpVariation];
    case DOUBLE_JUMP:
        return ANIM_DOUBLE_JUMP_C_2;
    default:
        return ANIM_DOUBLE_JUMP_2;
    }
}

void Player::updateJumpAnimation()
{
    updateJumpGravity();
    if (mainStateStep != JUMP_RISES)
        return;
    if (consecutiveJumps == DOUBLE_JUMP) {
        if (!isBodyAnimationCompleted() && !(collisionFlag & TOUCHES_CEILING))
            return;
        setAnimation(ANIM_DOUBLE_JUMP_C_2, false, FRAME_RESTART, FX32(0.5), 0);
    } else {
        if (velocity.y >= 0)
            return;
        if (!(actionFlag & ACTION_STARMAN_JUMP) && consecutiveJumps == 0) {
            if (isMega())
                setAnimation(ANIM_MEGA_JUMP_2, false, FRAME_RESTART, FX32(1), 0);
            else if (higherJumpFlag == 1 || isMini())
                setAnimation(ANIM_ZERO_G_JUMP_2, true, FRAME_RESTART, FX32(1), 0);
            else
                setAnimation(getFallAnimation(), true, FRAME_RESTART, FX32(0.5), 0);
        }
    }
    mainStateStep++;
}

bool Player::tryAirAction()
{
    if (isHoldingActor())
        return false;
    if (!isMega() && velocity.y >= 0 && collisionFlag & TOUCHES_ROPE) {
        switchMainState(&Player::monkeyBarsState, NULL);
        return true;
    }
    if (!(subActionFlag & SUB_ACTION_NO_GROUND_POUND) && !(collisionFlag & (TOUCHES_GROUND | TOUCHES_GROUND_SOON))) {
        if (getCrouchKeyPressedEx())
            groundPoundFlag = true;
        if (groundPoundTimer >= 4 && groundPoundRotateTimer == 0) {
            switchMainState(&Player::groundPoundState, NULL);
            return true;
        }
    }
    return false;
}

bool Player::beginIdle(u32 blend)
{
    if (velH != 0 && targetVelH != 0 && isTurning()) {
        rotation.y = getDirectionalRotation(velH < 0 ? 1 : 0);
        return switchMainState(&Player::turnState, NULL);
    }
    if (direction == 1) {
        if (velH > 0) {
            rotation.y = getDirectionalRotation(0);
            return switchMainState(&Player::turnState, NULL);
        }
    } else if (velH < 0) {
        rotation.y = getDirectionalRotation(1);
        return switchMainState(&Player::turnState, NULL);
    }
    return switchMainState(&Player::idleState, &blend);
}

void Player::beginFall()
{
    jumped = false;
    consecutiveJumps = 0;
    mainStateStep = JUMP_FALLS;
    if (isMega()) {
        setAnimation(ANIM_MEGA_JUMP_2, false, FRAME_RESTART, FX32(1), 0);
    } else if (higherJumpFlag == 1 || isMini()) {
        setAnimation(ANIM_ZERO_G_JUMP_2, true, FRAME_RESTART, FX32(1), 0);
    } else {
        bool blend;
        switch (animID) {
        case ANIM_FIRE:
        case ANIM_HANG_WAIT:
        case ANIM_HANG_WALK_LEFT:
        case ANIM_HANG_WALK_RIGHT:
            blend = true;
            break;
        default:
            blend = false;
            break;
        }
        setAnimation(ANIM_JUMP_2, blend, FRAME_RESTART, FX32(1), 0);
    }
    applyJumpExternalForce();
}

inline void Player::jump(const JumpState* jump, s8 variation)
{
    setMiniWaterWalk();
    rotation.x = 0;
    if (isStarman())
        actionFlag |= ACTION_STARMAN_JUMP;
    else
        actionFlag &= ~ACTION_STARMAN_JUMP;

    if (jump != NULL) {
        setJumpVariation(jump->noConsecutive, jump->variation);
        if (jump->allowZeroForce || jump->force != 0)
            velocity.y = jump->force;
        else
            beginJump();
        startJumpAnimation(jump->triggerSFX);
    } else {
        setJumpVariation(true, variation);
        beginJump();
        startJumpAnimation(true);
    }
    collisionFlag &= ~TOUCHES_GROUND;
    faceJumpDirection();
    applyJumpExternalForce();
    releaseHorizontalKeys();
}

void Player::startJumpState(const JumpState* jump)
{
    jumped = true;
    this->jump(jump, -1);
}

void Player::turnInAir()
{
    if (jumpFromLedge != 1)
        turnToDirection(false);
}

void Player::restartJump(const JumpState* jump)
{
    unkB72 = 0;
    this->jump(jump, 0);
}

void Player::applyJumpExternalForce()
{
    velH += externalForceH;
    if (velH < 0 && collisionFlag & TOUCHES_WALL_LEFT)
        velH = 0;
    else if (velH > 0 && collisionFlag & TOUCHES_WALL_RIGHT)
        velH = 0;
}

// From a narrow ledge it jumps with its back to the wall.
void Player::faceJumpDirection()
{
    if (jumpFromLedge == 1)
        rotation.y = 0;
    else
        rotation.y = getDirectionalRotation(direction);
}

void Player::startJumpAnimation(bool playSFX)
{
    mainStateStep = JUMP_RISES;
    if (isMega()) {
        setAnimation(ANIM_MEGA_JUMP_START, false, FRAME_RESTART, FX32(1), 0);
    } else if (!(subActionFlag & SUB_ACTION_CARRYING) && actionFlag & ACTION_STARMAN_JUMP) {
        setAnimation(ANIM_STAR_ROLL, false, FRAME_RESTART, FX32(1), 0);
    } else if (higherJumpFlag == 1) {
        setAnimation(ANIM_ZERO_G_JUMP, false, FRAME_RESTART, FX32(1), 0);
    } else {
        u32 id;
        fx32 speed;
        switch (consecutiveJumps) {
        case 0:
            id = jumpVariationAnimations[jumpVariation].id;
            speed = jumpVariationAnimations[jumpVariation].speed;
            break;
        case DOUBLE_JUMP:
            id = ANIM_DOUBLE_JUMP_C_1;
            speed = FX32(0.5);
            break;
        default:
            id = ANIM_ROLL_JUMP;
            speed = FX32(0.5);
            break;
        }
        setAnimation(id, false, FRAME_RESTART, speed, 0);
    }

    if (playSFX) {
        playJumpSFX();
        if (consecutiveJumps == DOUBLE_JUMP)
            playSFXUnique(doubleJumpSFXs[characterID][Net::getRandomBelow(2)], &position);
        else if (consecutiveJumps == TRIPLE_JUMP)
            playSFXUnique(tripleJumpSFXs[characterID], &position);
    }
}

fx32 Player::beginJump()
{
    fx32 jumpVelocity = getJumpVelocity();
    if (isMega())
        subActionFlag |= SUB_ACTION_MEGA_JUMP;
    if (consecutiveJumps == TRIPLE_JUMP)
        jumpVelocity = FX_Mul(jumpVelocity, TRIPLE_JUMP_FACTOR);
    velocity.y = jumpVelocity;
    return jumpVelocity;
}

fx32 Player::getJumpVelocity() const
{
    fx32 jumpVelocity;
    if (environmentFlag & ENVIRONMENT_SLOW_GROUND) {
        if (isMega())
            jumpVelocity = walkSpeedJumpModifier[MATH_ABS(velH) >> 11 & 0xF] + FX32(5);
        else
            jumpVelocity = walkSpeedJumpModifier[MATH_ABS(velH) >> 11 & 0xF] + FX32(3);
    } else if (collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND)) {
        if (collisionFlag & TOUCHES_QUICKSAND)
            jumpVelocity = constants->quicksandInJumpVelocity;
        else
            jumpVelocity = constants->quicksandJumpVelocity;
    } else if (MATH_ABS(velH) >= constants->dashMaxVelocity) {
        jumpVelocity = constants->jumpVelocity + DASH_JUMP_BONUS;
    } else {
        jumpVelocity = constants->jumpVelocity + walkSpeedJumpModifier[MATH_ABS(velH) >> 11 & 0xF];
    }
    if (isMini())
        jumpVelocity = FX_Mul(jumpVelocity, FX32(0.8125));
    else if (higherJumpFlag == 1)
        jumpVelocity = FX_Mul(jumpVelocity, FX32(0.84375));
    return jumpVelocity;
}

fx32 Player::getStompVelocity() const
{
    return processJumpVelocity(FX32(3.5));
}

void Player::countConsecutiveJump()
{
    consecutiveJumps++;
    if (consecutiveJumps > TRIPLE_JUMP)
        consecutiveJumps = 0;
}

inline bool Player::canJumpConsecutively() const
{
    return !(environmentFlag & ENVIRONMENT_SLOW_GROUND) && !(collisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND))
        && consecutiveJumpTimer != 0 && !(subActionFlag & SUB_ACTION_CARRYING);
}

void Player::setJumpVariation(bool noConsecutive, s8 variation)
{
    if (isMega()) {
        consecutiveJumps = 0;
        jumpVariation = 0;
        return;
    }
    if (noConsecutive) {
        if (!canJumpConsecutively() || MATH_ABS(velH) < CONSECUTIVE_JUMP_VELOCITY)
            consecutiveJumps = 0;
        if (!canJumpConsecutively())
            jumpVariation = 0;
    }
    if (variation >= 0)
        jumpVariation = variation;
}

bool Player::tryLandingJump()
{
    if (!(collisionFlag & TOUCHES_GROUND))
        return false;
    if (trySlideOnStairs())
        return true;
    if (getJumpKeyPressed()) {
        if (collisionFlag & TOUCHES_LEDGE) {
            JumpState jump(LEDGE_JUMP_VELOCITY, true, true, false, VARIATION_LEDGE);
            jumpFromLedge = true;
            restartJump(&jump);
            actionFlag &= ~ACTION_BOUNCY_BRICKS_JUMP;
            physicsFlag &= ~PHYSICS_WATER_TALL_JUMP;
            return true;
        }
        if (!(collisionFlag & TOUCHES_COLLAPSED_STAIRS)) {
            if (!trySpinBlockJump()) {
                countConsecutiveJump();
                consecutiveJumpTimer = CONSECUTIVE_JUMP_TIME;
                restartJump(NULL);
                actionFlag &= ~ACTION_BOUNCY_BRICKS_JUMP;
                physicsFlag &= ~PHYSICS_WATER_TALL_JUMP;
            }
            return true;
        }
    }
    return false;
}
