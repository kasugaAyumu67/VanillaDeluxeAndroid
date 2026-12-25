// ov018
#include "Actors/Cheepskipper.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum {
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

    BOSS_PARTICLE_MEGA_BUMP = 8,            // the first of so many, in the boss's file
    BOSS_PARTICLE_MEGA_BUMP_COUNT = 3
};

enum { MEGA_SCORE = 10 };

enum {
    BUMP_COOLDOWN = 8,
    FIREBALL_BLINK_TIME = 4,
    BLINK_TIME = 80
};

#define JUMP_VELOCITY FX32(4.28125)         // of the player, off it
#define STOMP_JUMP_VELOCITY FX32(0.28125)

const fx32 Cheepskipper::bumpVelocities[2] = { FX32(2), FX32(-2) };
const s32 Cheepskipper::hitPoints[4] = { 4, 5, 6, 6 };

void Cheepskipper::onGroundPound()
{
    if (blinkTimer != 0)
        return;
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 place(player.position);
    if (player.isMega()) {
        SND::playSFX(SFX_BOSS_STOMPED, &position);
        SND::playSFX(SFX_GROUND_POUND_MEGA, &position);
        takeDamage(DAMAGE_MAX);
        Game::addMegaDestructionScore(0, MEGA_SCORE);
    } else {
        SND::playSFX(SFX_BOSS_GROUND_POUND, &position);
        takeDamage(DAMAGE_GROUND_POUND);
    }
    if (!isBeaten()) {
        player.doJump(JUMP_VELOCITY, 0, false, true, 0);
        player.velH = direction != RIGHT ? FX32(-3) : FX32(3);
    } else {
        player.doJump(JUMP_VELOCITY, 0, false, true, 0);
        player.velH = direction != RIGHT ? FX32(1.5) : FX32(-1.5);
    }
    place.z += FX32(64);
    if (player.isMini() || player.currentPowerup == POWERUP_SMALL)
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
    else
        Particle::Handler::createParticle(PARTICLE_GROUND_POUND_BIG, place);
    if (isBeaten()) {
        playDamage();
        if (player.isMega())
            switchState(&Cheepskipper::squashedState, NULL);
        else
            switchState(&Cheepskipper::defeatedState, NULL);
    }
}

void Cheepskipper::onBlueShellHit()
{
    if (blinkTimer != 0 || bumpCooldown != 0)
        return;
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 place(player.position);
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    takeDamage(DAMAGE_STOMP);
    player.velH = -player.velH;
    player.doJump(JUMP_VELOCITY, 0, false, true, 0);
    if (isBeaten()) {
        playDamage();
        SND::playSFX(SFX_HIT, &position);
        switchState(&Cheepskipper::defeatedState, NULL);
    }
}

void Cheepskipper::onFireballHit()
{
    if (blinkTimer != 0)
        return;
    takeDamage(DAMAGE_FIREBALL);
    SND::playSFX(SFX_BOSS_DAMAGE, &position);
    if (isBeaten()) {
        playDamage();
        SND::playSFX(SFX_HIT, &position);
        switchState(&Cheepskipper::defeatedState, NULL);
    }
}

void Cheepskipper::damagePlayer(ActiveCollider& self, Player& player)
{
    Vec3 place(player.position);
    if (blinkTimer != 0 || bumpCooldown != 0)
        return;
    PlayerStompType stomp = STOMP_NONE;
    if (player.getShellState() == SHELL_IDLE) {
        Vec2 push;
        push.y = FX32(2);
        push.x = bumpVelocities[getHorizontalDirectionToPlayer(position)];
        player.tryBump(push);
        bumpCooldown = BUMP_COOLDOWN;
        SND::playSFX(SFX_BUMP, &position);
        Particle::Handler::createParticle(PARTICLE_BUMP, place);
        Particle::Handler::createParticle(PARTICLE_BUMP_2, place);
        return;
    }
    if (isInState(&Cheepskipper::jumpState)) {
        s32 keptSFX = stompSFX;
        if (player.isMini())
            stompSFX = -1;
        stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, true);
        stompSFX = keptSFX;
    }
    if (stomp == STOMP_NORMAL) {
        if (player.isMega()) {
            SND::playSFX(SFX_BOSS_STOMPED, &position);
            takeDamage(DAMAGE_MAX);
            Game::addMegaDestructionScore(0, MEGA_SCORE);
        } else {
            if (player.isMini()) {
                SND::playSFX(SFX_STOMP, &position);
                Particle::Handler::createParticle(PARTICLE_GROUND_POUND, place);
            }
            takeDamage(DAMAGE_STOMP);
        }
        if (isBeaten()) {
            if (player.isMega())
                switchState(&Cheepskipper::squashedState, NULL);
            else
                switchState(&Cheepskipper::defeatedState, NULL);
        }
    } else if (stomp == STOMP_MINI) {
        SND::playSFX(SFX_MINI_BOUNCE, &position);
    } else if (player.isMega()) {
        if (bumped)
            return;
        bool facesPlayer = true;
        if (direction == RIGHT) {
            if (position.x > place.x)
                facesPlayer = false;
        } else {
            if (position.x < place.x)
                facesPlayer = false;
        }
        player.velH = getHorizontalDirectionToPlayer(position) != RIGHT ? FX32(-3) : FX32(3);
        if (facesPlayer)
            velocity.x = -velocity.x;
        bumped = true;
        collisionMgr.collisionResult = CollisionMgr::NOTHING;
        Vec3 side(position);
        if (direction == RIGHT)
            side.x += position.x > place.x ? FX32(-16) : FX32(16);
        else
            side.x += position.x < place.x ? FX32(16) : FX32(-16);
        for (s32 i = 0; i < BOSS_PARTICLE_MEGA_BUMP_COUNT; i++)
            Particle::Handler::createParticleBoss(BOSS_PARTICLE_MEGA_BUMP + i, side);
        SND::playSFX(SFX_BUMP, &position);
    } else {
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    }
}

void Cheepskipper::takeDamage(s32 amount)
{
    damage += amount;
    if (amount > DAMAGE_FIREBALL || isBeaten()) {
        s32 total = damage > DAMAGE_MAX ? DAMAGE_MAX : damage;
        getScorePointsRegular(hitPoints[total / DAMAGE_STAGE - 1], 0, FX32(24), 0);
    }
    whiteFlag = true;
    blinkTimer = amount == DAMAGE_FIREBALL ? FIREBALL_BLINK_TIME : BLINK_TIME;
    if (amount >= DAMAGE_STOMP)
        playDamage();
}
