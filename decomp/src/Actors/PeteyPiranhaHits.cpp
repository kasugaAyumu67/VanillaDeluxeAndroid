// ov015
#include "Actors/PeteyPiranha.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum {
    SFX_DAMAGE = 0xC0,
    SFX_MINI_BOUNCE = 0x149,
    SFX_BUMP = 0x151,
    SFX_BOSS_DAMAGE = 0x1AE,
    SFX_BOSS_STOMPED = 0x1AF,
    SFX_BOSS_GROUND_POUND = 0x1B2
};

enum {
    PARTICLE_BUMP = 0x56,
    PARTICLE_BUMP_2 = 0x57,
    PARTICLE_GROUND_POUND_BIG = 0xE1,
    PARTICLE_GROUND_POUND = 0xE2,

    BOSS_PARTICLE_MEGA_HIT = 0xE,               // the first of so many, in the boss's file
    BOSS_PARTICLE_MEGA_HIT_COUNT = 3
};

enum { MEGA_SCORE = 10 };

#define JUMP_VELOCITY FX32(4.28125)             // of the player, off him
#define LAST_JUMP_VELOCITY FX32(2.28125)        // when he is beaten
#define STOMP_JUMP_VELOCITY FX32(0.28125)

const fx32 PeteyPiranha::bumpVelocities[2] = { FX32(2), FX32(-2) };
const s32 PeteyPiranha::hitPoints[4] = { 4, 5, 6, 6 };

inline bool PeteyPiranha::isWakingUp() const
{
    return isInState(&PeteyPiranha::sleepState) || isInState(&PeteyPiranha::hitAwakeState)
        || isInState(&PeteyPiranha::wakeUpState);
}

inline void PeteyPiranha::makePlayerJump(Player& player, fx32 velocity)
{
    player.doJump(velocity, 0, false, true, 0);
}

// Away from him and at the same time not against the wall that is closer than that.
inline fx32 PeteyPiranha::getPushVelocity(bool rightwards, fx32 x, fx32 wallDistance) const
{
    if (rightwards)
        return x >= Stage::playerLimitRight[0] - wallDistance ? FX32(-3) : FX32(3);
    return x <= Stage::playerLimitLeft[0] + wallDistance ? FX32(3) : FX32(-3);
}

// The way he looks doesn't matter any more.
inline void PeteyPiranha::defeatWithJump(Player& player, fx32 velocity)
{
    makePlayerJump(player, velocity);
    player.velH = direction != RIGHT ? FX32(1.5) : FX32(-1.5);
    switchState(&PeteyPiranha::defeatedState, ARG_NONE);
}

static inline s32 findRider(const Platform& platform, s32 player, s32 other)
{
    s32 found = 0;
    for (const PlatformMgr* rider = platform.managers; rider != NULL; rider = rider->next) {
        if (rider->owner->actorType == ACTOR_PLAYER)
            found = player;
        else if (rider->owner->actorType == ACTOR_NORMAL)
            found = other;
    }
    return found;
}

