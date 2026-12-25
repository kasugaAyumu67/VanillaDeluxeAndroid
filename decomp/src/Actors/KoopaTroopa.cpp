// ov010
#include "Actors/KoopaTroopa.hpp"
#include "Actors/Item.hpp"
#include "Game/Game.hpp"
#include "Game/StageHUD.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    SFX_KOOPA_STOMP = 0x6F,
    INVENTORY_SHELL = 3,
    DROPPED_BLUE_SHELL = 6                                      // of StageEntity::droppedItems
};

#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define FLY_JUMP_VELOCITY FX32(3.5625)
#define FALL_SPEED FX32(-4)
#define FLY_SPEED FX32(1)
#define FLY_ACCELERATION FX32(0.015625)

const u8 KoopaTroopa::paletteOffsets[4] = { 0, 1, 2, 2 };
const fx16 KoopaTroopa::flyVelocities[2] = { FLY_SPEED, -FLY_SPEED };
const s16 KoopaTroopa::shellExitRotationsX[2] = { 0xA00, -0xA00 };
const fx16 KoopaTroopa::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx16 KoopaTroopa::bowserJrThrowVelocitiesY[3] = { FX32(1), FX32(1), FX32(1) };
const fx32 KoopaTroopa::jumpFlyVelocitiesX[2] = { FX32(0.6875), FX32(-0.6875) };
const CollisionMgr::PointSensor KoopaTroopa::defaultTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(12));
const CollisionMgr::PointSensor KoopaTroopa::defaultBottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const fx16 KoopaTroopa::bowserJrThrowVelocitiesX[3][2] = {
    { FX32(1.875), FX32(-1.875) }, { FX32(1.875), FX32(-1.875) }, { FX32(2.625), FX32(-2.625) }
};
const CollisionMgr::LineSensorV KoopaTroopa::defaultSideSensor(CollisionMgr::SENSOR_LINE, FX32(6), FX32(9), FX32(6));
const AcConfig KoopaTroopa::defaultAcConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_CHASER) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile KoopaTroopa::profile = { construct, 0x5E, 0xA3, loadResources };
const ActorProfile KoopaParatroopa::profile = { construct, 0x5F, 0xA4, loadResources };

inline void KoopaTroopa::enableTileInteraction()
{
    topSensor.flags |= CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES
        | CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS;
    bottomSensor.flags |= CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES;
    sideSensor.flags |= CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES
        | CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS;
}

inline void KoopaTroopa::disableTileInteraction()
{
    topSensor.flags &= ~(CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES
        | CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS);
    bottomSensor.flags &= ~(CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES);
    sideSensor.flags &= ~(CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES
        | CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS);
}

inline void KoopaTroopa::layShell()
{
    properties |= PROPERTY_1;
    rotation.x = upsideDown ? -0x8000 : 0;
}

inline bool KoopaTroopa::fliesToAndFro() const
{
    return stateID == STATE_HORIZONTAL_FLY || stateID == STATE_VERTICAL_FLY;
}

inline bool KoopaTroopa::hasWings() const
{
    return isInState(&KoopaTroopa::horizontalFlyState) || isInState(&KoopaTroopa::verticalFlyState)
        || isInState(&KoopaTroopa::jumpFlyState);
}

inline void KoopaTroopa::setFlyingBox()
{
    activeCollider.config.rect.y = FX32(5);
    activeCollider.config.rect.halfWidth = FX32(6);
}

inline void KoopaTroopa::setWalkingBox()
{
    activeCollider.config.rect.y = FX32(8);
    activeCollider.config.rect.halfWidth = FX32(8);
}

inline void KoopaTroopa::updateSensors()
{
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
}

inline void KoopaTroopa::updateWalkMovement()
{
    updateVerticalVelocity();
    applyMovement();
    updateSensors();
}

inline void KoopaTroopa::stand()
{
    velocity.x = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
}

inline void KoopaTroopa::updateOnGround()
{
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        onGround = true;
        velocity.y = 0;
    } else {
        onGround = false;
    }
}

inline void KoopaTroopa::bounceInAir()
{
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        velocity.y = FLY_JUMP_VELOCITY;
    if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
        velocity.y = 0;
}

