// ov036
#include "Actors/Snailicorn.hpp"
#include "Actors/Timer.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4F0,
    FILE_MODEL = 0x4F1
};

enum { PARTICLE_HIT = 0xB6 };               // and the three after it

#define ANIMATION_SPEED FX32(0.5)
#define CHARGE_ANIMATION_SPEED FX32(1)
#define FALL_VELOCITY FX32(-4)
#define HOP_VELOCITY FX32(2.5)
#define STOMP_JUMP_VELOCITY FX32(0.28125)

#define SENSE_RANGE_X FX32(144)
#define SENSE_RANGE_X_ANGRY FX32(192)
#define SENSE_RANGE_Y FX32(80)
#define HEAR_RANGE_Y FX32(31)

const fx32 Snailicorn::chargeVelocitiesX[2] = { FX32(2), FX32(-2) };
const fx32 Snailicorn::walkVelocitiesX[2] = { FX32(0.625), FX32(-0.625) };
const fx32 Snailicorn::chargeAccels[2] = { FX32(0.125), FX32(0.0625) };
const CollisionMgr::PointSensor Snailicorn::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Snailicorn::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const AcConfig Snailicorn::acConfig = {
    { 0, FX32(12), FX32(13), FX32(12) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_3) | AC_BIT(ATTACK_4) | AC_BIT(ATTACK_SLIDING) | AC_BIT(ATTACK_6) | AC_BIT(ATTACK_7) | AC_BIT(ATTACK_8)
        | AC_BIT(ATTACK_ENTITY),
    0, damagePlayerCallback
};

const Snailicorn::StateFunction Snailicorn::sIdle = &Snailicorn::idleState;
const Snailicorn::StateFunction Snailicorn::sWalk = &Snailicorn::walkState;
const Snailicorn::StateFunction Snailicorn::sPlayerHeard = &Snailicorn::playerHeardState;
const Snailicorn::StateFunction Snailicorn::sHop = &Snailicorn::hopState;
const Snailicorn::StateFunction Snailicorn::sCharge = &Snailicorn::chargeState;
const Snailicorn::StateFunction Snailicorn::sStopCharge = &Snailicorn::stopChargeState;
const Snailicorn::StateFunction Snailicorn::sTurn = &Snailicorn::turnState;
const Snailicorn::StateFunction Snailicorn::sStomped = &Snailicorn::stompedState;
const Snailicorn::StateFunction Snailicorn::sStopped = &Snailicorn::stoppedState;
const Snailicorn::StateFunction Snailicorn::sUnused = &Snailicorn::unusedState;

const ActorProfile Snailicorn::profile = { Snailicorn::construct, 0x5B, 0x7F, Snailicorn::loadResources };

inline void Snailicorn::updateHitbox()
{
    hitbox.x = FX_Mul(rotation.y, FX32(-1));
    activeCollider.config.rect = hitbox;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
}

inline void Snailicorn::turnAtWall()
{
    slipperyFlag = onSlipperyGround;
    switchState(sTurn);
    velocity.x = 0;
    obstacleTurn = true;
}

inline void Snailicorn::turnAtEdge()
{
    velocity.y = 0;
    position.x = lastPosition.x;
    collisionMgr.updateGroundCollision();
    turnAtWall();
}

inline void Snailicorn::turnFromCharge(u16 time)
{
    if (chargedTimer == 0)
        chargedTimer = time;
}

bool Snailicorn::updateMain()
{
    countDown(stoppedTimer);
    countDown(turnedTimer);
    countDown(chargedTimer);
    updateState();
    onSlipperyGround = slipperyFlag;
    if (!updateVisibility())
        destroyInactive(0);
    return true;
}

s32 Snailicorn::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    centerOffset.x = 0;
    centerOffset.y = FX_Mul(scale.y, FX32(12));
    centerOffset.z = 0;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    hitbox.y = FX_Mul(scale.y, FX32(12));
    hitbox.halfWidth = FX_Mul(scale.x, FX32(13));
    hitbox.halfHeight = FX_Mul(scale.y, FX32(12));
    updateHitbox();
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(16);
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    targetVelocity.x = FX32(2);
    targetVelocity.y = FALL_VELOCITY;
    targetVelocity.z = 0;
    accelV = FX32(-0.1875);
    activeSize.x = 128;
    activeSize.y = 64;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 0;
    renderSize.y = 0;
    spawnY = position.y;
    stompReaction = SLIDES_AT_ONCE;
    stoppedTimer = 0;
    obstacleTurn = false;
    turnedTimer = 0;
    chargedTimer = 0;
    updateBottomSensor();
    switchState(sIdle);
    return 1;
}

