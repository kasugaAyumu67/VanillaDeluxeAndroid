// ov066
#include "Actors/Lakitu.hpp"
#include "Actors/Spiny.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x55E,
    FILE_MODEL = 0x55F,
    FILE_CLOUD_ANIMATION = 0x560,
    FILE_CLOUD_MODEL = 0x561,
    FILE_BLINK = 0x562
};

enum { SFX_LAKITU_APPEARS = 0x7D };

enum {
    EFFECT_CLOUD_BURST = 0xCA,
    EFFECT_CLOUD_MOUNT = 0xCB
};

enum {
    ANIMATION_FLY,
    ANIMATION_THROW,
    ANIMATION_FALL
};

enum { NODE_HAND = 4 };

enum {
    THROW_FRAME = 59,
    THROW_COOLDOWN = 140,                   // when there are enough Spinies
    SPINY_MAX = 4,
    SPAWNER_COOLDOWN = 255,
    TURN_TO_FRONT_COOLDOWN = 96,
    TOUCH_COOLDOWN = 32,                    // for a player in a tornado
    SPAWN_TURNS = 3
};

#define STOMP_JUMP_VELOCITY FX32(0.28125)

#define ACCELERATION 0x60
#define SPAWN_ACCELERATION 0x120            // less with each turn
#define PLAYER_FAR_DISTANCE FX32(24)        // from the middle of the screen
#define MOUNT_HEIGHT FX32(2)                // a player can be that much higher than the cloud

#define CLOUD_TIME 0x1E000                  // about 22 seconds
#define CLOUD_TIME_STEP 0x5C
#define CLOUD_BLINK_TIME 0x2280
#define CLOUD_GROW_SPEED FX32(0.015625)
#define SPAWN_GROW_SPEED FX32(0.0078125)

#define DEFEATED_VELOCITY FX32(1)
#define DEFEATED_GRAVITY FX32(0.1875)
#define DEFEATED_FALL_SPEED FX32(-4)

// While a player rides the cloud.
#define RIDE_KEY_ACCELERATION FX32(0.0625)
#define RIDE_ACCELERATION FX32(0.03125)
#define RIDE_SPEED FX32(1)
#define RIDE_UP_SPEED FX32(0.8125)
#define RIDE_DOWN_SPEED FX32(-1.1875)
#define RIDE_SINK_SPEED FX32(-0.1875)
#define RIDE_SCREEN_TOP FX32(16)
#define RIDE_ROTATION 0x2000
#define RIDE_ROTATION_STEP 0x200

const s16 Lakitu::rotationsY[2] = { 0x4000, -0x4000 };
const fx32 Lakitu::velocitiesX[2] = { FX32(2), FX32(-2) };
const CollisionMgr::PointSensor Lakitu::bottomSensor(CollisionMgr::SENSOR_ONLY_LOOK, 0, 0);
const AcConfig Lakitu::defaultAcConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_SLIDING), 0,
    damagePlayerCallback
};
const AcConfig Lakitu::cloudAcConfig = {
    { 0, 0, FX32(12), FX32(12) }, GROUP_CHASER, ATTACK_NONE, AC_PLAYERS, 0, 0, damagePlayerCallback
};
const FxRect Lakitu::cloudBox = { 0, 0, FX32(16), FX32(16) };
const FxRect Lakitu::lakituBox = { 0, FX32(8), FX32(16), FX32(16) };

const ActorProfile Lakitu::profile = { construct, 0x27, 0x35, loadResources };

inline void Lakitu::initializeCloud()
{
    currentAcConfig = cloudAcConfig;
    activeCollider.init(this, currentAcConfig, LAYER_FRONT);
    activeCollider.link();
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    switchState(&Lakitu::idleState);
}

inline void Lakitu::burst()
{
    detachLakitu();
    permanentDestroy = true;
    hiddenParts |= PART_CLOUD;
    lostParts |= PART_CLOUD;
    Particle::Handler::createParticle(EFFECT_CLOUD_BURST, position);
}