inline void KoopaTroopa::stompedBy(Player& player)
{
    velocity.y = 0;
    if (hasWings()) {
        switchState(&KoopaTroopa::walkState);
    } else if (isBlue()) {
        linkedPlayerID = player.linkedPlayerID;
        collisionType |= COLLISION_STOMP;
    } else {
        switchState(&KoopaTroopa::inShellState);
    }
}

KoopaTroopa::~KoopaTroopa()
{
}

void KoopaTroopa::onStomped()
{
    Vec3 place(position.x, position.y + FX32(16), 0);
    dropItem(place, DROPPED_BLUE_SHELL, linkedPlayerID,
             Item::SPAWN_THROWN << Item::SETTING_BEHAVIOR_SHIFT | Item::SETTING_FROM_ENEMY, true, false);
    destroy(true);
}

void KoopaTroopa::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    bool away = isBehindTarget(player);
    if (isBlue()) {
        activeCollider.unlink();
        getScorePointsRegular(4, 0, FX32(24), linkedPlayerID);
        if (player.currentPowerup == POWERUP_SHELL) {
            StageHUD::giveItem(linkedPlayerID, INVENTORY_SHELL);
        } else {
            player.applyPowerup(POWERUP_SHELL);
            player.powerupDummy();
        }
        destroy(true);
        return;
    }
    Vec3 middle((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1, FX32(512));
    Particle::Handler::createParticle(0xB6, middle);
    Particle::Handler::createParticle(0xB7, middle);
    Particle::Handler::createParticle(0xB8, middle);
    Particle::Handler::createParticle(0xB9, middle);
    switchState(&KoopaTroopa::inShellState);
    kickedFaster = true;
    shellStarted(player);
    targetVelocity.x = groundPoundedSpeed[away];
    velocity.x = targetVelocity.x;
}

void KoopaTroopa::enableACEntityDetection()
{
    activeCollider.config.detectGroups |= AC_BIT(GROUP_ENTITY);
}

void KoopaTroopa::bowserJrThrow(u8 direction, u16 throwType)
{
    linkedPlayerID = 0;
    activeSize.x = 144;
    activeSize.y = 160;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 0;
    renderSize.y = 0;
    if (throwType > 2)
        throwType = 2;
    velocity.x = bowserJrThrowVelocitiesX[throwType][direction];
    velocity.y = bowserJrThrowVelocitiesY[throwType];
    this->direction = direction;
    KoopaTroopa::shellKicked();
    activeCollider.config.detectGroups &= ~AC_BIT(GROUP_ENTITY);
    properties = IS_SHELL;
    updateStateID = UPDATE_ROLLING;
}

void KoopaTroopa::updateDespawn()
{
    if (!shellDespawns || despawnTimer == 0)
        return;
    despawnTimer--;
    if (despawnTimer >= DESPAWN_BLINK_TIME)
        return;
    if (despawnTimer == 0) {
        Base::destroy();
        return;
    }
    if (blinkTimer != 0) {
        blinkTimer--;
        return;
    }
    blinkTimer = 4;
    blinks ^= 1;
    visible = blinks == 0;
}

void KoopaTroopa::startDespawnTimer()
{
    if (!shellDespawns)
        return;
    despawnTimer = DESPAWN_TIME;
    blinkTimer = 4;
    blinks = 0;
}

void KoopaTroopa::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
    spriteAnimation.init(animations, ANIMATION_SHELL, OAM::Anim::LOOP, FX32(1), 3);
    stateID = STATE_IN_SHELL;
}

void KoopaTroopa::updateAnimation()
{
    if (updateStateID == UPDATE_DROPPED || updateStateID == UPDATE_ROLLING)
        spriteAnimation.update();
}

s32 KoopaTroopa::onDestroy()
{
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
    return true;
}

void KoopaTroopa::onCleanupResources()
{
}

