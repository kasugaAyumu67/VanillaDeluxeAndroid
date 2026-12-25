// ov028
#include "Actors/Bowser.hpp"
#include "Actors/BowserJr.hpp"
#include "Actors/KoopaTroopa.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageZoom.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// What Bowser Jr. does, from the end back to the beginning of the fight.

enum {
    LIFT = 0xA8,                            // the objects he can fight on
    TILT_METAL_DISH = 0xA9
};

enum { VIEW_SHAKE_BEATEN = 6 };

enum {
    PARTICLE_BEATEN_LANDS = 0x51,
    PARTICLE_GUARD_1,
    PARTICLE_GUARD_2,
    PARTICLE_DIZZY,
    PARTICLE_DUST = 0xA0
};

enum LoseStep {
    LOSE_FLIES,
    LOSE_BOUNCES,
    LOSE_LIES,
    LOSE_SPINS_AWAY                         // with Bowser
};

enum BridgeGoneStep {
    BRIDGE_GONE_RUNS,                       // on in the air
    BRIDGE_GONE_WAITS,
    BRIDGE_GONE_FALLS
};

enum {
    AIR_RUN_TIME = 32,
    AIR_WAIT_TIME = 40,
    LOSE_LIE_TIME = 4,
    SPIN_AWAY_TIME = 180,
    SQUASH_TIME = 4,
    DOWN_TIME = 256,
    DOWN_SHAKE_TIME = 64,                   // at the end of it
    HIDE_TIME = 64,
    HOLD_TIME = 64,
    AFTER_THROW_TIME = 64,
    RUN_TIME = 192,
    NO_TURN_TIME = 96,
    STAND_TIME = 32
};

#define ANIMATION_SPEED FX32(0.5)
#define RUN_ANIMATION_STEP FX32(0.125)
#define SKID_ANIMATION_STEP FX32(0.015625)
#define FALL_ANIMATION_VELOCITY FX32(-2)    // from then on he falls
#define STOMP_HEIGHT FX32(14.625)           // where the player stands on him
#define STOMP_JUMP_VELOCITY FX32(0.34375)
#define NEAR_DISTANCE 24                    // in pixels
#define SMOKE_Z FX32(16)

inline void BowserJr::hide()
{
    switchState(guardFunction);
    if (phase != PHASE_COUNT - 1)
        guardTimer = HIDE_TIME;
}

inline void BowserJr::makePlayerLook() const
{
    Game::setPlayerLookAtPosition(Vec3(headPosition));
}

inline bool BowserJr::isOutOfPicture() const
{
    FxRect box;
    box.x = 0;
    box.y = viewOffset.y << 12;
    box.halfWidth = FX32(16);
    box.halfHeight = renderSize.y << 11;
    return Stage::isOutsideCamera(position, box, Game::localPlayerID);
}

inline void BowserJr::dropShell()
{
    throwShell();
    thrownShellTimer = 28;
}

inline fx32 BowserJr::getRunVelocity() const
{
    if (isThrower()) {
        if (withBowser || phase == 0)
            return throwerVelocities1[direction];
        return phase == 1 ? throwerVelocities2[direction] : throwerVelocities3[direction];
    }
    if (speedLevel == 0)
        return phase <= 1 ? runnerSlowVelocities[direction] : runnerFastVelocities[direction];
    if (speedLevel == 1)
        return phase == 0 ? runnerSlowVelocities[direction] : runnerFastVelocities[direction];
    if (phase == 0)
        return runnerSlowVelocities[direction];
    return phase == 1 ? runnerFastVelocities[direction] : runnerFastestVelocities[direction];
}

bool BowserJr::bridgeGoneState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        step = BRIDGE_GONE_RUNS;
        play(ANIMATION_RUN, FrameCtrl::LOOPING, FX32(2));
        waitTimer = AIR_RUN_TIME;
        setBib(BIB_OVER_MOUTH);
    } else if (updateStep != -1) {
        if (step == BRIDGE_GONE_RUNS) {
            countDown(waitTimer);
            if (waitTimer == 0) {
                step = BRIDGE_GONE_WAITS;
                waitTimer = AIR_WAIT_TIME;
            }
        } else if (step == BRIDGE_GONE_WAITS) {
            countDown(waitTimer);
            if (waitTimer == 0)
                step = BRIDGE_GONE_FALLS;
        } else {
            move();
            if (isOutOfPicture()) {
                visible = false;
                Base::destroy();
            }
        }
        model.update();
    }
    return true;
}