inline void Lakitu::updateColliderSize()
{
    FxRect& rect = activeCollider.config.rect;
    rect.x = FX_Mul(defaultAcConfig.rect.x, scale.x);
    rect.y = FX_Mul(defaultAcConfig.rect.y, scale.y);
    rect.halfWidth = FX_Mul(defaultAcConfig.rect.halfWidth, scale.x);
    rect.halfHeight = FX_Mul(defaultAcConfig.rect.halfHeight, scale.y);
}

inline void Lakitu::setSize(fx32 size)
{
    scale.x = size;
    scale.y = size;
    scale.z = size;
    updateColliderSize();
}

inline bool Lakitu::isPartOutOfRange(const Vec3& place, const FxRect& box) const
{
    return Stage::isOutsidePlayerRange(place, box, viewID) || isOutOfView(place, box, viewID);
}

inline void Lakitu::moveWithCamera(s8 playerID)
{
    updateHorizontalVelocity();
    applyVelocity();
    position.x += Stage::cameraSpeed[playerID].x;
}

inline void Lakitu::turnToPlayer(s32 distanceX, s32 distanceY)
{
    Math::lerp(rotation.y, Math::atan2(distanceX, -distanceY), 16, 0x200);
}

inline void Lakitu::updateModels()
{
    cloudModel.update();
    lakituModel.update();
    blinkAnimation.update();
}

inline void Lakitu::renderPart(ModelAnm& model, const Vec3& place, bool skipped)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    model.matrix = Game::modelMatrix;
    model.setSkipped(skipped);
    model.draw(&wiggleScale);
}

Lakitu::~Lakitu()
{
}

bool Lakitu::updateVisibility()
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    u8 partsAway = 0;
    FxRect box = cloudBox;
    if (isPartOutOfRange(position, box))
        partsAway++;
    box = lakituBox;
    Vec3 place(lostParts & PART_LAKITU ? lakituPosition : position);
    if (isPartOutOfRange(place, box)) {
        if (lostParts & PART_LAKITU)
            hiddenParts |= PART_LAKITU;
        partsAway++;
    }
    return partsAway == 2;
}

// It only notes it for onRender(): he still has to hold his egg.
bool Lakitu::skipRender()
{
    skippedParts = 0;
    if (!(hiddenParts & PART_CLOUD)) {
        FxRect box = cloudBox;
        if (Stage::isOutsideCamera(position, box, Game::localPlayerID))
            skippedParts |= PART_CLOUD;
    }
    if (!(hiddenParts & PART_LAKITU)) {
        FxRect box = lakituBox;
        Vec3 place(lostParts & PART_LAKITU ? lakituPosition : position);
        if (Stage::isOutsideCamera(place, box, Game::localPlayerID))
            skippedParts |= PART_LAKITU;
    }
    return false;
}

