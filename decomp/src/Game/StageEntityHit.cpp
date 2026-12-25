// ov000
#include "Game/Game.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"


const fx32 StageEntity::megaKickSpeed[2] = { FX32(5), FX32(-5) };
const u8 StageEntity::layerFlag[2] = { 0, 1 };
const s8 StageEntity::unitDirection[2] = { 1, -1 };
const s16 StageEntity::directionalRotationY[2] = { 0x2000, -0x2000 };
const s16 StageEntity::rollingRotationYVelocity[2] = { 0xC00, -0xC00 };
const s16 StageEntity::directionalRotationYVelocity[2] = { 0x400, -0x400 };
const fx16 StageEntity::directionalDefeatedHVelocity[2] = { FX32(1), FX32(-1) };
const fx32 StageEntity::layerPosition[2] = { FX32(128), FX32(-256) };

Stage::BattleStarPoint Stage::battleStarPoints[32];

inline void StageEntity::notifyHit(const Player& player)
{
    collisionDirection = getDirectionOf(getCenterX() - player.getCenterX());
    linkedPlayerID = player.linkedPlayerID;
}

inline void StageEntity::releaseFromPlayers()
{
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
}

inline void StageEntity::updateCooldowns()
{
    if (cooldownC != 0)
        cooldownC--;
    if (cooldownA != 0)
        cooldownA--;
    if (cooldownB != 0)
        cooldownB--;
}

static inline fx32 clampInLiquid(fx32 velocity)
{
    if (velocity < FX32(-1))
        return FX32(-1);
    if (velocity > FX32(1.5))
        return FX32(1.5);
    return velocity;
}

u32 StageEntity::checkLiquidCollision(const Vec3& position, const Vec3& lastPosition, s32 waveLevel, bool playSFX)
{
    fx32 surface = Stage::liquidPosition[Game::localPlayerID];
    fx32 lastSurface = Stage::lastLiquidPosition[Game::localPlayerID];
    bool cameOut = lastPosition.y <= lastSurface && position.y > surface;
    bool wentIn = lastPosition.y >= lastSurface && position.y < surface;
    if (!cameOut && !wentIn)
        return LIQUID_NONE;

    Liquid::addRipple(position.x, waveLevel);
    Vec3 place(position.x, surface, position.z);
    if (Stage::liquidType[Game::localPlayerID] == LIQUID_POISON) {
        place.y += FX32(8);
        Particle::Handler::createPoisonedWaterParticles(place);
        if (playSFX)
            SND::playSFX(SFX_SPLASH, &position);
        return LIQUID_POISON;
    }
    if (Stage::liquidType[Game::localPlayerID] == LIQUID_LAVA) {
        Particle::Handler::createLavaParticles(position);
        return LIQUID_LAVA;
    }
    Particle::Handler::createWaterParticles(place);
    if (playSFX)
        SND::playSFX(SFX_SPLASH, &position);
    return LIQUID_WATER;
}

bool StageEntity::updateLiquidPhysics(const Vec3& position, fx32 defaultAccelY)
{
    if (CollisionMgr::getLiquidCollision(position.x, position.y, NULL, -1) != LIQUID_NONE) {
        accelV = FX32(-0.0625);
        targetVelocity.y = clampInLiquid(targetVelocity.y);
        targetVelV = clampInLiquid(targetVelV);
        velocity.y = clampInLiquid(velocity.y);
        return true;
    }
    accelV = defaultAccelY;
    targetVelocity.y = FX32(-4);
    targetVelV = FX32(-4);
    return false;
}

void StageEntity::updateLiquidCollision(const Vec3& position, fx32 defaultAccelY)
{
    if (checkLavaCollision(position)) {
        onFatalDamage();
        return;
    }
    if (defeatedLeftLiquid)
        return;
    liquidFlag = updateLiquidPhysics(position, defaultAccelY);
    if (permanentDestroy && defeatedInLiquid && !liquidFlag)
        defeatedLeftLiquid = true;
}

u32 StageEntity::updateLiquids(fx32 defaultAccelY)
{
    updateLiquidCollision(position, defaultAccelY);
    if (!(properties & SPLASHES))
        return LIQUID_NONE;
    return checkLiquidCollision(position, lastPosition, liquidWaveLevel, true);
}

