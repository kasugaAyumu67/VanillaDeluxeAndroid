// ov057
#include "Actors/ChainChomp.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x60D,
    FILE_MODEL = 0x60E
};

enum {
    SFX_CHOMP_BARK = 4,
    SFX_CHOMP_LAND = 5,
    SFX_CHOMP_CHAIN = 6
};

enum {
    ATTACK_TIME = 128,
    BUMP_COOLDOWN = 64
};

#define GRAVITY FX32(-0.1875)
#define HOP_GRAVITY FX32(-0.03125)
#define HOP_VELOCITY FX32(0.625)
#define REST_HOP_VELOCITY FX32(2)
#define FALL_SPEED FX32(-8)
#define ATTACK_SPEED 8
#define CHAIN_LENGTH 60                     // pixels
#define LOOK_UP_STEP 0x200

// Limits of aimTarget: flat enough to reach the player and not to go through the post.
#define AIM_UP 0x4000
#define AIM_RIGHT_MAX 0x2800
#define AIM_LEFT_MIN 0x5800

const s16 ChainChomp::rotationStepsY[2] = { 0x200, -0x200 };
const fx32 ChainChomp::defaultVerticalOffset = FX32(8);
const fx32 ChainChomp::defaultColliderOffset = FX32(16);
const fx32 ChainChomp::defaultGroundOffset = FX32(8);
const s16 ChainChomp::rotationsY[2] = { 0x4000, -0x4000 };
const fx16 ChainChomp::playerBumpVelocities[2] = { FX32(4), FX32(-4) };
const fx32 ChainChomp::defaultScale = FX32(1);
const fx32 ChainChomp::defaultHomeOffsetY = FX32(2);
const fx32 ChainChomp::releasedVelocitiesX[2] = { FX32(4), FX32(-4) };
const fx32 ChainChomp::accelerationsX[2] = { FX32(0.0078125), FX32(-0.0078125) };
const fx32 ChainChomp::targetVelocitiesX[2] = { 0x999, -0x999 };        // 0.6
const AcConfig ChainChomp::acConfig = {
    { 0, 0, FX32(12), FX32(12) }, GROUP_CHASER, ATTACK_NONE,
    AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const ActorProfile ChainChomp::profile = { construct, 0x2D, 0x3B, loadResources };

inline void ChainChomp::startDefeated()
{
    updateStateID = UPDATE_MAIN;
    switchState(&ChainChomp::defeatedState);
}

inline void ChainChomp::setWalkTarget()
{
    targetVelocity.x = targetVelocitiesX[direction];
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
}

inline void ChainChomp::walkTowards(u8 direction)
{
    this->direction = direction;
    if (direction == RIGHT ? velocity.x < 0 : velocity.x > 0)
        velocity.x = -velocity.x;
    setWalkTarget();
}

inline void ChainChomp::walk()
{
    fx32 speed = velocity.x + accelerationsX[direction];
    fx32 target = targetVelocitiesX[direction];
    velocity.x = direction != RIGHT ? Math::atLeast(speed, target) : Math::atMost(speed, target);
    updateVerticalVelocity();
    applyVelocity();
    fx32 distance = position.x - homePosition.x;
    if (direction != RIGHT) {
        if (distance < -FX32(CHAIN_LENGTH)) {
            position.x = lastPosition.x;
            walkTowards(RIGHT);
        }
    } else {
        if (distance > FX32(CHAIN_LENGTH)) {
            position.x = lastPosition.x;
            walkTowards(LEFT);
        }
    }
}

inline void ChainChomp::land()
{
    position.y = groundPosition;
    SND::playSFX(SFX_CHOMP_LAND, &position);
}

ChainChomp::~ChainChomp()
{
}

void ChainChomp::onMegaHit()
{
    StageEntity::onMegaHit();
    startDefeated();
}

void ChainChomp::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    startDefeated();
}

void ChainChomp::onStarmanHit()
{
    StageEntity::onStarmanHit();
    startDefeated();
}

void ChainChomp::onEntityHit()
{
    StageEntity::onEntityHit();
    startDefeated();
}

