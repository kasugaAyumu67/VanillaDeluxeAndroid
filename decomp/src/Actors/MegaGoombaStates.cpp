// ov014
#include "Actors/BossKey.hpp"
#include "Actors/MegaGoomba.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageScene.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SNDInternal.hpp"

enum {
    SFX_GROW = 0x5E,
    SFX_BIG_STEP = 0x5F,
    SFX_FALLS = 0x61,
    SFX_SHRINKS = 0x62,
    SFX_GONE = 0x63,
    SFX_SMALL_STEP = 0x65,
    SFX_LANDS = 0x8A,
    SFX_BOSS_DEATH = 0x1B3
};

enum BossParticle {                         // in the boss's file
    PARTICLE_KEY = 0,                       // the first of so many
    PARTICLE_KEY_COUNT = 6,
    PARTICLE_BURN = 6,
    PARTICLE_BURN_2 = 7,
    PARTICLE_SQUASH = 0xB,                  // the first of so many
    PARTICLE_SQUASH_COUNT = 5,
    PARTICLE_STEP_LEFT = 0x12,              // while it looks to the right
    PARTICLE_STEP_RIGHT,
    PARTICLE_STEP_LEFT_MIRRORED,
    PARTICLE_STEP_RIGHT_MIRRORED
};

enum {
    SHAKE_STEP = 4,
    SHAKE_GROWS = 7
};

enum { FRAME_FALL_LANDS = 44 };

enum Foot { NO_FOOT, LEFT_FOOT, RIGHT_FOOT };

#define ANIMATION_SPEED FX32(0.5)
#define GRAVITY FX32(-0.1875)
#define GROWN_SCALE 0x7330
#define GROWN_OFFSET_Y FX32(6)

inline void MegaGoomba::playAnimation(u32 animation, u32 face)
{
    model.init(animation, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
    faceAnimation.init(face, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
}

inline void MegaGoomba::createSquashParticles()
{
    Vec3 place(position.x, position.y + FX32(76), position.z);
    for (s32 i = 0; i < PARTICLE_SQUASH_COUNT; i++)
        Particle::Handler::createParticleBoss(PARTICLE_SQUASH + i, place);
}

bool MegaGoomba::spawnKeyState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        Vec3 place(position.x, position.y + FX32(64), position.z);
        spawnActor(BossKey::BOSS_KEY_ID, 0, &place, NULL, NULL, NULL);
        Stage::zoomCenter = Stage::ZOOM_AROUND_FOCUS;
        flags |= FLAG_DEFEATED;
        place.y = position.y + FX32(16);
        for (s32 i = 0; i < PARTICLE_KEY_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_KEY + i, place);
        destroy(true);
    }
    return true;
}

bool MegaGoomba::defeatedState(void*)
{
    if (updateStep == 0) {
        cooldownB = 2;
        updateStep++;
        Stage::stageClearerID = 0;
        zooms = false;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        endStep = END_STARTS;
        updateEndFlash();
        if (!playerIsFree)
            Game::getPlayer(Stage::stageClearerID)->scoreComboStandard = 0;
    } else if (updateStep != -1) {
        Vec3 place(position.x, position.y + FX32(16), position.z);
        burnEmitterIDs[0] = Particle::Handler::runEmitterBoss(burnEmitterIDs[0], PARTICLE_BURN, place, NULL, NULL, NULL,
                                                              Particle::ControllerManual::getHandlerController());
        burnEmitterIDs[1] = Particle::Handler::runEmitterBoss(burnEmitterIDs[1], PARTICLE_BURN_2, place, NULL, NULL, NULL,
                                                              Particle::ControllerManual::getHandlerController());
        updateEndFlash();
        if (cooldownB == 1) {
            SND::playSFX(SFX_SHRINKS, &position);
            SND::playSFX(SFX_BOSS_DEATH, &position);
        }
        if (cooldownB == 0) {
            scale.x -= FX32(0.125);
            if (scale.x <= 0)
                scale.x = 0;
            scale.y = scale.x;
            scale.z = scale.x;
            if (scale.x == 0) {
                SND::playSFX(SFX_GONE, &position);
                switchState(&MegaGoomba::spawnKeyState, NULL);
            }
        }
    }
    return true;
}

