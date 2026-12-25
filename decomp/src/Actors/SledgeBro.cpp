// ov056
#include "Actors/SledgeBro.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x521,
    FILE_MODEL = 0x522,
    FILE_HAMMER_MODEL = 0x589
};

enum { SFX_POUND = 0x8A, SFX_THROW_HAMMER = 0x135 };
enum { PARTICLE_DUST = 0xA0 };
enum { SHAKE_KIND = 3 };

enum ModelNode {
    NODE_RIGHT_HAND = 2,
    NODE_LEFT_HAND = 4,
    NODE_HEAD = 5
};

enum { FIRST_THROW_TIME = 124, SECOND_THROW_TIME = 52, JUMP_INTERVAL = 145 };      // cooldownA counts down from JUMP_INTERVAL
enum { SHOCK_TIME = 45 };
enum { THROW_FRAME = 9 };                   // of the throw's animation

#define WALK_VELOCITY FX32(0.25)
#define JUMP_VELOCITY FX32(5.5)
#define JUMP_FALL_SPEED FX32(-7)
#define JUMP_GRAVITY FX32(0.0625)
#define HAMMER_ANGLE 0x2000                 // how far it leans back in the hand
#define HAMMER_ANGLE_STEP 0x400
#define DEFEATED_GRAVITY FX32(-0.1875)
#define STOMP_JUMP_VELOCITY FX32(0.28125)

#define POUND_SENSOR_FLAGS (CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_STOMP_BLOCKS | CollisionMgr::SENSOR_BREAK_SOUND \
    | CollisionMgr::SENSOR_THROUGH_BROKEN)

const AcConfig SledgeBro::acConfig = {
    { 0, FX32(20), FX32(8), FX32(4) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};
const AcConfig SledgeBro::bodyAcConfig = {
    { 0, FX32(8), FX32(12), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const SledgeBro::StateFunction SledgeBro::walkFunction = &SledgeBro::walkState;
const SledgeBro::StateFunction SledgeBro::throwFunction = &SledgeBro::throwState;
const SledgeBro::StateFunction SledgeBro::landFunction = &SledgeBro::landState;
const SledgeBro::StateFunction SledgeBro::jumpFunction = &SledgeBro::jumpState;
const SledgeBro::StateFunction SledgeBro::crouchFunction = &SledgeBro::crouchState;

const ActorProfile SledgeBro::profile = { SledgeBro::construct, 0x46, 0x52, SledgeBro::loadResources };

inline void SledgeBro::updateHeadHitbox()
{
    activeCollider.config.rect.x = headHitbox.x;
    activeCollider.config.rect.y = headHitbox.y;
    activeCollider.config.rect.halfWidth = headHitbox.halfWidth;
    activeCollider.config.rect.halfHeight = headHitbox.halfHeight;
}

inline void SledgeBro::walkAnimation()
{
    if (model.animID != ANIMATION_WALK)
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
}

inline void SledgeBro::setHammerSize(fx32 size)
{
    hammerSize = size;
    hammerScale.x = size;
    hammerScale.y = size;
    hammerScale.z = size;
}

s32 SledgeBro::onDestroy()
{
    if (shockTimer != 0)
        releasePlayers();
    bodyCollider.unlink();
    return 1;
}

void SledgeBro::postRender3D()
{
    model.getNodePosition(NODE_HEAD, headPosition);
    if (direction != RIGHT)
        model.getNodePosition(NODE_LEFT_HAND, handPosition);
    else
        model.getNodePosition(NODE_RIGHT_HAND, handPosition);
    if (hammerTimer == 0)
        return;
    hammerPosition = handPosition;
    Vec3s angles = hammerRotation;
    MTX::setTranslation(Game::modelMatrix, hammerPosition.x, hammerPosition.y, hammerPosition.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    hammer.drawAt(Game::modelMatrix, &hammerScale);
}

bool SledgeBro::updateMain()
{
    headHitbox.x = headPosition.x - position.x;
    headHitbox.y = headPosition.y - position.y;
    updateHeadHitbox();
    if (!throwing) {
        u8 lastDirection = direction;
        direction = getHorizontalDirectionToPlayer(position);
        if (lastDirection != direction)
            turning = true;
    }
    updateState();
    if (paralyzedPlayers[0] == NO_PLAYER && paralyzedPlayers[1] == NO_PLAYER)
        destroyInactive(0);
    return true;
}

s32 SledgeBro::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    hammerScale.x = FX32(1);
    hammerScale.y = FX32(1);
    hammerScale.z = FX32(1);
    bottomSensor.flags = CollisionMgr::SENSOR_LINE;
    bottomSensor.left = FX32(-8);
    bottomSensor.right = FX32(8);
    bottomSensor.y = 0;
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    bodyCollider.init(this, bodyAcConfig, LAYER_FRONT);
    activeCollider.link();
    bodyCollider.link();
    headHitbox.x = 0;
    headHitbox.y = 0;
    headHitbox.halfWidth = FX32(6);
    headHitbox.halfHeight = FX32(4);
    updateHeadHitbox();
    centerOffset.x = 0;
    centerOffset.y = FX32(30);
    centerOffset.z = 0;
    direction = getHorizontalDirectionToPlayer(position);
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(20);
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    targetVelocity.x = FX32(2);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    accelV = FX32(-0.1875);
    rotation.y = directionalRotationY[direction];
    walkStep = WALK_LEFT;
    cooldownA = (Net::getRandom() >> 16 & 0x3F) + 80;
    hammerRotation.x = 0;
    hammerRotation.y = 0;
    hammerRotation.z = 0;
    unk66C.y = 0;
    unk66C.z = 0;
    unk688 = 0;
    throwing = false;
    turning = false;
    paralyzedPlayers[0] = NO_PLAYER;
    paralyzedPlayers[1] = NO_PLAYER;
    shockTimer = 0;
    hammerTimer = 0;
    throwStep = THROW_NOTHING;
    jumpKind = NO_JUMP;
    jumpDue = false;
    scoreType = SCORE_ENHANCED;
    model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
    switchState(walkFunction);
    return 1;
}

bool SledgeBro::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return hammer.create(FS::Cache::getFile(FILE_HAMMER_MODEL), 0, 0);
}

bool SledgeBro::landState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_LAND, FrameCtrl::ONCE, FX32(0.5), 0);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (cooldownA == 0)
            cooldownA = JUMP_INTERVAL;
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (model.finished()) {
            switchState(walkFunction);
            walkAnimation();
            jumpKind = NO_JUMP;
        }
        updateRotation();
        model.update();
    }
    return true;
}