void ChainChomp::damagePlayer(ActiveCollider& self, Player& player)
{
    if (bumpCooldown != 0 || player.isUnhurtable())
        return;
    if (player.getShellState() == SHELL_IDLE) {
        player.tryBump(Vec2(playerBumpVelocities[getHorizontalDirectionToPlayer(position)], FX32(4)));
        bumpCooldown = BUMP_COOLDOWN;
        return;
    }
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

s32 ChainChomp::onRender()
{
    applyFireballWiggle();
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    chain.render();
    return true;
}

bool ChainChomp::updateMain()
{
    if (isInState(&ChainChomp::releasedState)) {
        if (destroyInactive(0))
            return true;
    } else if (isInState(&ChainChomp::defeatedState)) {
        if (destroyOutOfRange())
            return true;
    }
    updateState();
    chain.update(position);
    updateColliderRotation();
    model.update();
    countDown(bumpCooldown);
    return true;
}

s32 ChainChomp::onCreate()
{
    spawnPosition = position;
    if (ObjectMemory::load(spawnPosition.x, spawnPosition.y) & MEMORY_GONE)
        return 0;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    activeSize.x = 256;
    activeSize.y = 256;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 256;
    renderSize.y = 256;
    properties = NO_GROUND_POUND | NO_SLIDING;
    spawnSettings = 0;
    rotation.x = 0;
    rotation.y = 0;
    aimRotation = 0;
    scale.x = defaultScale;
    scale.y = defaultScale;
    scale.z = defaultScale;
    groundPosition = spawnPosition.y + defaultGroundOffset;
    homePosition = spawnPosition;
    homePosition.y += defaultHomeOffsetY;
    colliderOffset = defaultColliderOffset;
    position.y += defaultVerticalOffset;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    direction = getHorizontalDirectionToPlayer(position);
    chain.create(homePosition);
    bumpCooldown = 0;
    updateFunction = NULL;
    jumpsLeft = 0;
    restLandedFlag = false;
    aimingFlag = false;
    switchState(&ChainChomp::walkState);
    return true;
}

bool ChainChomp::defeatedState()
{
    if (updateStep == 0) {
        updateStep++;
        flagDefeated();
        position.z = spawnPosition.z;
        chain.explode();
        forceRender = true;
        activeCollider.unlink();
        fx32 speed = ((direction ^ 1) * 2 - 1) * FX32(1);
        velocity.x = speed;
        velocity.y = FX32(4);
        velocity.z = 0;
        targetVelocity.x = speed;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyVelocity();
        updateTurnRotation();
    }
    return true;
}

bool ChainChomp::releasedState()
{
    if (updateStep == 0) {
        updateStep++;
        flagDefeated();
        chain.loosen(position);
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(0.5), 0);
        aimRotation = 0;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyVelocity();
        if (velocity.y < 0 && position.y < groundPosition) {
            position.y = groundPosition;
            velocity.y = FX32(4);
            groundPosition += FX32(32);         // up and away
            SND::playSFX(SFX_CHOMP_CHAIN, &position);
            SND::playSFX(SFX_CHOMP_LAND, &position);
        }
        updateTurnRotation();
    }
    return true;
}

bool ChainChomp::restState()
{
    if (updateStep == 0) {
        updateStep++;
        chain.updateFunction = &ChainChompChain::defaultState;
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(0.5), 0);
        aimRotation = 0;
        restLandedFlag = false;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        setWalkTarget();
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        walk();
        if (position.y < groundPosition) {
            land();
            if (!restLandedFlag) {
                restLandedFlag = true;
                walkTowards(position.x < spawnPosition.x ? RIGHT : LEFT);
                velocity.y = REST_HOP_VELOCITY;
            } else if (direction != RIGHT) {
                if (position.x <= spawnPosition.x - FX32(8)) {
                    s32 target = calculateAimTarget();
                    if (target <= AIM_UP) {
                        direction = RIGHT;
                        aimingFlag = true;
                        switchState(&ChainChomp::walkState);
                    } else {
                        aimTarget = MATH_MAX(target, AIM_LEFT_MIN);
                        switchState(&ChainChomp::aimState);
                    }
                } else {
                    velocity.y = REST_HOP_VELOCITY;
                }
            } else {
                if (position.x >= spawnPosition.x + FX32(8)) {
                    s32 target = calculateAimTarget();
                    if (target >= AIM_UP) {
                        direction = LEFT;
                        aimingFlag = true;
                        switchState(&ChainChomp::walkState);
                    } else {
                        aimTarget = MATH_MIN(target, AIM_RIGHT_MAX);
                        switchState(&ChainChomp::aimState);
                    }
                } else {
                    velocity.y = REST_HOP_VELOCITY;
                }
            }
        }
        updateTurnRotation();
    }
    return true;
}