s32 PeteyPiranha::updatePlatformHits()
{
    if (blinkTimer != 0 || pose != POSE_ON_BACK)
        return HIT_NONE;
    s32 hit = findRider(topPlatform, HIT_TOP, HIT_BY_OTHER);
    if (hit == HIT_NONE)
        hit = findRider(outerPlatform, HIT_OUTER, HIT_BY_OTHER);
    if (hit == HIT_NONE)
        hit = findRider(innerPlatform, HIT_TOP, HIT_BY_OTHER);
    if (hit == HIT_NONE)
        return HIT_NONE;
    if (hit == HIT_BY_OTHER) {
        if (!isWakingUp()) {
            SND::playSFX(SFX_BOSS_DAMAGE, &position);
            takeDamage(DAMAGE_FIREBALL);
            if (isBeaten()) {
                SND::playSFX(SFX_HIT, &position);
                switchState(&PeteyPiranha::defeatedState, ARG_NONE);
            }
        }
        return hit;
    }

    Player& player = *Game::getPlayer(0);
    if (Game::getPlayer(0)->isMini() && !(player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)) {
        makePlayerJump(player, JUMP_VELOCITY);
        return HIT_OUTER;
    }
    Vec3 place = player.position;
    s32 amount;
    if (Game::getPlayer(0)->isMini()) {
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
        amount = DAMAGE_STOMP;
    } else if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING) {
        place.z += FX32(64);
        if (player.isMega()) {
            SND::playSFX(SFX_BOSS_STOMPED, &position);
            SND::playSFX(SFX_GROUND_POUND_MEGA, &position);
            Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, place);
            amount = DAMAGE_MAX;
            Game::addMegaDestructionScore(0, MEGA_SCORE);
        } else {
            SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
            Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
            amount = DAMAGE_GROUND_POUND;
        }
    } else if (player.isMega()) {
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        amount = DAMAGE_MAX;
        Game::addMegaDestructionScore(0, MEGA_SCORE);
    } else {
        amount = DAMAGE_STOMP;
    }
    takeDamage(amount);
    if (!isBeaten()) {
        fx32 velocityX = 0;                     // unset in the game: this isn't asked while he sleeps
        if (!isInState(&PeteyPiranha::sleepState)) {
            makePlayerJump(player, JUMP_VELOCITY);
            velocityX = getPushVelocity(place.x >= headPosition.x, place.x, FX32(32));
            switchState(&PeteyPiranha::damagedState, ARG_NONE);
        }
        player.velH = velocityX;
        return HIT_OUTER;
    }
    if (player.isMega())
        switchState(&PeteyPiranha::squashedState, ARG_NONE);
    else
        defeatWithJump(player, LAST_JUMP_VELOCITY);
    return HIT_DEFEATED;
}

void PeteyPiranha::onStarmanHit()
{
    takeDamage(DAMAGE_MAX);
    switchState(&PeteyPiranha::fallState, ARG_NONE);
}

void PeteyPiranha::onGroundPound()
{
    if (blinkTimer != 0)
        return;
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 place = player.position;
    if (pose != POSE_ON_BACK) {
        hitPlayer = true;
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        player.velH = getPushVelocity(direction == RIGHT, place.x, FX32(64));
        return;
    }
    if (player.isMega()) {
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        SND::playSFX(SFX_GROUND_POUND_MEGA, &position);
        takeDamage(DAMAGE_MAX);
        Game::addMegaDestructionScore(0, MEGA_SCORE);
    } else {
        SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
        takeDamage(DAMAGE_GROUND_POUND);
    }
    place.z += FX32(64);
    if (player.isMini() || player.currentPowerup == POWERUP_SMALL)
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
    else
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, place);
    if (!isBeaten()) {
        makePlayerJump(player, JUMP_VELOCITY);
        player.velH = getPushVelocity(direction == RIGHT, place.x, FX32(64));
        switchState(&PeteyPiranha::damagedState, ARG_NONE);
    } else if (player.isMega()) {
        switchState(&PeteyPiranha::squashedState, ARG_NONE);
    } else {
        defeatWithJump(player, JUMP_VELOCITY);
    }
}

void PeteyPiranha::onBlueShellHit()
{
    if (blinkTimer != 0 || hitCooldown != 0)
        return;
    hitCooldown = HIT_COOLDOWN;
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 place = player.position;
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    takeDamage(DAMAGE_STOMP);
    player.velH = -player.velH;
    makePlayerJump(player, JUMP_VELOCITY);
    if (isBeaten()) {
        SND::playSFX(SFX_HIT, &position);
        if (pose == POSE_ON_BACK) {
            switchState(&PeteyPiranha::defeatedState, ARG_NONE);
            return;
        }
    }
    if (!isInState(&PeteyPiranha::fallState))
        switchState(&PeteyPiranha::fallState, ARG_NONE);
}

void PeteyPiranha::onFireballHit()
{
    if (blinkTimer != 0 || isWakingUp())
        return;
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    takeDamage(DAMAGE_FIREBALL);
    if (!isBeaten())
        return;
    SND::playSFX(SFX_HIT, &position);
    if (pose == POSE_ON_BACK)
        switchState(&PeteyPiranha::defeatedState, ARG_NONE);
    else if (!isInState(&PeteyPiranha::fallState))
        switchState(&PeteyPiranha::fallState, ARG_NONE);
}