bool MegaGoomba::fallState(void*)
{
    if (updateStep == 0) {
        cooldownB = 128;
        updateStep++;
        if (!playerIsFree)
            Game::getPlayer(attackerID)->leaveTransition();
        playAnimation(ANIMATION_DEAD, FACE_DEAD);
        stepTimer = 0;
        if (isPlayerInView())
            SND::stopBGM(30);
    } else if (updateStep != -1) {
        u32 frame = getNextFrame();
        countDown(stepTimer);
        if (stepTimer == 0 && frame == FRAME_FALL_LANDS) {
            stepTimer = 3;
            SND::playSFX(SFX_FALLS, &position);
            ViewShaker::start(SHAKE_STEP, viewID);
        }
        if (model.finished()) {
            SND::playSFX(SFX_LANDS, &position);
            switchState(&MegaGoomba::defeatedState, NULL);
        }
        model.update();
        faceAnimation.update();
    }
    return true;
}

bool MegaGoomba::lastSquashState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_DAMAGE, FACE_DAMAGE);
        createSquashParticles();
        zooms = false;
        StageLayout::lookLocked |= 1;
        stop();
        rotation.y = 0;
        cooldownA = 64;
        unk796 = 1;
    } else if (updateStep != -1) {
        if (!playerIsFree) {
            Player* player = Game::getPlayer(attackerID);
            player->position.y = headEndPosition.y;
            if (squashedByMega) {
                player->velocity.x = 0;
                player->velH = 0;
            }
        }
        if (model.finished()) {
            switchState(&MegaGoomba::fallState, NULL);
            ViewShaker::start(SHAKE_STEP, viewID);
            squashedByMega = false;
        }
        model.update();
        faceAnimation.update();
    }
    return true;
}

bool MegaGoomba::lastHitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        stop();
        playAnimation(ANIMATION_DEAD_2, FACE_DEAD_2);
        StageLayout::lookLocked |= 1;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        if (model.finished()) {
            SND::playSFX(SFX_LANDS, &position);
            switchState(&MegaGoomba::defeatedState, NULL);
        }
        model.update();
        faceAnimation.update();
    }
    return true;
}

// Slower and slower, for a full turn at least and until it looks at the screen.
bool MegaGoomba::spinState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        stop();
        spinDirection = getHorizontalDirectionToPlayer(position);
        spinSpeed = 0x2000;
        spunAngle = 0;
        spinBraking = 0x80;
        unk796 = 1;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        spunAngle += (u16)spinSpeed;
        spinSpeed -= spinBraking;
        if (spinSpeed <= 0x100)
            spinSpeed = 0x100;
        if (spinDirection != RIGHT)
            rotation.y += spinSpeed;
        else
            rotation.y -= spinSpeed;
        if ((u32)spunAngle >= 0x10000 && rotation.y < 0x4000 && rotation.y > -0x4000) {
            spinBraking = 0x100;
            if (rotation.y < 0x400 && rotation.y > -0x400) {
                rotation.y = 0;
                switchState(&MegaGoomba::lastHitState, NULL);
            }
        }
    }
    return true;
}

bool MegaGoomba::throwOffState(void*)
{
    if (updateStep == 0) {
        Player* player = Game::getPlayer(attackerID);
        thrownPlayerID = attackerID;
        player->leaveTransition();
        fx32 playerX = player->position.x;
        fx32 playerZ = player->position.z;
        fx32 velocityX = playerX < position.x ? FX32(-6) : FX32(6);
        player->velocity.x = velocityX;
        player->velH = velocityX;
        player->doTallJump(FX32(3.5), 8, true, true, 0);
        player->position.x = playerX;
        player->position.y = playerY;
        player->position.z = playerZ;
        player->subActionFlag |= PlayerBase::SUB_ACTION_NO_GROUND_POUND;
        updateStep++;
        playAnimation(ANIMATION_DAMAGE_END, FACE_DAMAGE_END);
        nextFunction = &MegaGoomba::turnState;
    } else if (updateStep == -1) {
        Game::getPlayer(thrownPlayerID)->actionFlag &= ~PlayerBase::ACTION_BOUNCY_BRICKS_JUMP;
    } else {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        if (model.finished()) {
            switchState(&MegaGoomba::turnState, NULL);
            turnsSlowly = false;
        }
        model.update();
        faceAnimation.update();
    }
    return true;
}

