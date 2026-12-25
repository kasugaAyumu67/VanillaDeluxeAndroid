// ov017
#include "Actors/Lakithunder.hpp"
#include "Actors/LightningBolt.hpp"
#include "Actors/Spiny.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"

enum { OBJECT_KEY = 0x5D };

enum {
    SFX_SWOOP_START = 0x56,
    SFX_SWOOP = 0x57,
    SFX_APPEAR = 0x59,
    SFX_CHARGE = 0x5A,
    SFX_THROW = 0x5B,
    SFX_DOWN = 0x5C,
    SFX_BOUNCE = 0x1B0,
    SFX_BOSS_DEATH = 0x1B3
};

enum BossParticle {                         // in the boss's file
    PARTICLE_KEY = 0,                       // the first of so many
    PARTICLE_KEY_COUNT = 6,
    PARTICLE_BURN = 6,                      // two each
    PARTICLE_CHARGE = 0xB,
    PARTICLE_DISCHARGE = 0xD,
    PARTICLE_CLOUD = 0xF,
    PARTICLE_FLASH = 0x10,
    PARTICLE_SQUASHED = 0x17,               // the first of so many
    PARTICLE_SQUASHED_COUNT = 5
};

enum {
    BURN_TIME = 80,                         // of endTimer
    LIGHTNING_TIME = 64,
    DISCHARGE_TIME = 15,
    THROW_FRAME = 55,                       // of the animation: he lets go of it
    SPINY_COUNT = 2                         // he throws in a row
};

#define ANIMATION_SPEED FX32(0.5)
#define SLOW FX32(0.5)                      // slow enough for the next attack
#define EDGE FX32(8)                        // of him, from his middle
#define SPIN_SPEED_MIN 0x200
#define FULL_CIRCLE 0x10000
#define DENSITY_STEP 0x20

const u8 Lakithunder::bounceVolumes[3] = { 127, 70, 40 };
const fx32 Lakithunder::farSwoopVelocities[2] = { FX32(3.75), FX32(-3.75) };
const fx32 Lakithunder::defeatVelocities[2] = { FX32(2), FX32(-2) };
const fx32 Lakithunder::rollVelocities[2] = { FX32(1.5), FX32(-1.5) };
const fx32 Lakithunder::middleSwoopVelocities[2] = { FX32(3), FX32(-3) };
const fx32 Lakithunder::nearSwoopVelocities[2] = { FX32(2.5), FX32(-2.5) };
const fx32 Lakithunder::returnVelocities[2] = { FX32(4.5), FX32(-4.5) };
const fx32 Lakithunder::throwEndVelocities[2] = { FX32(3), FX32(-3) };
const fx32 Lakithunder::hoverVelocities[2] = { FX32(2.5), FX32(-2.5) };
const fx32 Lakithunder::circleOffsets[2] = { FX32(16), FX32(-16) };
const fx32 Lakithunder::swayVelocities[2] = { FX32(0.25), FX32(-0.25) };
const s32 Lakithunder::viewWidths[3] = { 8, 32, 16 };
const u8 Lakithunder::attackPatterns[3][4] = {
    { ATTACK_SWOOP, ATTACK_SWOOP, ATTACK_LIGHTNING, ATTACK_SWOOP },         // the last one isn't used
    { ATTACK_SWOOP, ATTACK_SPINIES, ATTACK_SWOOP, ATTACK_SPINIES },
    { ATTACK_SWOOP, ATTACK_LIGHTNING, ATTACK_SWOOP, ATTACK_SPINIES }
};

static inline fx32 getSize(fx32 value) { return value < 0 ? -value : value; }

inline void Lakithunder::setScale(fx32 size)
{
    scale.x = size;
    scale.y = size;
    scale.z = size;
}

