// ov019
#include "Actors/BobOmb.hpp"
#include "Actors/MontyTank.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_BOB_OMB = 0x23 };

enum {
    SFX_BUMP = 0x151,
    SFX_BOSS_DAMAGE = 0x1AE,
    SFX_BOSS_STOMPED = 0x1AF,
    SFX_BOSS_GROUND_POUND = 0x1B2
};

enum {
    PARTICLE_HIT = 0xBA,                    // and the next two
    PARTICLE_GROUND_POUND_BIG = 0xE1,
    PARTICLE_GROUND_POUND = 0xE2,

    BOSS_PARTICLE_BUMP_MEGA = 0x13,         // these are in the boss's file
    BOSS_PARTICLE_BUMP = 0x14,
    BOSS_PARTICLE_BUMP_2 = 0x15,
    BOSS_PARTICLE_MEGA_GROUND_POUND = 0x20, // the first of so many
    BOSS_PARTICLE_MEGA_GROUND_POUND_COUNT = 5
};

#define FRONT_Z FX32(512)                   // of particles
#define PLAYER_JUMP_VELOCITY FX32(4)        // off the tank
#define POINTS_HEIGHT FX32(24)

const fx32 MontyTank::pushVelocities[2] = { FX32(2), FX32(-2) };
const s32 MontyTank::hitPoints[4] = { 4, 5, 6, 6 };
const ColliderCallback MontyTank::bodySideCallbacks[BODY_COUNT] = {
    bottomBodySideCallback, middleBodySideCallback, topBodySideCallback
};
const ColliderCallback MontyTank::cannonSideCallbacks[BODY_COUNT] = {
    bottomCannonSideCallback, middleCannonSideCallback, topCannonSideCallback
};

void MontyTank::onMegaGroundPoundShockwave()
{
    velocity.y = FX32(4);
}

void MontyTank::onMegaWalkShockwave()
{
    velocity.y = FX32(2);
}

void MontyTank::startFlash()
{
    BossFlash::setup();
    fogDensity = 0x80;
    burning = false;
    setWhiteFog();
    BossFlash::setWhite();
    flashStep = BossFlash::BRIGHTENS;
}

// Everything stands still, or the player changes.
static inline bool isFrozen()
{
    return Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY || Stage::requests & Stage::REQUEST_LOCK_PLAYER_0;
}

static inline u8 getPlayerSide(const MontyTank& tank, const Player& player)
{
    return player.position.x - tank.position.x < 0;
}

// Only one that is big or in its shell is bumped away; the tank pushes the others along.
static inline bool bumpPlayer(MontyTank& tank, Player& player)
{
    u8 side = getPlayerSide(tank, player);
    if (player.isMega() || player.getShellState() == SHELL_IDLE) {
        Vec2 velocity;
        velocity.x = MontyTank::pushVelocities[side];
        if (side != player.direction)
            velocity.x *= 2;
        velocity.y = FX32(2);
        player.doBossBump(velocity);
        return true;
    }
    if (tank.introTimer == 0)
        player.velH = StageEntity::unitDirection[side] * FX32(1.5);
    return false;
}

static inline void hitPart(MontyTank& tank, Player& player, const Vec3& part, const Vec2& size)
{
    if (!bumpPlayer(tank, player))
        return;
    Vec3 place;
    if (getPlayerSide(tank, player))
        place.x = tank.position.x + part.x - size.x;
    else
        place.x = tank.position.x + part.x + size.x;
    place.y = tank.position.y + part.y;
    place.z = FRONT_Z;
    if (player.isMega())
        Particle::Handler::createParticleBoss(BOSS_PARTICLE_BUMP_MEGA, place);
    Particle::Handler::createParticleBoss(BOSS_PARTICLE_BUMP, place);
    Particle::Handler::createParticleBoss(BOSS_PARTICLE_BUMP_2, place);
    SND::playSFX(SFX_BUMP, &place);
}

// A Bob-omb that isn't carried, or NULL.
static inline BobOmb* getBobOmb(StageActor& actor)
{
    if (actor.actorType != ACTOR_STAGE_ENTITY || actor.id != OBJECT_BOB_OMB)
        return NULL;
    BobOmb* bobOmb = static_cast<BobOmb*>(&actor);
    return bobOmb->updateStateID != StageEntity::UPDATE_CARRIED ? bobOmb : NULL;
}

static inline void explodeOnGround(StageActor& actor)
{
    BobOmb* bobOmb = getBobOmb(actor);
    if (bobOmb != NULL && bobOmb->collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)
        bobOmb->explode();
}

void MontyTank::topCannonSideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.cannonPositions[2], tank.cannonSizes[2]);
}

void MontyTank::middleCannonSideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.cannonPositions[1], tank.cannonSizes[1]);
}

void MontyTank::bottomCannonSideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.cannonPositions[0], tank.cannonSizes[0]);
    else
        explodeOnGround(other);
}

void MontyTank::topBodySideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.bodyPositions[2], tank.bodySizes[2]);
}

void MontyTank::middleBodySideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.bodyPositions[1], tank.bodySizes[1]);
}

void MontyTank::bottomBodySideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    if (other.actorType == ACTOR_PLAYER)
        hitPart(tank, static_cast<Player&>(other), tank.bodyPositions[0], tank.bodySizes[0]);
}

void MontyTank::wheelSideCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    if (other.actorType == ACTOR_PLAYER)
        bumpPlayer(static_cast<MontyTank&>(self), static_cast<Player&>(other));
    else
        explodeOnGround(other);
}