bool MegaGoomba::squashState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_DAMAGE, FACE_DAMAGE);
        stop();
        cooldownA = 32;
        createSquashParticles();
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        Game::getPlayer(attackerID)->position.y = headEndPosition.y;
        if (model.finished() && cooldownA == 0)
            switchState(&MegaGoomba::throwOffState, NULL);
        model.update();
        faceAnimation.update();
    }
    return true;
}

bool MegaGoomba::knockedBackState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        playAnimation(ANIMATION_DAMAGE_2, FACE_DAMAGE_2);
        accelH = FX32(0.125);
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        if (model.finished() && isInState(&MegaGoomba::knockedBackState))
            switchState(nextFunction, NULL);
        model.update();
        faceAnimation.update();
    }
    return true;
}

bool MegaGoomba::turnState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = FX32(1);
        targetVelocity.y = FX32(-8);
        targetVelocity.z = 0;
        accelV = GRAVITY;
        direction ^= 1;
        turnTimer = 32;
        turnStands = false;
        model.frameController.setAnimationType(FrameCtrl::ONCE);
    } else if (updateStep != -1) {
        updateBlinking();
        updateSquash();
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        if (!turnStands) {
            if (model.finished()) {
                turnStands++;
                stop();
            }
            updateSteps();
        } else {
            countDown(turnTimer);
            if (turnTimer == 1)
                model.frameController.setAnimationType(FrameCtrl::LOOPING);
            if (turnTimer == 0) {
                if (turnsSlowly) {
                    if (rotateToTarget((s16*)directionalRotationY, (s16*)slowTurnSpeeds))
                        switchState(&MegaGoomba::walkState, NULL);
                } else {
                    if (rotateToTarget((s16*)directionalRotationY, (s16*)turnSpeeds))
                        switchState(&MegaGoomba::walkState, NULL);
                }
                updateSteps();
            }
        }
        model.update();
    }
    return true;
}

bool MegaGoomba::walkState(void*)
{
    u8 walkDirection = direction;
    if (updateStep == 0) {
        updateStep++;
        squashTimer = 0;
        faceAnimation.init(FACE_BLINK, FrameCtrl::ONCE, FX32(1), 0);
        if (damageStage == 0) {
            model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(0.75), 0);
            velocity.x = walkVelocities[walkDirection];
            velocity.y = 0;
            velocity.z = 0;
            faceAnimation.setSpeed(FX32(0.75));
        } else if (damageStage == 1) {
            model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
            velocity.x = walkVelocitiesMiddle[walkDirection];
            velocity.y = 0;
            velocity.z = 0;
        } else {
            model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1.25), 0);
            velocity.x = walkVelocitiesFast[walkDirection];
            velocity.y = 0;
            velocity.z = 0;
            faceAnimation.setSpeed(FX32(1.25));
        }
        accelV = GRAVITY;
        squashScale = scale.y;
    } else if (updateStep != -1) {
        updateBlinking();
        updateSquash();
        updateVerticalVelocity();
        applyMovement();
        if (updateCollisionSensors() & TOUCHES_SIDES) {
            switchState(&MegaGoomba::turnState, NULL);
            turnsSlowly = false;
            walkTimer += 32;
        }
        updateSteps();
        if (walkTimer != 0) {
            walkTimer--;
        } else {
            u32 random = getRandom() >> 16;
            if (damageStage == 2)
                walkTimer = (random & 0x7F) + 128;
            else
                walkTimer = (random >> 8) + 192;
            if ((random & 2) == 0 && !isInState(&MegaGoomba::turnState)) {
                switchState(&MegaGoomba::turnState, NULL);
                turnsSlowly = true;
            }
        }
        model.update();
    }
    return true;
}