bool BowserJr::endState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 16;
    } else if (updateStep != -1) {
        if (cooldownA == 0) {
            Stage::stageClearerID = Game::getPlayer(Game::localPlayerID)->linkedPlayerID;
            Base::destroy();
            Game::fader.fadingMode = FadeMask::MODE_PLAYER_ON_SCREEN_2;
            Stage::exitLevel(Stage::EXIT_LEVEL_BEATEN);
        }
    }
    return true;
}

bool BowserJr::fleeState()
{
    makePlayerLook();
    Game::setPlayerLookingAtTarget(true);
    if (updateStep == 0) {
        updateStep++;
        velocity.x = FX32(4);
        velocity.y = FX32(7);
        play(ANIMATION_JUMP, FrameCtrl::ONCE, ANIMATION_SPEED);
        falling = false;
        SND::playSFX(SFX_JR_JUMP, &position);
        SND::playSFX(SFX_JR_THROW, &position);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        if (velocity.y <= FALL_ANIMATION_VELOCITY && !falling) {
            falling = true;
            play(ANIMATION_FALL, FrameCtrl::ONCE, ANIMATION_SPEED);
        }
        applyMovement();
        if (isOutOfPicture()) {
            visible = false;
            switchState(endFunction);
            Stage::freezeFlag = false;
        }
        model.update();
    }
    return true;
}

bool BowserJr::fleeCrouchState()
{
    makePlayerLook();
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_CROUCH, FrameCtrl::ONCE, ANIMATION_SPEED);
        velocity.x = 0;
        velocity.y = 0;
        noZoom = true;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (model.finished())
            switchState(fleeFunction);
        model.update();
    }
    return true;
}

bool BowserJr::fleeTurnState()
{
    makePlayerLook();
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_STAND, FrameCtrl::LOOPING, ANIMATION_SPEED);
        velocity.x = 0;
        velocity.y = 0;
        direction = RIGHT;
        turning = true;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (updateTurn(true))
            switchState(fleeCrouchFunction);
        model.update();
    }
    return true;
}

bool BowserJr::loseGetUpState()
{
    makePlayerLook();
    if (updateStep == 0) {
        updateStep++;
        waitTimer = LOSE_LIE_TIME;
        step = 0;
        Stage::requests |= Stage::STAGE_HIDES_HUD;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        countDown(waitTimer);
        if (step == 0) {
            if (waitTimer == 0) {
                play(ANIMATION_LOSE_2, FrameCtrl::ONCE, FX32(1));
                step = 1;
                SND::playSFX(SFX_JR_GETS_UP, &position);
            }
        } else {
            if (getNextFrame() == FX32(52))
                SND::playSFX(SFX_JR_SHIVER, &position);
            if (model.finished()) {
                if (rotation.y == directionalRotationY[0])
                    switchState(fleeCrouchFunction);
                else
                    switchState(fleeTurnFunction);
            }
        }
        model.update();
    }
    return true;
}

bool BowserJr::loseLieState()
{
    if (updateStep == 0) {
        updateStep++;
        beaten = true;
        Stage::freezeFlag = true;
        if (!withBowser) {
            Game::getLocalPlayer()->actionFlag |= Player::ACTION_BOWSER_JR_BEATEN;
            Stage::endFlags |= Stage::END_ANY_PLAYER;
        }
    } else if (updateStep != -1) {
        if (withBowser)
            return true;
        if (Stage::endFlags & Stage::END_PLAYER_POSED)
            switchState(loseGetUpFunction);
    }
    return true;
}

