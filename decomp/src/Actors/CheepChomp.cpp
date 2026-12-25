// ov046
#include "Actors/CheepChomp.hpp"
#include "Actors/Timer.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4AD,
    FILE_MODEL = 0x4AE
};

enum ModelAnimation {
    ANIMATION_SWIM,
    ANIMATION_ATTACK
};

enum {
    SFX_SUCK = 0x93,
    SFX_BITE = 0x94,
    SFX_SWALLOW = 0x99
};

// Frames of the attack.
#define FRAME_SUCK FX32(16)
#define FRAME_OPENS FX32(18)
#define FRAME_AIMED FX32(20)
#define FRAME_FAST FX32(33)
#define FRAME_FAST_END FX32(37)
#define FRAME_BITE FX32(42)
#define FRAME_BITE_END FX32(44)
#define FRAME_END FX32(64)

#define ANIMATION_SPEED FX32(0.5)
#define TURNING_ANIMATION_SPEED FX32(1.5)
#define CHOMP_SCALE FX32(1.25)
#define SLOWEST FX32(0.5)
#define FASTEST FX32(2)
#define NORMAL_Z FX32(128)
#define ATTACK_Z FX32(256)
#define MOUTH_DISTANCE FX32(16)
#define SWIM_RANGE FX32(96)
#define SQUARE(x) FX_Mul(MATH_ABS(x), MATH_ABS(x))

const s16 CheepChomp::rotationYSteps[2] = { 0x200, -0x200 };
const s16 CheepChomp::rotationsY[2] = { 0x4000, -0x4000 };
const fx32 CheepChomp::bobAccelerations[2] = { FX32(-0.0625), FX32(0.0625) };
const fx32 CheepChomp::bobVelocities[2] = { FX32(-0.25), FX32(0.25) };
const fx32 CheepChomp::spawnVelocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 CheepChomp::swimVelocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const AcConfig CheepChomp::mouthConfig = {
    { 0, 0, FX32(12), FX32(12) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, NULL
};
const AcConfig CheepChomp::acConfig = {
    { 0, FX32(6), FX32(12), FX32(12) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN) | AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const CheepChomp::StateFunction CheepChomp::swimFunction = &CheepChomp::swimState;
const CheepChomp::StateFunction CheepChomp::chaseFunction = &CheepChomp::chaseState;
const CheepChomp::StateFunction CheepChomp::attackFunction = &CheepChomp::attackState;
const CheepChomp::StateFunction CheepChomp::restFunction = &CheepChomp::restState;
const CheepChomp::StateFunction CheepChomp::swallowFunction = &CheepChomp::swallowState;

const ActorProfile CheepChomp::profile = { CheepChomp::construct, 0x70, 0x82, CheepChomp::loadResources };

inline void CheepChomp::turnTo(fx32 x, fx32 y, s16 step)
{
    s16 angle;
    if (direction != RIGHT)
        angle = Math::atan2(x, -y) + 0x4000;
    else
        angle = Math::atan2(x, y) - 0x4000;
    Math::stepFx(rotation.x, angle, step);
}

inline void CheepChomp::swimTo(Vec3& way, fx32 speed)
{
    way = normalizeSafe(way);
    way *= speed;
    velocity.x = way.x;
    velocity.y = way.y;
    velocity.z = 0;
    applyVelocity();
}

// The frame the next update gets to, whole.
inline fx32 CheepChomp::getNextFrame() const
{
    return (model.frameController.currentFrame + FX32(1)) & ~(FX32(1) - 1);
}

bool CheepChomp::skipRender()
{
    isOutsideCamera = false;
    if (Stage::isOutsideCamera(position, getBoxAround(activeSize), Game::localPlayerID))
        isOutsideCamera = true;
    return false;
}

s32 CheepChomp::onDestroy()
{
    mouthCollider.unlink();
    return 1;
}

void CheepChomp::postRender3D()
{
    model.getNodePosition(0, rootPosition);
}

void CheepChomp::preRender3D()
{
    model.setSkipped(isOutsideCamera & 1);
}

bool CheepChomp::updateMain()
{
    countDown(biteTimer);
    updateState();
    updatePushes();
    updateMouth();
    destroyInactive(0);
    updateHitbox();
    mouthCollider.clearCollision();
    return true;
}

s32 CheepChomp::onCreate()
{
    if ((s32)getActorCount(CHEEP_CHOMP) >= 2)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = CHOMP_SCALE;
    scale.y = CHOMP_SCALE;
    scale.z = CHOMP_SCALE;
    mouthOpen = false;
    biteTimer = 0;
    hitbox.x = 0;
    hitbox.y = 0;
    hitbox.halfWidth = FX32(16);
    hitbox.halfHeight = FX32(16);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.config.rect = hitbox;
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    mouthCollider.init(this, mouthConfig, LAYER_FRONT);
    mouthCollider.link();
    direction = getHorizontalDirectionToPlayer(position);
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    pushedPlayerIDs[0] = -1;
    pushedPlayerIDs[1] = -1;
    pushTimers[0] = 0;
    pushTimers[1] = 0;
    playerInMouth = false;
    cooldownA = 0;
    velocity.x = spawnVelocitiesX[direction];
    velocity.y = 0;
    velocity.z = 0;
    rotation.y = rotationsY[direction];
    centerOffset.x = 0;
    centerOffset.y = FX32(6);
    centerOffset.z = 0;
    activeSize.x = 256;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 0;
    renderSize.y = 0;
    swimCenterX = position.x;
    swimDirection = direction;
    switchState(swimFunction);
    return 1;
}

bool CheepChomp::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool CheepChomp::swallowState()
{
    if (updateStep == 0) {
        updateStep++;
        swallowTimer = 64;
        SND::playSFX(SFX_SWALLOW, &position);
    } else if (updateStep != -1) {
        fx32 frame = getNextFrame();
        if (frame == FRAME_BITE && frame != lastFrame)
            SND::playSFX(SFX_BITE, &position);
        lastFrame = frame;
        speed -= FX32(0.125);
        if (speed <= SLOWEST)
            speed = SLOWEST;
        chasePlayer(speed);
        updateTurn();
        if (swallowTimer != 0) {
            swallowTimer--;
        } else {
            Game::getPlayer(caughtPlayerID)->damage(this, 0, 0, DAMAGE_PIT);
            switchState(swimFunction);
        }
        model.update();
    }
    return true;
}

bool CheepChomp::restState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 90;
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    } else if (updateStep != -1) {
        moveOn(speed);
        updateTurn();
        if (cooldownA == 0)
            switchState(chaseFunction);
        model.update();
    }
    return true;
}