bool SledgeBro::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = JUMP_VELOCITY;
        Particle::Handler::createParticle(PARTICLE_DUST, position);
    } else if (updateStep == -1) {
        bottomSensor.flags = CollisionMgr::SENSOR_LINE;
    } else {
        if (jumpKind != JUMP_POUNDS)
            updateThrow();
        if (cooldownA == 0)
            cooldownA = JUMP_INTERVAL;
        applyMovement();
        if (velocity.y > JUMP_FALL_SPEED) {
            fx32 pull = velocity.y > 0 ? -velocity.y >> 4 : velocity.y >> 2;       // it hangs in the air, then falls hard
            velocity.y += pull - JUMP_GRAVITY;
        }
        if (jumpKind == JUMP_POUNDS)
            bottomSensor.flags = velocity.y < 0 ? (CollisionMgr::SensorFlags)POUND_SENSOR_FLAGS : CollisionMgr::SENSOR_LINE;
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            Particle::Handler::createParticle(PARTICLE_DUST, position);
            if (jumpKind == JUMP_POUNDS) {
                shockTimer = SHOCK_TIME;
                switchState(landFunction);
                ViewShaker::start(SHAKE_KIND, viewID);
                SND::playSFX(SFX_POUND, &position);
                paralyzePlayer(Game::getLocalPlayer()->linkedPlayerID);
            } else {
                jumpKind = NO_JUMP;
                switchState(walkFunction);
            }
        }
        updateRotation();
        model.update();
    }
    return true;
}

bool SledgeBro::crouchState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_CROUCH, FrameCtrl::ONCE, FX32(0.5), 0);
        velocity.x = 0;
    } else if (updateStep != -1) {
        if (cooldownA == 0)
            cooldownA = JUMP_INTERVAL;
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (model.finished())
            switchState(jumpFunction);
        updateRotation();
        model.update();
    }
    return true;
}

bool SledgeBro::throwState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
    } else if (updateStep != -1) {
        updateThrow();
        if (cooldownA == 0)
            cooldownA = JUMP_INTERVAL;
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        if (throwStep >= THROW_SWING)
            switchState(jumpFunction);
        updateRotation();
        model.update();
    }
    return true;
}

bool SledgeBro::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        jumpDue = false;
    } else if (updateStep != -1) {
        if (shockTimer != 0) {
            shockTimer--;
            if (shockTimer == 1)
                releasePlayers();
        }
        updateThrow();

        if (cooldownA == 0 || jumpDue) {
            if (cooldownA == 0)
                cooldownA = JUMP_INTERVAL;
            if (shockTimer == 0) {
                if (!throwing || throwStep == THROW_BEGIN) {
                    jumpDue = false;
                    u8 chance = Net::getRandomBelow(4);
                    if (chance != 0) {
                        if (chance == 1) {
                            switchState(crouchFunction);
                            jumpKind = JUMP_POUNDS;
                        } else {
                            switchState(throwFunction);
                            throwing = true;
                            throwStep = THROW_BEGIN;
                            jumpKind = JUMP_THROWS;
                        }
                        updateRotation();
                        model.update();
                        return true;
                    }
                } else {
                    jumpDue = true;
                }
            }
        }

        countDown(walkTimer);
        switch (walkStep) {
        case WALK_LEFT:
            if (walkTimer == 0) {
                walkStep++;
                walkTimer = 32;
            }
            velocity.x = -WALK_VELOCITY;
            break;
        case WALK_STAND:
        case WALK_STAND_AGAIN:
            if (walkTimer == 0) {
                walkStep++;
                walkTimer = 64;
                if (!throwing)
                    walkAnimation();
            }
            velocity.x = 0;
            break;
        default:
            if (walkTimer == 0) {
                walkStep++;
                walkTimer = 32;
            }
            velocity.x = WALK_VELOCITY;
            break;
        }
        walkStep &= 3;

        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        updateRotation();
        model.update();
    }
    return true;
}