void Lakitu::onBlueShellHit()
{
    Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(4, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    detachLakitu();
    initializeCloud();
}

void Lakitu::onStarmanHit()
{
    s8 combo = Game::getPlayer(linkedPlayerID)->cycleStarmanScoreCombo();
    getScorePointsEnhanced(combo, 0, FX32(24), linkedPlayerID);
    SND::playSFX((u32)combo < 8 ? SFX_HIT + combo : SFX_HIT_LAST, &position);
    detachLakitu();
    initializeCloud();
}

void Lakitu::onFireballHit()
{
    spawnCoin();
    getScorePointsRegular(4, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    detachLakitu();
    initializeCloud();
}

void Lakitu::onEntityHit()
{
    detachLakitu();
    initializeCloud();
}

void Lakitu::onStomped()
{
    burst();
}

void Lakitu::onBlockHit()
{
    SND::playSFX(SFX_HIT, &position);
    direction = blockHitDirection;
    burst();
}

s32 Lakitu::onDestroy()
{
    if (settings & SETTING_SPAWNED) {
        StageEntity* spawner = (StageEntity*)ProcessManager::getObjectByID(spawnerGUID);
        if (spawner != NULL)
            spawner->cooldownA = SPAWNER_COOLDOWN;
    }
    if (spinyGUID != 0) {
        StageEntity* spiny = (StageEntity*)ProcessManager::getObjectByID(spinyGUID);
        if (spiny != NULL)
            spiny->destroy(false);
    }
    if (mountedPlayerID != -1) {
        Player& player = *Game::getPlayer(mountedPlayerID);
        mountedPlayerID = -1;
        player.physicsFlag &= ~Player::PHYSICS_IGNORE_HORIZONTAL_KEYS;
        player.riddenCloudGUID = 0;
        Stage::cameraOffsetSpecial[player.linkedPlayerID] = false;
    }
    return true;
}

void Lakitu::onCleanupResources()
{
}

Player* Lakitu::getTargetPlayerDistance(Target target, s32* distanceX, s32* distanceY)
{
    if (target != TARGET_PLAYER_0 && target != TARGET_PLAYER_1)
        return getClosestPlayer(distanceX, distanceY);
    Player* player = Game::getPlayer(target);
    if (distanceX != NULL) {
        *distanceX = player->getCenterX() - getCenterX();
        *distanceX >>= 12;
    }
    if (distanceY != NULL) {
        *distanceY = player->getCenterY() - getCenterY();
        *distanceY >>= 12;
    }
    return player;
}

s32 Lakitu::onRender()
{
    applyFireballWiggle();
    if (!(hiddenParts & PART_CLOUD))
        renderPart(cloudModel, position, skippedParts & PART_CLOUD);
    if (!(hiddenParts & PART_LAKITU)) {
        Vec3 place(lostParts & PART_LAKITU ? lakituPosition : position);
        renderPart(lakituModel, place, (skippedParts & PART_LAKITU) != 0);
        lakituModel.getNodePosition(NODE_HAND, handPosition);
    }
    return true;
}

void Lakitu::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.constrainedMovement == Player::CONSTRAINED_TORNADO) {
        playerCollisionCooldown[player.linkedPlayerID] = TOUCH_COOLDOWN;
        return;
    }
    if (player.isMega()) {
        if (scale.x < FX32(1))
            return;
        linkedPlayerID = player.linkedPlayerID;
        collisionDirection = isBehindTarget(player);
        StageEntity::onMegaHit();
        return;
    }
    if (isInState(&Lakitu::idleState)) {
        // A player that falls onto the cloud rides it.
        playerCollisionCooldown[player.linkedPlayerID] = 0;
        if (position.y + MOUNT_HEIGHT < player.position.y || player.velocity.y >= 0
                || player.collisionFlag & Player::TOUCHES_GROUND || !player.isNotClimbing()
                || player.riddenCloudGUID != 0)
            return;
        player.riddenCloudGUID = guid;
        player.physicsFlag |= Player::PHYSICS_IGNORE_HORIZONTAL_KEYS;
        mountedPlayerID = player.linkedPlayerID;
        switchState(&Lakitu::riddenState);
        return;
    }
    if (isInState(&Lakitu::spawnState)) {
        if (player.collisionFlag & Player::TOUCHES_GROUND || scale.x <= FX32(0.5))
            return;
        if (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false) == STOMP_NORMAL && !(lostParts & PART_LAKITU)) {
            linkedPlayerID = player.linkedPlayerID;
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    if (isInState(&Lakitu::riddenState))
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_NORMAL && !(lostParts & PART_LAKITU)) {
            linkedPlayerID = player.linkedPlayerID;
            collisionType |= COLLISION_STOMP;
        }
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

bool Lakitu::updateMain()
{
    updateState();
    if (lostParts & PART_LAKITU) {
        lakituVelocity = Math::atLeast(lakituVelocity - DEFEATED_GRAVITY, DEFEATED_FALL_SPEED);
        lakituPosition.y += lakituVelocity;
        lakituModel.update();
        if (lostParts & PART_CLOUD)
            position = lakituPosition;
    }
    if (updateVisibility())
        destroy(permanentDestroy);
    return true;
}

s32 Lakitu::onCreate()
{
    if (!prepareResourcesSafe(0xC0, Memory::gameHeapPtr))
        return 0;
    target = (settings & SETTING_TARGET) >> SETTING_TARGET_SHIFT;
    s32 distanceX;
    Player* player = getTargetPlayerDistance((Target)target, &distanceX, NULL);
    position.z = FX32(128);
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    scoreType = SCORE_ENHANCED;
    destroyCooldown = CLOUD_TIME;
    cloudBlinkingTimer = 0;
    currentAcConfig = defaultAcConfig;
    activeCollider.init(this, currentAcConfig, LAYER_FRONT);
    activeCollider.link();
    if (settings & SETTING_APPEARS) {
        s8 playerID = player->linkedPlayerID;
#ifdef NSMB_PC
        position.x = Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1);
#else
        position.x = Stage::cameraX[playerID] + FX_Mul(FX32(128), Stage::cameraZoom[playerID]);
#endif
        direction = RIGHT;
        scale.x = 1;
        scale.y = 1;
        scale.z = 1;
        rotation.y = 0;
        switchState(&Lakitu::spawnState);
    } else {
        direction = getDirectionOf(distanceX);
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        rotation.y = rotationsY[direction];
        switchState(&Lakitu::mainState);
    }
    return true;
}