void KoopaTroopa::onBlockHit()
{
    SND::playSFX(SFX_HIT, &position);
    if (updateStateID != UPDATE_MAIN) {
        if (updateStateID == UPDATE_ROLLING)
            shellStopped();
        else if (updateStateID == UPDATE_DROPPED)
            thrownStop();
        else if (updateStateID == UPDATE_CARRIED)
            released();
        updateStateID = UPDATE_MAIN;
    }
    upsideDown = true;
    direction = blockHitDirection;
    velocity.x = directionalDefeatedHVelocity[direction] >> 1;
    velocity.y = FX32(3.5);
    velocity.z = 0;
    updateStep = 0;
    switchState(&KoopaTroopa::inShellState);
}

#ifdef NSMB_PC
// With the program's model instead of the picture, if it has one.
bool KoopaTroopa::drawModel(const Vec3& place, s16 angle, u8 facing)
{
    u32 table = spriteAnimation.frameTableID;
    bool flies = table == ANIMATION_FLY || table == ANIMATION_FLY_TURN;
    u32 model = stateID == STATE_IN_SHELL || table == ANIMATION_SHELL ? PC_MODEL_SHELL : flies ? PC_MODEL_PARATROOPA : PC_MODEL_KOOPA;
    if (!PC_hasModel(model))
        return false;
    s32 length = 0;
    s32 at = 0;
    for (u32 i = 0; i < spriteAnimation.frameCount; i++) {
        if (i == spriteAnimation.curFrameID)
            at = (length + spriteAnimation.frames[i].duration) * FX32(1) - spriteAnimation.curFrameDur;
        length += spriteAnimation.frames[i].duration;
    }
    fx32 time = PC_clamp(at / length, 0, FX32(1));

    PCPicture picture;
    picture.place = place;
    picture.place.z = layerPosition[backLayer];
    picture.angle = angle;
    picture.pivotY = model == PC_MODEL_SHELL ? FX32(8) : FX32(14);
    picture.scale = wiggleScale;
    picture.tilt = 0;
    s16 turn = directionalRotationY[facing];
    u32 motion = flies ? PC_MOTION_FLY : PC_MOTION_WALK;
    switch (table) {
    case ANIMATION_SHELL:
        turn += facing == RIGHT ? time * 16 : -time * 16;                   // once around
        time = 0;
        break;
    case ANIMATION_TURN:
    case ANIMATION_FLY_TURN:
        turn = PC_turnBetween(-turn, turn, time, FX32(1));
        if (table == ANIMATION_TURN)
            time = 0;
        break;
    case ANIMATION_EXIT_SHELL:
        motion = PC_MOTION_EXIT_SHELL;
        break;
    case ANIMATION_DANCE:
        motion = PC_MOTION_DANCE;
        break;
    }
    picture.turn = turn;
    PC_modelVariant = settings & SETTING_TYPE;
    PC_drawInstead(picture, model, motion, time);
    return true;
}
#endif

s32 KoopaTroopa::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    if (stateID == STATE_JUMP_FLY)
        place.y -= FX32(6);
    wrapPosition(place, &angle, true);
    applyFireballWiggle();

    s16 pivot[2] = { 0, -14 };
    u8 facing;
    if (manualTimerA != 0)
        facing = hurtFacing;
    else if (isInState(&KoopaTroopa::horizontalFlyState))
        facing = flyFacing;
    else
        facing = direction;
#ifdef NSMB_PC
    if (drawModel(place, angle.x, facing))
        return true;
#endif
    Vec2 scale(wiggleScale.x, wiggleScale.y);
    if (stateID == STATE_IN_SHELL)
        pivot[1] = -8;
    u8 palette = paletteOffsets[settings & SETTING_TYPE];
    OAM::Flags flags = (OAM::Flags)(u8)(getSpriteFlags(0) | facing);
    spriteAnimation.drawSprite(place.x, place.y, flags, palette, 3, &scale, angle.x, pivot, OAM::SETTINGS_NONE);
    if (Game::wrapType == Game::WRAP_STATIC) {
        bool atEdge = false;
        if (place.x < FX32(16)) {
            place.x += FX32(256);
            atEdge = true;
        } else if (place.x > FX32(240)) {
            place.x -= FX32(256);
            atEdge = true;
        }
        if (atEdge)
            spriteAnimation.drawSprite(place.x, place.y, flags, palette, 3, &scale, angle.x, pivot, OAM::NO_WRAP);
    }
    return true;
}

