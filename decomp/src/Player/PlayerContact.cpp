// ov010
#include "Player/Player.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"

// What happens when Mario and Luigi touch: one jumps off the other's head, kicks or stomps its shell, they bump into
// each other or one pushes the other.

#define HARD_BUMP_VELOCITY FX32(4.75)       // how fast they come closer to each other
#define FAST_BUMP_VELOCITY FX32(3.875)
#define BUMP_VELOCITY FX32(1.5)
#define PUSH_FRAMES 60

Player::BumpOffender Player::bumpOffender;
fx32 Player::bumpHeight;
fx32 Player::bumpSideHeight;
Vec3 Player::bumpPosition;

void Player::setSpecialColliderCallback()
{
    specialCollider.config.callback = &Player::specialActiveCallback;
}

void Player::specialActiveCallback(ActiveCollider& self, ActiveCollider& other)
{
}

// This one is above and falls on the other. Whoever of the two jumps, the game looks whether Luigi touches the ceiling.
inline void Player::stompPlayer(Player& other, s32 side, fx32 height, const Player& luigi)
{
    if (velocity.y >= 0)
        return;
    u32 groundPounded = checkGroundpoundBump();
    fx32 velocityX = side * (groundPounded ? FX32(2) : FX32(1));
    if (!other.isMega() && !other.isStarman())
        other.bumpUp(velocityX, groundPounded, true);
    if (luigi.collisionFlag & TOUCHES_CEILING)
        return;
    safeVerticalWarp(MATH_MIN(height, FX32(4)));
    consecutiveJumps = 0;
    jumpVariation = 4;
    if (doJump(FX32(3.5), 8, true, false, 0))
        playSFXUnique(SFX_STOMP, &position);
}

// The one that is faster gets as slow as the other, and the one that stands is in the way.
inline void Player::pushPlayers(Player& left, Player& right)
{
    if (left.velH > 0 && right.velH > 0) {
        if (left.targetVelH > 0 && left.velH > right.velH && left.velH > FX32(1.5))
            left.setHorizontalVelocity(right.velH + FX32(0.0625));
    } else if (left.velH < 0 && right.velH < 0) {
        if (right.targetVelH < 0 && right.velH < left.velH && right.velH < FX32(-1.5))
            right.setHorizontalVelocity(left.velH - FX32(0.0625));
    } else if (left.velH == 0 && right.velH < 0) {
        right.subActionFlag |= SUB_ACTION_PLAYER_PUSHES_BACK;
        if (right.constrainedMovement != CONSTRAINED_PUSHING)
            right.velH = 0;
    } else if (right.velH == 0 && left.velH > 0) {
        left.subActionFlag |= SUB_ACTION_PLAYER_PUSHES_BACK;
        if (left.constrainedMovement != CONSTRAINED_PUSHING)
            left.velH = 0;
    }
}

inline bool canTouchPlayer(const Player& player)
{
    return player.constrainedMovement == Player::CONSTRAINED_NONE
        || player.constrainedMovement == Player::CONSTRAINED_PUSHING
        || player.constrainedMovement == Player::CONSTRAINED_POLE;
}

// The lower one on a pole stops the one above it.
inline void stopOnPole(const Player& lower, Player& upper)
{
    if (upper.velocity.y >= 0)
        return;
    if (lower.velocity.y >= 0)
        upper.velocity.y = 0;
    else if (upper.velocity.y < lower.velocity.y)
        upper.velocity.y = lower.velocity.y;
}

// It takes half a pixel out of an overlap, so that they always touch.
inline fx32 shrinkOverlap(fx32 overlap)
{
    if (overlap < 0)
        return MATH_MIN(overlap + FX32(0.5), 0);
    if (overlap > 0)
        return MATH_MAX(overlap - FX32(0.5), 0);
    return overlap;
}