void StageEntity::applyMovement()
{
    fx32 speed = MATH_ABS(velocity.x);
    u16 angle = collisionMgr.getGroundAngle(getDirectionOf(velocity.x));
    Vec3 step;
    if (quicksandFlag) {
        step = Vec3(0, 0, 0);
    } else {
        step.x = FX_Mul(speed, FX_Cos(angle));
        step.y = velocity.y + FX_Mul(speed, FX_Sin(angle));
        step.z = velocity.z;
        if (liquidFlag)
            step.x >>= 1;
    }
    VEC_Add(&step, &externalForce, &step);
    VEC_Add(&position, &step, &position);
}

void StageEntity::virt34()
{
    activeCollider.config.attack = ATTACK_ENTITY;
    activeCollider.config.detectGroups = AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_PLAYER_SPECIAL) | AC_BIT(GROUP_ENTITY)
        | AC_BIT(GROUP_BULLET);
}

void StageEntity::defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY)
{
    defeat(velocityX, velocityY, accelY, 0);
    updateStateID = UPDATE_DEFEATED_MEGA;
    SND::playSFX(SFX_MEGA_HIT, &position);
}

void StageEntity::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    releaseFromPlayers();
    if (backLayer) {
        rotation.y = 0;
        position.z = FX32(-384);
    } else {
        rotation.y = directionalRotationY[direction] << 1;
        position.z = FX32(384);
    }
    defeatedArg = arg;
    quicksandFlag = false;
    permanentDestroy = true;
    accelV = accelY;
    defeatedInLiquid = liquidFlag;
    velocity.x = velocityX;
    velocity.y = velocityY;
    velocity.z = 0;
    targetVelocity.y = FX32(-4);
    collisionMgr.collisionResult = (CollisionMgr::Result)0;
    updateStateID = UPDATE_DEFEATED;
}

void StageEntity::onMegaGroundPoundShockwave()
{
}

void StageEntity::onMegaWalkShockwave()
{
    velocity.y = FX32(2);
}

void StageEntity::onFenceSlamHit()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    activeCollider.unlink();
    direction = collisionDirection;
    s8 combo = player.cycleFenceScoreCombo();
    scoreHits(combo);
    playHitSFX((u8)combo);
    targetVelocity.y = FX32(-4);
    defeat(directionalDefeatedHVelocity[direction] >> 1, FX32(6), FX32(-0.375), 0);
}