void PeteyPiranha::damagePlayer(ActiveCollider& self, Player& player)
{
    Vec3 place = player.position;
    if (blinkTimer != 0 || hitPlayer || hitCooldown != 0)
        return;
    s32 oldStompSFX = stompSFX;
    if (player.isMini())
        stompSFX = -1;
    PlayerStompType stomp = updatePlayerStomp(self, player.isMega() ? 0 : STOMP_JUMP_VELOCITY, false, true);
    stompSFX = oldStompSFX;

    if (pose == POSE_ON_BACK) {
        if (stomp == STOMP_NORMAL) {
            if (player.isMega()) {
                SND::playSFX(SFX_BOSS_STOMPED, &position);
                takeDamage(DAMAGE_MAX);
                Game::addMegaDestructionScore(0, MEGA_SCORE);
                switchState(&PeteyPiranha::squashedState, ARG_NONE);
                return;
            }
            if (player.isMini())
                Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
            takeDamage(DAMAGE_STOMP);
            makePlayerJump(player, JUMP_VELOCITY);
            if (!isBeaten()) {
                player.velH = getPushVelocity(place.x >= headPosition.x, place.x, FX32(64));
                switchState(&PeteyPiranha::damagedState, ARG_NONE);
            } else {
                defeatWithJump(player, LAST_JUMP_VELOCITY);
            }
        } else if (stomp == STOMP_MINI) {
            SND::playSFX(SFX_MINI_BOUNCE, &position);
        } else {
            player.limitedHorizontalWarp(-self.intersectionDistX[GROUP_PLAYER] * 2);
            player.velH = place.x >= headPosition.x ? FX32(1) : FX32(-1);
        }
        return;
    }

    if (player.getShellState() == SHELL_IDLE) {
        Vec2 velocity;
        velocity.y = FX32(2);
        velocity.x = bumpVelocities[getHorizontalDirectionToPlayer(position)];
        player.tryBump(velocity);
        hitCooldown = HIT_COOLDOWN;
        SND::playSFX(SFX_BUMP, &position);
        Particle::Handler::createParticle(PARTICLE_BUMP, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
        return;
    }
    player.velH = getPushVelocity(place.x >= headPosition.x, place.x, FX32(64));
    if (!player.isMega()) {
        hitPlayer = true;
        StageEntity::damagePlayer(self, player);
        return;
    }
    if (!isInState(&PeteyPiranha::fallState) && pose == POSE_UPRIGHT && wiggleTimer == 0) {
        wiggleTimer = 24;
        Vec3 side = navelPosition;
        side.y += FX32(16);
        bool fromLeft = direction == RIGHT ? position.x > place.x : position.x >= place.x;
        side.x += fromLeft ? FX32(-16) : FX32(16);
        for (s32 i = 0; i < BOSS_PARTICLE_MEGA_HIT_COUNT; i++)
            Particle::Handler::createParticleBoss(BOSS_PARTICLE_MEGA_HIT + i, side);
        SND::playSFX(SFX_BUMP, &position);
        switchState(&PeteyPiranha::fallState, ARG_NONE);
    }
}

void PeteyPiranha::takeDamage(s32 amount)
{
    damage += amount;
    if (amount != DAMAGE_NONE)
        hurt = true;
    if (amount > DAMAGE_FIREBALL || isBeaten()) {
        s32 taken = damage;
        if (taken > DAMAGE_MAX)
            taken = DAMAGE_MAX;
        getScorePointsRegular(hitPoints[taken / DAMAGE_STAGE - 1], 0, FX32(24), 0);
    }
    SND::playSFX(SFX_DAMAGE, &position);
    activeCollider.unlink();
    hitbox.halfWidth = FX32(16);
    unlinkPlatforms();
    whiteFlag = true;
    if (!isBeaten() && amount == DAMAGE_FIREBALL)
        blinkTimer = 4;
    else
        blinkTimer = 80;
}
