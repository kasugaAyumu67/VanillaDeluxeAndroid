// ov108
#include "Actors/Broozer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4EA,
    FILE_MODEL = 0x4EB
};

enum { SFX_BROOZER_PUNCH = 0xA9 };

enum {
    HITS = 3,
    STUNNED_TIME = 64,
    FLASH_TIME = 17,
    TURN_TIME = 32,
    BLOCK_BREAK_TIME = 8,
    PUNCH_SOUND_TIME = 8,
    UNK522_TIME = 96
};

// What it breaks when it runs.
#define SENSOR_RUNNING (CollisionMgr::SensorFlags)(CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_NO_COLLIDERS \
    | CollisionMgr::SENSOR_DESTROY_BLOCKS | CollisionMgr::SENSOR_BRICKS | CollisionMgr::SENSOR_BREAK_SOUND \
    | CollisionMgr::SENSOR_THROUGH_BROKEN)

#define GRAVITY FX32(-0.1875)
#define STOMP_VELOCITY FX32(0.28125)
#define HOME_DISTANCE FX32(48)
#define SIGHT_X FX32(128)
#define SIGHT_Y FX32(160)
#define RUN_ANIMATION_SPEED FX32(1.5)
#define LOOK_STEP 0x400

const fx32 Broozer::runVelocities[2] = { FX32(1.5), FX32(-1.5) };
const fx32 Broozer::walkVelocities[2] = { FX32(0.5), FX32(-0.5) };
const AcConfig Broozer::acConfig = {
    { 0, FX32(22), FX32(14), FX32(22) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const Broozer::StateFunction Broozer::sWalk = &Broozer::walkState;
const Broozer::StateFunction Broozer::sStomped = &Broozer::stompedState;
const Broozer::StateFunction Broozer::sRun = &Broozer::runState;
const Broozer::StateFunction Broozer::sAlert = &Broozer::alertState;
const Broozer::StateFunction Broozer::sSearch = &Broozer::searchState;
const Broozer::StateFunction Broozer::sTurn = &Broozer::turnState;

const ActorProfile Broozer::profile = { Broozer::construct, 0x78, 0x8B, Broozer::loadResources };

inline void Broozer::updateGround()
{
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
        velocity.y = 0;
}

inline void Broozer::playPunchSound()
{
    if (punchSoundTimer == 0) {
        SND::playSFX(SFX_BROOZER_PUNCH, &position);
        punchSoundTimer = PUNCH_SOUND_TIME;
    }
}

inline bool Broozer::isPlayerNear() const
{
    return checkPlayersInRange(SIGHT_X, SIGHT_Y);
}

Broozer::~Broozer()
{
}

bool Broozer::updateMain()
{
    if (fogTimer != 0) {
        fogTimer--;
        if (fogTimer == 1)
            fogFlag = false;
    }
    updateState();
    destroyInactive(0);
    return true;
}

s32 Broozer::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(0.75);
    scale.y = FX32(0.75);
    scale.z = FX32(0.75);
    homePositionX = position.x;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);

    bottomSensor.flags = CollisionMgr::SENSOR_LINE;
    bottomSensor.left = FX32(-8);
    bottomSensor.right = FX32(8);
    bottomSensor.y = 0;
    topSensor.flags = CollisionMgr::SENSOR_POINT;
    topSensor.x = 0;
    topSensor.y = FX32(32);
    sideSensor.flags = CollisionMgr::SENSOR_LINE;
    sideSensor.top = FX32(2);
    sideSensor.bottom = FX32(28);
    sideSensor.x = FX32(12);
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);

    activeCollider.init(this, acConfig, 0);
    hitboxRect.x = 0;
    hitboxRect.y = FX_Mul(scale.y, FX32(22));
    hitboxRect.halfWidth = FX_Mul(scale.x, FX32(14));
    hitboxRect.halfHeight = FX_Mul(scale.y, FX32(22));
    activeCollider.link();
    activeCollider.config.rect = hitboxRect;

    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(16);
    renderOffset.x = 0;
    renderOffset.y = 0;
    centerOffset.x = 0;
    centerOffset.y = FX_Mul(scale.y, FX32(22));
    centerOffset.z = 0;
    accelV = GRAVITY;
    activeSize.x = 256;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 64;
    renderSize.x = 0;
    renderSize.y = 0;
    targetVelocity.x = FX32(2);
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 0xFF;
    direction = getHorizontalDirectionToPlayer(position);
    searchingFlag = false;
    hitCounter = 0;
    fogTimer = 0;
    blockBreakCooldown = 0;
    attackFlag = false;
    punchSoundTimer = 0;
    rotation.y = directionalRotationY[direction];
    switchState(sWalk);
    return 1;
}