bool KoopaTroopa::onDamageDealt(const Player& player)
{
    u8 toPlayer = isInFrontOfTarget(player);
    if (direction == toPlayer || stateID == STATE_IN_SHELL)
        return false;
    manualTimerA = 2;
    hurtFacing = toPlayer;
    if (fliesToAndFro())
        return false;
    if (isInState(&KoopaTroopa::turnState)) {
        switchState(&KoopaTroopa::walkState);
        return true;
    }
    if (isInState(&KoopaTroopa::flyTurnState)) {
        switchState(&KoopaTroopa::jumpFlyState);
        return true;
    }
    direction = toPlayer;
    velocity.x = -velocity.x;
    return true;
}

bool KoopaTroopa::checkDamaged(Player& player)
{
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return false;
    onDamageDealt(player);
    return true;
}

void KoopaTroopa::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    if (player.getShellState() == SHELL_IDLE) {
        if (isInState(&KoopaTroopa::inShellState)) {
            collisionDirection = side;
            linkedPlayerID = player.linkedPlayerID;
            collisionType |= COLLISION_BLUE_SHELL;
            return;
        }
        if (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false) == STOMP_NORMAL) {
            stompedBy(player);
            return;
        }
        // The shell is solid: the player stops, and it turns around.
        if ((side == RIGHT && player.velH > 0) || (side != RIGHT && player.velH < 0))
            player.velH = 0;
        if (direction == side)
            return;
        if (isInState(&KoopaTroopa::walkState))
            switchState(&KoopaTroopa::turnState);
        else if (isInState(&KoopaTroopa::jumpFlyState))
            switchState(&KoopaTroopa::flyTurnState);
        return;
    }
    if (isInState(&KoopaTroopa::inShellState)) {
        if (!tryGrab(player))
            shellStarted(player);
        return;
    }
    switch (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false)) {
    case STOMP_NONE:
        checkDamaged(player);
        break;
    case STOMP_NORMAL:
        stompedBy(player);
        break;
    default:
        break;
    }
}

void KoopaTroopa::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    bool ahead = (direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0);
    if (isInState(&KoopaTroopa::walkState)) {
        if (ahead)
            switchState(&KoopaTroopa::turnState);
    } else if (isInState(&KoopaTroopa::jumpFlyState)) {
        if (ahead)
            switchState(&KoopaTroopa::flyTurnState);
    }
}

bool KoopaTroopa::updateMain()
{
    updateRotationAndState();
    if (checkCrushed()) {
        getScorePointsRegular(1, 0, FX32(24), 0);
        onFatalDamage();
        return true;
    }
    if (stateID == STATE_JUMP_FLY) {
        updateLiquids(FX32(-0.140625));
    } else if (fliesToAndFro()) {
        if (checkLavaCollision(position)) {
            onFatalDamage();
            return true;
        }
    } else {
        updateLiquids(FX32(-0.1875));
    }
    destroyInactive(0);
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 KoopaTroopa::onCreate()
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    topSensor = defaultTopSensor;
    bottomSensor = defaultBottomSensor;
    sideSensor = defaultSideSensor;
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.lastPosition.x = position.x;
    acConfig = defaultAcConfig;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    activeSize.x = 80;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 16;
    renderSize.y = 32;
    shellDespawns = settings >> SETTING_DESPAWNS_SHIFT & 1;
    relativeDefeatSpin = true;
    carryWeight = CARRY_LIGHT;
    releaseMode = RELEASE_DROP;
    onGround = false;
    scoreCombo = 0;
    stompSFX = SFX_KOOPA_STOMP;

    if (id == KOOPA_TROOPA) {
        direction = getHorizontalDirectionToPlayer(position);
        if (settings & SETTING_IN_SHELL) {
            velocity.y = 0;
            switchState(&KoopaTroopa::inShellState);
        } else {
            stateID = STATE_WALK;
            switchState(&KoopaTroopa::walkState);
        }
    } else if (id == KOOPA_PARATROOPA) {
        stompTriggerHeight = 1;
        activeCollider.config.rect.halfWidth = FX32(6);
        u8 flyMode = settings >> SETTING_FLY_MODE_SHIFT & 3;
        u8 start = settings >> SETTING_START_DIRECTION_SHIFT & 3;
        if (flyMode == FLY_VERTICAL) {
            direction = getHorizontalDirectionToPlayer(position);
            verticalDirection = start != 0 ? start - 1 : getVerticalDirectionToPlayer(position);
            switchState(&KoopaTroopa::verticalFlyState);
        } else {
            direction = start != 0 ? start - 1 : getHorizontalDirectionToPlayer(position);
            if (flyMode == FLY_HORIZONTAL) {
                switchState(&KoopaTroopa::horizontalFlyState);
            } else {
                stateID = STATE_JUMP_FLY;
                switchState(&KoopaTroopa::jumpFlyState);
            }
        }
    }
    return true;
}