bool Lakitu::riddenState()
{
    Player& player = *Game::getPlayer(mountedPlayerID);
    player.physicsFlag |= Player::PHYSICS_LAKITU_CLOUD;
    if (updateStep == 0) {
        Particle::Handler::createParticle(EFFECT_CLOUD_MOUNT, position);
        Stage::cameraOffsetSpecial[player.linkedPlayerID] = true;
        position = player.position;
        rotation = player.rotation;
        player.velH = 0;
        direction = player.direction;
        velocity.y = FX32(-1.5);
        properties |= NO_MEGA;
        updateStep++;
        return true;
    }
    if (updateStep == -1) {
        mountedPlayerID = -1;
        player.physicsFlag &= ~Player::PHYSICS_IGNORE_HORIZONTAL_KEYS;
        player.riddenCloudGUID = 0;
        Stage::cameraOffsetSpecial[player.linkedPlayerID] = false;
        position.z = FX32(128);
        properties &= ~NO_MEGA;
        return true;
    }
    if (updateDestroyCooldown()) {
        mountedPlayerID = -1;
        player.physicsFlag &= ~Player::PHYSICS_IGNORE_HORIZONTAL_KEYS;
        player.riddenCloudGUID = 0;
        destroy(permanentDestroy);
        return true;
    }
    if (player.riddenCloudGUID != guid) {               // it jumped off
        switchState(&Lakitu::idleState);
        return true;
    }
    if (scale.x < FX32(1))
        setSize(Math::atMost(scale.x + CLOUD_GROW_SPEED, FX32(1)));

    // The cloud goes where the player can.
    if (player.collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        if (player.isMega()) {
            switchState(&Lakitu::idleState);
            return true;
        }
        if (velocity.y < 0) {
            velocity.y = 0;
            if (player.collisionMgr.getBottomModifierType() == TILE_QUICKSAND)
                position.y = -(-player.position.y & ~(FX32(16) - 1));
            else
                position.y = player.position.y;
        }
    }
    if (player.collisionFlag & (Player::TOUCHES_WALL_LEFT | Player::TOUCHES_WALL_RIGHT)) {
        velocity.x = 0;
        position.x = player.position.x;
    }
    if (player.collisionFlag & Player::TOUCHES_CEILING) {
        velocity.y = 0;
        position.y = player.position.y;
    }

    accelV = -RIDE_ACCELERATION;
    targetVelV = RIDE_SINK_SPEED;
    accelH = RIDE_ACCELERATION;
    targetVelocity.x = 0;
    if (player.keysHeld != 0) {
        if (player.isMega()) {
            accelV = -RIDE_KEY_ACCELERATION;
            targetVelV = RIDE_DOWN_SPEED;
        } else if (player.getUpKeyHeld()) {
            accelV = -RIDE_KEY_ACCELERATION;
            targetVelV = RIDE_UP_SPEED;
        } else if (player.getDownKeyHeld()) {
            accelV = -RIDE_KEY_ACCELERATION;
            targetVelV = RIDE_DOWN_SPEED;
        }
        if (player.getLeftKeyHeld()) {
            direction = LEFT;
            accelH = RIDE_KEY_ACCELERATION;
            targetVelocity.x = -RIDE_SPEED;
        } else if (player.getRightKeyHeld()) {
            direction = RIGHT;
            accelH = RIDE_KEY_ACCELERATION;
            targetVelocity.x = RIDE_SPEED;
        }
    }
    if (direction == LEFT)
        rotation.y = MATH_MAX(rotation.y - RIDE_ROTATION_STEP, -RIDE_ROTATION);
    else
        rotation.y = MATH_MIN(rotation.y + RIDE_ROTATION_STEP, RIDE_ROTATION);
    updateHorizontalVelocity();
    updateVerticalVelocityClamped();
    applyVelocity();

    fx32 left = Stage::cameraX[mountedPlayerID];
    fx32 right = left + Stage::cameraWidth[mountedPlayerID];
    if (position.x < left) {
        position.x = left;
        if (velocity.x < 0)
            velocity.x = 0;
    } else if (position.x > right) {
        position.x = right;
        if (velocity.x > 0)
            velocity.x = 0;
    }
    if (Stage::flagpoleX != 0 && position.x > Stage::flagpoleX) {
        position.x = Stage::flagpoleX;
        if (velocity.x > 0)
            velocity.x = 0;
    }
    if (-Stage::cameraY[mountedPlayerID] < position.y + RIDE_SCREEN_TOP) {
        position.y = -RIDE_SCREEN_TOP - Stage::scrollLimitTop[mountedPlayerID];
        if (velocity.y > 0)
            velocity.y = 0;
    }

    player.position = position;
    player.rotation = rotation;
    player.direction = direction;
    cloudModel.update();
    return true;
}

