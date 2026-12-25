// ov026
#include "Actors/KabOmb.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x515,
    FILE_MODEL = 0x516,
    FILE_FACE = 0x517
};

enum ModelAnimation {
    ANIMATION_WALK,
    ANIMATION_RUN,
    ANIMATION_FIRE
};

enum {
    FACE_NORMAL,
    FACE_BURNING
};

enum { NODE_FIRE = 2 };                     // of the model

enum {
    SFX_KAB_OMB_STOMP = 0x6F,
    SFX_FUSE = 0x3E,
    SFX_BEFORE_START = 0x3F,
    SFX_START = 0x40,
    SFX_EXPLOSION = 0x41
};

enum {
    PARTICLE_IGNITION = 0xAF,
    PARTICLE_FIRE,
    PARTICLE_SMOKE,
    PARTICLE_EXPLOSION_1,
    PARTICLE_EXPLOSION_2,
    PARTICLE_EXPLOSION_3
};

enum { OBJECT_VOLCANO_ERUPTION = 0x79 };

enum {                                      // burnTimer
    BURN_TIME = 0x120,
    BURN_FLAMES_UP = 0x116,                 // the first frames, with a flash
    BURN_BLINKING = 0xE0,
    BURN_ENDS = 0x30
};

#define ANIMATION_SPEED FX32(0.5)
#define RUN_DISTANCE FX32(48)
#define EXPLOSION_SIZE FX32(18)

const fx16 KabOmb::runVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const fx16 KabOmb::walkVelocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const CollisionMgr::PointSensor KabOmb::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor KabOmb::sideSensor(CollisionMgr::SENSOR_POINT, FX32(6), FX32(6));
const AcConfig KabOmb::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL) | AC_BIT(GROUP_DEBRIS), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile KabOmb::profile = { KabOmb::construct, 0x95, 0xAD, KabOmb::loadResources };

inline void KabOmb::updateFire()
{
    fireEmitterID = Particle::Handler::runEmitter(fireEmitterID, PARTICLE_FIRE, firePosition, NULL, NULL, NULL, NULL);
    smokeEmitterID = Particle::Handler::runEmitter(smokeEmitterID, PARTICLE_SMOKE, firePosition, NULL, NULL, NULL, NULL);
}

inline void KabOmb::updateFall()
{
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
        velocity.y = 0;
}

bool KabOmb::skipRender()
{
    isOutOfScreen = false;
    if (StageEntity::skipRender())
        isOutOfScreen = true;
    return false;
}

void KabOmb::explosionCallback(ActiveCollider& self, ActiveCollider& other)
{
    KabOmb& bomb = *(KabOmb*)self.owner;
    StageActor& actor = *other.owner;
    u8 side = bomb.isBehindTarget(actor);
    bomb.collisionSelfPos = self.intersectionCenter;
    bomb.collisionActorPos = other.intersectionCenter;
    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (!(other.config.detectAttacks & AC_BIT(ATTACK_ENTITY)))
            return;
        StageEntity& entity = (StageEntity&)actor;
        entity.collisionDirection = side ^ 1;
        entity.linkPlayer(bomb.playerID);
        entity.collisionType |= COLLISION_ENTITY;
        self.collisionState |= ActiveCollider::DONE;
        if (entity.scoreType == SCORE_NONE)
            return;
        u8 combo = bomb.scoreCombo;
        if (combo < 8)
            combo++;
        bomb.scoreCombo = combo;
        if (entity.scoreType == SCORE_REGULAR)
            entity.getScorePointsRegular(combo, 0, FX32(24), bomb.playerID);
        else if (entity.scoreType == SCORE_ENHANCED)
            entity.getScorePointsEnhanced(combo, 0, FX32(24), bomb.playerID);
        entity.playHitSFX(combo);
    } else if (actor.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)actor;
        if (!isBelowCamera(bomb.position.y, self, player.linkedPlayerID))
            player.dealDamage(bomb, 0, FX32(4), DAMAGE_HIT);
    }
}

s32 KabOmb::onDestroy()
{
    return 1;
}

void KabOmb::onCleanupResources()
{
}

s32 KabOmb::onRender()
{
    if (isInState(&KabOmb::explodeState))
        return 1;
    Vec3 place(position);
    Vec3s angles(rotation);
    if (manualTimerA != 0)
        angles.y = hurtRotationY;
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::translate(Game::modelMatrix, 0, FX32(8), 0);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::translate(Game::modelMatrix, 0, FX32(-8), 0);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    applyFireballWiggle();
    model.setSkipped(isOutOfScreen);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    if (burning)
        model.getNodePosition(NODE_FIRE, firePosition);
    return 1;
}

