// ov019
#include "Actors/MontyTank.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Game/StageView.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Save.hpp"

enum { OBJECT_KEY = 0x5D };

enum {
    SFX_BUMP = 0x151,
    SFX_BOSS_DEATH = 0x1B3,
    SFX_EXPLOSION = 0x1B8
};

enum BossParticle {
    PARTICLE_KEY = 0,                       // the first of so many
    PARTICLE_KEY_COUNT = 6,
    PARTICLE_BURN = 6,
    PARTICLE_BURN_2 = 7,
    PARTICLE_EXPLOSION = 0x10,              // three each
    PARTICLE_BUMP = 0x13
};

enum {
    SHAKE_BUMP = 2,
    SHAKE_BIG = 9
};

enum { FLASHES_OVER = BossFlash::TURNS_WHITE + 1 };    // it is white, and explodes soon

enum { WAIT_FRAMES = 28 };                  // before it comes in, when Bowser Jr.'s scene was shown already

#define FRONT_Z FX32(512)                   // of particles
#define DENSITY_STEP 12
#define CAMERA_ACCELERATION FX32(0.00390625)
#define FAR_DISTANCE 0x48                   // in pixels
#define TURN_BACK_DISTANCE FX32(48)         // from the picture's center, when it rushes

const u8 MontyTank::allIdle[BODY_COUNT] = { 1, 3, 7 };
const fx32 MontyTank::cameraOffsets[2] = { FX32(-96), FX32(-160) };
const fx32 MontyTank::rushVelocities[2] = { FX32(1.5), FX32(-1.5) };

inline void MontyTank::updateColliders()
{
    wheelCollider.updatePosition();
    for (s32 i = 0; i <= topBody; i++) {
        bodyColliders[i].updatePosition();
        cannonColliders[i].updatePosition();
    }
}

inline void MontyTank::move()
{
    updateVerticalVelocity();
    applyMovement();
    updateColliders();
    collisionMgr.updateBottomSensor(false);
    updateBounce(FX32(0.1875), FX32(1), FX32(0.5));
}

void MontyTank::explodeState()
{
    if (tankStep == 0) {
        Player* player = Game::getPlayer(0);
        Vec3 place = position;
        place.y += bodyHeights[topBody];
        spawnActor(OBJECT_KEY, 1, &place, NULL, NULL, NULL);
        player->scoreComboStandard = 0;
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        for (s32 i = 0; i < PARTICLE_KEY_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_KEY + i, place);
        for (s32 i = 0; i < 3; i++)
            Particle::Handler::createParticleBoss(PARTICLE_EXPLOSION + i, place);
        for (s32 i = 0; i < BODY_COUNT; i++)
            switchBodyState(i, BODY_BLOWN_OFF);
        wheelCollider.unlink();
        wheelPosition = position;
        wheelVelocity.x = FX32(-0.5);
        wheelVelocity.y = FX32(1.5);
        wheelVelocity.z = 0;
        ViewShaker::start(SHAKE_BIG, viewID);
        SND::playSFX(SFX_EXPLOSION, &place);
        Game::addMegaDestructionScore(player->linkedPlayerID, 10);
        tankStep++;
        return;
    }
    if (tankStep == -1)
        return;
    updateBodies();
    if (goneParts() == GONE_ALL)
        destroy(true);
}

inline void MontyTank::fadeToWhite()
{
    if (fogDensity >= 0xFF)
        return;
    if (fogDensity >= 0xF8) {
        fogDensity = 0xFF;
        flashStep = FLASHES_OVER;
    } else {
        fogDensity += 8;
    }
    setWhiteFog();
}