bool Lakitu::idleState()
{
    if (updateStep == 0) {
        updateStep++;
        properties |= NO_STARMAN | NO_GROUND_POUND | NO_MEGA;
        mountedPlayerID = -1;
        commonCooldown = TURN_TO_FRONT_COOLDOWN;
    } else if (updateStep == -1) {
        properties &= ~NO_MEGA;
    } else {
        // Its time only goes on once a player has ridden it for long.
        if (destroyCooldown < CLOUD_BLINK_TIME && updateDestroyCooldown()) {
            destroy(permanentDestroy);
            return true;
        }
        if (scale.x < FX32(1))
            setSize(Math::atMost(scale.x + CLOUD_GROW_SPEED, FX32(1)));
        applyVelocity();
        if (commonCooldown != 0)
            commonCooldown--;
        else
            Math::stepFx<s16>(rotation.y, 0, 0xC0);
        cloudModel.update();
    }
    return true;
}

bool Lakitu::updateDestroyCooldown()
{
    destroyCooldown -= CLOUD_TIME_STEP;
    if (destroyCooldown < CLOUD_BLINK_TIME) {
        visible = (cloudBlinkingTimer & 2) != 0;
        cloudBlinkingTimer++;
        if (destroyCooldown <= 0)
            return true;
    }
    return false;
}