void Player::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Player& mario = *(Player*)self.owner;
    if (other.owner->actorType != ACTOR_PLAYER)
        other.collidedPlayerID = mario.linkedPlayerID;

    // Both players' colliders call this: one is enough.
    if (mario.linkedPlayerID != 0 || other.owner->actorType != ACTOR_PLAYER || other.config.group != GROUP_PLAYER)
        return;

    Player& luigi = *(Player*)other.owner;
    fx32 overlap = self.intersectionDistX[0];
    fx32 luigiOverlap = other.intersectionDistX[0];
    fx32 height = self.intersectionDistY[0];
    fx32 luigiHeight = other.intersectionDistY[0];
    bumpPosition.x = self.intersectionCenter.x;
    bumpPosition.y = self.intersectionCenter.y;
    bumpPosition.z = mario.position.z;
    if (mario.physicsFlag & PHYSICS_ENTRANCE_OUT || luigi.physicsFlag & PHYSICS_ENTRANCE_OUT)
        return;
    if (!canTouchPlayer(mario) || !canTouchPlayer(luigi))
        return;
    if (mario.isUnhurtable() || luigi.isUnhurtable())
        return;

    bumpHeight = MATH_ABS(height);
    bumpSideHeight = FX_Mul(height > luigiHeight ? mario.constants->scale : luigi.constants->scale, FX32(4));
    bumpOffender = findBumpOffender(mario, luigi);
    if (!(self.collidedGroupsPrev & AC_BIT(GROUP_PLAYER)) && mario.touchPlayer(luigi, overlap))
        return;

    if (mario.constrainedMovement == CONSTRAINED_POLE && luigi.constrainedMovement == CONSTRAINED_POLE) {
        if (mario.position.y < luigi.position.y)
            stopOnPole(mario, luigi);
        else
            stopOnPole(luigi, mario);
        mario.safeVerticalWarp(height);
        luigi.safeVerticalWarp(luigiHeight);
    } else if (bumpOffender == BUMP_MARIO) {
        mario.stompPlayer(luigi, overlap < 0 ? 1 : -1, height, luigi);
    } else if (bumpOffender == BUMP_LUIGI) {
        luigi.stompPlayer(mario, overlap < 0 ? -1 : 1, luigiHeight, luigi);
    } else {
        if (overlap != 0) {
            Player& left = overlap < 0 ? mario : luigi;
            Player& right = overlap < 0 ? luigi : mario;
            s32 side = overlap < 0 ? -1 : 1;                // the way Mario has to go
            fx32 speed = left.velH - right.velH;
            bool pushes = mario.isStarman() || luigi.isStarman() || mario.constrainedMovement == CONSTRAINED_PUSHING
                || luigi.constrainedMovement == CONSTRAINED_PUSHING;
            if (!pushes && speed >= HARD_BUMP_VELOCITY) {
                mario.tryPlayerBump(Vec2(side * FX32(2), FX32(3)));
                luigi.tryPlayerBump(Vec2(-side * FX32(2), FX32(3)));
                spawnBumpParticles(bumpPosition);
            } else if (!pushes && speed > BUMP_VELOCITY) {
                fx32 velocityX = speed < FAST_BUMP_VELOCITY ? FX32(1.5) : FX32(2);
                mario.tryBump(Vec2(side * velocityX, FX32(3)));
                luigi.tryBump(Vec2(-side * velocityX, FX32(3)));
                spawnBumpParticles(bumpPosition);
            } else {
                pushPlayers(left, right);
            }
        }
        if (mario.pushingHorizontalWarp(shrinkOverlap(overlap)))
            mario.pushTimer = PUSH_FRAMES;
        if (luigi.pushingHorizontalWarp(shrinkOverlap(luigiOverlap)))
            luigi.pushTimer = PUSH_FRAMES;
        mario.subActionFlag |= SUB_ACTION_PUSHING_PLAYER;
        luigi.subActionFlag |= SUB_ACTION_PUSHING_PLAYER;
    }
}

bool Player::touchPlayer(Player& other, const fx32& overlap)
{
    if (isStarman() && other.isStarman()) {
        bumpApart(other, overlap);
        return true;
    }
    switch (currentPowerup) {
    case POWERUP_MEGA:
        return touchPlayerMega(other, overlap);
    case POWERUP_MINI:
        return touchPlayerMini(other, overlap);
    default:
        return touchPlayerNormal(other, overlap);
    }
}

inline bool Player::isInShell() const
{
    PlayerShellState state = getShellState();
    return state == SHELL_IDLE || state == SHELL_SLIDING;
}