bool BowserJr::loseState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = FX32(6);
        activeCollider.unlink();
        fallAngle = 0;
        step = LOSE_FLIES;
        unk5B8 = 0;
        bounces = 0;
        holdsShell = false;
        if (bibAnimation.animation->frame == BIB_HIDDEN)
            setBib(normalBib);
        if (!withBowser) {
            Stage::stageClearerID = Game::getPlayer(Game::localPlayerID)->linkedPlayerID;
            Stage::endFlags |= Stage::END_PLAYER_0 << Stage::stageClearerID;
        }
    } else if (updateStep != -1) {
        move();
        bool over = false;
        fallAngle += 0x1000;
        if (fallAngle >= 0x10000)
            fallAngle = 0x10000;
        if (step == LOSE_FLIES) {
            if (fallAngle >= 0x10000) {
                step = LOSE_BOUNCES;
                play(ANIMATION_LOSE_1, FrameCtrl::ONCE, ANIMATION_SPEED);
            }
        } else if (step == LOSE_BOUNCES) {
            if (updateCollisionSensors() & TOUCHES_BOTTOM) {
                if (bounces == 0) {
                    velocity.y = FX32(3);
                } else if (bounces == 1) {
                    velocity.y = FX32(1);
                } else {
                    velocity.y = FX32(0.5);
                    step = LOSE_LIES;
                    model.frameController.setAnimationType(FrameCtrl::ONCE);
                }
                if (withBowser) {
                    step = LOSE_SPINS_AWAY;
                    Bowser::setJuniorStatus(Bowser::JUNIOR_BEATEN);
                    timer = SPIN_AWAY_TIME;
                    rotationTranslation.y = FX32(14);
                }
                SND::playSFX(SFX_JR_LAND, &position);
                Particle::Handler::createParticle(PARTICLE_BEATEN_LANDS, position);
                bounces++;
            }
        } else if (step == LOSE_LIES) {
            if ((updateCollisionSensors() & TOUCHES_BOTTOM) && model.finished())
                over = true;
        } else {
            if (direction == RIGHT)
                rotation.x += 0x1000;
            else
                rotation.x -= 0x1000;
            countDown(timer);
            if (timer == 0) {
                visible = false;
                Base::destroy();
                ViewShaker::start(VIEW_SHAKE_BEATEN, viewID);
            }
        }
        if (over)
            switchState(loseLieFunction);
        if (step != LOSE_SPINS_AWAY)
            rotation.x = fallAngle;
        model.update();
    }
    return true;
}

bool BowserJr::fumeState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_FUME, FrameCtrl::ONCE, ANIMATION_SPEED);
        velocity.x = 0;
        velocity.y = 0;
        enableEntityHits();
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (model.finished()) {
            switchState(standFunction);
            waitTimer = STAND_TIME;
        }
        model.update();
    }
    return true;
}

bool BowserJr::damagedState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_DAMAGE, FrameCtrl::LOOPING, ANIMATION_SPEED);
        animationSpeed = ANIMATION_SPEED;
        squashTimer = SQUASH_TIME;
        if (isThrower())
            damageTimer = 96;
        else
            damageTimer = 64;
        fogFlag = true;
        blinkPause = 32;
        blinkOff = false;
        shakeCount = 0;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (squashTimer != 0) {
            squashTimer--;
            if (squashTimer == 1) {
                Player* player = Game::getPlayer(stompingPlayerID);
                player->leaveTransition();
                player->doJump(player->constants->jumpVelocity + STOMP_JUMP_VELOCITY, 0, true, true, 0);
                Vec3 place = player->position;
                fx32 velocityX = playerVelocityH >> 2;
                if ((velocityX < 0 ? -velocityX : velocityX) < FX32(1))
                    velocityX = place.x < position.x ? -FX32(1) : FX32(1);
                player->velH = velocityX;
                player->velocity.x = velocityX;
                place.y = position.y + FX_Mul(scale.y, STOMP_HEIGHT);
                player->position = place;
            }
        }
        if (damageTimer != 0) {
            damageTimer--;
            s32 shakeTime = 64;
            if (isRunner())
                shakeTime = 48;
            if (damageTimer < shakeTime) {
                shakeCount++;
                rotation.x += shakeSteps[shakeCount >> 2 & 1];
                slowDownAnimation(SKID_ANIMATION_STEP);
            }
        } else {
            if (isBeaten()) {
                rotation.x = 0;
                switchState(loseFunction);
            } else {
                rotation.x = 0;
                enableEntityHits();
                activeCollider.link();
                switchState(guardFunction);
            }
            if (phase != PHASE_COUNT - 1)
                guardTimer = HIDE_TIME;
        }
        if (squashTimer <= 1)
            model.update();
    }
    return true;
}