void Lakitu::detachLakitu()
{
    lakituModel.init(ANIMATION_FALL, FrameCtrl::ONCE, FX32(0.5), 0);
    lostParts |= PART_LAKITU;
    lakituPosition = position;
    lakituRotation = rotation;
    lakituVelocity = DEFEATED_VELOCITY;
    activeCollider.unlink();
}

bool Lakitu::throwState()
{
    if (lostParts & PART_LAKITU)
        return true;
    if (updateStep == 0) {
        u32 spinySettings = Spiny::FORM_EGG;
        if (settings & SETTING_EGGS_STAY)
            spinySettings |= Spiny::SETTING_STAYS_EGG;
        Spiny* spiny = Spiny::spawn(position, spinySettings);
        if (spiny != NULL) {
            spiny->lakituGUID = guid;
            spiny->held = true;
            spinyGUID = spiny->guid;
        }
        lakituModel.init(ANIMATION_THROW, FrameCtrl::ONCE, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        s32 distanceX;
        s32 distanceY;
        s8 playerID = getTargetPlayerDistance((Target)target, &distanceX, &distanceY)->linkedPlayerID;
        moveWithCamera(playerID);
        collisionMgr.updateBottomSensor(false);
        if (velocity.x == targetVelocity.x)
            updateTargetVelocity(playerID);
        turnToPlayer(distanceX, distanceY);
        if (settings & SETTING_SPAWNED && inactiveDestroyFlag) {
            switchState(&Lakitu::inactiveState);
            return true;
        }
        if (lakituModel.getFrame() == THROW_FRAME && spinyGUID != 0) {
            Spiny* spiny = (Spiny*)ProcessManager::getObjectByID(spinyGUID);
            if (spiny != NULL) {
                spiny->held = false;
                throwSpiny(spiny);
            }
            spinyGUID = 0;
        }
        if (lakituModel.finished()) {
            switchState(&Lakitu::mainState);
            return true;
        }
        updateModels();
    }
    return true;
}

// At a player who runs, half as fast as they do and a little more.
void Lakitu::throwSpiny(StageEntity* spiny)
{
    s32 distanceX;
    fx32 velocityX = getTargetPlayerDistance((Target)target, &distanceX, NULL)->velocity.x >> 1;
    fx32 throwVelocity = MATH_ABS(distanceX) < 32 ? FX32(0.125) : FX32(0.5);
    if (getDirectionOf(distanceX) != RIGHT)
        velocityX = Math::atLeast(velocityX - throwVelocity, FX32(-2));
    else
        velocityX = Math::atMost(velocityX + throwVelocity, FX32(2));
    spiny->direction = getDirectionOf(velocityX);
    spiny->velocity.x = velocityX;
    spiny->velocity.y = FX32(3);
    spiny->velocity.z = 0;
}

bool Lakitu::mainState()
{
    if (lostParts & PART_LAKITU)
        return true;
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getTargetPlayerDistance((Target)target, &distanceX, &distanceY)->linkedPlayerID;
    if (updateStep == 0) {
        collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
        lakituModel.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateTargetVelocity(playerID);
        accelH = ACCELERATION;
        updateStep++;
    } else if (updateStep != -1) {
        moveWithCamera(playerID);
        collisionMgr.updateBottomSensor(false);
        if (velocity.x == targetVelocity.x)
            updateTargetVelocity(playerID);
        turnToPlayer(distanceX, distanceY);
        if (settings & SETTING_SPAWNED && inactiveDestroyFlag) {
            switchState(&Lakitu::inactiveState);
            return true;
        }
        if (commonCooldown != 0) {
            commonCooldown--;
        } else {
            if ((s32)getActorCount(Spiny::SPINY) < SPINY_MAX) {
                switchState(&Lakitu::throwState);
                return true;
            }
            commonCooldown = THROW_COOLDOWN;
        }
        updateModels();
    }
    return true;
}

// Always towards the middle of the screen, and beyond it: to the side where the player isn't when they are near an edge.
void Lakitu::updateTargetVelocity(s8 playerID)
{
    fx32 playerX = Game::getPlayer(playerID)->position.x;
    fx32 middle = Stage::getCameraCenterX(playerID);
    fx32 turn = middle;
    if (playerX <= middle - PLAYER_FAR_DISTANCE)
        turn = middle + PLAYER_FAR_DISTANCE;
    else if (playerX >= middle + PLAYER_FAR_DISTANCE)
        turn = middle - PLAYER_FAR_DISTANCE;
    targetVelocity.x = velocitiesX[position.x > turn ? LEFT : RIGHT];
}

bool Lakitu::spawnState()
{
    s32 distanceX;
    s32 distanceY;
    s8 playerID = getTargetPlayerDistance((Target)target, &distanceX, &distanceY)->linkedPlayerID;
    fx32 middle = Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1);
    if (updateStep == 0) {
        lakituModel.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(0.5), 0);
        spawnTurns = 0;
        targetVelocity.x = velocitiesX[position.x > middle ? LEFT : RIGHT];
        velocity.x = -targetVelocity.x;
        accelH = SPAWN_ACCELERATION;
        updateColliderSize();
        activeCollider.config.detectGroups &= ~defaultAcConfig.detectGroups;
        SND::playSFX(SFX_LAKITU_APPEARS, &position);
        updateStep++;
    } else if (updateStep != -1) {
        moveWithCamera(playerID);
        if (velocity.x == targetVelocity.x) {
            if (spawnTurns < SPAWN_TURNS)
                spawnTurns++;
            targetVelocity.x = velocitiesX[position.x > middle ? LEFT : RIGHT];
            accelH = Math::atLeast(accelH - ACCELERATION, ACCELERATION);
        }
        turnToPlayer(distanceX, distanceY);
        fx32 size = scale.x + SPAWN_GROW_SPEED;
        if (size > FX32(1)) {
            size = FX32(1);
            if (spawnTurns == SPAWN_TURNS) {
                setSize(size);
                switchState(&Lakitu::mainState);
                return true;
            }
        } else if (size > FX32(0.5)) {
            activeCollider.config.detectGroups |= defaultAcConfig.detectGroups;
        }
        setSize(size);
        updateModels();
    }
    return true;
}