void MegaGoomba::updateBlinking()
{
    if (blinkTimer != 0) {
        blinkTimer--;
    } else {
        u32 random = getRandom() >> 16;
        if (random & 1) {
            blinkTimer = (random & 0x7F) + 64;
            blinking = true;
            faceAnimation.setFrame(0);
        }
    }
    if (blinking) {
        faceAnimation.update();
        if (faceAnimation.finished())
            blinking = false;
    }
}

bool MegaGoomba::growState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SCALE_UP, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        SND::playSFX(SFX_GROW, &position);
        SND::playBGM(BGM_BOSS, false);
        ViewShaker::start(SHAKE_GROWS, viewID);
        zooms = true;
        Game::setPlayerInCutscene(true);
    } else if (updateStep == -1) {
        flags &= ~FLAG_IN_SCENE;
        linkColliders();
    } else {
        scale.x += FX32(0.25);
        growOffsetY += 0x3D7;
        if (growOffsetY >= GROWN_OFFSET_Y)
            growOffsetY = GROWN_OFFSET_Y;
        if (scale.x >= GROWN_SCALE)
            scale.x = GROWN_SCALE;
        scale.y = scale.x;
        scale.z = scale.x;
        if (model.finished()) {
            Game::getPlayer(0)->endCutscene();
            Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
            Stage::clockStops &= ~Stage::CLOCK_BOSS;
            initTopPlatform();
            initLeftPlatform();
            initRightPlatform();
            growOffsetY = GROWN_OFFSET_Y;
            renderOffset.y = growOffsetY;
            ViewShaker::reset();
            switchState(&MegaGoomba::walkState, NULL);
        }
        model.update();
    }
    return true;
}

bool MegaGoomba::walkInState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(0.75), 0);
        velocity.x = FX32(-0.5);
        velocity.y = 0;
        velocity.z = 0;
        arrived = false;
        playerLooksAtIt = true;
    } else if (updateStep != -1) {
        applyMovement();
        if (!arrived) {
            updateSmallSteps();
            if (position.x <= growPositionX) {
                position.x = growPositionX;
                arrived = true;
                growTimer = 30;
                stop();
                model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
            }
        } else {
            countDown(growTimer);
            if (growTimer == 0)
                switchState(&MegaGoomba::growState, NULL);
        }
        model.update();
    }
    return true;
}

bool MegaGoomba::waitActivationState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        turnTimer = 16;
        model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        stop();
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        if (Stage::events & (u64)1 << (events.first - 1)) {
            switchState(&MegaGoomba::walkInState, NULL);
            flags |= FLAG_AWAKE | FLAG_IN_SCENE;
            Stage::zoomCenter = 3;          // the same as ZOOM_AROUND_ROOM
        }
        model.update();
    }
    return true;
}

bool MegaGoomba::isPlayerInView()
{
    if (Game::getPlayer(Game::getLocalPlayer()->linkedPlayerID)->viewID != viewID)
        return false;
    playerInView = true;
    return true;
}