bool BowserJr::downState()
{
    if (updateStep == 0) {
        updateStep++;
        setShellBox();
        applyHitbox();
        downTimer = DOWN_TIME;
        play(ANIMATION_DOWN, FrameCtrl::LOOPING, ANIMATION_SPEED);
        shakeCount = 0;
    } else if (updateStep == -1) {
        rotation.x = 0;
    } else {
        move();
        updateCollisionSensors();
        countDown(downTimer);
        if (downTimer < DOWN_SHAKE_TIME) {
            shakeCount++;
            rotation.x += shakeSteps[shakeCount >> 2 & 1];
        }
        SND::playSFXContinuous(SFX_JR_STRUGGLE, &position);
        if (downTimer == 0) {
            enableEntityHits();
            setStandingBox(scale.y);
            applyHitbox();
            switchState(guardFunction);
        }
        dizzyEmitterID = Particle::Handler::runEmitter(dizzyEmitterID, PARTICLE_DIZZY, position, NULL, NULL, NULL, NULL);
        model.update();
    }
    return true;
}

bool BowserJr::knockedOverState()
{
    if (updateStep == 0) {
        play(ANIMATION_KNOCKED_OVER, FrameCtrl::ONCE, ANIMATION_SPEED);
        activeCollider.config.detectAttacks &= ~AC_BIT(ATTACK_ENTITY);
        updateStep++;
        holdsShell = false;
        velocity.x = 0;
        velocity.y = FX32(3);
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (model.finished())
            switchState(downFunction);
        model.update();
    }
    return true;
}

bool BowserJr::unguardState()
{
    if (updateStep == 0) {
        updateStep++;
        model.setSpeed(unguardSpeeds[type]);
        model.setFrame(model.frameController.getFrameCount());
        lastHideFrame = model.frameController.getFrameCount() - FX32(5);
        SND::playSFX(SFX_JR_GUARD_OFF, &position);
    } else if (updateStep == -1) {
        setStandingBox(scale.y);
        applyHitbox();
    } else {
        if (isThrower())
            updateHorizontalVelocity();
        move();
        CollisionResponse touched = updateCollisionSensors();
        if (!(touched & TOUCHES_BOTTOM)) {
            velocity.x = 0;
            velocity.y = 0;
            stepBack();
            turnBack();
        }
        if (touched & TOUCHES_SIDES)
            turnBack();
        fx32 frame = getNextFrame();
        shellFrame = frame;
        bool canHide = true;
        // The frame count above is no fx32, so this is always true: in the last phase he never goes back in.
        if (phase == PHASE_COUNT - 1 && lastHideFrame < frame)
            canHide = false;
        if (canHide) {
            s32 distanceX;
            s32 distanceY;
            Player* player = getClosestPlayer(&distanceX, &distanceY);
            if (distanceX < 0)
                distanceX = -distanceX;
            if (distanceX <= NEAR_DISTANCE && !(player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)) {
                switchState(guardFunction);
                model.setFrame(model.frameController.getFrameCount());
            }
        }
        if (frame < FX32(7))
            setBib(normalBib);
        if (model.finished() && isInState(unguardFunction))
            switchState(standFunction);
        model.update();
    }
    return true;
}

bool BowserJr::guardState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_GUARD, FrameCtrl::ONCE, guardSpeeds[phase]);
        guardTimer = guardTimes[phase];
        if (isThrower()) {
            accelH = guardAccels[phase];
            targetVelocity.x = 0;
        } else {
            velocity.x = 0;
            targetVelocity.x = 0;
        }
        velocity.y = 0;
        holdsShell = false;
        setShellBox();
        applyHitbox();
        SND::playSFX(SFX_JR_GUARD_ON, &position);
    } else if (updateStep != -1) {
        if (isThrower())
            updateHorizontalVelocity();
        move();
        CollisionResponse touched = updateCollisionSensors();
        if (!(touched & TOUCHES_BOTTOM)) {
            velocity.x = 0;
            velocity.y = 0;
            stepBack();
            turnBack();
        }
        if (touched & TOUCHES_SIDES)
            turnBack();
        if (isThrower() && velocity.x != 0)
            Particle::Handler::createSmokePuff(position.x, position.y, position.z + SMOKE_Z);
        countDown(guardTimer);
        fx32 frame = getNextFrame();
        if (frame >= FX32(3) && frame <= FX32(22)) {
            guardEmitterIDs[0] = Particle::Handler::runEmitter(guardEmitterIDs[0], PARTICLE_GUARD_1, position, NULL, NULL,
                                                               NULL, NULL);
            guardEmitterIDs[1] = Particle::Handler::runEmitter(guardEmitterIDs[1], PARTICLE_GUARD_2, position, NULL, NULL,
                                                               NULL, NULL);
        }
        shellFrame = frame;
        if (frame >= FX32(7))
            setBib(BIB_HIDDEN);
        if (model.finished()) {
            if (guardTimer == 0)
                switchState(unguardFunction);
            else
                SND::playSFXContinuous(SFX_JR_GUARDING, &position);
        }
        model.update();
    }
    return true;
}