inline void Lakithunder::playOnce(u32 id)
{
    model.init(id, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
}

inline void Lakithunder::playWait()
{
    model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
}

inline void Lakithunder::spin()
{
    if (direction != RIGHT)
        rotation.y += spinSpeed;
    else
        rotation.y -= spinSpeed;
}

inline void Lakithunder::lookAtPlayer(s32 distanceX, s32 distanceY)
{
    if (distanceY > 0)
        distanceY = -distanceY;
    Math::lerp(rotation.y, Math::atan2(distanceX, -distanceY), 16, 0x200);
}

inline void Lakithunder::startCharge()
{
    lightningTimer = LIGHTNING_TIME;
    chargeTimer = LIGHTNING_TIME + DISCHARGE_TIME;
    dischargeTimer = 0;
    playOnce(ANIMATION_LIGHTNING_START);
    runCharge();
    SND::playSFX(SFX_CHARGE, &position);
}

inline void Lakithunder::updateCharge()
{
    if (lightningTimer != 0)
        lightningTimer--;
    if (chargeTimer != 0)
        chargeTimer--;
    if (dischargeTimer != 0)
        dischargeTimer--;
    if (chargeTimer != 0)
        runCharge();
    if (lightningTimer == DISCHARGE_TIME)
        dischargeTimer = DISCHARGE_TIME;
    if (lightningTimer == DISCHARGE_TIME - 1)
        stopDischarge();
    if (dischargeTimer != 0)
        runDischarge();
}

inline bool Lakithunder::strike()
{
    playOnce(ANIMATION_LIGHTNING_END);
    stopCharge();
    LightningBolt* bolt = LightningBolt::spawn(Vec3(position));
    if (bolt == NULL)
        return false;
    bolt->setLakithunder(this);
    SND::playSFX(SFX_THUNDER, &position);
    return true;
}

inline void Lakithunder::setFog()
{
    BossFlash::setDensity(fogTable, fogDensity);
}

bool Lakithunder::defeatedState()
{
    if (updateStep == 0) {
        updateStep++;
        endTimer = 0x60;
        unk564 = 0x10;
        unk566 = 0;
        playOnce(ANIMATION_DEAD);
        Stage::stageClearerID = 0;
        Stage::endFlags |= Stage::END_PLAYER_0;
        SND::stopBGM(60);
        forceUpdate = true;
        Game::getPlayer(Stage::stageClearerID)->scoreComboStandard = 0;
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        defeatStep = DEFEAT_FALLS;
        defeatY = position.y;
        accelV = 0;
        velocity.y = FX32(-3);
        velocity.x = 0;
        whiteStep = WHITE_STARTS;
        groundY = 0;
        keptInView = false;
        statusFlags |= STATUS_DEFEATED;
        SND::playSFX(SFX_DOWN, &position);
        StageLayout::lookLocked |= 1;
        return true;
    }
    if (updateStep == -1)
        return true;

    updateVerticalVelocity();
    applyMovement();
    if (defeatStep == DEFEAT_FALLS) {
        fx32 bottom = defeatY - FX32(24);
        if (position.y <= bottom) {
            position.y = bottom;
            defeatStep = DEFEAT_BOUNCES;
            // Away from the edges of the screen.
            u8 side = LEFT;
            fx32 x = position.x - Stage::cameraX[0];
            if (x <= FX32(64))
                side = RIGHT;
#ifdef NSMB_PC
            else if (x < Stage::cameraWidth[0] - FX32(80))
#else
            else if (x < FX32(176))
#endif
                side = direction;
            velocity.x = defeatVelocities[side];
            velocity.y = FX32(6);
            bounceTimer = 5;
            bounceCount = 0;
            accelV = FX32(-0.1875);
        }
    } else if (defeatStep == DEFEAT_BOUNCES) {
        if (position.x <= FX32(512)) {
            position.x = FX32(512);
            velocity.x = -velocity.x;
        }
        if (bounceTimer != 0)
            bounceTimer--;
        if (bounceTimer == 0) {
            if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
                groundY = position.y;
                bounceCount++;
                accelV = FX32(-0.3125);
                velocity.x >>= 1;
                SND::playSFX(SFX_BOUNCE, &position, bounceVolumes[bounceCount - 1]);
                if (velocity.y < 0) {
                    velocity.y = -velocity.y;
                    if (velocity.y <= FX32(0.3125)) {
                        velocity.y = 0;
                        velocity.x = 0;
                    }
                    velocity.y = FX_Mul(velocity.y, FX32(0.875));
                }
            }
            if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING)
                velocity.x = -velocity.x;
            if (bounceCount >= 3) {
                velocity.x = 0;
                velocity.y = 0;
                defeatStep = DEFEAT_LIES;
                playOnce(ANIMATION_DEAD_LANDED);
            }
        }
    } else {
        collisionMgr.updateGroundCollision();
        renderOffset.y -= FX32(1);
        if (renderOffset.y <= FX32(-8))
            renderOffset.y = FX32(-8);
        Vec3 place = position;
        place.y += FX32(8);
        if (endTimer != 0)
            endTimer--;
        if (endTimer == 0) {
            removeWalls();
            Stage::zoomCenter = Stage::ZOOM_AROUND_FOCUS;
            spawnActor(OBJECT_KEY, 0, &place, NULL, NULL, NULL);
            for (s32 i = 0; i < PARTICLE_KEY_COUNT; i++)
                Particle::Handler::createParticleBoss(PARTICLE_KEY + i, place);
            destroy(true);
        } else if (endTimer == BURN_TIME + 1) {
            updateWhite();
        } else if (endTimer <= BURN_TIME) {
            if (burnEmitterIDs[0] == 0)
                SND::playSFX(SFX_BOSS_DEATH, &place);
            for (s32 i = 0; i < 2; i++) {
                Particle::ControllerBase* controller = Particle::ControllerManual::getHandlerController();
                burnEmitterIDs[i] = Particle::Handler::runEmitterBoss(burnEmitterIDs[i], PARTICLE_BURN + i, place,
                                                                      NULL, NULL, NULL, controller);
            }
            updateWhite();
        }
    }
    model.frameController.update();
    return true;
}

