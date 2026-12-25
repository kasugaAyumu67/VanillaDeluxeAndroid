// ov014
#include "Actors/BossKey.hpp"
#include "Actors/MegaGoomba.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/StageZoom.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x582,
    FILE_MODEL = 0x583,
    FILE_FACE = 0x584
};

enum {
    SFX_GROUND_POUNDED = 0x60,
    SFX_SQUASHED_BY_MEGA = 0x64,
    SFX_SPINS = 0x134,
    SFX_MEGA_GROUND_POUND = 0x14E,
    SFX_BOSS_DAMAGE = 0x1AE
};

enum {
    PARTICLE_HIT = 8,                       // in the boss's file: the first of three
    PARTICLE_BUMP = 0x56,
    PARTICLE_BUMP_2 = 0x57,
    PARTICLE_GROUND_POUND = 0xE2
};

enum { LAST_HIT_POINTS = 6 };               // for getScorePointsRegular()

#define PARTICLE_Z FX32(512)
#define POINTS_Y FX32(72)
#define WIGGLE_STEP 0x80

const s16 MegaGoomba::slowTurnSpeeds[2] = { 0x200, -0x200 };
const s16 MegaGoomba::turnSpeeds[2] = { 0x400, -0x400 };
const fx32 MegaGoomba::walkVelocities[2] = { FX32(0.75), FX32(-0.75) };
const fx32 MegaGoomba::walkVelocitiesFast[2] = { FX32(1.25), FX32(-1.25) };
const fx32 MegaGoomba::walkVelocitiesMiddle[2] = { FX32(1), FX32(-1) };
const fx32 MegaGoomba::bumpOffsetsX[2] = { FX32(-16), FX32(16) };
const fx32 MegaGoomba::hitOffsetsX[2] = { FX32(44), FX32(-44) };
const fx32 MegaGoomba::knockVelocities[2] = { FX32(4), FX32(-4) };
const fx32 MegaGoomba::bumpVelocities[2] = { FX32(2), FX32(-2) };
const s32 MegaGoomba::hitPoints[STAGE_COUNT] = { 4, 5, 6 };
const CollisionMgr::LineSensorV MegaGoomba::sideSensor(CollisionMgr::SENSOR_LINE, FX32(127), FX32(16), FX32(48));
const CollisionMgr::LineSensorH MegaGoomba::bottomSensor(CollisionMgr::SENSOR_LINE, FX32(-44), FX32(44), FX32(4));
const AcConfig MegaGoomba::acConfig = {
    { 0, FX32(80), FX32(48), FX32(36) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS & ~AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};
const AcConfig MegaGoomba::headAcConfig = {
    { 0, FX32(24), FX32(32), FX32(22) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS & ~AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const ActorProfile MegaGoomba::profile = { MegaGoomba::construct, 0xEF, 0x1E, MegaGoomba::loadResources };

s32 MegaGoomba::onDestroy()
{
    headCollider.unlink();
    topPlatform.unlink();
    leftPlatform.unlink();
    rightPlatform.unlink();
    return 1;
}

void MegaGoomba::postRender3D()
{
    model.getNodePosition(NODE_LEFT_LEG, leftLegPosition);
    model.getNodePosition(NODE_RIGHT_LEG, rightLegPosition);
    model.getNodePosition(NODE_HEAD, headPosition);
    model.getNodePosition(NODE_HEAD_END, headEndPosition);
}

bool MegaGoomba::updateMain()
{
    updateHeadCollision();
    countDown(unk778);
    countDown(hitCooldown);
    countDown(bumpCooldown);
    countDown(flickerDelay);
    if (flickerTimer != 0) {
        flickerTimer--;
        if (flickerTimer == 1)
            fogFlag = false;
        updateFlicker();
    }
    updateState(NULL);
    updateActiveCollider();
    if (playerLooksAtIt) {
        Game::setPlayerLookAtPosition(Vec3(headPosition));
        Game::setPlayerLookingAtTarget(true);
    }
    if (collidersLinked) {
        topPlatform.follow();
        rightPlatform.follow();
        leftPlatform.follow();
    }
    if (zooms) {
        Stage::addZoomPoint(position.x);
        flags &= ~FLAG_4;
    }
    headCollider.clearCollision();
    playerVelocityY = Game::getPlayer(Game::localPlayerID)->velocity.y;
    return true;
}

s32 MegaGoomba::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    growPositionX = position.x;
    position.x += FX32(72);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.shape = ActiveCollider::TRAPEZOID_V;
    activeCollider.trapV.topLeft = FX32(-12);
    activeCollider.trapV.topRight = FX32(12);
    activeCollider.trapV.bottomLeft = FX32(-48);
    activeCollider.trapV.bottomRight = FX32(48);
    activeCollider.sharedData = 0;
    playerIsMega = 0xFF;                    // neither: updateActiveCollider() sets the box
    updateActiveCollider();
    headCollider.init(this, headAcConfig, LAYER_FRONT);
    headCollider.sharedData = 1;
    stompTriggerHeight = 2;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    growOffsetY = 0;
    damageStage = 0;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(64);
    renderOffset.x = 0;
    renderOffset.y = growOffsetY;
    walkTimer = (u8)(getRandom() > 16) + 256;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    damageTaken = 0;
    squashTimer = 0;
    stepTimer = 0;
    flags = 0;
    unk796 = 0;
    unk778 = 0;
    playerInView = false;
    blinkTimer = 128;
    blinking = false;
    squashedByMega = false;
    collidersLinked = false;
    playerIsFree = false;
    zooms = false;
    burnEmitterIDs[0] = 0;
    burnEmitterIDs[1] = 0;
    forceRender = true;
    playerLooksAtIt = false;
    renderOffset.y = FX32(6);
    activeSize.x = 256;
    activeSize.y = 256;
    renderSize.x = 256;
    renderSize.y = 256;
    collisionType = COLLISION_UNK1;
    switchState(&MegaGoomba::waitActivationState, NULL);
    return 1;
}

bool MegaGoomba::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return faceAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_FACE), 0, model.texture);
}