bool Broozer::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Broozer::updateDefeated()
{
    updateVerticalVelocity();
    applyVelocity();
    model.update();
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

bool Broozer::stompedState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_HIT, FrameCtrl::ONCE, FX32(0.5), 0);
        stunnedTimer = STUNNED_TIME;
        velocity.x = 0;
        velocity.y = 0;
    } else if (updateStep != -1) {
        updateGround();
        if (stunnedTimer != 0)
            stunnedTimer--;
        if (stunnedTimer == 0) {
            activeCollider.link();
            switchState(sRun);
        }
        model.update();
    }
    return true;
}

bool Broozer::runState()
{
    if (updateStep == 0) {
        updateStep++;
        attackFlag = true;
        animationSpeed = 0;
        velocity.x = 0;
        velocity.y = 0;
        blockBreakCooldown = 0;
        unk522 = UNK522_TIME;
        accelH = FX32(0.03125);
        model.init(ANIMATION_PUNCH, FrameCtrl::LOOPING, 0, 0);
    } else if (updateStep == -1) {
        sideSensor.flags = CollisionMgr::SENSOR_LINE;
        topSensor.flags = CollisionMgr::SENSOR_POINT;
    } else {
        sideSensor.flags = SENSOR_RUNNING;
        if (direction != getHorizontalDirectionToPlayer(position) && turnTimer == 0)
            turnTimer = hasLeftCamera() ? 1 : TURN_TIME;
        if (turnTimer != 0) {
            turnTimer--;
            if (turnTimer == 0) {
                u8 lastDirection = direction;
                direction = getHorizontalDirectionToPlayer(position);
                if (lastDirection != direction)
                    turningFlag = true;
            }
        }
        if (blockBreakCooldown != 0)
            blockBreakCooldown--;
        if (unk522 != 0)
            unk522--;
        else
            unk522 = UNK522_TIME;

        if (blockBreakCooldown == 0)
            incrementAnimationSpeed(FX32(0.1875));
        targetVelocity.x = runVelocities[direction];
        if (blockBreakCooldown == 0)
            updateHorizontalVelocity();
        updateGround();
        CollisionMgr::Result walls = collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        if (walls != CollisionMgr::NOTHING) {
            if (walls & CollisionMgr::BRICK_HIT) {
                blockBreakCooldown = BLOCK_BREAK_TIME;
                animationSpeed = 0;
            }
            velocity.x = 0;
            unk522 = UNK522_TIME / 2;
        }
        if (!turningFlag && !isPlayerNear() && isInState(sRun)) {
            switchState(sWalk);
            homePositionX = position.x;
        }
        updateTurnRotation();
        updatePunchSound();
        model.update();
    }
    return true;
}

bool Broozer::alertState()
{
    if (updateStep == 0) {
        updateStep++;
        attackFlag = true;
        velocity.x = 0;
        velocity.y = FX32(2);
        model.init(ANIMATION_PUNCH, FrameCtrl::LOOPING, FX32(1), 0);
        topSensor.flags = CollisionMgr::SENSOR_NO_COLLIDERS;
        sideSensor.flags = (CollisionMgr::SensorFlags)(CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_NO_COLLIDERS);
    } else if (updateStep != -1) {
        u8 lastDirection = direction;
        direction = getHorizontalDirectionToPlayer(position);
        if (lastDirection != direction)
            turningFlag = true;
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        if (ground != CollisionMgr::NOTHING) {
            velocity.y = 0;
            switchState(sRun);
        }
        if (collisionMgr.updateTopSensor(ground) != CollisionMgr::NOTHING)
            velocity.y = FX32(-2);
        collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        updateTurnRotation();
        updatePunchSound();
        model.update();
    }
    return true;
}