void MontyTank::bottomCallback(StageActor& self, StageActor& other)
{
    if (isFrozen())
        return;
    BobOmb* bobOmb = getBobOmb(other);
    if (bobOmb != NULL)
        bobOmb->explode();
}

void MontyTank::topCallback(StageActor& self, StageActor& other)
{
    if (isFrozen() || other.actorType != ACTOR_PLAYER)
        return;
    MontyTank& tank = static_cast<MontyTank&>(self);
    Player& player = static_cast<Player&>(other);
    if (!player.isMega()) {
        tank.playerOnTop = true;
        tank.cooldownB = 192;
        return;
    }
    if (player.velocity.y >= 0)
        return;
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING) {
        Vec3 place(tank.position.x, tank.position.y + FX32(76), FRONT_Z);
        for (s32 i = 0; i < BOSS_PARTICLE_MEGA_GROUND_POUND_COUNT; i++)
            Particle::Handler::createParticleBoss(BOSS_PARTICLE_MEGA_GROUND_POUND + i, place);
    }
    tank.defeatByMega();
}

// Points for damage that counted: at the mole.
inline void MontyTank::scoreDamage(fx32 oldDamage, s32 playerID)
{
    s32 hits = damage >> 12;
    if (hits > oldDamage >> 12) {
        getScorePointsRegular(hitPoints[hits - 1], molePosition.x - position.x,
                              molePosition.y - position.y + POINTS_HEIGHT, playerID);
    }
}

inline void MontyTank::takeHit(fx32 amount, s32 playerID)
{
    fx32 oldDamage = damage;
    takeDamage(amount);
    scoreDamage(oldDamage, playerID);
}

inline void MontyTank::bounceOff(Player& player)
{
    player.velH = pushVelocities[collisionDirection ^ 1];
    player.doWaterTallJump(PLAYER_JUMP_VELOCITY, 0, false, true, 0);
}

void MontyTank::onBlueShellHit()
{
    bounceOff(*Game::getPlayer(linkedPlayerID));
    fx32 oldDamage = damage;
    takeDamage(FX32(1));
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    scoreDamage(oldDamage, linkedPlayerID);
}

void MontyTank::onEntityHit()
{
    takeHit(FX32(0.5), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
}

void MontyTank::onMegaHit()
{
    defeatByMega();
}

void MontyTank::defeatByMega()
{
    Player& player = *Game::getPlayer(0);
    fx32 distance = position.x - player.position.x;
    camera.stop();
    stopDriveSFX();
    beaten = true;
    beatenByMega = true;
    cooldownA = 0;
    collisionDirection = distance < 0;
    getScorePointsRegular(6, bodyPositions[topBody].x, bodyPositions[topBody].y + POINTS_HEIGHT, 0);
    wheelCollider.unlink();
    wheelPosition = position;
    wheelVelocity.x = unitDirection[collisionDirection] * FX32(0.875);
    wheelVelocity.y = FX32(5);
    wheelVelocity.z = 0;
    switchTankState(&MontyTank::explodeState);
    switchMoleState(&MontyTank::moleBlownOffState);
    SND::playSFX(SFX_BOSS_STOMPED, &position);
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
}

void MontyTank::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
    bounceOff(player);
    takeHit(FX32(2), linkedPlayerID);
    if (player.isMini() || player.currentPowerup == POWERUP_SMALL)
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, position);
    else
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, position);
    Vec3 place((collisionSelfPos.x + collisionActorPos.x) >> 1, (collisionSelfPos.y + collisionActorPos.y) >> 1,
               FRONT_Z);
    for (s32 i = 0; i < 3; i++)
        Particle::Handler::createParticle(PARTICLE_HIT + i, place);
}

void MontyTank::onStarmanHit()
{
    bounceOff(*Game::getPlayer(linkedPlayerID));
    takeHit(FX32(1), linkedPlayerID);
}

void MontyTank::onFireballHit()
{
    takeHit(FX32(0.375), linkedPlayerID);
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
}

void MontyTank::damagePlayer(ActiveCollider& self, Player& player)
{
    u8 side = self.intersectionDistX[GROUP_PLAYER] >= 0;
    PlayerStompType stomp = updatePlayerStomp(self, FX32(0.28125), true, true);
    if (stomp == STOMP_NONE) {
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return;
    }
    player.velH = pushVelocities[side];
    if (stomp == STOMP_NORMAL)
        takeHit(FX32(1), player.linkedPlayerID);
}

void MontyTank::doPlayerJump(Player& player, fx32 velocity)
{
    fx32 force = velocity + player.constants->jumpVelocity;
    if (player.isMini())
        force = FX_Mul(force, FX32(0.8125));
    else if (player.getHigherJump())
        force = FX_Mul(force, FX32(0.84375));
    player.doWaterTallJump(force, 0, false, true, player.scoreJumpVariation);
    stompGraceTimer = 4;
}

void MontyTank::takeDamage(fx32 amount)
{
    fx32 oldDamage = damage;
    damage += amount;
    if (damage >> 12 == oldDamage >> 12) {
        switchMoleState(&MontyTank::moleHurtState);
    } else if (damage >= FX32(BODY_COUNT)) {
        switchTankState(&MontyTank::beatenState);
        switchMoleState(&MontyTank::moleBeatenState);
    } else {
        switchMoleState(&MontyTank::moleHurtMoreState);
    }
}