bool CheepChomp::attackState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_ATTACK, FrameCtrl::ONCE, ANIMATION_SPEED, 0);
        position.z = ATTACK_Z;
        speed = FX32(0.75);
        playerReached = false;
        playerInMouth = false;
        biteTimer = 0;
        stoppedAnimation = false;
    } else if (updateStep == -1) {
        position.z = NORMAL_Z;
    } else {
        fx32 frame = getNextFrame();
        if (frame == FRAME_SUCK && frame != lastFrame)
            SND::playSFX(SFX_SUCK, &position);
        if (frame == FRAME_BITE && frame != lastFrame)
            SND::playSFX(SFX_BITE, &position);
        lastFrame = frame;
        if (frame == FRAME_FAST && !stoppedAnimation) {
            biteTimer = 16;
            stoppedAnimation = true;
        }
        if (frame >= FRAME_FAST && frame <= FRAME_FAST_END) {
            speed += FX32(0.5);
            if (speed >= FASTEST)
                speed = FASTEST;
        } else {
            speed -= FX32(1);
            if (speed <= SLOWEST)
                speed = SLOWEST;
        }
        if (frame < FRAME_AIMED)
            chasePlayer(speed);
        else
            moveOn(speed);
        updateTurn();
        if (frame >= FRAME_OPENS && frame <= FRAME_BITE_END) {
            mouthOpen = true;
            if (touchesMouth()) {
                caughtPlayerID = mouthCollider.collidedPlayerID;
                playerReached = true;
            }
        } else {
            playerReached = false;
            mouthOpen = false;
        }
        if (playerReached) {
            // The game doesn't set it when it leaves the player alone. It stops itself then: the register still has it.
            StageActor* stopped = this;
            if (activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER) && !caught) {
                Player* player = Game::getPlayer(caughtPlayerID);
                stopped = player;
                if (!player->isStarman() && player->tryEnterTransition(true))
                    caught = true;
            }
            if (frame >= FRAME_BITE && frame <= FRAME_BITE_END) {
                position.z = NORMAL_Z;
                Player* player = Game::getPlayer(caughtPlayerID);
                if (caught) {
                    player->subActionFlag |= PlayerBase::SUB_ACTION_INVISIBLE;
                    switchState(swallowFunction);
                }
            } else {
                if (!playerInMouth && caught) {
                    Player* player = Game::getPlayer(caughtPlayerID);
                    stopped = player;
                    Vec3 place(player->position);
                    Vec3 way = Vec3::sub(rootPosition, place);
                    way.z = 0;
                    if (MATH_ABS(way.x) <= FX32(12) && MATH_ABS(way.y) <= FX32(12)) {
                        player->subActionFlag |= PlayerBase::SUB_ACTION_INVISIBLE;
                        playerInMouth = true;
                    }
                    way = normalizeSafe(way);
                    way *= FX32(2);
                    place.x += way.x;
                    place.y += way.y;
                    player->position = place;
                }
                stopped->velH = 0;
                stopped->velocity.x = 0;
                stopped->velocity.y = 0;
                stopped->velocity.z = 0;
            }
        }
        if (frame >= FRAME_END) {
            if (!caught)
                switchState(restFunction);
            else
                switchState(swallowFunction);
        }
        if (biteTimer == 0)
            model.update();
    }
    return true;
}