void Lakithunder::removeWalls()
{
    fx32 y = groundY + TILE_SIZE;
    for (s32 i = 0; i < 11; i++) {
        Stage::stageLayout->changeTile(528, TILE_PIXEL(-y), 0);
        Stage::stageLayout->changeTile(864, TILE_PIXEL(-y), 0);
        y += TILE_SIZE;
    }
}

bool Lakithunder::rollState()
{
    if (updateStep == 0) {
        updateStep++;
        rolled = 0;
        rollSpeed = 0x1000;
        unk54A = 0;
        acceleration = 0xA0;
        targetVelocity.x = rollVelocities[direction];
        velocity.x = 0;
        velocity.y = FX32(-2);
        accelH = acceleration;
    } else if (updateStep != -1) {
        updateSwoop();
        u8 done = 0;
        position.x = followCamera(position.x, getClosestPlayer(NULL, NULL)->linkedPlayerID);
        if (rolled >= FULL_CIRCLE * 5 / 4) {
            rollSpeed -= 0x200;
            if (rollSpeed <= 0x200)
                rollSpeed = 0x200;
        }
        rotation.x += rollSpeed;
        rolled += rollSpeed;
        if (rolled >= FULL_CIRCLE * 2) {
            rolled = FULL_CIRCLE * 2;
            rotation.x = 0;
            done++;
        }
        if (position.y >= spawnY) {
            position.y = spawnY;
            acceleration = 0;
            targetVelocity.x = 0;
            velocity.x = 0;
            accelH = acceleration;
            done++;
        }
        if (done == 2) {
            linkTimer = 16;
            resumeState(interruptedFunction);
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::squashedState()
{
    if (updateStep == 0) {
        updateStep++;
        setScale(FX32(1));
        Game::getPlayer(stompPlayerID)->tryEnterTransition(true);
        actionStep = SQUASH_FALLS;
        startBlinking(32);
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        activeCollider.unlink();
        velocity.x = 0;
        velocity.y = FX32(-4);
        Vec3 place = position;
        place.y += FX32(24);
        for (s32 i = 0; i < PARTICLE_SQUASHED_COUNT; i++)
            Particle::Handler::createParticleBoss(PARTICLE_SQUASHED + i, place);
        return true;
    }
    if (updateStep == -1) {
        Game::getPlayer(scenePlayerID)->leaveTransition();
        return true;
    }

    applyMovement();
    Player* player = Game::getPlayer(scenePlayerID);
    Vec3 place = player->position;
    place.y = headPosition.y;
    player->position = place;
    bool landed = collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING;
    if (landed)
        velocity.y = 0;
    switch (actionStep) {
    case SQUASH_FALLS:
        if (landed)
            actionStep++;
        break;
    case SQUASH_FLATTENS:
        scale.y -= FX32(0.0625);
        scale.x += FX32(0.0625);
        if (scale.x >= FX32(1.5)) {
            scale.x = FX32(1.5);
            squashTimer = 32;
            actionStep++;
        }
        break;
    case SQUASH_STAYS:
        if (squashTimer == 0)
            actionStep++;
        break;
    default:
        scale.y += FX32(0.125);
        scale.x -= FX32(0.125);
        if (scale.x <= FX32(1)) {
            setScale(FX32(1));
            switchState(sDefeatedState);
        }
        break;
    }
    model.frameController.update();
    return true;
}

bool Lakithunder::hurtState()
{
    if (updateStep == 0) {
        updateStep++;
        playOnce(ANIMATION_DAMAGE);
        accelH = FX32(0.1875);
        velocity.y = 0;
        targetVelocity.x = 0;
        goalRotationY = rotation.y;
        spinSpeed = 0x1000;
        actionStep = 0;
        activeCollider.unlink();
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        applyMovement();
        bool isBack = false;                // where he looked before
        if (actionStep == 0 || spinSpeed != SPIN_SPEED_MIN)
            spin();
        else if (Math::stepFx<s16>(rotation.y, goalRotationY, spinSpeed))
            isBack = true;
        if (targetVelocity.x == velocity.x) {
            actionStep = 1;
            spinSpeed -= 0x80;
            if (spinSpeed <= SPIN_SPEED_MIN) {
                spinSpeed = SPIN_SPEED_MIN;
                if (isBack) {
                    checkView();
                    if (interruptedFunction == &sSwoopState && !swooping) {
                        swooping = true;
                        startSwoop();
                    }
                    resumeState(interruptedFunction);
                    activeCollider.link();
                }
            }
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::stunnedState()
{
    if (updateStep == 0) {
        updateStep++;
        playOnce(ANIMATION_DAMAGE);
    } else if (updateStep != -1) {
        s32 distanceX;
        s32 distanceY;
        position.x = followCamera(position.x, getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID);
        if (stunTimer != 0)
            stunTimer--;
        if (stunTimer == 0)
            resumeState(interruptedFunction);
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::lightningState()
{
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID;
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = hoverVelocities[isRightOfMiddle(position.x, playerID)];
        velocity.y = 0;
        accelH = 0x80;
        cooldownA = 64;
        lightningTimer = 0;
        checkView();
        playWait();
        return true;
    }
    if (updateStep == -1) {
        visible = true;
        return true;
    }

    if (!boltHitPlayer) {
        if (isOutOfView) {
            fx32 left = Stage::cameraX[playerID];
            fx32 right = left + Stage::cameraWidth[playerID];
            if (position.x - EDGE > left && position.x + EDGE < right)
                isOutOfView = false;
        }
        if (isOutOfView) {
            hover(HOVER_ACROSS);
            cooldownA++;                    // it doesn't run yet
        } else {
            hover(HOVER_IN_VIEW);
        }
    }
    s32 count = getStage() != 0 ? 3 : 2;
    if (lightningCount >= count) {
        if (cooldownB == 0) {
            if (getSize(velocity.x) < SLOW)
                chooseAttack();
            else if (boltHitPlayer)
                hover(HOVER_IN_VIEW);
        }
    } else if (cooldownA == 0 && lightningTimer == 0) {
        startCharge();
    }
    updateCharge();
    if (lightningTimer == 1) {
        strike();
        flashScreen();
        cooldownA = 32;
        cooldownB = 64;
        lightningCount++;
    }
    if (model.animID == ANIMATION_LIGHTNING_END && model.finished())
        playWait();
    model.frameController.update();
    return true;
}

void Lakithunder::checkView()
{
    s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
    isOutOfView = false;
    boltHitPlayer = false;
    fx32 left = Stage::cameraX[playerID];
    fx32 right = left + Stage::cameraWidth[playerID];
    if (position.x - EDGE <= left || position.x + EDGE >= right)
        isOutOfView = true;
}

void Lakithunder::flashScreen()
{
    s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
    Vec3 middle(Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1),
                -(Stage::cameraY[playerID] + (Stage::cameraHeight[playerID] >> 1)), position.z);
    Particle::Handler::createParticleBoss(PARTICLE_FLASH, middle);
}

bool Lakithunder::throwState()
{
    s32 distanceX;
    s32 distanceY;
    Player* player = getClosestPlayer(&distanceX, &distanceY);
    if (updateStep == 0) {
        updateStep++;
        Spiny* spiny = Spiny::spawn(position, Spiny::SETTING_BOUNCY | Spiny::FORM_EGG);
        if (spiny != NULL) {
            spiny->thunderLakituGUID = guid;
            spiny->held = true;
            spinyGUID = spiny->guid;
        }
        model.init(ANIMATION_THROW, FrameCtrl::ONCE, FX32(1), 0);
    } else if (updateStep == -1) {
        playWait();
    } else {
        hover(HOVER_ACROSS);
        if (model.getFrame() == THROW_FRAME && spinyGUID != 0) {
            Spiny* spiny = (Spiny*)ProcessManager::getObjectByID(spinyGUID);
            if (spiny != NULL) {
                spiny->held = false;
                throwSpiny(*spiny);
                spiny->position.x = handPosition.x;
                spiny->position.y = handPosition.y;
                spiny->position.z = FX32(192);
                SND::playSFX(SFX_THROW, &position);
            }
            spinyGUID = 0;
        }
        if (model.finished()) {
            spiniesThrown++;
            switchState(sThrowPauseState);
            if (spiniesThrown > SPINY_COUNT) {
                targetVelocity.x = throwEndVelocities[isRightOfMiddle(position.x, player->linkedPlayerID)];
                velocity.y = 0;
                accelH = 0x100;
            }
            throwTimer = 10;
        }
        model.frameController.update();
    }
    return true;
}

// Ahead of where the player goes.
void Lakithunder::throwSpiny(Spiny& spiny)
{
    fx32 velocityX = getClosestPlayer(NULL, NULL)->velocity.x;
    velocityX += getHorizontalDirectionToPlayer(position) != RIGHT ? FX32(-1) : FX32(1);
    velocityX += velocity.x;
    spiny.direction = getDirectionOf(velocityX);
    spiny.velocity.x = velocityX;
    spiny.velocity.y = FX32(-2);
    spiny.velocity.z = 0;
}

bool Lakithunder::throwPauseState()
{
    s32 distanceX;
    s32 distanceY;
    Player* player = getClosestPlayer(&distanceX, &distanceY);
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = hoverVelocities[isRightOfMiddle(position.x, player->linkedPlayerID)];
        velocity.y = 0;
        accelH = 0x80;
        throwTimer = 32;
        playWait();
    } else if (updateStep != -1) {
        hover(HOVER_ACROSS);
        if (spiniesThrown < SPINY_COUNT) {
            if (throwTimer != 0)
                throwTimer--;
            if (throwTimer == 0)
                switchState(sThrowState);
        } else if (getSize(velocity.x) < SLOW) {
            chooseAttack();
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::hoverState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.y = 0;
        cooldownA = 2;
        direction ^= 1;
        targetVelocity.x = swayVelocities[direction];
        accelH = 0x80;
        playWait();
    } else if (updateStep != -1) {
        hover(HOVER_ON_SPOT);
        if (cooldownA == 0)
            switchState(sSwoopState);
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::swoopState()
{
    s8 playerID = getClosestPlayer(NULL, NULL)->linkedPlayerID;
    if (updateStep == 0) {
        updateStep++;
        s32 side = isRightOfMiddle(position.x, playerID);
        circleCenter = position;
        circleCenter.x += circleOffsets[side];
        swooping = false;
        circleProgress = 0;
        swoopKind = SWOOP_MIDDLE;
        circleAngle = side == 0 ? 0x8000 : 0;
        direction = side;
        SND::playSFX(SFX_SWOOP_START, &position);
    } else if (updateStep != -1) {
        if (!swooping) {
            flyCircle();
            if (circleProgress >= FULL_CIRCLE) {
                circleCenter.x -= circleOffsets[direction];
                position = circleCenter;
                swooping++;
                startSwoop();
            }
        } else {
            updateSwoop();
            SND::playSFXContinuous(SFX_SWOOP, &position);
            if (position.y >= spawnY) {
                position.y = spawnY;
                chooseAttack();
            }
        }
        model.frameController.update();
    }
    return true;
}

void Lakithunder::startSwoop()
{
    Player* player = getClosestPlayer(NULL, NULL);
    s8 playerID = player->linkedPlayerID;
    Vec3 place = player->position;
    s32 side = isRightOfMiddle(position.x, playerID);
    s32 playerSide = isRightOfMiddle(place.x, playerID);
    fx32 playerX = place.x - Stage::cameraX[playerID];
    if (playerX <= FX32(48))
        swoopKind = side != 0 ? SWOOP_FAR : SWOOP_NEAR;
#ifdef NSMB_PC
    else if (playerX >= Stage::cameraWidth[playerID] - FX32(64))
#else
    else if (playerX >= FX32(192))
#endif
        swoopKind = side == 0 ? SWOOP_FAR : SWOOP_NEAR;
    else if (side == playerSide)
        swoopKind = SWOOP_NEAR;

    if (swoopKind == SWOOP_MIDDLE) {
        acceleration = 0x100;
        targetVelocity.x = middleSwoopVelocities[side];
    }
    if (swoopKind == SWOOP_NEAR) {
        acceleration = 0xA0;
        targetVelocity.x = nearSwoopVelocities[side];
    }
    if (swoopKind == SWOOP_FAR) {
        acceleration = 0x100;
        targetVelocity.x = farSwoopVelocities[side];
    }
    velocity.x = 0;
    velocity.y = FX32(-3.5);
    accelH = acceleration;
    model.init(ANIMATION_SWOOP, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
}

bool Lakithunder::introEndState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 32;
        direction = RIGHT;
        velocity.x = 0;
        targetVelocity.x = swayVelocities[direction];
        accelH = 0x80;
    } else if (updateStep != -1) {
        hover(HOVER_ON_SPOT);
        if (cooldownA == 0) {
            Game::getPlayer(scenePlayerID)->endCutscene();
            Stage::busyFlags &= ~Stage::BUSY_BOSS_SCENE;
            Stage::clockStops &= ~Stage::CLOCK_BOSS;
            switchState(sSwoopState);
            keptInView = true;
            statusFlags &= ~STATUS_INTRO;
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::introLightningState()
{
    if (updateStep == 0) {
        updateStep++;
        startCharge();
    } else if (updateStep != -1) {
        updateCharge();
        if (lightningTimer == 1) {
            if (strike())
                Game::setPlayerInCutscene(true);
            cooldownA = 32;
            cooldownB = 64;
            lightningCount++;
        }
        if (model.animID == ANIMATION_LIGHTNING_END && model.finished()) {
            playWait();
            switchState(sIntroEndState);
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::appearState()
{
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID;
    if (updateStep == 0) {
        updateStep++;
        playWait();
        setScale(0);
        circleProgress = 0;
        appearRadius = FX32(32);
        position.x = Stage::cameraX[playerID] + Stage::cameraWidth[playerID] - FX32(64);
        appearX = position.x;
        SND::playSFX(SFX_APPEAR, &position);
        isWatched = true;
    } else if (updateStep != -1) {
        circleProgress += 0x400;
        appearRadius -= 0x303;
        if (appearRadius <= 0)
            appearRadius = 0;
        position.x = appearX + FX_Mul(appearRadius, FX_Cos(circleProgress));
        fx32 size = scale.x + 0x18;
        if (size >= FX32(1))
            size = FX32(1);
        setScale(size);
        lookAtPlayer(distanceX, distanceY);
        if (size == FX32(1) && appearRadius == 0) {
            SND::playStageBGM(BGM_BOSS);
            switchState(sIntroLightningState);
        }
        model.frameController.update();
    }
    return true;
}

bool Lakithunder::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1 && Stage::events & 1ULL << (events.first - 1)) {
        activeCollider.link();
        scenePlayerID = 0;
        visible = true;
        position.x = Stage::cameraX[scenePlayerID] + Stage::cameraWidth[scenePlayerID] - FX32(64);
        switchState(sAppearState);
        statusFlags |= STATUS_APPEARED | STATUS_INTRO;
        Stage::zoomCenter = Stage::ZOOM_AROUND_ROOM;
    }
    return true;
}

void Lakithunder::flyCircle()
{
    s32 distanceX;
    s32 distanceY;
    circleCenter.x = followCamera(circleCenter.x, getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID);
    if (direction != RIGHT)
        circleAngle += 0x800;
    else
        circleAngle -= 0x800;
    circleProgress += 0x800;
    position.x = circleCenter.x + FX_Mul(FX_Cos(circleAngle), FX32(16));
    position.y = circleCenter.y + FX_Mul(FX_Sin(circleAngle), FX32(16));
}

void Lakithunder::updateSwoop()
{
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID;
    if ((swoopKind == SWOOP_MIDDLE || swoopKind == SWOOP_FAR) && velocity.y > 0) {
        acceleration = 0xC0;
        accelH = acceleration;
    }
    velocity.y += FX32(0.0625);
    if (velocity.y >= FX32(2))
        velocity.y = FX32(2);
    updateHorizontalVelocity();
    applyVelocity();
    if (velocity.x == targetVelocity.x) {
        s32 side = isRightOfMiddle(position.x, playerID);
        if (swoopKind == SWOOP_MIDDLE)
            targetVelocity.x = middleSwoopVelocities[side];
        else if (swoopKind == SWOOP_NEAR)
            targetVelocity.x = nearSwoopVelocities[side];
        else if (swoopKind == SWOOP_FAR)
            targetVelocity.x = farSwoopVelocities[side];
    }
    lookAtPlayer(distanceX, distanceY);
    runCloud();
}

void Lakithunder::hover(s32 mode)
{
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getClosestPlayer(&distanceX, &distanceY)->linkedPlayerID;
    if (mode == HOVER_IN_VIEW && isOutsideCamera(1)) {
        fx32 lastVelocity = velocity.x;
        velocity.x = returnVelocities[isRightOfMiddle(position.x, playerID)];
        applyVelocity();
        velocity.x = lastVelocity;
    } else {
        updateHorizontalVelocity();
        applyVelocity();
    }
    if (mode == HOVER_IN_VIEW)
        position.x &= Game::wrapX;
    else
        position.x = followCamera(position.x, playerID);
    if (velocity.x == targetVelocity.x) {
        if (mode == HOVER_ACROSS || mode == HOVER_IN_VIEW) {
            targetVelocity.x = hoverVelocities[isRightOfMiddle(position.x, playerID)];
        } else {
            direction ^= 1;
            targetVelocity.x = swayVelocities[direction];
        }
    }
    if (mode == HOVER_IN_VIEW && !isOutOfView) {
        fx32 left = Stage::cameraX[playerID];
        fx32 right = left + Stage::cameraWidth[playerID];
        if (position.x - EDGE <= left)
            position.x = left + EDGE;
        else if (position.x + EDGE >= right)
            position.x = right - EDGE;
    }
    lookAtPlayer(distanceX, distanceY);
    runCloud();
}

fx32 Lakithunder::followCamera(fx32 x, s32 playerID)
{
    return (x + Stage::cameraSpeed[playerID].x) & Game::wrapX;
}

s32 Lakithunder::isRightOfMiddle(fx32 x, s32 playerID)
{
    fx32 middle = Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1);
    fx32 half = (Game::wrapX + 1) >> 1;
    if (getSize(middle - x) > half) {
        if (x < half)
            x += Game::wrapX + FX32(1);
        else if (middle < half)
            middle += Game::wrapX + FX32(1);
    }
    return x > middle;
}

void Lakithunder::chooseAttack()
{
    s32 stage = getStage();
    attackIndex = (attackIndex + 1) & 3;
    if (stage == 0 && attackIndex >= 3)
        attackIndex = 0;
    switch (attackPatterns[stage][attackIndex]) {
    case ATTACK_SWOOP:
        switchState(sHoverState);
        break;
    case ATTACK_SPINIES:
        spiniesThrown = 0;
        switchState(sThrowPauseState);
        break;
    default:
        spiniesThrown = 0;
        lightningCount = 0;
        switchState(sLightningState);
        break;
    }
}

void Lakithunder::stopDischarge()
{
    Particle::Handler::stopEmitterGenerationBoss(dischargeEmitterIDs[0]);
    Particle::Handler::stopEmitterGenerationBoss(dischargeEmitterIDs[1]);
}

void Lakithunder::runDischarge()
{
    for (s32 i = 0; i < 2; i++)
        dischargeEmitterIDs[i] = Particle::Handler::runEmitterBoss(dischargeEmitterIDs[i], PARTICLE_DISCHARGE + i,
                                                                   position, NULL, NULL, NULL, NULL);
}

void Lakithunder::stopCharge()
{
    Particle::Handler::stopEmitterGenerationBoss(chargeEmitterIDs[0]);
    Particle::Handler::stopEmitterGenerationBoss(chargeEmitterIDs[1]);
}

void Lakithunder::runCharge()
{
    for (s32 i = 0; i < 2; i++)
        chargeEmitterIDs[i] = Particle::Handler::runEmitterBoss(chargeEmitterIDs[i], PARTICLE_CHARGE + i, position,
                                                                NULL, NULL, NULL, NULL);
}

void Lakithunder::runCloud()
{
    cloudEmitterID = Particle::Handler::runEmitterBoss(cloudEmitterID, PARTICLE_CLOUD, position, NULL, NULL, NULL,
                                                       NULL);
}

bool Lakithunder::isOutsideCamera(s32 widthIndex)
{
    FxRect box;
    box.x = 0;
    box.y = viewOffset.y << 12;
    box.halfWidth = viewWidths[widthIndex] << 11;
    box.halfHeight = renderSize.y << 11;
    return Stage::isOutsideCamera(position, box, Game::localPlayerID);
}

void Lakithunder::updateWhite()
{
    switch (whiteStep) {
    case WHITE_STARTS:
        flashStep = BossFlash::BRIGHTENS;
        burning = false;
        BossFlash::setup();
        fogDensity = 0x80;
        setFog();
        BossFlash::setWhite();
        whiteStep = WHITE_BURNS;
        flashCount = 0;
        fogFlag = true;
        break;
    case WHITE_BURNS:
        burning = true;
        flashTimer = 12;
        whiteStep = WHITE_FLASHES;
        burnTimer = 0;
        Particle::Handler::setPolygonAttributeBoss(0x8000);
        break;
    case WHITE_FLASHES:
        if (flashStep == BossFlash::BRIGHTENS) {
            fogDensity += DENSITY_STEP;
            flashTimer--;
            if (flashTimer == 0) {
                flashTimer = 12;
                flashStep = BossFlash::DARKENS;
            }
        } else if (flashStep == BossFlash::DARKENS) {
            fogDensity -= DENSITY_STEP;
            flashTimer--;
            if (flashTimer == 0) {
                flashTimer = 12;
                flashStep = BossFlash::BRIGHTENS;
                flashCount++;
                if (flashCount == 2)
                    whiteStep = WHITE_INCREASES;
            }
        }
        setFog();
        break;
    case WHITE_INCREASES:
        if (fogDensity < 0xFF) {
            if (fogDensity >= 0xF8)
                fogDensity = 0xFF;
            else
                fogDensity += 8;
        } else {
            flashTimer = 20;
            whiteStep = WHITE_FULL;
        }
        setFog();
        break;
    case WHITE_FULL:
        if (burnTimer >= 80)                // it doesn't run here, as it does in other bosses
            whiteStep = WHITE_OVER;
        break;
    }
}

s32 Lakithunder::getStage()
{
    if (damage >= DAMAGE_STAGE * 2)
        return 2;
    return damage >= DAMAGE_STAGE ? 1 : 0;
}