void KabOmb::onFireballHit()
{
    if (ignite())
        velocity.x = 0;
}

bool KabOmb::updateDefeated()
{
    updateVerticalVelocity();
    applyVelocity();
    updateAnimation();
    destroyInactive(properties & KEEP_INACTIVE ? INACTIVE_KEEP : 0);
    return true;
}

void KabOmb::onStomped()
{
    activeCollider.unlink();
    direction = collisionDirection;
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    targetVelocity.y = FX32(-4);
    defeat(0, FX32(0.75), FX32(-0.1875), 0);
}

void KabOmb::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    rotation.y = directionalRotationY[direction];
}

void KabOmb::entityCollision(ActiveCollider& self, StageActor& actor)
{
    if (actor.id == OBJECT_VOLCANO_ERUPTION) {
        ignite();
        return;
    }
    fx32 distance = self.intersectionDistX[GROUP_ENTITY];
    if (!isInState(&KabOmb::walkState))
        return;
    if (actor.id == KAB_OMB && ((KabOmb&)actor).burning)
        return;
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0)) {
        distanceLeft = RUN_DISTANCE;
        switchState(&KabOmb::turnState);
    }
}

bool KabOmb::hurtPlayer(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    u32 side = isInFrontOfTarget(player);
    manualTimerA = 2;
    hurtRotationY = rotation.y;
    if (direction != side)
        hurtRotationY = directionalRotationY[side];
    return true;
}

void KabOmb::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    PlayerStompType stomp = updatePlayerStomp(self, FX32(0.28125), true, false);
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_NORMAL)
            return;
        linkedPlayerID = player.linkedPlayerID;
        collisionDirection = direction;
        collisionType |= COLLISION_STOMP;
        return;
    }
    if (player.getShellState() == SHELL_IDLE) {
        if ((side == RIGHT && player.velH > 0) || (side != RIGHT && player.velH < 0))
            player.velH = 0;
        if (direction != side && isInState(&KabOmb::walkState))
            switchState(&KabOmb::turnState);
        return;
    }
    hurtPlayer(player);
}

bool KabOmb::updateMain()
{
    if (burnTimer != 0) {
        burnTimer--;
        bool red;
        if (burnTimer > BURN_BLINKING)
            red = Game::actorTimer & 4;
        else if (burnTimer > BURN_ENDS)
            red = true;
        else
            red = Game::actorTimer & 2;
        facePattern.setFrame(red ? FX32(FACE_BURNING) : FX32(FACE_NORMAL));
    }
    updateState();
    destroyInactive(0);
    countDown(manualTimerA);
    return true;
}

s32 KabOmb::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    burning = false;
    stompSFX = SFX_KAB_OMB_STOMP;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    ignitionEmitterID = 0;
    fireEmitterID = 0;
    smokeEmitterID = 0;
    switchState(&KabOmb::walkState);
    return 1;
}

bool KabOmb::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (!facePattern.create(&model.renderObj, FS::Cache::getFile(FILE_FACE), 0, model.texture))
        return false;
    facePattern.setFrame(FX32(FACE_NORMAL));
    return true;
}

bool KabOmb::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_FACE, false);
    return true;
}

bool KabOmb::explodeState()
{
    if (updateStep == 0) {
        Vec3 center = Vec3::add(position, centerOffset);
        Particle::Handler::createParticle(PARTICLE_EXPLOSION_1, center);
        Particle::Handler::createParticle(PARTICLE_EXPLOSION_2, center);
        Particle::Handler::createParticle(PARTICLE_EXPLOSION_3, center);
        SND::playSFX(SFX_EXPLOSION, &position);
        stateCounter = 0;
        activeCollider.config.attack = ATTACK_ENTITY;
        activeCollider.config.detectGroups = AC_PLAYERS | AC_BIT(GROUP_ENTITY);
        activeCollider.config.detectAttacks = 0;
        activeCollider.config.rect.halfWidth = EXPLOSION_SIZE;
        activeCollider.config.rect.halfHeight = EXPLOSION_SIZE;
        activeCollider.config.callback = explosionCallback;
        updateStep++;
    } else if (updateStep != -1) {
        stateCounter++;
        if (stateCounter >= 16)
            Base::destroy();
    }
    return true;
}

bool KabOmb::flyState()
{
    if (updateStep == 0) {
        velocity.y = FX32(4);
        burnTimer = (Net::getRandomBelow(3) << 2) + 16;
        SND::playSFX(SFX_START, &position);
        updateStep++;
    } else if (updateStep != -1) {
        applyMovement();
        rotation.y += directionalRotationYVelocity[direction] << 2;
        if (burnTimer == 0) {
            switchState(&KabOmb::explodeState);
            return true;
        }
        model.update();
    }
    return true;
}