bool CheepChomp::chaseState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    } else if (updateStep != -1) {
        chasePlayer(FX32(1.25));
        updateTurn();
        if (!turning && SQUARE(playerDistance.x) + SQUARE(playerDistance.y) <= FX32(80 * 80)) {
            getClosestPlayer(NULL, NULL);
            switchState(attackFunction);
        }
        model.update();
    }
    return true;
}

void CheepChomp::moveOn(fx32 speed)
{
    Vec3 way(playerDistance);
    way.z = 0;
    turnTo(way.x, way.y, 0x200);
    swimTo(way, speed);
}

void CheepChomp::chasePlayer(fx32 speed)
{
    Vec3 place(getClosestPlayer(NULL, NULL)->position);
    Vec3 offset(centerOffset);
    Vec3 way = Vec3::add(Vec3::sub(place, position), offset);
    playerDistance = way;
    way.z = 0;
    u8 side = getHorizontalDirectionToPlayer(position);
    if (direction == side) {
        turnTo(way.x, way.y, 0x200);
    } else {
        direction = side;
        turning = true;
    }
    swimTo(way, speed);
}

bool CheepChomp::swimState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = spawnVelocitiesX[direction];
        velocity.y = 0;
        velocity.z = 0;
        velocity.x = 0;
        velocity.y = 0;
        model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        accelH = 0x10;
        turnedBack = false;
    } else if (updateStep != -1) {
        swim();
        if (updateTurn())
            model.setSpeed(ANIMATION_SPEED);
        if (!turning) {
            Player* player = getClosestPlayer(NULL, NULL);
            Vec3 place(player->position);
            Vec3 offset(centerOffset);
            Vec3 distance = Vec3::add(Vec3::sub(place, position), offset);
            if (SQUARE(distance.x) + SQUARE(distance.y) <= FX32(120 * 120) && !player->isStarman())
                switchState(chaseFunction);
        }
        model.update();
    }
    return true;
}