void StageEntity::onBlueShellHit()
{
    Game::getPlayer(linkedPlayerID);        // for nothing, like in others below
    activeCollider.unlink();
    direction = collisionDirection;
    scoreHit();
    SND::playSFX(SFX_HIT, &position);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

bool StageEntity::setBlueShellCollision(const Player& player)
{
    if (properties & NO_BLUE_SHELL)
        return false;
    notifyHit(player);
    collisionType |= COLLISION_BLUE_SHELL;
    return true;
}

void StageEntity::onFatalDamage()
{
    Vec3 place = position;
    activeCollider.unlink();
    permanentDestroy = true;
    releaseFromPlayers();
    VEC_Add(&place, &centerOffset, &place);
    Particle::Handler::createSmokePuff(place);
    SND::playSFX(SFX_HIT, &place);
    destroy(true);
}

void StageEntity::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 center = Vec3::add(position, centerOffset);
    permanentDestroy = true;
    activeCollider.unlink();
    releaseFromPlayers();
    scoreHits(player.cycleStandardScoreCombo());
    Vec3 place((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1, FX32(512));
    Particle::Handler::createParticle(0xBA, place);
    Particle::Handler::createParticle(0xBB, place);
    Particle::Handler::createParticle(0xBC, place);
    SND::playSFX(SFX_HIT, &center);
    destroy(true);
}

void StageEntity::onStomped()
{
}

void StageEntity::setStompCollision(const Player& player)
{
    notifyHit(player);
    collisionType |= COLLISION_STOMP;
}

void StageEntity::onSpinDrillHit()
{
    Game::getPlayer(linkedPlayerID);
    scoreHit();
    activeCollider.unlink();
    direction = collisionDirection;
    SND::playSFX(SFX_HIT, &position);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

bool StageEntity::setSpinDrillCollision(const Player& player)
{
    if (!(properties & SPIN_DRILL))
        return false;
    notifyHit(player);
    collisionType |= COLLISION_SPIN_DRILL;
    return true;
}

void StageEntity::onMegaKicked()
{
    Game::getPlayer(linkedPlayerID);
    scoreHit();
    activeCollider.unlink();
    direction = collisionDirection;
    Particle::Handler::createParticle(0x86, Vec3(collisionSelfPos.x, collisionSelfPos.y, FX32(512)));
    defeatMega(megaKickSpeed[direction], FX32(4), 0);
}

bool StageEntity::setMegaKickCollision(const Player& player)
{
    if (properties & NO_MEGA_KICK)
        return false;
    notifyHit(player);
    return true;
}

void StageEntity::onMegaHit()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    scoreHit();
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    activeCollider.unlink();
    direction = collisionDirection;
    fx32 speed = player.velocity.x - velocity.x + (unitDirection[direction] << 12);
    if (speed > FX32(6))
        speed = FX32(6);
    else if (speed < FX32(-6))
        speed = FX32(-6);
    Particle::Handler::createParticle(0x86, Vec3(collisionSelfPos.x, collisionSelfPos.y, FX32(512)));
    defeatMega(speed, FX32(3), FX32(-0.1875));
}

bool StageEntity::setMegaCollision(const Player& player)
{
    if (properties & NO_MEGA)
        return false;
    notifyHit(player);
    collisionType |= COLLISION_MEGA;
    return true;
}

void StageEntity::onSlidingHit()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    s8 combo = player.cycleSlidingScoreCombo();
    scoreHits(combo);
    direction = collisionDirection;
    activeCollider.unlink();
    playHitSFX(combo);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

void StageEntity::onStarmanHit()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    s8 combo = player.cycleStarmanScoreCombo();
    scoreHits(combo);
    direction = collisionDirection;
    activeCollider.unlink();
    playHitSFX(combo);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

void StageEntity::spawnCoin()
{
    Vec3 place = Vec3::add(position, centerOffset);
    place.x &= Game::wrapX;
    Actor* coin = Actor::spawnActor(0x42, 5, &place, NULL, NULL, NULL);
    if (coin != NULL)
        coin->position.x -= FX32(8);
}

bool StageEntity::setFenceSlamCollision(const Player& player)
{
    if (!(properties & FENCE_SLAM))
        return false;
    notifyHit(player);
    collisionType |= COLLISION_FENCE_SLAM;
    return true;
}

bool StageEntity::setSlidingCollision(const Player& player)
{
    if (properties & NO_SLIDING)
        return false;
    notifyHit(player);
    collisionType |= COLLISION_SLIDING;
    return true;
}

bool StageEntity::setStarmanCollision(const Player& player)
{
    if (properties & NO_STARMAN)
        return false;
    notifyHit(player);
    collisionType |= COLLISION_STARMAN;
    return true;
}

void StageEntity::onFireballHit()
{
    direction = collisionDirection;
    activeCollider.unlink();
    spawnCoin();
    scoreHit();
    SND::playSFX(SFX_HIT, &position);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

void StageEntity::onEntityHit()
{
    direction = collisionDirection;
    activeCollider.unlink();
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), FX32(-0.1875));
}

void StageEntity::onBlockHit()
{
    activeCollider.unlink();
    targetVelocity.y = FX32(-4);
    SND::playSFX(SFX_HIT, &position);
    direction = blockHitDirection;
    knockOff(FX32(3), FX32(-0.1875));
}

void StageEntity::updateAnimation()
{
}

void Stage::clearBattleStarPoints()
{
    resetBattleStarPoints();
}

void Stage::resetBattleStarPoints()
{
    for (u16 i = 0; i < 32; i++) {
        battleStarPoints[i].x = 0;
        battleStarPoints[i].y = 0;
        battleStarPoints[i].number = 0;
    }
}

bool StageEntity::preRender()
{
    if (!Actor::preRender())
        return false;
    return !skipRender();
}

void StageEntity::postUpdate(BaseReturnState state)
{
    if (!(Stage::actorFreezeFlag & (ACTOR_CATEGORY(ACTOR_PLAYER) | ACTOR_CATEGORY_ENTITIES)))
        sidesPushed = 0;
    StageActor::postUpdate(state);
}

