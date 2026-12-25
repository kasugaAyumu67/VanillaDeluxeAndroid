// ov015
#include "Actors/PeteyPiranha.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageView.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Save.hpp"

enum { OBJECT_KEY = 0x5D };

enum {
    SFX_UPSIDE_DOWN = 0xBA,
    SFX_BREATHE_IN = 0xBB,
    SFX_BREATHE_OUT = 0xBC,
    SFX_FLAP = 0xBD,
    SFX_SLIP = 0xBE,
    SFX_DIZZY = 0xBF,
    SFX_ATTACK = 0xC1,
    SFX_BOSS_DEATH = 0x1B3
};

enum BossParticle {                         // in the boss's file
    PARTICLE_KEY = 0,                       // the first of so many
    PARTICLE_KEY_COUNT = 6,
    PARTICLE_BURN = 6,
    PARTICLE_BURN_2 = 7,
    PARTICLE_FALL_LEFT = 8,                 // these are three each
    PARTICLE_FALL_RIGHT = 0xB,
    PARTICLE_LAND = 0x11,
    PARTICLE_DIVE = 0x12,
    PARTICLE_DIVE_2 = 0x13,
    PARTICLE_SLIP_LEFT = 0x14,              // two each
    PARTICLE_SLIP_RIGHT = 0x16,
    PARTICLE_DIZZY = 0x18,
    PARTICLE_SQUASHED = 0x19,               // the first of so many
    PARTICLE_SQUASHED_COUNT = 5
};

enum {
    SHAKE_SLIP = 3,
    SHAKE_FALL = 6
};

enum {                                      // of his animations
    FRAME_FLAP = 0,                         // the wings go down
    FRAME_GLIDE = 12,
    FRAME_WINGS_UP = 25
};

#define ANIMATION_SPEED FX32(0.5)
#define DIVE_SPEED FX32(-8)
#define DIVE_GRAVITY FX32(-0.75)
#define HOP_VELOCITY FX32(4.5)
#define FULL_TURN 0x2800                    // the angle he looks at when he turned faster and faster
#define DENSITY_STEP 12

const fx16 PeteyPiranha::flyVelocities[3][2] = {
    { FX32(3), FX32(-3) }, { FX32(3.25), FX32(-3.25) }, { FX32(3.5), FX32(-3.5) }
};
const fx16 PeteyPiranha::diveVelocities[3][2] = {
    { FX32(3), FX32(-3) }, { FX32(3.5), FX32(-3.5) }, { FX32(4), FX32(-4) }
};

inline bool PeteyPiranha::turnAround(const s16* speeds, const s16* angles)
{
    rotation.y += speeds[direction];
    if (rotation.y != angles[direction])
        return false;
    direction ^= 1;
    return true;
}

inline bool PeteyPiranha::turnFaster(s32 acceleration)
{
    if (turnSpeed < 0x400)
        turnSpeed += acceleration;
    if (direction == RIGHT) {
        rotation.y += turnSpeed;
        if (rotation.y < FULL_TURN)
            return false;
        rotation.y = FULL_TURN;
    } else {
        rotation.y -= turnSpeed;
        if (rotation.y > -FULL_TURN)
            return false;
        rotation.y = -FULL_TURN;
    }
    return true;
}

inline bool PeteyPiranha::land()
{
    if (velocity.y >= 0 || position.y > spawnPosition.y)
        return false;
    position.y = spawnPosition.y;
    return true;
}

void PeteyPiranha::updateState(s32 arg)
{
    getClosestPlayer(&playerDistance.x, &playerDistance.y);
    (this->*updateFunction)(arg);
}

inline void PeteyPiranha::setFog()
{
    BossFlash::setDensity(fogTable, fogDensity);
}

inline Vec3 PeteyPiranha::getEndPosition() const
{
    Vec3 place = navelPosition;
    if (direction == RIGHT)
        place.x -= FX32(16);
    else
        place.x += FX32(16);
    return place;
}