// The faster animation can skip a frame, so there it looks for two.
void MegaGoomba::updateSteps()
{
    u32 frame = getNextFrame();
    bool fast = damageStage == 2;
    countDown(stepTimer);
    if (stepTimer == 0) {
        if (frame == 1 || frame == 16 || (fast && (frame == 2 || frame == 17))) {
            stepTimer = fast ? 4 : 3;
            ViewShaker::start(SHAKE_STEP, viewID);
            SND::playSFX(SFX_BIG_STEP, &position);
        }
    }

    u32 foot = NO_FOOT;
    countDown(smokeTimer);
    if (smokeTimer == 0) {
        if (frame == 15 || (fast && frame == 16))
            foot = RIGHT_FOOT;
        else if (frame == 30 || (fast && frame == 31))
            foot = LEFT_FOOT;
        if (foot != NO_FOOT)
            smokeTimer = fast ? 4 : 3;
    }
    if (foot == NO_FOOT)
        return;
    if (rotation.y >= 0) {
        if (foot == LEFT_FOOT)
            Particle::Handler::createParticleBoss(PARTICLE_STEP_LEFT, leftLegPosition);
        else
            Particle::Handler::createParticleBoss(PARTICLE_STEP_RIGHT, rightLegPosition);
    } else {
        if (foot == LEFT_FOOT)
            Particle::Handler::createParticleBoss(PARTICLE_STEP_LEFT_MIRRORED, leftLegPosition);
        else
            Particle::Handler::createParticleBoss(PARTICLE_STEP_RIGHT_MIRRORED, rightLegPosition);
    }
}

void MegaGoomba::updateSmallSteps()
{
    u32 frame = getNextFrame();
    bool fast = damageStage == 2;
    countDown(stepTimer);
    if (stepTimer != 0)
        return;
    if (frame == 1 || frame == 16 || (fast && (frame == 2 || frame == 17))) {
        stepTimer = fast ? 4 : 3;
        SND::playSFX(SFX_SMALL_STEP, &position);
    }
}

// Down and up again after the player jumped on its head, less and less.
void MegaGoomba::updateSquash()
{
    if (squashTimer == 0)
        return;
    squashTimer--;
    if (squashTimer >= 24) {
        squashStep = FX32(0.25);
    } else if (squashTimer >= 8) {
        squashStep = FX32(0.125);
    } else {
        if (squashTimer == 1) {
            squashScale = scale.x;
            scale.y = squashScale;
            return;
        }
        squashStep = FX32(0.0625);
    }
    if (!squashRises) {
        squashCount++;
        squashScale -= squashStep;
        if (squashCount >= 4) {
            squashRises ^= 1;
            squashCount = 0;
        }
    } else {
        squashScale += squashStep;
        if (squashScale >= scale.x) {
            squashScale = scale.x;
            squashRises ^= 1;
        }
    }
    scale.y = squashScale;
}

void MegaGoomba::updateEndFlash()
{
    enum { DENSITY_STEP = 12 };
    switch (endStep) {
    case END_STARTS:
        flashStep = BossFlash::BRIGHTENS;
        burning = false;
        BossFlash::setup();
        fogDensity = 0x80;
        BossFlash::setDensity(fogTable, fogDensity);
        BossFlash::setWhite();
        endStep = END_FLASHES_SOON;
        flashCount = 0;
        fogFlag = true;
        break;
    case END_FLASHES_SOON:
        burning = true;
        flashTimer = 6;
        endStep = END_FLASHES;
        endTimer = 0;
        Particle::Handler::setPolygonAttributeBoss(0x8000);
        break;
    case END_FLASHES:
        if (flashStep == BossFlash::BRIGHTENS) {
            fogDensity += DENSITY_STEP;
            flashTimer--;
            if (flashTimer == 0) {
                flashTimer = 4;
                flashStep = BossFlash::DARKENS;
            }
        } else if (flashStep == BossFlash::DARKENS) {
            fogDensity -= DENSITY_STEP;
            flashTimer--;
            if (flashTimer == 0) {
                flashTimer = 6;
                flashStep = BossFlash::BRIGHTENS;
                flashCount++;
                if (flashCount == 2)
                    endStep = END_TURNS_WHITE;
            }
        }
        BossFlash::setDensity(fogTable, fogDensity);
        break;
    case END_TURNS_WHITE:
        if (fogDensity < 0xFF) {
            if (fogDensity >= 0xF8)
                fogDensity = 0xFF;
            else
                fogDensity += 8;
        } else {
            flashTimer = 20;
            endStep = END_WAITS;
        }
        BossFlash::setDensity(fogTable, fogDensity);
        break;
    case END_WAITS:
        if (endTimer >= 80)                 // never: nothing counts it
            endStep = END_DONE;
        break;
    }
}