// The last moment on the ground.
bool KabOmb::waitState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_FIRE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        rotation.y = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateFire();
        updateFall();
        if (burnTimer == 0) {
            switchState(&KabOmb::flyState);
            return true;
        }
        model.update();
    }
    SND::playSFXContinuous(SFX_FUSE, &position);
    SND::playSFXContinuous(SFX_BEFORE_START, &position);
    return true;
}

bool KabOmb::runState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_RUN, FrameCtrl::LOOPING, FX32(0.75), 0);
        velocity.x = runVelocitiesX[direction];
        updateStep++;
    } else if (updateStep != -1) {
        updateFire();
        updateFall();
        if (burnTimer < BURN_ENDS) {
            switchState(&KabOmb::waitState);
            return true;
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING) {
            stateCounter = 32;
            distanceLeft = RUN_DISTANCE;
            switchState(&KabOmb::turnState);
            return true;
        }
        if (settings & SETTING_CHASES) {
            s32 distanceX;
            playerID = getClosestPlayer(&distanceX, NULL)->linkedPlayerID;
            if (MATH_ABS(distanceX) >= 48) {
                if (stateCounter != 0) {
                    stateCounter--;
                } else if (getDirectionOf(distanceX) != direction) {
                    switchState(&KabOmb::turnState);
                    return true;
                }
            }
        } else {
            distanceLeft -= MATH_ABS(velocity.x);
            if (distanceLeft < 0) {
                distanceLeft = RUN_DISTANCE;
                switchState(&KabOmb::turnState);
                return true;
            }
        }
        model.update();
    }
    SND::playSFXContinuous(SFX_FUSE, &position);
    return true;
}

bool KabOmb::ignitedState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_FIRE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.y = FX32(2);
        velocity.z = 0;
        rotation.y = directionalRotationY[direction];
        burnTimer = BURN_TIME;
        updateStep++;
    } else if (updateStep != -1) {
        if (burnTimer > BURN_FLAMES_UP) {
            ignitionEmitterID = Particle::Handler::runEmitter(ignitionEmitterID, PARTICLE_IGNITION, firePosition,
                                                              NULL, NULL, NULL, NULL);
        }
        updateFire();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            u8 side = getHorizontalDirectionToPlayer(position);
            velocity.y = 0;
            distanceLeft = RUN_DISTANCE / 2;
            if (side != direction)
                switchState(&KabOmb::turnState);
            else
                switchState(&KabOmb::runState);
            return true;
        }
        model.update();
    }
    SND::playSFXContinuous(SFX_FUSE, &position);
    return true;
}

bool KabOmb::ignite()
{
    if (burning)
        return false;
    burning = true;
    if (!isInState(&KabOmb::walkState) && !isInState(&KabOmb::turnState))
        return false;
    switchState(&KabOmb::ignitedState);
    return true;
}

bool KabOmb::turnState()
{
    if (updateStep == 0) {
        if (lastFunction == &KabOmb::walkState)
            model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        else
            model.init(ANIMATION_RUN, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        direction ^= 1;
        velocity.x = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateFall();
        s32 step = directionalRotationYVelocity[direction];
        if (burning) {
            updateFire();
            if (burnTimer < BURN_ENDS) {
                switchState(&KabOmb::waitState);
                return true;
            }
            step <<= 2;
            SND::playSFXContinuous(SFX_FUSE, &position);
        }
        rotation.y += step;
        if (rotation.y == directionalRotationY[direction]) {
            if (burning)
                switchState(&KabOmb::runState);
            else
                switchState(&KabOmb::walkState);
            return true;
        }
        model.update();
    }
    return true;
}

bool KabOmb::walkState()
{
    if (updateStep == 0) {
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1.125), 0);
        velocity.x = walkVelocitiesX[direction];
        stateCounter = false;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            stateCounter = true;
            velocity.y = 0;
        } else if (stateCounter) {          // the ground ends here
            stateCounter = false;
            position = lastPosition;
            collisionMgr.updateGroundCollision();
            switchState(&KabOmb::turnState);
            return true;
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING) {
            switchState(&KabOmb::turnState);
            return true;
        }
        model.update();
    }
    return true;
}

void KabOmb::updateState()
{
    (this->*updateFunction)();
}

void KabOmb::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    lastFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
}

Object* KabOmb::construct()
{
    return new KabOmb;
}