bool PeteyPiranha::defeatedState(s32 arg)
{
    if (updateStep == 0) {
        Game::getPlayer(0)->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        playAnimation(ANIMATION_DAMAGE, 0, FrameCtrl::ONCE, ANIMATION_SPEED);
        actionStep = DEFEAT_HURT;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    model.update();
    switch (actionStep) {
    case DEFEAT_HURT:
        if (model.frameController.finished() && !whiteFlag) {
            playAnimation(ANIMATION_DEAD, 2, FrameCtrl::ONCE, ANIMATION_SPEED);
            flashStep = BossFlash::BRIGHTENS;
            burning = false;
            BossFlash::setup();
            fogDensity = 0x80;
            setFog();
            BossFlash::setWhite();
            whiteFlag = true;
            burnEmitterIDs[0] = 0;
            burnEmitterIDs[1] = 0;
            actionStep = DEFEAT_WITHERS;
            flashCount = 0;
        }
        break;
    case DEFEAT_WITHERS:
        if (getFrame() == 34) {
            burning = true;
            flashTimer = 6;
            actionStep = DEFEAT_FLASHES;
            endTimer = 0;
            Particle::Handler::setPolygonAttributeBoss(0x8000);
        }
        break;
    case DEFEAT_FLASHES:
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
                    actionStep = DEFEAT_TURNS_WHITE;
            }
        }
        setFog();
        break;
    case DEFEAT_TURNS_WHITE:
        if (fogDensity < 0xFF) {
            if (fogDensity >= 0xF8)
                fogDensity = 0xFF;
            else
                fogDensity += 8;
        } else {
            flashTimer = 20;
            actionStep = DEFEAT_BURNS;
        }
        setFog();
        break;
    case DEFEAT_BURNS:
        if (endTimer >= 80) {
            Vec3 place = getEndPosition();
            spawnActor(OBJECT_KEY, 0, &place, NULL, NULL, NULL);
            for (s32 i = 0; i < PARTICLE_KEY_COUNT; i++)
                Particle::Handler::createParticleBoss(PARTICLE_KEY + i, place);
            Particle::Handler::resetPolygonAttributeBoss();
            destroy(true);
        }
        break;
    }
    if (burning) {
        endTimer++;
        Vec3 place = getEndPosition();
        if (burnEmitterIDs[0] == 0)
            SND::playSFX(SFX_BOSS_DEATH, &position);
        burnEmitterIDs[0] = Particle::Handler::runEmitterBoss(burnEmitterIDs[0], PARTICLE_BURN, place, NULL, NULL, NULL,
                                                              Particle::ControllerManual::getHandlerController());
        burnEmitterIDs[1] = Particle::Handler::runEmitterBoss(burnEmitterIDs[1], PARTICLE_BURN_2, place, NULL, NULL,
                                                              NULL, Particle::ControllerManual::getHandlerController());
    }
    return true;
}

bool PeteyPiranha::squashedState(s32 arg)
{
    if (updateStep == 0) {
        Game::getPlayer(0)->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::clockStops |= Stage::CLOCK_BOSS;
        SND::stopBGM(60);
        forceUpdate = true;
        for (s32 i = 0; i < PARTICLE_SQUASHED_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_SQUASHED + i, position);
        squashed = true;
        squashTimer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (squashTimer < 8) {
            squash.x += FX32(0.25);
            squash.y -= FX32(0.125);
        } else {
            squash.x -= FX32(0.25);
            squash.y += FX32(0.125);
        }
        wiggleScale.x = FX_Mul(squash.x, scale.x);
        wiggleScale.y = FX_Mul(squash.y, scale.y);
        wiggleScale.z = FX_Mul(squash.z, scale.z);
        squashTimer++;
        if (squashTimer == 7)
            Game::getPlayer(0)->doJump(FX32(6.28125), 0, false, true, 0);
        if (squashTimer >= 16) {
            wiggleScale.x = scale.x;
            wiggleScale.y = scale.y;
            wiggleScale.z = scale.z;
            switchState(&PeteyPiranha::defeatedState, ARG_NONE);
        }
    }
    return true;
}