void MegaGoomba::onBlueShellHit()
{
    startFlicker();
    damageTaken += DAMAGE_GROUND_POUND;
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    u16 stage = damageStage;
    if (!damage(true))
        getScorePointsRegular(hitPoints[stage], 0, POINTS_Y, linkedPlayerID);
    else
        SND::playSFX(SFX_HIT, &position);
    MegaGoomba::onMegaHit();
}

void MegaGoomba::onGroundPound()
{
}

void MegaGoomba::onSlidingHit()
{
}

void MegaGoomba::onEntityHit()
{
}

void MegaGoomba::onMegaKicked()
{
}

void MegaGoomba::onMegaHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    if (hitCooldown != 0)
        return;
    u8 side = getHorizontalDirectionToPlayer(position);
    Vec3 place(position.x + hitOffsetsX[side], position.y + FX32(80), PARTICLE_Z);
    Particle::Handler::createParticleBoss(PARTICLE_HIT, place);
    Particle::Handler::createParticleBoss(PARTICLE_HIT + 1, place);
    Particle::Handler::createParticleBoss(PARTICLE_HIT + 2, place);
    Vec2 bump(bumpVelocities[side], FX32(2));
    if (bumpCooldown == 0) {
        player->tryBump(bump);
        bumpCooldown = 16;
    }
    if (!isInState(&MegaGoomba::knockedBackState)) {
        hitCooldown = 32;
        velocity.x = knockVelocities[side ^ 1];
        targetVelocity.x = 0;
        nextFunction = updateFunction;
        switchState(&MegaGoomba::knockedBackState, NULL);
    }
}

void MegaGoomba::onStarmanHit()
{
    unlinkColliders();
    switchState(&MegaGoomba::spinState, NULL);
    SND::playSFX(SFX_SPINS, &position);
}

void MegaGoomba::onFireballHit()
{
    if (flickerTimer != 0)
        return;
    flickerTimer = 5;
    flickerDark = true;
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    damageTaken += DAMAGE_FIREBALL;
    if (damage(true))
        SND::playSFX(SFX_HIT, &position);
}

void MegaGoomba::onStomped()
{
}

void MegaGoomba::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.getShellState() != SHELL_IDLE) {
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return;
    }
    u8 side = getHorizontalDirectionToPlayer(position);
    Vec2 bump(bumpVelocities[side], FX32(2));
    if (bumpCooldown == 0) {
        player.tryBump(bump);
        bumpCooldown = 16;
        Vec3 place(player.position);
        place.x += bumpOffsetsX[side];
        place.y += FX32(8);
        place.z = PARTICLE_Z;
        Particle::Handler::createParticle(PARTICLE_BUMP, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
    }
}