bool Lakitu::inactiveState()
{
    if (lostParts & PART_LAKITU)
        return true;
    if (updateStep == 0) {
        lakituModel.init(ANIMATION_FLY, FrameCtrl::LOOPING, FX32(0.5), 0);
        accelH = ACCELERATION;
        targetVelocity.x = FX32(2);
        updateStep++;
    } else if (updateStep != -1) {
        s32 distanceX;
        s32 distanceY;
        moveWithCamera(getTargetPlayerDistance((Target)target, &distanceX, &distanceY)->linkedPlayerID);
        collisionMgr.updateBottomSensor(false);
        turnToPlayer(distanceX, distanceY);
        updateModels();
    }
    return true;
}

void Lakitu::updateState()
{
    (this->*updateFunction)();
}

bool Lakitu::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    prevUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool Lakitu::onPrepareResources()
{
    void* cloudFile = FS::Cache::getFile(FILE_CLOUD_MODEL);
    if (!cloudModel.create(cloudFile, FS::Cache::getFile(FILE_CLOUD_ANIMATION), 0, 0, 0))
        return false;
    cloudModel.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!lakituModel.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return blinkAnimation.createCtrl(&lakituModel.renderObj, FS::Cache::getFile(FILE_BLINK), 0, lakituModel.texture);
}

bool Lakitu::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_CLOUD_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_CLOUD_ANIMATION, false);
    FS::Cache::loadFile(FILE_BLINK, false);
    Spiny::loadResources();
    return true;
}

Object* Lakitu::construct()
{
    return new Lakitu;
}