bool PeteyPiranha::fallState(s32 arg)
{
    if (updateStep == 0) {
        pose = POSE_FALLING;
        accelH = 0;
        velocity.x = 0;
        actionStep = FALL_STARTS;
        switch (animationID) {
        case ANIMATION_ATTACK_START:
        case ANIMATION_ATTACK_END:
            actionStep = FALL_DOWN;
            break;
        case ANIMATION_FLY:
            playAnimation(ANIMATION_ATTACK_START, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
            targetVelV = DIVE_SPEED;
            accelV = DIVE_GRAVITY;
            actionStep = FALL_STARTS;
            break;
        case ANIMATION_STAND:
            switchState(&PeteyPiranha::slipState, ARG_NONE);
            break;
        default:
            if (!isBeaten())
                switchState(&PeteyPiranha::damagedState, ARG_NONE);
            else
                switchState(&PeteyPiranha::defeatedState, ARG_NONE);
            break;
        }
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        switch (actionStep) {
        case FALL_STARTS:
            if (model.frameController.finished()) {
                playAnimation(ANIMATION_ATTACK_END, 10, FrameCtrl::LOOPING, FX32(2));
                actionStep = FALL_DOWN;
            }
            break;
        case FALL_DOWN:
            updateVerticalVelocityClamped();
            applyMovement();
            if (land()) {
                Particle::Handler::createParticleBoss(PARTICLE_LAND, position);
                switchState(&PeteyPiranha::slipState, ARG_NONE);
            }
            break;
        }
    }
    return true;
}

// He glides for a moment before he comes down.
inline void PeteyPiranha::updateHopAnimation()
{
    if (velocity.y > 0 && velocity.y < FX32(3) && getFrame() == FRAME_GLIDE)
        return;
    model.update();
}

inline void PeteyPiranha::hopBack()
{
    velocity.x = -velocity.x;
    turning = TURNS_AROUND;
    turnSpeed = 0x80;
    direction ^= 1;
}

bool PeteyPiranha::hopState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_FLY, 10, FrameCtrl::LOOPING, ANIMATION_SPEED);
        velocity.x = 0;
        hitPlayer = false;
        pose = POSE_UPRIGHT;
        nodeRotation = ROTATES_LEGS;
        if (arg == ARG_TURN)
            turning = TURNS_AROUND;
        actionStep = HOP_CROUCHES;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    switch (actionStep) {
    case HOP_CROUCHES:
        position.y -= FX32(1);
        leftLegRotation.y -= 0x800;
        rightLegRotation.y += 0x800;
        if (leftLegRotation.y == -0x3000) {
            actionStep = HOP_CROUCHED;
            timer = 5;
        }
        break;
    case HOP_CROUCHED:
        timer--;
        if (timer == 0) {
            SND::playSFX(SFX_FLAP, &position);
            actionStep = HOP_STRETCHES;
        }
        break;
    case HOP_STRETCHES:
        if (turning != TURNS_NOT && turnAround(hopTurnSpeeds, hopTurnAngles))
            turning = TURNS_NOT;
        position.y += FX32(2);
        leftLegRotation.y += 0x1000;
        rightLegRotation.y -= 0x1000;
        if (leftLegRotation.y == 0) {
            nodeRotation = ROTATES_NOTHING;
            hitPlayer = false;
            velocity.y = HOP_VELOCITY;
            accelV = FX32(-0.125);
            actionStep = HOP_ON_SPOT;
            Particle::Handler::createParticleBoss(PARTICLE_LAND, position);
        }
        break;
    case HOP_ON_SPOT:
        if (turning != TURNS_NOT && turnAround(hopTurnSpeeds, hopTurnAngles))
            turning = TURNS_NOT;
        updateVerticalVelocity();
        applyMovement();
        if (land()) {
            Particle::Handler::createParticleBoss(PARTICLE_LAND, position);
            velocity.x = direction == RIGHT ? FX32(1.5) : FX32(-1.5);
            velocity.y = HOP_VELOCITY;
            timer = ((Net::getRandom() & 0x1000) >> 12) + 1;
            pose = POSE_UPRIGHT;
            hitPlayer = false;
            SND::playSFX(SFX_FLAP, &position);
            actionStep = HOP_ALONG;
        }
        updateHopAnimation();
        break;
    case HOP_ALONG:
        updateVerticalVelocity();
        applyMovement();
        if (land()) {
            Particle::Handler::createParticleBoss(PARTICLE_LAND, position);
            if (hitPlayer || timer == 0) {
                actionStep = HOP_LANDED;
                pose = POSE_UPRIGHT;
            } else {
                timer--;
                velocity.y = HOP_VELOCITY;
                SND::playSFX(SFX_FLAP, &position);
            }
        } else if (direction == RIGHT) {
            if (position.x >= Stage::playerLimitRight[0] - FX32(16))
                hopBack();
        } else {
            if (position.x <= Stage::playerLimitLeft[0] + FX32(16))
                hopBack();
        }
        updateHopAnimation();
        break;
    case HOP_LANDED:
        model.update();
        if (turning == TURNS_NOT && getFrame() == FRAME_WINGS_UP) {
            if (direction != getHorizontalDirectionToPlayer(position))
                actionStep = HOP_TURNS;
            else
                switchState(&PeteyPiranha::flyState, ARG_NONE);
        }
        break;
    case HOP_TURNS:
        model.update();
        if (turnAround(hopTurnSpeeds, hopTurnAngles)) {
            timer = 20;
            actionStep = HOP_WAITS;
        }
        break;
    case HOP_WAITS:
        if (timer == 0 && getFrame() == FRAME_WINGS_UP) {
            switchState(&PeteyPiranha::flyState, ARG_NONE);
        } else {
            model.update();
            countDown(timer);
        }
        break;
    }
    if (actionStep >= HOP_ALONG && actionStep <= HOP_LANDED && turning != TURNS_NOT && turnFaster(0x80))
        turning = TURNS_NOT;
    return true;
}