void MegaGoomba::startFlicker()
{
    flickerDark = false;
    flickerDelay = 0;
    flickerTimer = 64;
}

void MegaGoomba::updateFlicker()
{
    if (flickerDelay != 0 || flickerTimer <= 1)
        return;
    flickerDark = (flickerDark + 1) & 1;
    fogFlag = !flickerDark;
    flickerDelay = 8;
}

// For a mega player it is lower and only a line: they are to jump on it.
void MegaGoomba::updateActiveCollider()
{
    u16 wasMega = playerIsMega;
    playerIsMega = Game::getPlayer(Game::localPlayerID)->currentPowerup == POWERUP_MEGA;
    if (wasMega != playerIsMega) {
        if (playerIsMega) {
            hitbox.x = 0;
            hitbox.y = FX32(56);
            hitbox.halfWidth = 0;
            hitbox.halfHeight = FX32(16);
        } else {
            hitbox.x = 0;
            hitbox.y = FX32(80);
            hitbox.halfWidth = 0;
            hitbox.halfHeight = FX32(36);
        }
    }
    activeCollider.config.rect = hitbox;
}

void MegaGoomba::unlinkColliders()
{
    collidersLinked = false;
    activeCollider.unlink();
    headCollider.unlink();
    topPlatform.unlink();
    leftPlatform.unlink();
    rightPlatform.unlink();
}

void MegaGoomba::linkColliders()
{
    collidersLinked = true;
    activeCollider.link();
    headCollider.link();
    topPlatform.link();
    leftPlatform.link();
    rightPlatform.link();
}

// Who stands on a platform: the last player there is, and whether a fireball is.
static inline void findRiders(const Platform& platform, Player*& player, bool& fireball)
{
    for (const PlatformMgr* rider = platform.managers; rider != NULL; rider = rider->next) {
        if (rider->owner->actorType == ACTOR_PLAYER)
            player = (Player*)rider->owner;
        else if (rider->owner->actorType == ACTOR_NORMAL)
            fireball = true;
    }
}

void MegaGoomba::updateHeadCollision()
{
    if (!collidersLinked)
        return;
    Player* player = NULL;
    bool fireball = false;
    findRiders(topPlatform, player, fireball);
    findRiders(rightPlatform, player, fireball);
    findRiders(leftPlatform, player, fireball);
    if (player == NULL) {
        if (fireball) {
            wiggleTimer = 24;
            wiggleFactor = FX32(1);
            MegaGoomba::onFireballHit();
        }
        return;
    }

    linkedPlayerID = player->linkedPlayerID;
    if (player->currentPowerup == POWERUP_MEGA) {
        if (playerVelocityY < 0) {
            squashedByMega = true;
            playerIsFree = false;
            startFlicker();
            switchState(&MegaGoomba::lastSquashState, NULL);
            attackerID = player->linkedPlayerID;
            Game::addMegaDestructionScore(attackerID, 10);
            SND::playSFX(SFX_SQUASHED_BY_MEGA, &position);
            SND::playSFX(SFX_MEGA_GROUND_POUND, &position);
            getScorePointsRegular(LAST_HIT_POINTS, 0, POINTS_Y, linkedPlayerID);
            unlinkColliders();
        } else {
            fx32 velocityX = player->position.x < position.x ? FX32(-4) : FX32(4);
            player->velocity.x = velocityX;
            player->velH = velocityX;
            player->doJump(FX32(6), 0, true, true, 0);
        }
    } else if (player->currentPowerup == POWERUP_MINI) {
        if (isInState(&MegaGoomba::throwOffState) || isInState(&MegaGoomba::squashState))
            return;
        if (player->actionFlag & PlayerBase::ACTION_GROUND_POUNDING) {
            Particle::Handler::createParticle(
                PARTICLE_GROUND_POUND, Vec3(player->position.x, player->position.y, player->position.z + FX32(64)));
            flickerTimer = 5;
            flickerDark = true;
            damageTaken += DAMAGE_MINI_GROUND_POUND;
            SND::playSFX(SFX_STOMP, &position);
            damage(true);
        }
        giveHeadKnockback(player, true);
    } else if (player->actionFlag & PlayerBase::ACTION_GROUND_POUNDING) {
        if (isInState(&MegaGoomba::throwOffState) || isInState(&MegaGoomba::squashState))
            return;
        startFlicker();
        playerY = player->position.y;
        attackerID = player->linkedPlayerID;
        nextFunction = &MegaGoomba::turnState;
        player->tryEnterBossTransition(true);
        SND::playSFX(SFX_GROUND_POUNDED, &position);
        damageTaken += DAMAGE_GROUND_POUND;
        u16 stage = damageStage;
        if (!damage(false))
            getScorePointsRegular(hitPoints[stage], 0, POINTS_Y, linkedPlayerID);
    } else if (isInState(&MegaGoomba::throwOffState)) {
        if (player->velocity.y < 0)
            player->doJump(FX32(4), 0, true, true, 0);
        if (!(player->subActionFlag & PlayerBase::SUB_ACTION_NO_GROUND_POUND))
            player->doJump(FX32(4), 0, true, true, 0);
    } else {
        giveHeadKnockback(player, false);
    }
}