bool ChainChomp::attackState()
{
    if (updateStep == 0) {
        updateStep++;
        chain.updateFunction = &ChainChompChain::pulledState;
        model.init(ANIMATION_BITE, FrameCtrl::LOOPING, FX32(0.5), 0);
        velocity.x = FX_Cos(aimTarget) * ATTACK_SPEED;
        velocity.y = FX_Sin(aimTarget) * ATTACK_SPEED;
        velocity.z = 0;
        targetVelocity.x = velocity.x;
        targetVelocity.y = velocity.y;
        targetVelocity.z = 0;
        attackTimer = 0;
        chainTightFlag = false;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyVelocity();
        if (!chainTightFlag) {
            fx32 x = position.x - homePosition.x;
            fx32 y = position.y - homePosition.y;
            if (FX_Mul(x, x) + FX_Mul(y, y) > FX32(CHAIN_LENGTH * CHAIN_LENGTH)) {
                SND::playSFX(SFX_CHOMP_CHAIN, &position);
                SND::playSFX(SFX_CHOMP_LAND, &position);
                chainTightFlag = true;
                velocity.x = 0;
                velocity.y = 0;
                velocity.z = 0;
                targetVelocity.x = 0;
                targetVelocity.y = 0;
                targetVelocity.z = 0;
                accelV = 0;
                position = lastPosition;
                chain.tighten();
            }
        }
        updateTurnRotation();
        if (model.frameController.passing(3) || model.frameController.passing(9))
            SND::playSFX(SFX_CHOMP_BARK, &position);
        attackTimer++;
        if (attackTimer >= ATTACK_TIME) {
            jumpsLeft = 4;
            switchState(&ChainChomp::restState);
        }
    }
    return true;
}

bool ChainChomp::aimState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(1), 0);
        jumpsLeft = 2;
        if (aimTarget < AIM_UP) {
            direction = RIGHT;
            aimRotation = -aimTarget;
        } else {
            direction = LEFT;
            aimRotation = aimTarget + 0x8000;
        }
        velocity.x = 0;
        velocity.y = HOP_VELOCITY;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = HOP_GRAVITY;
    } else if (updateStep != -1) {
        bool turned = updateTurnRotation();
        updateVerticalVelocity();
        applyVelocity();
        if (position.y < groundPosition) {
            land();
            if (turned) {
                jumpsLeft--;
                if (jumpsLeft != 0)
                    velocity.y = HOP_VELOCITY;
                else
                    switchState(&ChainChomp::attackState);
            } else {
                velocity.y = HOP_VELOCITY;
            }
        }
    }
    return true;
}

bool ChainChomp::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        chain.updateFunction = &ChainChompChain::defaultState;
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(0.5), 0);
        aimRotation = 0;
        velocity.x = targetVelocitiesX[direction];
        velocity.y = HOP_VELOCITY;
        velocity.z = 0;
        setWalkTarget();
        accelV = HOP_GRAVITY;
    } else if (updateStep != -1) {
        walk();
        if (position.y < groundPosition) {
            land();
            if (direction != RIGHT) {
                if (position.x <= spawnPosition.x) {
                    s32 target = calculateAimTarget();
                    if (!aimingFlag && target <= AIM_UP) {
                        walkTowards(RIGHT);
                    } else {
                        aimTarget = MATH_MAX(target, AIM_LEFT_MIN);
                        switchState(&ChainChomp::aimState);
                    }
                    aimingFlag = true;
                } else {
                    velocity.y = HOP_VELOCITY;
                }
            } else {
                if (position.x >= spawnPosition.x) {
                    s32 target = calculateAimTarget();
                    if (!aimingFlag && target >= AIM_UP) {
                        walkTowards(LEFT);
                    } else {
                        aimTarget = MATH_MIN(target, AIM_RIGHT_MAX);
                        switchState(&ChainChomp::aimState);
                    }
                    aimingFlag = true;
                } else {
                    velocity.y = HOP_VELOCITY;
                }
            }
        }
        updateTurnRotation();
    }
    return true;
}