bool KoopaTroopa::loadResources()
{
    OAM::loadFilesToVRAM(17);
    return true;
}

void KoopaTroopa::thrownStop()
{
    StageEntity::thrownStop();
    disableTileInteraction();
    collisionMgr.playerID = -1;
}

void KoopaTroopa::thrown()
{
    StageEntity::thrown();
    enableTileInteraction();
    collisionMgr.playerID = linkedPlayerID;
    layShell();
}

bool KoopaTroopa::updateCarried()
{
    if (!updateBeginShellExit())
        return StageEntity::updateCarried();
    direction = Game::getPlayer(linkedPlayerID)->direction;
    if (updateCarriedCollision()) {
        activeCollider.unlink();
        SND::playSFX(SFX_HIT, &position);
        getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
        defeat(0, FX32(3), FX32(-0.1875), 0);
        return true;
    }
    released();
    updateStateID = UPDATE_MAIN;
    switchState(&KoopaTroopa::exitShellState);
    return true;
}

void KoopaTroopa::released()
{
    StageEntity::released();
    carriedTimer = 0;
}

void KoopaTroopa::grabbed()
{
    StageEntity::grabbed();
    if (timer > SHELL_SHAKE_TIME)
        carriedTimer = timer;
    stateID = STATE_IN_SHELL;
}

bool KoopaTroopa::danceState()
{
    if (updateStep == 0) {
        spriteAnimation.init(animations, ANIMATION_DANCE, OAM::Anim::ONCE, FX32(1), 0);
        verticalDirection = 0;
        stand();
        updateStep++;
    } else if (updateStep != -1) {
        updateWalkMovement();
        updateOnGround();
        if (spriteAnimation.update())
            switchState(&KoopaTroopa::walkState);
    }
    return true;
}

bool KoopaTroopa::turnState()
{
    if (updateStep == 0) {
        spriteAnimation.init(animations, ANIMATION_TURN, OAM::Anim::ONCE, FX32(1), 0);
        direction ^= 1;
        stand();
        updateStep++;
    } else if (updateStep != -1) {
        updateWalkMovement();
        updateOnGround();
        if (spriteAnimation.update())
            switchState(&KoopaTroopa::walkState);
    }
    return true;
}

void KoopaTroopa::shellStopped()
{
    StageEntity::shellStopped();
    disableTileInteraction();
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.playerID = -1;
    updateStep = 0;
    switchState(&KoopaTroopa::inShellState);
}

