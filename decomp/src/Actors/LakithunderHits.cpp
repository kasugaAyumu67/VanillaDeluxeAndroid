// ov017
#include "Actors/Lakithunder.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum {
    SFX_BOSS_DAMAGE = 0x1AE,
    SFX_BOSS_STOMPED = 0x1AF,
    SFX_BOSS_GROUND_POUND = 0x1B2
};

enum {
    PARTICLE_GROUND_POUND_BIG = 0xE1,
    PARTICLE_GROUND_POUND = 0xE2,

    BOSS_PARTICLE_BUMP = 8,                 // the first of so many, in the boss's file
    BOSS_PARTICLE_BUMP_COUNT = 3
};

enum {
    SCORE_GROUND_POUND = 5,
    SCORE_DEFEATED = 6,
    MEGA_SCORE = 10
};

enum {
    HIT_TIME = 64,                          // he can't be hit
    DEFEATED_TIME = 16,
    FIREBALL_TIME = 5,
    STUN_TIME = 32,
    BUMP_COOLDOWN = 10
};

#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define MIN_BOUNCE_VELOCITY FX32(1)

const s32 Lakithunder::scoreTypes[3] = { 4, 5, 6 };
const fx32 Lakithunder::bumpParticleOffsets[2] = { FX32(14), FX32(-14) };
const fx32 Lakithunder::knockVelocities[2] = { FX32(5), FX32(-5) };
const fx32 Lakithunder::bumpVelocities[2] = { FX32(2), FX32(-2) };

inline void Lakithunder::score(s32 type)
{
    getScorePointsRegular(type, 0, FX32(24), linkedPlayerID);
}

// The player bounces off, and he flies to the other side.
inline void Lakithunder::bumpPlayer(u8 side)
{
    Vec2 bump(bumpVelocities[side], FX32(2));
    Game::getPlayer(Game::localPlayerID)->tryBump(bump);
    velocity.x = knockVelocities[side ^ 1];
}

void Lakithunder::onBlueShellHit()
{
    interrupt(sHurtState);
    bumpPlayer(getHorizontalDirectionToPlayer(position));
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    s32 stage = getStage();
    damage += DAMAGE_STOMP;
    if (!checkDefeat())
        score(scoreTypes[stage]);
    else
        SND::playSFX(SFX_HIT, &position);
}

void Lakithunder::onEntityHit()
{
}

void Lakithunder::onStarmanHit()
{
}

void Lakithunder::onSlidingHit()
{
}

void Lakithunder::onFireballHit()
{
    if (invincibleTimer != 0)
        return;
    lastAnimation = model.animID;
    hitByFireball = true;
    model.init(ANIMATION_DAMAGE, FrameCtrl::ONCE, FX32(0.5), 0);
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    damage += DAMAGE_FIREBALL;
    if (checkDefeat())
        SND::playSFX(SFX_HIT, &position);
    invincibleTimer = FIREBALL_TIME;
    blinkOff = true;
}

void Lakithunder::onGroundPound()
{
    if (isInState(sStunnedState) || isInState(sRollState))
        return;
    Player* player = Game::getPlayer(Game::localPlayerID);
    Vec3 place = player->position;
    if (player->isMega()) {
        SND::playSFX(SFX_GROUND_POUND, &place);
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
        score(SCORE_DEFEATED);
        switchState(sSquashedState);
        return;
    }
    Vec3 front = place;
    front.z += FX32(64);
    if (player->isMini() || player->currentPowerup == POWERUP_SMALL)
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, front);
    else
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, front);
    SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
    if (stompCount != 0)
        damage = DAMAGE_MAX;
    else
        damage += DAMAGE_GROUND_POUND;
    attackIndex = 0;
    if (damage >= DAMAGE_MAX) {
        switchState(sDefeatedState);
        score(SCORE_DEFEATED);
        startBlinking(DEFEATED_TIME);
        activeCollider.unlink();
    } else {
        interrupt(sRollState);
        startBlinking(HIT_TIME);
        activeCollider.unlink();
        score(SCORE_GROUND_POUND);
    }
    groundPoundCount++;
}