bool BowserJr::throwState()
{
    if (updateStep == 0) {
        updateStep++;
        play(direction != 0 ? ANIMATION_THROW_LEFT : ANIMATION_THROW_RIGHT, FrameCtrl::ONCE, ANIMATION_SPEED);
        model.setSpeed(throwSpeeds[phase]);
        shellGUID = 0;
        SND::playSFX(SFX_JR_THROW, &position);
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (!chooseAction()) {
            if (thrownShell == SHELL_NOT_THROWN && getNextFrame() >= FX32(4)) {
                throwShell();
                thrownShellTimer = 16;
            }
            if (model.finished()) {
                switchState(standFunction);
                waitTimer = AFTER_THROW_TIME;
            }
        } else if (isInState(guardFunction)) {
            dropShell();
        }
        model.update();
    }
    return true;
}

bool BowserJr::holdShellState()
{
    if (updateStep == 0) {
        updateStep++;
        play(direction != 0 ? ANIMATION_HOLD_LEFT : ANIMATION_HOLD_RIGHT, FrameCtrl::LOOPING, ANIMATION_SPEED);
        shellAnimation.init(KoopaTroopa::animations, KoopaTroopa::ANIMATION_SHELL, OAM::Anim::LOOP, FX32(1), 3);
        holdTimer = HOLD_TIME;
        holdsShell = true;
        thrownShell = SHELL_NOT_THROWN;
        SND::playSFX(SFX_JR_TAKE_AIM, &position);
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (!chooseAction()) {
            if (holdTimer != 0)
                holdTimer--;
            else
                switchState(throwFunction);
        } else if (isInState(guardFunction)) {
            dropShell();
        }
        model.update();
    }
    return true;
}

void BowserJr::throwShell()
{
    if (thrownShell != SHELL_NOT_THROWN)
        return;
    u32 shellSettings = KoopaTroopa::SETTING_IN_SHELL | 1 << KoopaTroopa::SETTING_DESPAWNS_SHIFT;
    KoopaTroopa* shell = (KoopaTroopa*)spawnActor(KoopaTroopa::KOOPA_TROOPA, shellSettings, &handPosition, NULL, NULL,
                                                  NULL);
    if (shell != NULL) {
        if (withBowser)
            shell->bowserJrThrow(direction, 0);
        else
            shell->bowserJrThrow(direction, phase);
        shellGUID = shell->guid;
    }
    holdsShell = false;
    thrownShell = SHELL_JUST_THROWN;
}

bool BowserJr::takeShellState()
{
    if (updateStep == 0) {
        updateStep++;
        play(direction != 0 ? ANIMATION_TAKE_SHELL_LEFT : ANIMATION_TAKE_SHELL_RIGHT, FrameCtrl::ONCE, ANIMATION_SPEED);
        holdsShell = false;
        velocity.x = 0;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (!chooseAction()) {
            if (model.finished())
                switchState(holdShellFunction);
        }
        model.update();
    }
    return true;
}

bool BowserJr::landState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_LAND, FrameCtrl::ONCE, ANIMATION_SPEED);
        velocity.x = 0;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (model.finished())
            switchState(standFunction);
        model.update();
    }
    return true;
}