bool Snailicorn::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Snailicorn::unusedState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        activeCollider.unlink();
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        rotation.x -= 0x400;
        if (rotation.x <= -0x4000) {
            rotation.x = -0x4000;
            destroy(true);
        }
        model.update();
    }
    return true;
}

bool Snailicorn::stoppedState()
{
    if (updateStep == 0) {
        updateStep++;
        stateTimer = 32;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (stoppedTimer == 0) {
            if (stateTimer != 0) {
                stateTimer--;
            } else if (direction != getHorizontalDirectionToPlayer(position) || stompedFunction == &sTurn) {
                switchState(sTurn);
                model.init(ANIMATION_TURN, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
            } else if (checkPlayersInRange(senseRangeX, SENSE_RANGE_Y)) {
                model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                switchState(sHop);
            } else {
                switchState(sWalk);
            }
            model.update();
        }
    }
    return true;
}

bool Snailicorn::stompedState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_VELOCITY;
        targetVelocity.z = 0;
        model.init(ANIMATION_HIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    } else if (updateStep != -1) {
        if (stompReaction == SLIDES_AT_ONCE && slipperyFlag) {
            slideAccel -= 0x80;
            if (slideAccel <= 0x80)
                slideAccel = 0x80;
            accelH = slideAccel;
        }
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        bool onGround = false;
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            onGround = true;
            if (stompReaction != SLIDES_AT_ONCE) {
                velocity.x = landedSlideVelocity;
                accelH = landedSlideAccel;
            }
            stompReaction = SLIDES_AT_ONCE;
            velocity.y = 0;
            null();
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            velocity.x = -velocity.x;
        if (stompReaction == SLIDES_AT_ONCE && velocity.x == 0) {
            stoppedTimer = 0;
            switchState(sStopped);
            activeCollider.config.detectGroups |= AC_PLAYERS;
        }
        if (onGround)
            Particle::Handler::createSmokePuff(position.x, position.y, position.z + FX32(16));
        model.update();
    }
    return true;
}

bool Snailicorn::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        direction ^= 1;
        obstacleTurn = false;
        if (slipperyFlag)
            targetVelocity.x = 0;
        else
            velocity.x = 0;
    } else if (updateStep != -1) {
        if (slipperyFlag)
            updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        } else if (slipperyFlag) {
            velocity.y = 0;
            position.x = lastPosition.x;
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
            turnedTimer = obstacleTurn ? 16 : 0;
            switchState(sWalk);
        }
        updateHitbox();
        model.update();
    }
    return true;
}

bool Snailicorn::stopChargeState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_VELOCITY;
        targetVelocity.z = 0;
        if (slipperyFlag)
            accelH = FX32(0.03125);
        else
            animationSpeed = CHARGE_ANIMATION_SPEED;
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        } else {
            turnAtEdge();
            turnFromCharge(30);
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING) {
            turnAtWall();
            turnFromCharge(109);
        }
        if (!slipperyFlag) {
            animationSpeed -= FX32(0.125);
            if (animationSpeed < ANIMATION_SPEED)
                animationSpeed = ANIMATION_SPEED;
            model.setSpeed(animationSpeed);
        }
        if (velocity.x == 0 && isInState(sStopCharge)) {
            stoppedTimer = 0;
            switchState(sStopped);
        }
        if (!slipperyFlag)
            model.update();
    }
    return true;
}

bool Snailicorn::chargeState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = chargeVelocitiesX[direction];
        targetVelocity.y = FALL_VELOCITY;
        targetVelocity.z = 0;
        accelH = chargeAccels[slipperyFlag];
    } else if (updateStep != -1) {
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        } else {
            turnAtEdge();
            turnFromCharge(30);
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING) {
            turnAtWall();
            turnFromCharge(109);
        }
        if (!checkPlayersInRange(senseRangeX, SENSE_RANGE_Y) && isInState(sCharge))
            switchState(sStopCharge);
        if (direction != getHorizontalDirectionToPlayer(position) && isInState(sCharge))
            switchState(sStopCharge);
        model.update();
    }
    return true;
}

bool Snailicorn::hopState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        stateTimer = 2;
        model.setSpeed(CHARGE_ANIMATION_SPEED);
        hopsOnSlipperyGround = slipperyFlag;
    } else if (updateStep != -1) {
        countDown(stateTimer);
        if (stateTimer == 1)
            velocity.y = HOP_VELOCITY;
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            null();
            velocity.y = 0;
            if (stateTimer == 0)
                switchState(sCharge);
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        slipperyFlag = hopsOnSlipperyGround;
        model.update();
    }
    return true;
}

bool Snailicorn::playerHeardState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        direction ^= 1;
    } else if (updateStep != -1) {
        if (updateBottomSensor() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
            switchState(sHop);
        model.update();
    }
    return true;
}