bool Broozer::searchState()
{
    if (updateStep == 0) {
        updateStep++;
        attackFlag = false;
        velocity.x = 0;
        velocity.y = 0;
        model.init(ANIMATION_SEARCH, FrameCtrl::LOOPING, FX32(0.5), 0);
        searchAction = SEARCH_TURN_TO_FRONT;
        searchActionTimer = 0;
    } else if (updateStep != -1) {
        updateGround();
        collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        if (searchActionTimer != 0) {
            searchActionTimer--;
        } else if (searchAction == SEARCH_TURN_TO_FRONT) {
            if (Math::stepFx<s16>(rotation.y, 0, 0x400)) {
                searchAction = SEARCH_LOOK_RIGHT;
                lookProgress = 0;
                searchActionTimer = 8;
                searchingFlag = true;
            }
        } else if (searchAction == SEARCH_LOOK_RIGHT) {
            lookProgress += LOOK_STEP;
            if (lookProgress >= 0x8000) {
                lookAngle = 0;
                lookProgress = 0;
                searchActionTimer = 16;
                searchAction = SEARCH_LOOK_LEFT;
            } else if (lookProgress > 0x4000) {
                if (isPlayerNear() && getHorizontalDirectionToPlayer(position) == RIGHT) {
                    searchAction = SEARCH_FOUND;
                    searchActionTimer = 32;
                }
                lookAngle = 0x8000 - lookProgress;
            } else {
                lookAngle = lookProgress;
            }
        } else if (searchAction == SEARCH_LOOK_LEFT) {
            lookProgress += LOOK_STEP;
            if (lookProgress >= 0x8000) {
                lookAngle = 0;
                searchActionTimer = 16;
                searchAction = SEARCH_GIVE_UP;
            } else if (lookProgress > 0x4000) {
                if (isPlayerNear() && getHorizontalDirectionToPlayer(position) != RIGHT) {
                    searchAction = SEARCH_FOUND;
                    searchActionTimer = 32;
                }
                lookAngle = -(0x8000 - lookProgress);
            } else {
                lookAngle = -lookProgress;
            }
        } else if (searchAction == SEARCH_FOUND) {
            turningFlag = true;
            searchingFlag = false;
            lookAngle = 0;
            switchState(sAlert);
        } else {
            searchingFlag = false;
            lookAngle = 0;
            u8 lastDirection = direction;       // it goes on the way it went
            switchState(sTurn);
            direction = lastDirection;
        }
        model.update();
    }
    return true;
}

bool Broozer::turnState()
{
    if (updateStep == 0) {
        attackFlag = false;
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        direction ^= 1;
    } else if (updateStep != -1) {
        updateGround();
        collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0);
        if (rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
            switchState(sWalk);
        model.update();
    }
    return true;
}

bool Broozer::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(1), 0);
        velocity.x = walkVelocities[direction];
        searchTimer = (getRandom() & 63) + 96;
        attackFlag = false;
    } else if (updateStep != -1) {
        updateGround();
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING)
            switchState(sTurn);
        if (isPlayerNear() && Game::getLocalPlayer()->getShellState() != SHELL_IDLE && isInState(sWalk))
            switchState(sAlert);

        bool atEnd = false;
        if (position.x <= homePositionX - HOME_DISTANCE) {
            position.x = homePositionX - HOME_DISTANCE;
            atEnd = true;
        }
        if (position.x >= homePositionX + HOME_DISTANCE) {
            position.x = homePositionX + HOME_DISTANCE;
            atEnd = true;
        }
        if (atEnd && isInState(sWalk))
            switchState(sTurn);

        if (searchTimer != 0) {
            searchTimer--;
        } else if (isInState(sWalk)) {
            searchTimer = (getRandom() & 63) + 32;
            switchState(sSearch);
        }
        model.update();
    }
    return true;
}