void CheepChomp::swim()
{
    if ((Game::actorTimer & 7) == 0) {
        u8 bob = bobCount & 1;
        velocity.y += bobAccelerations[bob];
        if (velocity.y == bobVelocities[bob])
            bobCount++;
    }
    Vec3 way(velocity);
    way.z = 0;
    way = normalizeSafe(way);
    turnTo(way.x, way.y, 0x40);
    swimToAndFro();
    updateHorizontalVelocity();
    applyVelocity();
}

bool CheepChomp::updateTurn()
{
    if (turning) {
        if (rotateToTarget((s16*)rotationsY, (s16*)rotationYSteps))
            turning = false;
        if (!turning)
            return true;
    }
    return false;
}

bool CheepChomp::swimToAndFro()
{
    bool inRange;
    if (swimDirection != RIGHT)
        inRange = swimCenterX - SWIM_RANGE < position.x;
    else
        inRange = swimCenterX + SWIM_RANGE > position.x;
    if (inRange) {
        turnedBack = false;
        accelH = FX32(0.03125);
        targetVelocity.x = swimVelocitiesX[swimDirection];
        return false;
    }
    if (!turnedBack && !turning) {
        direction ^= 1;
        turning = true;
        turnedBack = true;
        model.setSpeed(TURNING_ANIMATION_SPEED);
    }
    accelH = FX32(0.015625);
    targetVelocity.x = 0;
    if (velocity.x != 0)
        return false;
    swimDirection ^= 1;
    return true;
}

void CheepChomp::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
    position.z = backLayer ? FX32(-384) : FX32(384);
    defeatedArg = arg;
    permanentDestroy = true;
    accelV = accelY;
    velocity.x = velocityX;
    velocity.y = velocityY;
    velocity.z = 0;
    collisionMgr.collisionResult = CollisionMgr::NOTHING;
    updateStateID = UPDATE_DEFEATED;
}

void CheepChomp::updateHitbox()
{
    hitbox.x = rootPosition.x - position.x;
    hitbox.y = rootPosition.y - position.y;
    activeCollider.config.rect = hitbox;
}

void CheepChomp::updateMouth()
{
    mouthCollider.config.rect.x = FX_Mul(FX_Mul(FX_Cos(rotation.x), MOUTH_DISTANCE), FX_Sin(rotation.y));
    mouthCollider.config.rect.y = -FX_Mul(FX_Sin(rotation.x), MOUTH_DISTANCE);
}

bool CheepChomp::touchesMouth()
{
    return (mouthCollider.collidedGroups & AC_BIT(GROUP_PLAYER)) != 0;
}

void CheepChomp::updatePushes()
{
    if (pushedPlayerIDs[0] >= 0)
        updatePush(0);
    if (pushedPlayerIDs[1] >= 0)
        updatePush(1);
}

void CheepChomp::updatePush(s32 index)
{
    countDown(pushTimers[index]);
    if (pushTimers[index] == 0) {
        pushedPlayerIDs[index] = -1;
        pushTimers[index] = 0;
        return;
    }
    Player* player = Game::getPlayer(pushedPlayerIDs[index]);
    player->velH = pushVelocities[index].x;
    player->velocity.y += pushVelocities[index].y;
}

void CheepChomp::onFireballHit()
{
    if (playerInMouth)
        return;
    model.init(ANIMATION_SWIM, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    mouthCollider.unlink();
    StageEntity::onFireballHit();
    wiggleTimer = 24;
    wiggleFactor = FX32(1);
}

void CheepChomp::onBlockHit()
{
}

void CheepChomp::onStomped()
{
}

void CheepChomp::damagePlayer(ActiveCollider&, Player& player)
{
    if (mouthOpen || player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void CheepChomp::updateFireballWiggle()
{
    if (wiggleTimer == 0) {
        wiggleScale = scale;
        wiggleFactor = FX32(1);
        return;
    }
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += FX32(0.0625);
    else
        wiggleFactor -= FX32(0.0625);
}

void CheepChomp::updateState()
{
    if (updateFunction == NULL)
        switchState(swimFunction);
    (this->**updateFunction)();
}

bool CheepChomp::switchState(const StateFunction& function)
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

bool CheepChomp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* CheepChomp::construct()
{
    return new CheepChomp;
}