bool PeteyPiranha::standUpState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_STAND, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
        pose = POSE_UPRIGHT;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (model.frameController.finished()) {
            bool hops = damage >= DAMAGE_HOPS;
            if (direction != getHorizontalDirectionToPlayer(position)) {
                if (hops)
                    switchState(&PeteyPiranha::hopState, ARG_TURN);
                else
                    switchState(&PeteyPiranha::flyState, ARG_TURN);
            } else {
                if (hops)
                    switchState(&PeteyPiranha::hopState, ARG_NONE);
                else
                    switchState(&PeteyPiranha::flyState, ARG_UNK1);
            }
        }
    }
    return true;
}

bool PeteyPiranha::damagedState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_DAMAGE, 0, FrameCtrl::ONCE, ANIMATION_SPEED);
        pose = POSE_UPRIGHT;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (model.frameController.finished()) {
            if (!isBeaten())
                switchState(&PeteyPiranha::standUpState, ARG_NONE);
            else
                switchState(&PeteyPiranha::defeatedState, ARG_NONE);
        } else if (isBeaten()) {
            switchState(&PeteyPiranha::defeatedState, ARG_NONE);
        }
    }
    return true;
}

bool PeteyPiranha::dizzyState(s32 arg)
{
    if (updateStep == 0) {
        accelH = 0;
        velocity.x = 0;
        actionStep = DIZZY_WAKES;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    bool dizzy = true;
    if (!isBeaten()) {
        if (updatePlatformHits() == HIT_DEFEATED)
            return true;
        if (hurt == true)
            dizzy = false;
    } else {
        dizzy = false;
    }
    model.update();
    switch (actionStep) {
    case DIZZY_WAKES:
        if (model.frameController.finished()) {
            if (isBeaten()) {
                switchState(&PeteyPiranha::defeatedState, ARG_NONE);
            } else if (!hurt) {
                playAnimation(ANIMATION_TRANCE, 10, FrameCtrl::LOOPING, ANIMATION_SPEED);
                timer = (3 - getStage()) * 180;
                actionStep = DIZZY_LIES;
            } else {
                switchState(&PeteyPiranha::standUpState, ARG_NONE);
            }
        }
        break;
    case DIZZY_LIES:
        if (hurt) {
            switchState(&PeteyPiranha::standUpState, ARG_NONE);
        } else if (timer != 0) {
            timer--;
        } else {
            playAnimation(ANIMATION_DOWN, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
            actionStep = DIZZY_GETS_UP;
        }
        break;
    case DIZZY_GETS_UP:
        if (model.frameController.finished()) {
            if (!isBeaten())
                switchState(&PeteyPiranha::standUpState, ARG_NONE);
            else
                switchState(&PeteyPiranha::defeatedState, ARG_NONE);
        } else if (getFrame() >= 10) {
            dizzy = false;
        }
        break;
    }
    if (dizzy) {
        Vec3 place = headPosition;
        place.y -= FX32(8);
        dizzyEmitterID = Particle::Handler::runEmitterBoss(dizzyEmitterID, PARTICLE_DIZZY, place, NULL, NULL, NULL,
                                                           NULL);
        SND::playSFXContinuous(SFX_DIZZY, &position);
    }
    return true;
}

bool PeteyPiranha::slipState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_SLIP, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
        ViewShaker::start(SHAKE_SLIP, viewID);
        SND::playSFX(SFX_SLIP, &position);
        velocity.x >>= 10;
        velocity.y = 0;
        timer = 40;
        actionStep = 0;
        slipped = false;
        hurt = false;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (getFrame() == 22 && !slipped) {
            slipped = true;
            u32 particle = direction != RIGHT ? PARTICLE_SLIP_LEFT : PARTICLE_SLIP_RIGHT;
            for (s32 i = 0; i < 2; i++)
                Particle::Handler::createParticleBoss(particle + i, position);
        } else if (pose != POSE_ON_BACK && getFrame() == 31) {
            pose = POSE_ON_BACK;
            SND::playSFX(SFX_UPSIDE_DOWN, &position);
            ViewShaker::start(SHAKE_FALL, viewID);
            u32 particle = direction != RIGHT ? PARTICLE_FALL_LEFT : PARTICLE_FALL_RIGHT;
            for (s32 i = 0; i < 3; i++)
                Particle::Handler::createParticleBossSimpleCollisionY(particle + i, position, &position.y);
            switchState(&PeteyPiranha::dizzyState, ARG_NONE);
        }
    }
    return true;
}