void KoopaTroopa::shellKicked()
{
    StageEntity::shellKicked();
    enableTileInteraction();
    collisionMgr.init(this, &shellBottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.playerID = linkedPlayerID;
    spriteAnimation.init(animations, ANIMATION_SHELL, OAM::Anim::LOOP, FX32(2), 3);
    layShell();
}

bool KoopaTroopa::exitShellState()
{
    if (updateStep == 0) {
        direction = getHorizontalDirectionToPlayer(position);
        spriteAnimation.init(animations, ANIMATION_EXIT_SHELL, OAM::Anim::ONCE, FX32(1), 0);
        stateID = STATE_WALK;
        upsideDown = false;
        rotation.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        stand();
        updateStep++;
    } else if (updateStep != -1) {
        updateWalkMovement();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            velocity.y = 0;
        if (spriteAnimation.update()) {
            if (direction == getHorizontalDirectionToPlayer(position))
                switchState(&KoopaTroopa::walkState);
            else
                switchState(&KoopaTroopa::turnState);
        }
    }
    return true;
}

bool KoopaTroopa::inShellState()
{
    if (updateStep == 0) {
        stateID = STATE_IN_SHELL;
        spriteAnimation.init(animations, ANIMATION_SHELL, OAM::Anim::LOOP, FX32(1), 3);
        properties &= ~PROPERTY_1;
        timer = SHELL_TIME;
        accelV = FX32(-0.1875);
        targetVelocity.y = FALL_SPEED;
        scoreCombo = 0;
        startDespawnTimer();
        updateStep++;
    } else if (updateStep == -1) {
        properties |= PROPERTY_1;
    } else {
        updateWalkMovement();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
            updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY)
            velocity.y = 0;
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            direction ^= 1;
            velocity.x = -velocity.x;
            targetVelocity.x = -targetVelocity.x;
        }
        if (updateBeginShellExit()) {
            switchState(&KoopaTroopa::exitShellState);
            return true;
        }
        updateDespawn();
    }
    return true;
}

bool KoopaTroopa::updateBeginShellExit()
{
    if (id == KOOPA_TROOPA && settings & SETTING_IN_SHELL)
        return false;
    if (carriedTimer != 0) {
        carriedTimer--;
        return false;
    }
    timer--;
    if (timer < SHELL_SHAKE_TIME) {
        properties |= PROPERTY_1;
        s16 shake = shellExitRotationsX[(timer & 2) >> 1];
        rotation.x = upsideDown ? shake + 0x8000 : shake;
        if (timer == 0)
            return true;
    }
    return false;
}

bool KoopaTroopa::walkState()
{
    if (updateStep == 0) {
        stateID = STATE_WALK;
        spriteAnimation.init(animations, ANIMATION_WALK, OAM::Anim::LOOP, FX32(1), 0);
        accelV = FX32(-0.1875);
        velocity.x = velocitiesX[direction];
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (SND::bgmVariables[2] > 0) {
            switchState(&KoopaTroopa::danceState);
            return true;
        }
        updateWalkMovement();
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            onGround = true;
            velocity.y = 0;
        } else if (turnsAtLedges()) {
            if (onGround) {                 // it just walked over one
                position = lastPosition;
                collisionMgr.updateGroundCollision();
                switchState(&KoopaTroopa::turnState);
                return true;
            }
            onGround = false;
        }
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&KoopaTroopa::turnState);
            return true;
        }
        if (turnsAtLedges() && collisionMgr.collisionResult & CollisionMgr::GROUND_ANY
                && platformMgr.isNearLedge(FX32(1), direction)) {
            switchState(&KoopaTroopa::turnState);
            return true;
        }
        spriteAnimation.update();
    }
    return true;
}

bool KoopaTroopa::flyTurnState()
{
    if (updateStep == 0) {
        spriteAnimation.init(animations, ANIMATION_FLY_TURN, OAM::Anim::ONCE, FX32(1), 0);
        direction ^= 1;
        velocity.x = -velocity.x;
        setFlyingBox();
        updateStep++;
    } else if (updateStep == -1) {
        setWalkingBox();
    } else {
        applyMovement();
        updateHorizontalVelocity();
        updateVerticalVelocity();
        updateSensors();
        bounceInAir();
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            updateStep = 0;
            return true;
        }
        if (spriteAnimation.update())
            switchState(lastUpdateFunction);
    }
    return true;
}

bool KoopaTroopa::jumpFlyState()
{
    if (updateStep == 0) {
        stateID = STATE_JUMP_FLY;
        spriteAnimation.init(animations, ANIMATION_FLY, OAM::Anim::LOOP, FX32(1), 0);
        accelV = FX32(-0.140625);
        velocity.x = jumpFlyVelocitiesX[direction];
        targetVelocity.y = FALL_SPEED;
        setFlyingBox();
        updateStep++;
    } else if (updateStep == -1) {
        setWalkingBox();
    } else {
        updateWalkMovement();
        bounceInAir();
        if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
            switchState(&KoopaTroopa::flyTurnState);
            return true;
        }
        spriteAnimation.update();
    }
    return true;
}