bool Player::touchPlayerNormal(Player& other, const fx32& overlap)
{
    if (touchPlayerStarman(other, overlap))
        return true;

    switch (other.currentPowerup) {
    case POWERUP_MEGA:
        dealDamage(other, 0, FX32(4), DAMAGE_HIT);
        return true;
    case POWERUP_MINI:
        if (other.isStarman()) {
            dealDamage(other, 0, FX32(4), DAMAGE_HIT);
            return true;
        }
        if (bumpOffender == BUMP_LUIGI) {
            if (other.checkGroundpoundBump())
                bumpAlong(overlap, true);
            else
                other.bounceOffPlayer(NULL);
            return true;
        }
        if (bumpOffender == BUMP_MARIO && checkGroundpoundBump()) {
            other.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
            return true;
        }
        if (getShellState() == SHELL_SLIDING)
            hitWithShell(other);
        else
            getKicked(other, overlap);
        return true;
    }

    if (other.isStarman()) {
        dealDamage(other, 0, FX32(4), DAMAGE_HIT);
        return true;
    }
    switch (bumpOffender) {
    case BUMP_MARIO:
        if (checkGroundpoundBump()) {
            other.bumpAgainst(overlap, true);
            return true;
        }
        switch (getShellState()) {
        case SHELL_IDLE:
            if (other.isInShell())
                stompPlayerShell(other, overlap);
            else
                other.bumpAgainst(overlap, false);
            return true;
        case SHELL_SLIDING:
            if (other.getShellState() != SHELL_NONE)
                stompPlayerShell(other, overlap);
            else
                hitWithShell(other);
            return true;
        default:
            if (!other.isInShell())
                return false;
            stompPlayerShell(other, overlap);
            return true;
        }
    case BUMP_LUIGI:
        if (other.checkGroundpoundBump()) {
            bumpAlong(overlap, true);
            return true;
        }
        if (isInShell()) {
            getShellStomped(other, overlap);
            return true;
        }
        switch (other.getShellState()) {
        case SHELL_IDLE:
            kickPlayer(other, overlap);
            return true;
        case SHELL_SLIDING:
            other.hitWithShell(*this);
            return true;
        default:
            return false;
        }
    default:
        switch (getShellState()) {
        case SHELL_IDLE:
            if (other.isInShell())
                bumpApart(other, overlap);
            else
                getKicked(other, overlap);
            return true;
        case SHELL_SLIDING:
            if (other.isInShell())
                bumpApart(other, overlap);
            else
                hitWithShell(other);
            return true;
        default:
            switch (other.getShellState()) {
            case SHELL_IDLE:
                kickPlayer(other, overlap);
                return true;
            case SHELL_SLIDING:
                other.hitWithShell(*this);
                return true;
            default:
                return false;
            }
        }
    }
}

// Mini Mario only hurts another mini player, and only with a ground pound.
bool Player::touchPlayerMini(Player& other, const fx32& overlap)
{
    if (touchPlayerStarman(other, overlap))
        return true;

    switch (other.currentPowerup) {
    case POWERUP_MEGA:
        dealDamage(other, 0, FX32(4), DAMAGE_HIT);
        return true;
    case POWERUP_MINI:
        if (bumpOffender == BUMP_MARIO) {
            if (!checkGroundpoundBump())
                return false;
            other.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
            return true;
        }
        if (bumpOffender == BUMP_LUIGI) {
            if (!other.checkGroundpoundBump())
                return false;
            dealDamage(other, 0, FX32(4), DAMAGE_HIT);
            return true;
        }
        return false;
    }

    if (bumpOffender == BUMP_MARIO) {
        if (checkGroundpoundBump())
            other.bumpAgainst(overlap, true);
        else
            bounceOffPlayer(NULL);
        return true;
    }
    if (bumpOffender == BUMP_LUIGI && other.checkGroundpoundBump()) {
        dealDamage(other, 0, FX32(4), DAMAGE_HIT);
        return true;
    }
    if (other.getShellState() == SHELL_SLIDING)
        other.hitWithShell(*this);
    else
        kickPlayer(other, overlap);
    return true;
}