bool MegaGoomba::damage(bool playerFree)
{
    bool defeated = false;
    if (!playerFree) {
        if (damageTaken >= DAMAGE_MAX) {
            squashedByMega = false;
            unlinkColliders();
            playerIsFree = false;
            switchState(&MegaGoomba::lastSquashState, NULL);
            getScorePointsRegular(LAST_HIT_POINTS, 0, POINTS_Y, linkedPlayerID);
            defeated = true;
        } else {
            switchState(&MegaGoomba::squashState, NULL);
        }
    } else if (damageTaken >= DAMAGE_MAX) {
        squashedByMega = false;
        unlinkColliders();
        playerIsFree = true;
        switchState(&MegaGoomba::lastHitState, NULL);
        getScorePointsRegular(LAST_HIT_POINTS, 0, POINTS_Y, linkedPlayerID);
        defeated = true;
    }
    if (damageTaken < DAMAGE_STAGE)
        damageStage = 0;
    else if (damageTaken < 2 * DAMAGE_STAGE)
        damageStage = 1;
    else
        damageStage = 2;
    return defeated;
}

void MegaGoomba::giveHeadKnockback(Player* player, bool small)
{
    if (squashTimer < 18 && !isInState(&MegaGoomba::knockedBackState)) {
        squashTimer = 32;
        squashCount = 0;
    }
    player->velH = 0;
    player->velocity.x = 0;
    player->doJump(small ? FX32(4) : FX32(6), 0, true, true, 0);
}

void MegaGoomba::initRightPlatform()
{
    rightPlatform.init(this, headEndPosition.x + FX32(48) - position.x, headEndPosition.y - FX32(20) - position.y,
                       headEndPosition.x + FX32(16) - position.x, headEndPosition.y + FX32(40) - position.y);
    rightPlatform.flags = Platform::ONLY_PLAYERS;
    rightPlatform.link();
    collidersLinked = true;
}

void MegaGoomba::initLeftPlatform()
{
    leftPlatform.init(this, headEndPosition.x - FX32(48) - position.x, headEndPosition.y - FX32(20) - position.y,
                      headEndPosition.x - FX32(16) - position.x, headEndPosition.y + FX32(40) - position.y);
    leftPlatform.flags = Platform::ONLY_PLAYERS;
    leftPlatform.link();
    collidersLinked = true;
}

void MegaGoomba::initTopPlatform()
{
    fx32 y = headEndPosition.y + FX32(40) - position.y;
    topPlatform.init(this, headEndPosition.x - FX32(16) - position.x, y, headEndPosition.x + FX32(16) - position.x, y);
    topPlatform.flags = Platform::ONLY_PLAYERS;
    topPlatform.link();
    collidersLinked = true;
}

void MegaGoomba::updateFireballWiggle()
{
    if ((activeCollider.collidedGroups & AC_BIT(GROUP_FIREBALL)) != 0
        || (headCollider.collidedGroups & AC_BIT(GROUP_FIREBALL)) != 0) {
        wiggleTimer = 24;
        wiggleFactor = FX32(1);
    }
    if (wiggleTimer == 0)
        return;
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += WIGGLE_STEP;
    else
        wiggleFactor -= WIGGLE_STEP;
}

bool MegaGoomba::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&MegaGoomba::walkState, NULL);
    return (this->*updateFunction)(arg);
}

bool MegaGoomba::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool MegaGoomba::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_FACE, false);
    BossKey::loadResources();
    return true;
}

Object* MegaGoomba::construct()
{
    return new MegaGoomba;
}