bool StageEntity::preUpdate()
{
    if (!StageActor::preUpdate())
        return false;
    if ((freezeFlag || Stage::freezeFlag) && !forceUpdate)
        return false;

    u32 type = collisionType;
    bool grounded = (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) != 0;
    u32 trigger = Stage::globalCollisionTrigger;
    u32 groundPound0 = type & (COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0);
    if (!grounded)
        groundPound0 &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    u32 groundPound1 = type & (COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1);    // in the air as well
    u32 stageBeaten = type & COLLISION_STAGE_BEATEN;

    if ((trigger & groundPound0 && Stage::megaGroundPoundViews[0] & 1 << viewID)
        || (trigger & groundPound1 && Stage::megaGroundPoundViews[1] & 1 << viewID)) {
        onMegaGroundPound();
    } else if (trigger & COLLISION_STAGE_BEATEN && !permanentDestroy) {
        if (trigger & stageBeaten) {
            collisionType &= ~COLLISION_STAGE_BEATEN;
            onStageBeaten(*Game::getPlayer(Stage::stageClearerID));
        } else {
            updateCooldowns();
            if (stompGraceTimer != 0)
                stompGraceTimer--;
            if (playerCollisionCooldown[0] != 0)
                playerCollisionCooldown[0]--;
            if (playerCollisionCooldown[1] != 0)
                playerCollisionCooldown[1]--;
            freezeFlag = true;
        }
    } else if (type & COLLISION_ENTITY) {
        collisionType &= ~COLLISION_ENTITY;
        onEntityHit();
    } else if (type & COLLISION_FIREBALL) {
        collisionType &= ~COLLISION_FIREBALL;
        onFireballHit();
    } else if (type & COLLISION_BLOCK) {
        collisionType &= ~COLLISION_BLOCK;
        onBlockHit();
    } else if (type & COLLISION_STARMAN) {
        collisionType &= ~COLLISION_STARMAN;
        onStarmanHit();
    } else if (type & COLLISION_SLIDING) {
        collisionType &= ~COLLISION_SLIDING;
        onSlidingHit();
    } else if (type & COLLISION_MEGA) {
        collisionType &= ~COLLISION_MEGA;
        onMegaHit();
    } else if (type & COLLISION_STOMP) {
        collisionType &= ~COLLISION_STOMP;
        onStomped();
    } else if (type & COLLISION_GROUND_POUND) {
        collisionType &= ~COLLISION_GROUND_POUND;
        onGroundPound();
    } else if (type & COLLISION_BLUE_SHELL) {
        collisionType &= ~COLLISION_BLUE_SHELL;
        onBlueShellHit();
    } else if (type & COLLISION_SPIN_DRILL) {
        collisionType &= ~COLLISION_SPIN_DRILL;
        onSpinDrillHit();
    } else if (type & COLLISION_FENCE_SLAM) {
        collisionType &= ~COLLISION_FENCE_SLAM;
        onFenceSlamHit();
    } else {
        if (grounded && Stage::megaInteractionViews & 1 << viewID) {
            if (Stage::megaInteractionFlags & Stage::MEGA_WALK)
                onMegaWalkShockwave();
            else if (Stage::megaInteractionFlags & Stage::MEGA_POUND)
                onMegaGroundPoundShockwave();
        }
        updateCooldowns();
        if (playerCollisionCooldown[0] != 0)
            playerCollisionCooldown[0]--;
        if (playerCollisionCooldown[1] != 0)
            playerCollisionCooldown[1]--;
    }
    return !destroyFlag;
}

StageEntity::StageEntity()
{
    actorType = ACTOR_STAGE_ENTITY;
    actorCategory = ACTOR_CATEGORY(actorType);
    actorCategory |= ACTOR_CATEGORY_ENTITIES;
    unk2D0 = 0;
    unk3E7 = -1;
    collisionType = COLLISION_UNK1 | COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1 | COLLISION_STAGE_BEATEN;
    accelV = FX32(-0.1875);
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    objectSpawnFlags = NULL;
    wiggleFactor = FX32(1);
    activeSize.x = 0;
    activeSize.y = 0;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 0;
    renderSize.y = 0;
    externalForce.x = 0;
    externalForce.y = 0;
    externalForce.z = 0;
    inactiveDestroyFlag = 0;
    playerCollisionCooldown[0] = 0;
    playerCollisionCooldown[1] = 0;
    manualTimerA = 0;
    relativeDefeatSpin = false;
    quicksandFlag = false;
    permanentDestroy = false;
    slipperyFlag = false;
    collisionData = 0;
    stompTriggerHeight = 0;
    unk2C4 = 0;
    stompSFX = SFX_STOMP;
    viewID = StageView::getAt(position);
    unk3ED = 0;
    freezeFlag = false;
    linkedPlayerID = -1;
    kickedFaster = false;
    defeatedLeftLiquid = false;
    scoreType = SCORE_REGULAR;
    liquidWaveLevel = 1;
    kickedInWall = false;
}