void MontyTank::beatenState()
{
    if (tankStep == 0) {
        beaten = true;
        burnsStill = true;
        endTimer = 80;
        velocity.x = 0;
        flashDelay = 96;
        stopDriveSFX();
        tankStep++;
        return;
    }
    if (tankStep == -1) {
        burnsStill = false;
        camera.stop();
        Particle::Handler::resetPolygonAttributeBoss();
        flashStep = BossFlash::OFF;
        return;
    }
    updateColliders();
    if (hitFlashTimer != 0)
        return;
    if (flashStep == BossFlash::OFF)
        startFlash();
    if (flashDelay != 0) {
        flashDelay--;
        if (flashDelay == 0) {
            burning = true;
            flashTimer = 6;
            Particle::Handler::setPolygonAttributeBoss(0x8000);
            SND::playSFX(SFX_BOSS_DEATH, &position);
        }
    } else if (flashStep == BossFlash::BRIGHTENS) {
        fogDensity += DENSITY_STEP;
        flashTimer--;
        if (flashTimer == 0) {
            flashTimer = 4;
            flashStep = BossFlash::DARKENS;
        }
        setWhiteFog();
    } else if (flashStep == BossFlash::DARKENS) {
        fogDensity -= DENSITY_STEP;
        flashTimer--;
        if (flashTimer == 0) {
            flashTimer = 6;
            flashStep = BossFlash::BRIGHTENS;
            flashCount++;
            if (flashCount == 2)
                flashStep = BossFlash::TURNS_WHITE;
        }
        setWhiteFog();
    } else if (flashStep == BossFlash::TURNS_WHITE) {
        fadeToWhite();
    } else if (endTimer != 0) {
        endTimer--;
    } else {
        switchTankState(&MontyTank::explodeState);
    }
    if (!burning)
        return;
    Vec3 place = position;
    place.y += bodyHeights[topBody];
    burnEmitterIDs[0] = Particle::Handler::runEmitterBoss(burnEmitterIDs[0], PARTICLE_BURN, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
    burnEmitterIDs[1] = Particle::Handler::runEmitterBoss(burnEmitterIDs[1], PARTICLE_BURN_2, place, NULL, NULL, NULL,
                                                          Particle::ControllerManual::getHandlerController());
}

void MontyTank::slowDownState()
{
    if (tankStep == 0) {
        targetVelocity.x = 0;
        accelH = FX32(0.03125);
        tankStep++;
        return;
    }
    if (tankStep == -1) {
        accelH = 0;
        camera.start();
        return;
    }
    updateHorizontalVelocity();
    move();
    updateBodies();
    if (velocity.x != 0 || !areAllIdle())
        return;
    if (bodiesToAdd != 0)
        switchTankState(&MontyTank::stopState);
    else
        switchTankState(&MontyTank::driveState);
}

void MontyTank::rushState()
{
    if (tankStep == 0) {
        rushTimer = 240;
        velocity.x = rushVelocities[getHorizontalDirectionToPlayer(position)];
        tankStep++;
        return;
    }
    if (tankStep == -1)
        return;
    move();
    updateBodies();
    fx32 distance = position.x - Stage::getCameraCenterX(0);
    if (rushTimer != 0) {
        rushTimer--;
    } else if (MATH_ABS(distance) < FX32(32)) {
        switchTankState(&MontyTank::slowDownState);
        return;
    }
    if (distance >= TURN_BACK_DISTANCE)
        velocity.x = rushVelocities[LEFT];
    else if (distance <= -TURN_BACK_DISTANCE)
        velocity.x = rushVelocities[RIGHT];
}

void MontyTank::stopState()
{
    if (tankStep == 0) {
        camera.stop();
        targetVelocity.x = 0;
        pauseTimer = 64;
        accelH = FX32(0.0078125);
        tankStep++;
        return;
    }
    if (tankStep == -1) {
        accelH = 0;
        return;
    }
    updateHorizontalVelocity();
    move();
    updateBodies();
    if (!areAllIdle())
        return;
    if (pauseTimer != 0)
        pauseTimer--;
    else
        switchTankState(&MontyTank::rushState);
}

inline void MontyTank::checkPlayerDistance()
{
    getClosestPlayer(&playerDistance, NULL);
    playerIsFar = cooldownB == 0 && MATH_ABS(playerDistance) >= FAR_DISTANCE;
}

inline void MontyTank::shootAll()
{
    for (s32 i = 0; i <= topBody; i++) {
        shootDelays[i] = Net::getRandomBelow(5) << 5;
        switchBodyState(i, BODY_SHOOTS);
    }
}

// The middle one always does, unless the player was on top a moment ago.
inline void MontyTank::turnSome()
{
    for (s32 i = 0; i <= topBody; i++) {
        if ((i == 1 && cooldownB == 0) || Net::getRandomBelow(2) != 0)
            switchBodyState(i, BODY_TURNS);
    }
}

void MontyTank::driveState()
{
    if (tankStep == 0) {
        shakesPlayerOff = false;
        targetVelocity.x = FX32(0.25);
        accelH = FX32(0.0078125);
        camera.setSpeed(FX32(0.25), CAMERA_ACCELERATION);
        tankStep++;
        return;
    }
    if (tankStep == -1) {
        accelH = 0;
        return;
    }
    if (cooldownA == 0 && cooldownB == 0) {
        cooldownA = 96;
        camera.setOffset(cameraOffsets[getHorizontalDirectionToPlayer(position)]);
    }
    if (playerOnTop) {
        if (playerOnTopTimer < 90)
            playerOnTopTimer++;
        else
            shakesPlayerOff = true;
    } else {
        playerOnTopTimer = 0;
    }
    updateHorizontalVelocity();
    move();
    updateBodies();
    if (topBody != 0) {
        if (areAllIdle()) {
            checkPlayerDistance();
            attackTimer++;
            if (attackTimer > 64) {
                attackTimer = 0;
                if (playerIsFar && shootsNext) {
                    shootsNext = false;
                    shootAll();
                } else {
                    shootsNext = true;
                    turnSome();
                }
            }
        }
    } else {
        // It only turns when the player has been behind it for a while.
        if (bodyDirections[0] == (playerDistance < 0))
            attackTimer = 96;
        else
            countDown(attackTimer);
        if (areAllIdle()) {
            checkPlayerDistance();
            if (attackTimer == 0) {
                switchBodyState(0, BODY_TURNS);
            } else if (playerIsFar) {
                shootDelays[0] = 128;
                switchBodyState(0, BODY_SHOOTS);
            }
        }
    }
    if (MATH_ABS(playerDistance) > 0x30)
        cooldownB = 0;
    if (bodiesToAdd != 0 || shakesPlayerOff)
        switchTankState(&MontyTank::stopState);
}

void MontyTank::introState()
{
    Player* player = Game::getPlayer(0);
    if (tankStep == 0) {
        accelH = FX32(0.00390625);
        velocity.x = FX32(2);
        targetVelocity.x = FX32(2);
        fx32 offset;
        if (player->currentPowerup == POWERUP_SMALL)
            offset = FX32(-52);
        else if (player->isMini())
            offset = FX32(-54);
        else if (player->isMega())
            offset = FX32(-36);
        else
            offset = FX32(-52);
        camera.init(this, offset, FX32(-2), FX32(2), CAMERA_ACCELERATION, 0);
        rotation.x = 0;
        introTimer = 112;
        Stage::inventoryLocked = true;
        bodyRotations[0].x = 0;
        introStep = 0;
        SND::playSFX(SFX_DRIVE, &position);
        tankStep++;
        return;
    }
    if (tankStep == -1) {
        accelH = 0;
        return;
    }
    updateHorizontalVelocity();
    move();
    if (camera.arrived) {
        if (introStep != 0) {
            switchTankState(&MontyTank::driveState);
        } else {
            player->endCutscene();
            Stage::clockStops &= ~Stage::CLOCK_BOSS;
            Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
            camera.init(this, cameraOffsets[0], 0, FX32(0.25), CAMERA_ACCELERATION, 0);
            player->doBossBump(Vec2(FX32(4.5), 0));
            velocity.x = 0;
            targetVelocity.x = FX32(0.25);
            velocity.y = FX32(3.5);
            SND::playSFX(SFX_BUMP, &position);
            Vec3 place(position.x + cannonPositions[0].x + cannonSizes[0].x, position.y + cannonPositions[0].y,
                       FRONT_Z);
            for (s32 i = 0; i < 3; i++)
                Particle::Handler::createParticleBoss(PARTICLE_BUMP + i, place);
            ViewShaker::start(player->isMega() ? SHAKE_BIG : SHAKE_BUMP, viewID);
            introStep++;
        }
    }
    if (introStep != 0) {
        Math::stepFx<s16>(rotation.x, 0, 0xC0);
        bodyRotations[0].x = rotation.x;
        return;
    }
    // It tilts just before it hits the player.
    fx32 distance = player->position.x - position.x;
    if (MATH_ABS(distance) < (player->isMega() ? FX32(88) : FX32(72))) {
        Math::stepFx<s16>(rotation.x, 0x1000, 0x100);
        bodyRotations[0].x = rotation.x;
    }
}

void MontyTank::waitForEventState()
{
    if (tankStep == 0) {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        waitTimer = Save::animationPlayed() ? WAIT_FRAMES : 0;
        tankStep++;
        visible = false;
        return;
    }
    if (tankStep == -1) {
        visible = true;
        return;
    }
    if (!(Stage::events & (1ULL << (events.first - 1))))
        return;
    if (waitTimer != 0) {
        if (waitTimer == WAIT_FRAMES && Save::animationPlayed())
            SND::playStageBGM(BGM_BOSS);
        waitTimer--;
        return;
    }
    switchTankState(&MontyTank::introState);
}

void MontyTank::updateTank()
{
    (this->*tankFunction)();
}

void MontyTank::switchMoleState(StateFunction function)
{
    if (moleFunction == function)
        return;
    if (isSet(moleFunction)) {
        moleStep = -1;
        (this->*moleFunction)();
    }
    lastMoleFunction = moleFunction;
    moleFunction = function;
    moleStep = 0;
    (this->*moleFunction)();
}

void MontyTank::switchBodyState(s32 body, s32 state)
{
    if (state == bodyStates[body])
        return;
    bodySteps[body] = -1;
    (this->*bodyFunctions[bodyStates[body]])(body);
    bodyStates[body] = state;
    bodySteps[body] = 0;
    (this->*bodyFunctions[bodyStates[body]])(body);
}

void MontyTank::switchTankState(StateFunction function)
{
    if (tankFunction == function)
        return;
    if (isSet(tankFunction)) {
        tankStep = -1;
        (this->*tankFunction)();
    }
    lastTankFunction = tankFunction;
    tankFunction = function;
    tankStep = 0;
    (this->*tankFunction)();
}