bool KoopaTroopa::horizontalFlyState()
{
    if (updateStep == 0) {
        stateID = STATE_HORIZONTAL_FLY;
        timer = 0;
        flyFacing = direction;
        if (settings & SETTING_START_MIDDLE) {
            spriteAnimation.init(animations, ANIMATION_FLY_TURN, OAM::Anim::ONCE, FX32(1), 2);
            flyFacing ^= 1;
            directionChangeCooldown = 0;
            velocity.x = 0;
            accelH = FLY_ACCELERATION;
            targetVelocity.x = flyVelocities[direction];
        } else {
            spriteAnimation.init(animations, ANIMATION_FLY, OAM::Anim::LOOP, FX32(1), 0);
            directionChangeCooldown = 24;
            accelH = 0;
            velocity.x = flyVelocities[direction];
            targetVelocity.x = 0;
        }
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        updateHorizontalVelocity();
        if (directionChangeCooldown != 0) {
            directionChangeCooldown--;
            if (directionChangeCooldown == 0) {
                accelH = FLY_ACCELERATION;
                targetVelocity.x = flyVelocities[direction ^ 1];
            }
        } else if (MATH_ABS(velocity.x) == FLY_SPEED) {
            directionChangeCooldown = 48;
            accelH = 0;
            targetVelocity.x = 0;
        }
        direction = getDirectionOf(velocity.x);
        timer++;
        velocity.y = timer & 0x20 ? FX32(0.125) : FX32(-0.125);
        if (spriteAnimation.update()) {
            spriteAnimation.init(animations, ANIMATION_FLY, OAM::Anim::LOOP, FX32(1), 0);
            flyFacing = direction;
        } else if (spriteAnimation.frameTableID == ANIMATION_FLY
                && ((targetVelocity.x > 0 && velocity.x == FX32(-0.125))
                    || (targetVelocity.x < 0 && velocity.x == FX32(0.125)))) {
            spriteAnimation.init(animations, ANIMATION_FLY_TURN, OAM::Anim::ONCE, FX32(1), 0);
            flyFacing = direction ^ 1;
        }
    }
    return true;
}

bool KoopaTroopa::verticalFlyState()
{
    if (updateStep == 0) {
        stateID = STATE_VERTICAL_FLY;
        spriteAnimation.init(animations, ANIMATION_FLY, OAM::Anim::LOOP, FX32(1), 0);
        if (settings & SETTING_START_MIDDLE) {
            directionChangeCooldown = 0;
            velocity.y = 0;
            accelV = -FLY_ACCELERATION;
            targetVelV = flyVelocities[verticalDirection];
        } else {
            directionChangeCooldown = 24;
            accelV = 0;
            velocity.y = flyVelocities[verticalDirection];
            targetVelV = 0;
        }
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        updateVerticalVelocityClamped();
        if (directionChangeCooldown != 0) {
            directionChangeCooldown--;
            if (directionChangeCooldown == 0) {
                accelV = -FLY_ACCELERATION;
                targetVelV = flyVelocities[verticalDirection ^ 1];
            }
        } else if (MATH_ABS(velocity.y) == FLY_SPEED) {
            directionChangeCooldown = 48;
            accelV = 0;
            targetVelV = 0;
        }
        verticalDirection = getDirectionOf(velocity.y);
        spriteAnimation.update();
    }
    return true;
}

void KoopaTroopa::updateRotationAndState()
{
    if (upsideDown) {
        u16 angle = rotation.x;
        if (direction != RIGHT) {
            angle -= 0x800;
            if (angle < 0x8000)
                angle = 0x8000;
        } else {
            angle += 0x800;
            if (angle > 0x8000)
                angle = 0x8000;
        }
        rotation.x = angle;
    }
    (this->*updateFunction)();
}

bool KoopaTroopa::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    lastUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

Object* KoopaParatroopa::construct()
{
    return new KoopaTroopa;
}

Object* KoopaTroopa::construct()
{
    return new KoopaTroopa;
}