bool BowserJr::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_JUMP, FrameCtrl::ONCE, ANIMATION_SPEED);
        velocity.y = jumpVelocitiesY[type];
        if (isThrower())
            velocity.x = throwerJumpVelocitiesX[direction];
        else
            velocity.x = runnerJumpVelocitiesX[direction];
        SND::playSFX(SFX_JR_JUMP, &position);
        falling = false;
        Particle::Handler::createParticle(PARTICLE_DUST, position);
        position.x &= -FX32(1);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        if (velocity.y <= FALL_ANIMATION_VELOCITY && !falling) {
            falling = true;
            play(ANIMATION_FALL, FrameCtrl::ONCE, ANIMATION_SPEED);
        }
        applyMovement();
        if (updateCollisionSensors() & TOUCHES_BOTTOM) {
            switchState(landFunction);
            SND::playSFX(SFX_JR_LAND, &position);
            Particle::Handler::createParticle(PARTICLE_DUST, position);
        }
        model.update();
    }
    return true;
}

bool BowserJr::crouchState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_CROUCH, FrameCtrl::ONCE, ANIMATION_SPEED);
        timer = 1;
        velocity.y = 0;
        velocity.x = 0;
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (model.finished())
            switchState(jumpFunction);
        if (timer != 0)
            timer--;
        else
            model.update();
    }
    return true;
}

bool BowserJr::skidState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        if (isThrower())
            accelH = throwerSkidAccels[phase];
        else
            accelH = runnerSkidAccels[phase];
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        move();
        updateFootsteps();
        if (!skidsToTurn)
            slowDownAnimation(SKID_ANIMATION_STEP);
        CollisionResponse touched = updateCollisionSensors();
        if (touched & TOUCHES_BOTTOM) {
            if (skidsToTurn)
                Particle::Handler::createSmokePuff(position.x, position.y, position.z + SMOKE_Z);
        } else {
            velocity.x = 0;
            velocity.y = 0;
            stepBack();
        }
        if (touched & TOUCHES_SIDES)
            velocity.x = 0;
        updateTurn(!isThrower());
        if (velocity.x == 0 && !turning)
            switchState(standFunction);
        model.update();
    }
    return true;
}

bool BowserJr::runState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_RUN, FrameCtrl::LOOPING, 0);
        if (isThrower())
            accelH = withBowser ? throwerAccels[0] : throwerAccels[phase];
        else
            accelH = runnerAccels[phase];
        runTimer = (getRandom() >> 16 & 127) + RUN_TIME;
        lastStepFrame = 0;
        skidsToTurn = false;
        onDish = false;
        if (ProcessManager::getNextObjectByObjectID(TILT_METAL_DISH, NULL) != NULL)
            onDish = true;
    } else if (updateStep != -1) {
        countDown(noTurnTimer);
        if (noTurnTimer == 0)
            facePlayer();
        targetVelocity.x = getRunVelocity();
        speedUpAnimation(RUN_ANIMATION_STEP, FX32(1));
        updateHorizontalVelocity();
        move();
        updateFootsteps();
        CollisionResponse touched = updateCollisionSensors();
        if (!(touched & TOUCHES_BOTTOM)) {
            velocity.y = 0;
            stepBack();
            turnBack();
            if (!onDish) {
                // He leaves a player below him alone for a while.
                if (position.y - Game::getPlayer(0)->position.y > 0)
                    noTurnTimer = NO_TURN_TIME;
                else
                    noTurnTimer = 0;
            }
        }
        if (touched & TOUCHES_SIDES)
            turnBack();
        if (!chooseAction()) {
            if (isThrower() && targetVelocity.x == velocity.x)
                hide();
            if (isInState(runFunction)) {
                if (turning) {
                    skidsToTurn = true;
                    switchState(skidFunction);
                } else {
                    countDown(runTimer);
                    if (runTimer == 0)
                        switchState(skidFunction);
                }
            }
        }
        model.update();
    }
    return true;
}