void Lakithunder::onMegaHit()
{
}

void Lakithunder::onMegaKicked()
{
}

void Lakithunder::onStomped()
{
    if (isInState(sStunnedState) || isInState(sRollState))
        return;
    Player* player = Game::getPlayer(stompPlayerID);
    if (stompResult == STOMP_RESULT_HIT) {
        stompResult = STOMP_RESULT_NONE;
        score(SCORE_DEFEATED);
        Game::addMegaDestructionScore(linkedPlayerID, MEGA_SCORE);
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        switchState(sSquashedState);
        return;
    }
    if (stompResult == STOMP_RESULT_BUMPED) {
        stompResult = STOMP_RESULT_NONE;
        interrupt(sHurtState);
        u8 side = getHorizontalDirectionToPlayer(position);
        Vec3 place(position.x + bumpParticleOffsets[side], position.y, FX32(512));
        for (s32 i = 0; i < BOSS_PARTICLE_BUMP_COUNT; i++)
            Particle::Handler::createParticleBoss(BOSS_PARTICLE_BUMP + i, place);
        bumpPlayer(side);
        return;
    }

    player->doJump(player->constants->jumpVelocity + FX32(0.34375), 0, false, true, 0);
    // He slows the player down, but not to a stop: one that is too slow goes on to its own side of him.
    fx32 velocityX = player->velH >> 2;
    if ((velocityX < 0 ? -velocityX : velocityX) < MIN_BOUNCE_VELOCITY) {
        fx32 x = position.x;
        fx32 playerX = player->position.x;
        fx32 half = (Game::wrapX + 1) >> 1;
        fx32 distance = playerX - x;
        if (distance < 0)
            distance = -distance;
        if (distance > half) {
            if (x < half)
                x += Game::wrapX + FX32(1);
            else if (playerX < half)
                playerX += Game::wrapX + FX32(1);
        }
        velocityX = playerX < x ? -MIN_BOUNCE_VELOCITY : MIN_BOUNCE_VELOCITY;
    }
    player->velH = velocityX;
    player->velocity.x = velocityX;

    s32 stage = getStage();
    interrupt(sStunnedState);
    if (groundPoundCount != 0)
        damage = DAMAGE_MAX;
    else
        damage += DAMAGE_STOMP;
    attackIndex = 0;
    if (!checkDefeat())
        score(scoreTypes[stage]);
    stunTimer = STUN_TIME;
    stompCount++;
}

void Lakithunder::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.isMega()) {
        stompPlayerID = player.linkedPlayerID;
        linkedPlayerID = player.linkedPlayerID;
        setStompCollision(player);
        if (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, true) != STOMP_NONE)
            stompResult = STOMP_RESULT_HIT;
        else
            stompResult = STOMP_RESULT_BUMPED;
        return;
    }
    bool isMiniPound = player.isMini() && player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, true);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_MINI)
            return;
        if (isMiniPound) {
            Vec3 place = player.position;
            place.z += FX32(64);
            Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
        }
        setStompCollision(player);
        stompPlayerID = player.linkedPlayerID;
        return;
    }
    if (player.getShellState() == SHELL_IDLE) {
        if (bumpCooldown != 0)
            return;
        player.tryBump(Vec2(bumpVelocities[getHorizontalDirectionToPlayer(position)], FX32(2)));
        bumpCooldown = BUMP_COOLDOWN;
        return;
    }
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT)) {
        manualTimerA = 2;
        initRotation = lookAngles[isInFrontOfTarget(player)];
    }
}

void Lakithunder::entityCollision(ActiveCollider& self, StageActor& actor)
{
}

bool Lakithunder::checkDefeat()
{
    bool isDefeated = false;
    if (damage < DAMAGE_MAX) {
        startBlinking(HIT_TIME);
    } else {
        switchState(sDefeatedState);
        score(SCORE_DEFEATED);
        startBlinking(DEFEATED_TIME);
        isDefeated = true;
    }
    activeCollider.unlink();
    return isDefeated;
}