bool Broozer::updateTurnRotation()
{
    if (turningFlag && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity)) {
        turningFlag = false;
        return true;
    }
    return false;
}

bool Broozer::incrementAnimationSpeed(fx32 value)
{
    animationSpeed += value;
    if (animationSpeed >= RUN_ANIMATION_SPEED)
        animationSpeed = RUN_ANIMATION_SPEED;
    model.setSpeed(animationSpeed);
    return true;
}

bool Broozer::hasLeftCamera()
{
    FxRect box;
    box.x = FX32(viewOffset.x);
    box.halfWidth = FX32(32);
    box.y = FX32(viewOffset.y);
    box.halfHeight = activeSize.y * FX32(0.5);
    return Stage::isOutsideCamera(position, box, Game::localPlayerID);
}

void Broozer::updatePunchSound()
{
    if (punchSoundTimer != 0)
        punchSoundTimer--;
    fx32 nextFrame = (model.frameController.currentFrame + FX32(1)) & -FX32(1);
    if (nextFrame == FX32(2))
        playPunchSound();
    if (nextFrame == FX32(25) || nextFrame == FX32(26))
        playPunchSound();
}

void Broozer::onMegaWalkShockwave()
{
}

void Broozer::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    setDefeated();
}

void Broozer::onGroundPound()
{
    StageEntity::onGroundPound();
    setDefeated();
}

void Broozer::onSlidingHit()
{
    StageEntity::onSlidingHit();
    setDefeated();
}

void Broozer::onEntityHit()
{
    StageEntity::onEntityHit();
    setDefeated();
}

void Broozer::onMegaKicked()
{
    StageEntity::onMegaKicked();
    setDefeated();
}

void Broozer::onMegaHit()
{
    StageEntity::onMegaHit();
    setDefeated();
}

void Broozer::onStarmanHit()
{
    StageEntity::onStarmanHit();
    setDefeated();
}

void Broozer::onFireballHit()
{
    StageEntity::onFireballHit();
    setDefeated();
}

void Broozer::onStomped()
{
    hitCounter++;
    if (hitCounter >= HITS) {
        targetVelocity.y = FX32(-4);
        defeat(0, 0, GRAVITY, 0);
        activeCollider.unlink();
        setDefeated();
    } else {
        switchState(sStomped);
        fogFlag = true;
        fogTimer = FLASH_TIME;
    }
    Player* player = Game::getPlayer(0);
    player->doJump(player->constants->jumpVelocity + STOMP_VELOCITY, 0, true, true, 0);
    fx32 velocityX = player->position.x < position.x ? FX32(-1) : FX32(1);
    player->velH = velocityX;
    player->velocity.x = velocityX;
}

void Broozer::setDefeated()
{
    model.init(ANIMATION_HIT, FrameCtrl::LOOPING, FX32(0.5), 0);
    rotation.y = 0;
}

void Broozer::damagePlayer(ActiveCollider& self, Player& player)
{
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp != STOMP_MINI)
            setStompCollision(player);
        return;
    }
    if (stopPlayerInShell(self, player) != NOT_IN_SHELL) {
        if (!isInState(sTurn)) {
            switchState(sTurn);
            homePositionX = position.x;
        }
        return;
    }
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    if (isInState(sTurn))
        switchState(sWalk);
    velocity.x = 0;
    direction = isInFrontOfTarget(player);
    rotation.y = directionalRotationY[direction];
}

void Broozer::updateState()
{
    if (updateFunction == NULL)
        switchState(sWalk);
    (this->**updateFunction)();
}

bool Broozer::switchState(const StateFunction& function)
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

bool Broozer::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* Broozer::construct()
{
    return new Broozer;
}