bool Snailicorn::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        senseRangeX = SENSE_RANGE_X;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        if (slipperyFlag) {
            model.setSpeed(CHARGE_ANIMATION_SPEED);
            velocity.x = 0;
            targetVelocity.x = walkVelocitiesX[direction];
            targetVelocity.y = FALL_VELOCITY;
            targetVelocity.z = 0;
            accelH = FX32(0.0625);
        } else {
            velocity.x = walkVelocitiesX[direction];
            velocity.y = 0;
            velocity.z = 0;
        }
    } else if (updateStep != -1) {
        if (slipperyFlag)
            updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        } else {
            turnAtEdge();
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT) != CollisionMgr::NOTHING)
            turnAtWall();
        if (turnedTimer == 0 && chargedTimer == 0 && seesPlayer() && isInState(sWalk)) {
            if (direction != getHorizontalDirectionToPlayer(position))
                switchState(sPlayerHeard);
            else
                switchState(sHop);
        }
        model.update();
    }
    return true;
}

bool Snailicorn::idleState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        cooldownA = 64;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            null();
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        if (cooldownA == 0)
            switchState(sWalk);
        model.update();
    }
    return true;
}

bool Snailicorn::seesPlayer()
{
    Player* player = getClosestPlayer(NULL, NULL);
    return player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY && checkPlayersInRange(senseRangeX, HEAR_RANGE_Y);
}

bool Snailicorn::updateVisibility()
{
    if (!isOutOfView(position, getBoxAround(activeSize), viewID))
        return false;
    destroy(true);
    return true;
}

void Snailicorn::null()
{
}

void Snailicorn::onSlidingHit()
{
}

void Snailicorn::onGroundPound()
{
}

void Snailicorn::onMegaKicked()
{
}

void Snailicorn::damagePlayer(ActiveCollider& self, Player& player)
{
    bool groundPounded = player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING;
    PlayerStompType stomp = updatePlayerStomp(self, groundPounded ? 0 : STOMP_JUMP_VELOCITY, true, true);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_MINI)
            return;
        activeCollider.config.detectGroups &= ~AC_PLAYERS;
        stompReaction = SLIDES_AT_ONCE;
        if (isInState(sHop))
            stompReaction = SLIDES_LANDED;
        if (groundPounded)
            stompReaction = SLIDES_FAST;
        stompedFunction = updateFunction;
        switchState(sStomped);

        fx32 speed = slipperyFlag ? FX32(5.5) : FX32(5);
        if (slipperyFlag)
            slideAccel = groundPounded ? 0x7A0 : 0x850;
        else
            slideAccel = 0x500;
        if (groundPounded) {
            Vec3 middle((player.activeCollider.intersectionCenter.x + self.intersectionCenter.x) >> 1,
                        (player.activeCollider.intersectionCenter.y + self.intersectionCenter.y) >> 1, FX32(512));
            Particle::Handler::createParticle(PARTICLE_HIT, middle);
            Particle::Handler::createParticle(PARTICLE_HIT + 1, middle);
            Particle::Handler::createParticle(PARTICLE_HIT + 2, middle);
            Particle::Handler::createParticle(PARTICLE_HIT + 3, middle);
        }
        if (stompReaction == SLIDES_AT_ONCE) {
            velocity.x = player.position.x < position.x ? speed : -speed;
            accelH = slideAccel;
        } else {
            if (stompReaction == SLIDES_LANDED)
                landedSlideVelocity = player.position.x < position.x ? speed : -speed;
            else
                landedSlideVelocity = player.position.x < position.x ? FX32(7) : FX32(-7);
            landedSlideAccel = slideAccel;
            velocity.x = 0;
            accelH = 0;
        }
        player.velocity.x = 0;
        player.velH = 0;
        return;
    }

    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    if (stopPlayerInShell(self, player) != NOT_IN_SHELL) {
        if (direction != side && !isInState(sTurn))
            switchState(sTurn);
        return;
    }
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    direction = isInFrontOfTarget(player);
    rotation.y = directionalRotationY[direction];
    if (isInState(sStopped))
        return;
    stoppedTimer = 56;
    switchState(sStopped);
    stateTimer = 64;
    velocity.x = 0;
    senseRangeX = SENSE_RANGE_X_ANGRY;
}

void Snailicorn::entityCollision(ActiveCollider&, StageActor&)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    bool walksInto = (direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0);
    if (walksInto && !isInState(sTurn) && !isInState(sStomped) && !isInState(sStopped))
        switchState(sTurn);
}

void Snailicorn::updateState()
{
    if (updateFunction == NULL)
        switchState(sWalk);
    (this->**updateFunction)();
}

bool Snailicorn::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool Snailicorn::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Snailicorn::construct()
{
    return new Snailicorn;
}