bool Player::touchPlayerStarman(Player& other, const fx32& overlap)
{
    if (isStarman()) {
        if (other.isMega())
            bumpAlong(overlap, false);
        else if (other.isStarman())
            bumpApart(other, overlap);
        else
            other.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return true;
    }
    if (!other.isStarman())
        return false;
    dealDamage(other, 0, FX32(4), DAMAGE_HIT);
    return true;
}

bool Player::touchPlayerMega(Player& other, const fx32& overlap)
{
    if (other.isMega())
        return false;
    if (other.isStarman())
        other.bumpAgainst(overlap, false);
    else
        other.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    return true;
}

// A drill spin counts as one.
bool Player::checkGroundpoundBump()
{
    return actionFlag & ACTION_GROUND_POUNDING || isDrillSpinning();
}

void Player::hitWithShell(Player& other)
{
    other.dealDamage(*this, FX32(2), FX32(4), DAMAGE_BUMPED);
    velH = -velH;
    targetVelH = -targetVelH;
    velocity.y = FX32(3);
    collisionFlag &= ~TOUCHES_GROUND;
}

void Player::getKicked(Player& other, const fx32& overlap)
{
    if (!kickShell(overlap < 0 ? FX32(-2.75) : FX32(2.75), false))
        other.bumpUp(overlap < 0 ? FX32(2) : FX32(-2), false, true);
}

void Player::kickPlayer(Player& other, const fx32& overlap)
{
    if (!other.kickShell(overlap < 0 ? FX32(2.75) : FX32(-2.75), false))
        bumpUp(overlap < 0 ? FX32(-2) : FX32(2), false, true);
}

void Player::getShellStomped(Player& other, const fx32& overlap)
{
    if (getShellState() == SHELL_IDLE)
        kickShell(overlap < 0 ? FX32(-2.75) : FX32(2.75), true);
    else
        bumpAlong(overlap, false);
    other.bounceOffPlayer(NULL);
}

void Player::stompPlayerShell(Player& other, const fx32& overlap)
{
    if (other.getShellState() == SHELL_IDLE)
        other.kickShell(overlap < 0 ? FX32(2.75) : FX32(-2.75), true);
    else
        other.bumpAgainst(overlap, false);
    bounceOffPlayer(NULL);
}

void Player::bumpAgainst(const fx32& overlap, u32 groundPounded)
{
    bumpUp(overlap < 0 ? FX32(2) : FX32(-2), groundPounded, true);
}

void Player::bumpAlong(const fx32& overlap, u32 groundPounded)
{
    bumpUp(overlap < 0 ? FX32(-2) : FX32(2), groundPounded, true);
}

void Player::bumpApart(Player& other, const fx32& overlap)
{
    fx32 velocityX = overlap < 0 ? FX32(2) : FX32(-2);
    other.bumpUp(velocityX, false, true);
    velocityX = -velocityX;
    bumpUp(velocityX, false, false);
}

void Player::bumpUp(const fx32& velocityX, u32 groundPounded, u32 particles)
{
    doPlayerBump(Vec2(velocityX, processJumpVelocity(FX32(3))), groundPounded);
    if (particles)
        spawnBumpParticles(bumpPosition);
}

void Player::bounceOffPlayer(const fx32* height)
{
    if (collisionFlag & TOUCHES_CEILING)
        return;
    if (height != NULL)
        safeVerticalWarp(MATH_MIN(*height, FX32(4)));
    consecutiveJumps = 0;
    jumpVariation = 4;
    if (jumpOffPlayer(getStompVelocity(), 8, true, false, 0))
        playSFXUnique(SFX_STOMP, &position);
}

Player::BumpOffender Player::findBumpOffender(const Player& mario, const Player& luigi)
{
    if (mario.position.y != luigi.position.y && bumpHeight < bumpSideHeight)
        return mario.position.y < luigi.position.y ? BUMP_LUIGI : BUMP_MARIO;
    return mario.position.x < luigi.position.x ? OTHER_ON_RIGHT : OTHER_ON_LEFT;
}

void Player::spawnBumpParticles(const Vec3& position)
{
    Particle::Handler::createParticle(0x5C, position);
    Particle::Handler::createParticle(0x5D, position);
}