bool PeteyPiranha::flyState(s32 arg)
{
    if (updateStep == 0) {
        startFlying();
        if (arg == ARG_TURN)
            turning = TURNS_AROUND;
        if (arg == ARG_TURN_FASTER)
            turning = TURNS_FASTER;
        actionStep = FLY_RISES;
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    model.update();
    switch (actionStep) {
    case FLY_BRAKES:
        if (getFrame() == FRAME_FLAP)
            SND::playSFX(SFX_FLAP, &position);
        if (velocity.y < targetVelV) {
            updateVerticalVelocity();
            applyMovement();
            break;
        }
        passesLeft = (Net::getRandom() & 0x6000) >> 13;
        passesLeft++;
        if (passesLeft >= 4)
            passesLeft >>= 1;
        passed = false;
        hitPlayer = false;
        accelH = flyAcceleration;
        targetVelocity.x = flyVelocities[getStage()][direction];
        bobTimer = 0;
        maxFlapSpeed >>= 1;
        actionStep = FLY_ACROSS;
        break;
    case FLY_ACROSS: {
        if (model.frameController.speed > maxFlapSpeed)
            model.frameController.speed -= FX32(0.0625);
        bobTimer++;
        if (bobTimer <= 26) {
            velocity.y = FX32(-0.5);
        } else {
            velocity.y = FX32(0.5);
            if (bobTimer == 52)
                bobTimer = 0;
        }
        updateHorizontalVelocity();
        applyMovement();
        if (getFrame() == FRAME_FLAP)
            SND::playSFX(SFX_FLAP, &position);
        bool attacks = false;
        if (!passed && turning == TURNS_NOT) {
            if (direction == RIGHT) {
                if (playerDistance.x >= 32 && playerDistance.x <= attackDistance) {
                    passed = true;
                    passesLeft--;
                    if (passesLeft == 0) {
                        velocity.x = diveVelocities[getStage()][direction];
                        accelH = FX32(0.0625);
                        attacks = true;
                        if (position.x >= Stage::playerLimitRight[0] - FX32(48))
                            velocity.x >>= 1;
                        if (position.x >= Stage::playerLimitRight[0] - FX32(32))
                            velocity.x >>= 2;
                    }
                }
            } else {
                if (playerDistance.x <= -32 && playerDistance.x >= -attackDistance) {
                    passed = true;
                    passesLeft--;
                    if (passesLeft == 0) {
                        velocity.x = diveVelocities[getStage()][direction];
                        accelH = FX32(0.0625);
                        attacks = true;
                        if (position.x <= Stage::playerLimitLeft[0] + FX32(48))
                            velocity.x >>= 1;
                        if (position.x <= Stage::playerLimitLeft[0] + FX32(32))
                            velocity.x >>= 2;
                    }
                }
            }
        }
        if (attacks) {
            actionStep = FLY_AIMS;
            break;
        }
        bool atEnd;
        if (direction == RIGHT)
            atEnd = position.x >= Stage::playerLimitRight[0] - ((attackDistance - 24) << 12);
        else
            atEnd = position.x <= Stage::playerLimitLeft[0] + ((attackDistance - 24) << 12);
        if (atEnd) {
            accelH = flyAcceleration;
            direction ^= 1;
            targetVelocity.x = flyVelocities[getStage()][direction];
            turning = TURNS_AROUND;
            turnSpeed = 0x40;
        }
        if (turning != TURNS_NOT && turnFaster(turnAcceleration)) {
            turning = TURNS_NOT;
            passed = false;
        }
        break;
    }
    case FLY_AIMS:
        if (getFrame() >= 22 && getFrame() < FRAME_WINGS_UP) {
            targetVelV = DIVE_SPEED;
            accelV = DIVE_GRAVITY;
            playAnimation(ANIMATION_ATTACK_START, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
            SND::playSFX(SFX_ATTACK, &position);
            diveStep = 1;
            hitPlayer = false;
            actionStep = FLY_DIVES;
        } else if (model.frameController.speed < FX32(2)) {
            model.frameController.speed += FX32(0.25);
        }
        break;
    case FLY_DIVES:
        if (model.frameController.finished()) {
            playAnimation(ANIMATION_ATTACK_END, 10, FrameCtrl::LOOPING, FX32(2));
            diveStep = 2;
            timer = 5;
            actionStep = FLY_FALLS;
        }
        break;
    case FLY_FALLS:
        updateVerticalVelocityClamped();
        applyMovement();
        if (timer != 0) {
            timer--;
        } else if (land()) {
            Particle::Handler::createParticleBossSimpleCollisionY(PARTICLE_DIVE, position, &position.y);
            Particle::Handler::createParticleBoss(PARTICLE_DIVE_2, position);
            if (hitPlayer) {
                playAnimation(ANIMATION_HIT_START, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
                ViewShaker::start(SHAKE_FALL, viewID);
                actionStep = FLY_HIT_START;
            } else {
                switchState(&PeteyPiranha::slipState, ARG_NONE);
            }
            diveStep = 0;
        }
        break;
    case FLY_HIT_START:
        if (model.frameController.finished()) {
            playAnimation(ANIMATION_HIT_END, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
            velocity.x = 0;
            velocity.y = 0;
            actionStep = FLY_HIT_END;
        } else {
            countDown(timer);
        }
        break;
    case FLY_HIT_END:
        if (model.frameController.finished()) {
            startFlying();
            actionStep = FLY_RISES;
        }
        model.update();
        break;
    case FLY_RISES:
        if (turning == TURNS_AROUND) {
            if (turnAround(flyTurnSpeeds, flyTurnAngles))
                turning = TURNS_NOT;
        } else if (turning == TURNS_FASTER) {
            if (turnFaster(turnAcceleration)) {
                turning = TURNS_NOT;
                passed = false;
            }
        }
        updateVerticalVelocity();
        applyMovement();
        if (getFrame() == FRAME_FLAP)
            SND::playSFX(SFX_FLAP, &position);
        if (model.frameController.speed < maxFlapSpeed) {
            // It gets faster while the wings are up; when they come down he rises faster as well.
            if (flapSpeed == model.frameController.speed && getFrame() == FRAME_WINGS_UP) {
                model.frameController.speed += flapSpeedStep;
                if (model.frameController.speed > maxFlapSpeed)
                    model.frameController.speed = maxFlapSpeed;
            }
            if (flapSpeed + flapSpeedStep == model.frameController.speed && getFrame() == FRAME_FLAP) {
                riseVelocity += FX32(0.625);
                velocity.y = riseVelocity;
                flapSpeed += flapSpeedStep;
            }
        }
        if (timer == 0 && maxFlapSpeed == model.frameController.speed) {
            targetVelV = FX32(1.5);
            actionStep = FLY_BRAKES;
            if (damage < DAMAGE_STAGE)
                accelV = FX32(0.03125);
            else if (damage < 2 * DAMAGE_STAGE)
                accelV = FX32(0.125);
            else
                accelV = FX32(0.25);
        } else {
            countDown(timer);
        }
        break;
    }
    return true;
}

void PeteyPiranha::startFlying()
{
    velocity.x = 0;
    if (damage < DAMAGE_STAGE) {
        maxFlapSpeed = FX32(1);
        flapSpeedStep = FX32(0.125);
        flapSpeed = FX32(0.625);
        targetVelV = FX32(-0.5);
        accelV = -0x5C;
        velocity.y = FX32(0.625);
        riseVelocity = FX32(0.125);
        attackDistance = 80;
        turnAcceleration = 0x80;
        flyAcceleration = FX32(0.0625);
        timer = 90;
    } else if (damage < 2 * DAMAGE_STAGE) {
        maxFlapSpeed = FX32(1.25);
        flapSpeedStep = FX32(0.25);
        flapSpeed = FX32(0.625);
        targetVelV = FX32(-0.5);
        accelV = -0x3C;
        velocity.y = FX32(0.75);
        riseVelocity = FX32(0.25);
        attackDistance = 80;
        turnAcceleration = 0x80;
        flyAcceleration = FX32(0.09375);
        timer = 80;
    } else {
        maxFlapSpeed = FX32(1.5);
        flapSpeedStep = FX32(0.375);
        flapSpeed = FX32(0.625);
        targetVelV = FX32(-0.5);
        accelV = -0x2C;
        velocity.y = FX32(0.875);
        riseVelocity = FX32(0.375);
        attackDistance = 80;
        turnAcceleration = 0x80;
        flyAcceleration = FX32(0.125);
        timer = 70;
    }
    playAnimation(ANIMATION_FLY, 10, FrameCtrl::LOOPING, flapSpeed);
    model.frameController.setFrame(23);
    turning = TURNS_NOT;
    hitPlayer = false;
}

// Bowser Jr. wakes him up: the player waits.
inline void PeteyPiranha::beginScene()
{
    Rectangle<fx32> zone;
    StageZone::get(0, &zone);
    zoneLeft = zone.x;
    zoneRight = zone.x + zone.width;
    Stage::busyFlags |= Stage::BUSY_BOSS_SCENE;
    Game::getPlayer(0)->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
}

inline void PeteyPiranha::endScene()
{
    Game::getPlayer(0)->endCutscene();
    Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
    Stage::clockStops &= ~Stage::CLOCK_BOSS;
}

// The player looks up at one frame of his animation, the music begins at the other.
inline void PeteyPiranha::updateScene(u32 lookFrame, u32 musicFrame)
{
    if (timer == 0 && getFrame() == lookFrame) {
        timer = 1;
        Game::setPlayerInCutscene(true);
    } else if (timer == 1 && getFrame() == musicFrame) {
        SND::playStageBGM(BGM_BOSS);
        timer = 2;
    }
}

bool PeteyPiranha::wakeUpState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_SLEEP_MAME, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
        beginScene();
        nodeRotation = ROTATES_NOTHING;
        turning = TURNS_NOT;
        actionStep = 5;
        updateStep++;
    } else if (updateStep != -1) {
        if (actionStep == 5) {
            model.update();
            if (getFrame() == 22) {
                timer = 0;
                actionStep = 10;
            }
        } else if (actionStep == 10) {
            model.update();
            if (model.frameController.finished()) {
                switchState(&PeteyPiranha::flyState, ARG_NONE);
                endScene();
            } else {
                updateScene(90, 121);
            }
        }
    }
    return true;
}

bool PeteyPiranha::hitAwakeState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_SLEEP_DAMAGE, 10, FrameCtrl::ONCE, ANIMATION_SPEED);
        beginScene();
        timer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (model.frameController.finished()) {
            timer = 0;
            switchState(&PeteyPiranha::flyState, ARG_NONE);
            endScene();
        } else {
            updateScene(35, 61);
        }
    }
    return true;
}

inline void PeteyPiranha::breathe()
{
    if (getFrame() == 0 && timer == 0) {
        SND::playSFX(SFX_BREATHE_IN, &position);
        timer = 1;
    } else if (getFrame() == 66 && timer == 1) {
        SND::playSFX(SFX_BREATHE_OUT, &position);
        timer = 0;
    }
}

bool PeteyPiranha::sleepState(s32 arg)
{
    if (updateStep == 0) {
        playAnimation(ANIMATION_SLEEP, 0, FrameCtrl::LOOPING, ANIMATION_SPEED);
        pose = POSE_UPRIGHT;
        timer = 0;
        updateStep++;
    } else if (updateStep != -1) {
        model.update();
        if (Save::animationPlayed()) {
            breathe();
            if (Stage::events & eventMask) {
                activeCollider.link();
                switchState(&PeteyPiranha::wakeUpState, ARG_NONE);
            }
        } else {
            breathe();
            if (Stage::events & eventMask) {
                takeDamage(DAMAGE_NONE);
                blinkTimer = 90;
                activeCollider.link();
                switchState(&PeteyPiranha::hitAwakeState, ARG_NONE);
            }
        }
    }
    return true;
}

bool PeteyPiranha::switchState(StateFunction function, s32 arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}