bool ChainChomp::destroyOutOfRange()
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    if (collisionMgr.getActorGroundCollision() != CollisionMgr::NOTHING)
        return false;
    FxRect box;
    box.x = 0;
    box.y = 0;
    box.halfWidth = FX32(32);
    box.halfHeight = FX32(32);
    if (!checkOutOfRange(position, box))
        return false;
    box.halfWidth = FX32(8);
    box.halfHeight = FX32(8);
    for (s32 i = 0; i < ChainChompChain::LINK_COUNT; i++) {
        Vec3 place(chain.links[i].origin);
        if (!checkOutOfRange(place, box))
            return false;
    }
    Base::destroy();
    return true;
}

bool ChainChomp::checkOutOfRange(const Vec3& position, const FxRect& rect)
{
    return Stage::isOutsidePlayerRange(position, rect, viewID) || isOutOfView(position, rect, viewID);
}

void ChainChomp::updateColliderRotation()
{
    fx32 level = FX_Mul(colliderOffset, FX_Cos(-rotation.x));
    activeCollider.config.rect.x = FX_Mul(level, FX_Sin(rotation.y));
    activeCollider.config.rect.y = FX_Mul(colliderOffset, FX_Sin(-rotation.x));
}

u16 ChainChomp::calculateAimTarget() const
{
    s32 distanceX;
    s32 distanceY;
    if (getClosestPlayer(&distanceX, &distanceY) == NULL)
        return 0;
    u16 angle = FX_Atan2Idx(distanceY << 12, distanceX << 12);
    if (angle > 0xC000)
        angle = 0;
    else if (angle > 0x8000)
        angle = 0x8000;
    // At a player who is less than 20 degrees above the ground it sometimes jumps higher.
    if (angle <= 0xE38)
        angle += Net::getRandomBelow(2) << 12;
    else if (angle >= 0x71C8)
        angle -= Net::getRandomBelow(2) << 12;
    return angle;
}

void ChainChomp::despawn()
{
    if (isInState(&ChainChomp::releasedState) || isInState(&ChainChomp::defeatedState))
        return;
    Base::destroy();
}

void ChainChomp::release()
{
    direction = getDirectionOf(position.x - homePosition.x);
    velocity.x = releasedVelocitiesX[direction];
    velocity.y = FX32(4);
    velocity.z = 0;
    targetVelocity.x = velocity.x;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    switchState(&ChainChomp::releasedState);
}

void ChainChomp::flagDefeated() const
{
    ObjectMemory::store(spawnPosition.x, spawnPosition.y,
                        (u16)(ObjectMemory::load(spawnPosition.x, spawnPosition.y) | MEMORY_GONE));
}

bool ChainChomp::updateTurnRotation()
{
    bool turned = false;
    rotation.y += rotationStepsY[direction];
    if (rotation.y >= rotationsY[RIGHT] || rotation.y <= rotationsY[LEFT]) {
        turned = true;
        rotation.y = rotationsY[direction];
    }
    s16 target = aimRotation;
    s16 angle;
    if ((s16)(target - rotation.x) < 0) {
        angle = rotation.x - LOOK_UP_STEP;
        if ((s16)(target - angle) > 0)
            angle = target;
    } else {
        angle = rotation.x + LOOK_UP_STEP;
        if ((s16)(target - angle) < 0)
            angle = target;
    }
    rotation.x = angle;
    return turned;
}

void ChainChomp::updateState()
{
    (this->*updateFunction)();
}

bool ChainChomp::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool ChainChomp::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return chain.prepareModel();
}

bool ChainChomp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    ChainChompChain::loadModel();
    return true;
}

Object* ChainChomp::construct()
{
    return new ChainChomp;
}