bool BowserJr::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_RUN, FrameCtrl::LOOPING, 0);
        runTimer = (getRandom() >> 16 & 127) + RUN_TIME;
        accelH = FX32(0.09375);
    } else if (updateStep != -1) {
        facePlayer();
        speedUpAnimation(RUN_ANIMATION_STEP, FX32(0.5));
        targetVelocity.x = walkVelocities[direction];
        updateHorizontalVelocity();
        move();
        CollisionResponse touched = updateCollisionSensors();
        if (!(touched & TOUCHES_BOTTOM)) {
            velocity.y = 0;
            stepBack();
            turnBack();
        }
        if (touched & TOUCHES_SIDES)
            turnBack();
        if (!chooseAction()) {
            if (updateTurn(false)) {
                switchState(standFunction);
            } else {
                countDown(runTimer);
                if (runTimer == 0)
                    switchState(standFunction);
            }
        }
        model.update();
    }
    return true;
}

bool BowserJr::hopState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_RUN, FrameCtrl::LOOPING, FX32(1));
        model.setSpeed(hopSpeeds[phase]);
        velocity.x = 0;
        velocity.y = FX32(3);
        velocity.z = 0;
        Particle::Handler::createParticle(PARTICLE_DUST, position);
        SND::playSFX(SFX_JR_JUMP, &position);
    } else if (updateStep != -1) {
        move();
        if (updateCollisionSensors() & TOUCHES_BOTTOM) {
            SND::playSFX(SFX_JR_LAND, &position);
            Particle::Handler::createParticle(PARTICLE_DUST, position);
            switchState(runFunction);
        }
        model.update();
    }
    return true;
}

bool BowserJr::standState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_STAND, FrameCtrl::LOOPING, ANIMATION_SPEED);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        if (isRunner())
            waitTimer = 1;
        else
            waitTimer = STAND_TIME;
    } else if (updateStep == -1) {
        hopsFirst = false;
    } else {
        countDown(waitTimer);
        if (noTurnTimer == 0)
            facePlayer();
        move();
        if (!(updateCollisionSensors() & TOUCHES_BOTTOM)) {
            velocity.y = 0;
            stepBack();
            turnBack();
        }
        chooseAction();
        updateTurn(!isThrower());
        model.update();
    }
    return true;
}

bool BowserJr::introState()
{
    if (updateStep == 0) {
        updateStep++;
        play(ANIMATION_READY, FrameCtrl::ONCE, ANIMATION_SPEED);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        introStep = 0;
        laughed = false;
        SND::stopBGM(30);
    } else if (updateStep != -1) {
        move();
        updateCollisionSensors();
        if (waitsForEvent && (events.first != 0 || events.second != 0)) {
            if (Stage::events & eventMask)
                switchState(standFunction);
            model.update();
            return true;
        }
        s32 distanceX;
        s32 distanceY;
        Player* player = getClosestPlayer(&distanceX, &distanceY);
        countDown(waitTimer);
        fx32 frame = getNextFrame();
        if (!laughed && frame >= FX32(8)) {
            SND::playSFX(SFX_JR_LAUGH, &position);
            laughed = true;
        }
        if (introStep == 0) {
            player->subActionFlag |= Player::SUB_ACTION_RELEASE_KEYS;
            player->velH = 0;
            if (player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
                player->beginCutscene(false);
                Stage::busyFlags |= Stage::BUSY_BOSS_SCENE;
                Stage::clockStops |= Stage::CLOCK_BOSS;
                introStep = 1;
                Stage::freezeFlag = true;
            }
        } else if (introStep == 1) {
            if (model.finished()) {
                play(ANIMATION_STAND, FrameCtrl::LOOPING, ANIMATION_SPEED);
                activeCollider.config.detectGroups |= AC_BIT(GROUP_FIREBALL);
                activeCollider.config.detectAttacks |= AC_BIT(ATTACK_FIREBALL);
                switchState(standFunction);
                player->endCutscene();
                SND::playStageBGM(BGM_KUPPAJR);
                Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
                Stage::clockStops &= ~Stage::CLOCK_BOSS;
                waitTimer = 0;
                Stage::freezeFlag = false;
                hopsFirst = true;
                Base* lift = ProcessManager::getNextObjectByObjectID(LIFT, NULL);
                if (lift != NULL)
                    liftGUID = lift->guid;
                Base* dish = ProcessManager::getNextObjectByObjectID(TILT_METAL_DISH, NULL);
                if (dish != NULL)
                    dishGUID = dish->guid;
                if (!noZoom)
                    Stage::resetFocus();
            }
        }
        model.update();
    }
    return true;
}