void SledgeBro::updateThrow()
{
    if ((cooldownA == FIRST_THROW_TIME || cooldownA == SECOND_THROW_TIME) && !turning && !throwing) {
        walkAnimation();
        throwing = true;
        throwStep = THROW_BEGIN;
    }
    updateThrowStep();
}

void SledgeBro::updateThrowStep()
{
    if (!throwing)
        return;
    switch (throwStep) {
    case THROW_BEGIN:
        model.frameController.setAnimationType(FrameCtrl::ONCE);
        throwStep = THROW_READY;
        break;
    case THROW_READY:
        if (!model.finished())
            return;
        throwStep = THROW_SWING;
        if (direction != RIGHT)
            model.init(ANIMATION_THROW_LEFT, FrameCtrl::ONCE, FX32(0.5), 0);
        else
            model.init(ANIMATION_THROW_RIGHT, FrameCtrl::ONCE, FX32(0.5), 0);
        setHammerSize(0);
        hammerTimer = 3;
        hammerRotation.z = 0;
        break;
    case THROW_SWING: {
        hammerTimer = 3;
        fx32 size = hammerSize + FX32(0.125);
        if (size >= FX32(1))
            size = FX32(1);
        setHammerSize(size);
        if (direction != RIGHT) {
            hammerRotation.z -= HAMMER_ANGLE_STEP;
            if (hammerRotation.z <= -HAMMER_ANGLE)
                hammerRotation.z = -HAMMER_ANGLE;
        } else {
            hammerRotation.z += HAMMER_ANGLE_STEP;
            if (hammerRotation.z >= HAMMER_ANGLE)
                hammerRotation.z = HAMMER_ANGLE;
        }
        if (model.getFrame() != THROW_FRAME)
            return;
        hammerTimer = 3;
        throwStep = THROW_RELEASE;
        break;
    }
    case THROW_RELEASE:
        if (hammerTimer == 0)
            return;
        hammerTimer--;
        if (hammerTimer != 0)
            return;
        throwHammer();
        model.setSpeed(FX32(1));
        throwStep = THROW_END;
        break;
    case THROW_END:
        if (!model.finished())
            return;
        throwStep = THROW_NOTHING;
        throwing = false;
        walkAnimation();
        break;
    }
}

void SledgeBro::releasePlayers()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (paralyzedPlayers[i] >= 0) {
            Game::getPlayer(paralyzedPlayers[i])->endParalysis();
            paralyzedPlayers[i] = NO_PLAYER;
        }
    }
}

void SledgeBro::paralyzePlayer(s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    if (player->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY && player->viewID == viewID) {
        paralyzedPlayers[playerID] = playerID;
        player->velH = 0;
        player->paralyze();
    } else {
        paralyzedPlayers[playerID] = NO_PLAYER;
    }
}

void SledgeBro::updateRotation()
{
    if (turning && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
        turning = false;
}

void SledgeBro::throwHammer()
{
    Vec3 place = hammerPosition;
    Vec3 size(FX32(1), FX32(1), FX32(1));
    Projectiles::spawn(Projectile::SLEDGEHAMMER, place, 0, direction, &size);
    SND::playSFX(SFX_THROW_HAMMER, &position);
}

void SledgeBro::onBlueShellHit()
{
    bodyCollider.unlink();
    StageEntity::onBlueShellHit();
}

void SledgeBro::onGroundPound()
{
    bodyCollider.unlink();
    StageEntity::onGroundPound();
}

void SledgeBro::onSpinDrillHit()
{
    bodyCollider.unlink();
    StageEntity::onSpinDrillHit();
}

void SledgeBro::onMegaHit()
{
    bodyCollider.unlink();
    StageEntity::onMegaHit();
}

void SledgeBro::onFireballHit()
{
    bodyCollider.unlink();
    StageEntity::onFireballHit();
}

void SledgeBro::onEntityHit()
{
    bodyCollider.unlink();
    StageEntity::onEntityHit();
}

void SledgeBro::onStomped()
{
    activeCollider.unlink();
    bodyCollider.unlink();
}

void SledgeBro::damagePlayer(ActiveCollider& self, Player& player)
{
    if (updateStateID == UPDATE_DEFEATED)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_MINI)
            return;
        defeat(0, 0, DEFEATED_GRAVITY, 1);
        setStompCollision(player);
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    direction = isInFrontOfTarget(player);
    rotation.y = directionalRotationY[direction];
}

bool SledgeBro::updateState()
{
    if (updateFunction == NULL)
        switchState(walkFunction);
    return (this->**updateFunction)();
}

bool SledgeBro::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool SledgeBro::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_HAMMER_MODEL, false);
    return true;
}

Object* SledgeBro::construct()
{
    return new SledgeBro;
}
