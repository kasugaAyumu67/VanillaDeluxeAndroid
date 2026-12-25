// ov013
#include "Actors/Bowser.hpp"
#include "Actors/Timer.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageZoom.hpp"
#include "Game/ViewShaker.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// Bowser's every frame: when it attacks, and what happens when it and the player touch.

enum {
    SFX_HURT = 0xDD,
    SFX_SQUASHED = 0xDE,
    SFX_FIREBALL_FAILS = 0x125,
    SFX_MEGA_STOMP = 0x14E,
    SFX_MEGA_BUMP = 0x151
};

enum {
    KOOPA_SHELL_ID = 0x5E,
    BOWSER_JR_ID = 0x71
};

#define TOUCH_PAUSE 40                      // frames in which the player isn't hurt again
#define FLASH_TIME 4
#define SHUDDER_TIME 24
#define SHUDDER_SIZE FX32(0.1875)
#define DRY_ANIM_SPEED FX32(0.75)
#define SHUDDER_STEP FX32(0.046875)
#define POINTS_Y FX32(24)                   // where the points come out, from its position
#define BRIDGE_POINTS 4000

const fx32 Bowser::dryActionFrames[2] = { FX32(43), FX32(40.5) };
const fx32 Bowser::giantFireFrames[2] = { FX32(47), FX32(41.5) };
const fx32 Bowser::giantJumpFrames[2] = { FX32(47), FX32(41.5) };
const fx32 Bowser::jumpFrames[2] = { FX32(47), FX32(41.5) };
const fx32 Bowser::fireFrames[2] = { FX32(47), FX32(41.5) };
const s16 Bowser::giantJumpTimes[4] = { 9, 11, 13, 15 };
const s16 Bowser::dryJumpTimes[4] = { 13, 14, 15, 14 };
const s16 Bowser::bowserJumpTimes[4] = { 12, 15, 18, 20 };
const u32 Bowser::shellHitPoints[3] = { 6, 5, 4 };
const s16 Bowser::bowserFireTimes[8] = { 25, 12, 25, 25, 25, 12, 12, 25 };
const s16 Bowser::dryFireTimes[8] = { 12, 6, 12, 12, 12, 6, 6, 12 };
const s16 Bowser::giantFireTimes[8] = { 21, 10, 21, 21, 21, 10, 10, 21 };
const s16* const Bowser::fireTimes[KIND_COUNT] = { bowserFireTimes, dryFireTimes, giantFireTimes };
const s16* const Bowser::jumpTimes[KIND_COUNT] = { bowserJumpTimes, dryJumpTimes, giantJumpTimes };

bool Bowser::updateMain()
{
    if (flashTimer != 0) {
        flashTimer--;
        flashTimer &= 3;
        if (flashTimer == 0)
            flashing ^= 1;
    }
    countDown(touchTimer);
    if (fallStatus == NOT_BEATEN) {
        (this->*setHead)();
        headCollider.link();
    }
    if (keepsInView)
        Stage::addZoomPoint(position.x);
    if (!isInState(&Bowser::waitState) && fallStatus != FALLEN) {
        Game::setPlayerLookAtPosition(Vec3(mouth.x, mouth.y - FX32(8), mouth.z));
        Game::setPlayerLookingAtTarget(true);
    }
    updateState(false);
    if (shudderTimer >= 0) {
        shudderTimer--;
        updateShudder();
    }
    return true;
}

bool Bowser::idleState(bool switching)
{
    if (updateStep == 0) {
        stop();
        turnsHead = true;
        turnTimer = 0;
        stateTimer = (Net::getRandomBelow(0x7FFF) & 63) + 16;
        startIdle();
        updateStep++;
    } else if (updateStep != -1) {
        updateAnimation();
        if ((this->*checkJuniorBeaten)())
            return true;
        (this->*countActionTimers)();
        if ((this->*chooseAction)(false)) {
            walkSide++;
            walkSide &= 1;
            return true;
        }
        updateVerticalVelocity();
        applyMovement();
        stopAtTiles();
        if (turnToPlayer())
            return true;
        lookAtPlayer();
        if (isStateTimeOver())
            switchToOtherSide();
    }
    return true;
}

// Which way, by the room there is; false for no jump now.
bool Bowser::chooseJump()
{
    fx32 left = arenaLeft + FX32(32);
    fx32 right = arenaRight;
    fx32 front = getFrontX();
    fx32 back = getBackX();
    if (isInState(&Bowser::idleState)) {
        if (position.x < (arenaLeft + arenaRight) >> 1)
            stateArg = ARG_RIGHT;
        else
            stateArg = 0;
    } else if (isInState(&Bowser::walkState)) {
        if (velocity.x < 0) {
            if (front <= left - FX32(24))
                return false;
            stateArg = 0;
        } else if (velocity.x > 0) {
            if ((Net::getRandomBelow(0x7FFF) & 3) != 0) {
                if (front <= left - FX32(24))
                    stateArg = ARG_RIGHT;
                else
                    stateArg = 0;
            } else {
                if (back >= right - FX32(32))
                    return false;
                stateArg = ARG_RIGHT;
            }
        }
    }
    return true;
}

bool Bowser::chooseGiantAction(bool walking)
{
    fx32 frame = model.frameController.currentFrame;
    if (fireTimer <= 0 && frame == giantFireFrames[walking]) {
        switchToFire();
        resetFireTimer();
        return true;
    }
    if (jumpTimer <= 0 && frame == giantJumpFrames[walking]) {
        resetJumpTimer();
        if (chooseJump()) {
            switchState(&Bowser::jumpState);
            return true;
        }
    }
    return false;
}

bool Bowser::chooseDryAction(bool walking)
{
    u32 frame = model.frameController.currentFrame;
    if (walking && velocity.x > 0) {
        if (!wentBackPast(frame, frame + DRY_ANIM_SPEED, dryActionFrames[walking]))
            return false;
    } else {
        if (!wentPast(frame, frame - DRY_ANIM_SPEED, dryActionFrames[walking]))
            return false;
    }
    if (fireTimer <= 0) {
        switchToFire();
        resetFireTimer();
        return true;
    }
    if (jumpTimer <= 0) {
        resetJumpTimer();
        if (chooseJump()) {
            switchState(&Bowser::jumpState);
            return true;
        }
    }
    if (throwTimer <= 0) {
        switchState(&Bowser::throwState);
        resetThrowTimer();
        return true;
    }
    return false;
}

bool Bowser::chooseNormalAction(bool walking)
{
    fx32 frame = model.frameController.currentFrame;
    if (fireTimer <= 0 && frame == fireFrames[walking]) {
        switchToFire();
        resetFireTimer();
        return true;
    }
    if (jumpTimer <= 0 && frame == jumpFrames[walking]) {
        resetJumpTimer();
        if (chooseJump()) {
            switchState(&Bowser::jumpState);
            return true;
        }
    }
    return false;
}

void Bowser::resetThrowTimer()
{
    throwTimer = 16;
}

void Bowser::resetJumpTimer()
{
    const s16* times = jumpTimes[kind];
    jumpTimer = times[Net::getRandomBelow(0x7FFF) & 3];
}

void Bowser::resetFireTimer()
{
    fireTimer = fireTimes[kind][fireTimeIndex];
    if (kind == GIANT_BOWSER && getJuniorStatus() == JUNIOR_FIGHTS)
        fireTimer += 180;
    fireTimeIndex++;
    fireTimeIndex &= 7;
}

bool Bowser::updateState(bool switching)
{
    if ((Stage::events & (1ULL << (events.second - 1))) && !bridgeGone) {
        bridgeGone = true;
        if (fallStatus == NOT_BEATEN) {
            keepsInView = false;
            Game::addPlayerScore(Game::localPlayerID, BRIDGE_POINTS);
            switchState(&Bowser::bridgeGoneState);
        } else if (kind == GIANT_BOWSER) {
            if (!isJuniorBeaten())
                Game::addPlayerScore(Game::localPlayerID, BRIDGE_POINTS);
        }
    }
    if (!isSet(state))
        return true;
    return (this->*state)(switching);
}

void Bowser::switchToSquashed()
{
    static const StateFunction states[KIND_COUNT] = {
        &Bowser::squashedState, &Bowser::drySquashedState, &Bowser::squashedState
    };
    switchState(states[kind]);
}

void Bowser::switchToFall()
{
    static const StateFunction states[KIND_COUNT] = {
        &Bowser::fallState, &Bowser::dryFallState, &Bowser::giantFallState
    };
    switchState(states[kind]);
}

void Bowser::switchToFire()
{
    static const StateFunction states[4] = {
        &Bowser::fireState, &Bowser::hopFireState, &Bowser::burstState, &Bowser::fireState
    };
    static const u32 masks[2] = { 1, 3 };           // by JuniorStatus
    u32 number = Net::getRandomBelow(0x7FFF);
    switchState(states[number & masks[getJuniorStatus()]]);
}

bool Bowser::switchToWalk()
{
    static const s32 args[2] = { ARG_WALK, ARG_WALK | ARG_RIGHT };
    stateArg = args[walkSide];
    switchState(&Bowser::walkState);
    return true;
}

bool Bowser::switchToOtherSide()
{
    walkSide++;
    walkSide &= 1;
    nextWalkSide = -1;
    return switchToWalk();
}

bool Bowser::switchState(StateFunction next, bool switching)
{
    if (state == next)
        return true;
    if (isSet(state)) {
        updateStep = -1;
        (this->*state)(switching);
    }
    state = next;
    updateStep = 0;
    (this->*state)(switching);
    return true;
}

void Bowser::endFight()
{
    if (kind == GIANT_BOWSER && ProcessManager::getNextObjectByObjectID(BOWSER_JR_ID, NULL) != NULL)
        return;
    Game::getPlayer(0)->scoreComboStandard = 0;
    Stage::stageClearerID = 0;
    Stage::endFlags |= Stage::END_PLAYER_0;
    SND::stopBGM(60);
    ViewShaker::reset();
    forceUpdate = true;
}

void Bowser::bumpPlayer(Player& player)
{
    static const fx32 speeds[2] = { FX32(2), FX32(-2) };
    Vec2 velocity(0, FX32(2));
    velocity.x = speeds[getHorizontalDirectionToPlayer(position)];
    player.tryBump(velocity);
}

// The player in the shell bounces off, back to where it came from.
void Bowser::repelShell(Player& player)
{
    fx32 force;
    if (player.velocity.x > 0) {
        pushedRight = true;
        player.velH = FX32(-2.6875);
        force = FX32(6);
    } else if (player.velocity.x < 0) {
        pushedRight = false;
        player.velH = FX32(2.6875);
        force = FX32(6);
    } else {
        force = FX32(3);
        if (player.position.x > position.x) {
            pushedRight = false;
            player.velH = FX32(1.6875);
        } else {
            pushedRight = true;
            player.velH = FX32(-1.6875);
        }
    }
    player.doTallJump(force, 0, true, true, 0);
}

// Its size goes down and up again every 8 frames.
void Bowser::updateShudder()
{
    s32 frame = 3 - (shudderTimer & 3);
    fx32 extra;
    if ((shudderTimer >> 2) & 1)
        extra = frame * SHUDDER_STEP;
    else
        extra = SHUDDER_SIZE - frame * SHUDDER_STEP;
    scale.z = extra + normalScales[size];
    scale.y = extra + normalScales[size];
}

void Bowser::onBlueShellHit()
{
    if (isInState(&Bowser::unusedDamageState))
        return;
    if (flashTimer != 0)
        return;
    flashing = true;
    flashTimer = FLASH_TIME;
    SND::playSFX(SFX_HURT, &position);
    bodyCollider.clearCollision();
    headCollider.clearCollision();
    touchTimer = TOUCH_PAUSE;
    if (kind == GIANT_BOWSER)
        hitPoints -= 10;
    else
        hitPoints -= 3;
    shellHitsLeft--;
    getScorePointsRegular(shellHitPoints[shellHitsLeft], 0, POINTS_Y, Game::localPlayerID);
    if (hitPoints <= 0) {
        bodyCollider.unlink();
        headCollider.unlink();
        endFight();
        keepsInView = false;
        SND::playSFX(SFX_HIT, &position);
        setFightStatus(FIGHT_WON);
        stateArg = 0;
        switchToFall();
    } else {
        stateArg = ARG_SHELL;
        switchState(&Bowser::shellHitState);
    }
}

void Bowser::onFireballHit()
{
    if (kind == DRY_BOWSER) {
        SND::playSFX(SFX_FIREBALL_FAILS, &position);
        return;
    }
    if (flashTimer != 0)
        return;
    bodyCollider.clearCollision();
    headCollider.clearCollision();
    shudderTimer = SHUDDER_TIME;
    SND::playSFX(SFX_HURT, &position);
    hitPoints--;
    if (hitPoints <= 0) {
        bodyCollider.unlink();
        headCollider.unlink();
        getScorePointsRegular(6, 0, POINTS_Y, Game::localPlayerID);
        endFight();
        keepsInView = false;
        setFightStatus(FIGHT_WON);
        stateArg = ARG_FAST;
        SND::playSFX(SFX_HIT, &position);
        switchToFall();
    } else {
        flashing = true;
        flashTimer = FLASH_TIME;
    }
}

// Shells break.
void Bowser::entityCollision(ActiveCollider& self, StageActor& actor)
{
    if (fallStatus != NOT_BEATEN || actor.id != KOOPA_SHELL_ID)
        return;
    StageEntity& shell = (StageEntity&)actor;
    SND::playSFX(SFX_HIT, &shell.position);
    shell.collisionDirection = shell.velocity.x >= 0 ? LEFT : RIGHT;
    shell.collisionType |= COLLISION_ENTITY;
}

// Even a player that nothing hurts flies to the left.
void Bowser::hurtPlayerGiant(Player& player)
{
    if (touchTimer != 0)
        return;
    Vec2 bump(FX32(-3.5), FX32(6));
    if (flashTimer == 0)
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    player.damageCooldown = 127;
    player.doPlayerBump(bump, false);
}

void Bowser::hurtPlayerNormal(Player& player)
{
    if (touchTimer != 0 || flashTimer != 0)
        return;
    if (!player.isUnhurtable())
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

// A player that hides in the shell is only bumped away.
void Bowser::meetShellPlayer(Player& player)
{
    static const fx32 bumpsX[SIZE_COUNT] = { FX32(2), FX32(4) };
    static const fx32 bumpsY[SIZE_COUNT] = { FX32(2), FX32(3.125) };
    if (player.getShellState() == SHELL_IDLE) {
        Vec3 place(((player.position.x + position.x) >> 1) - FX32(3), player.position.y + FX32(8), position.z);
        spawnHitParticles(place);
        Vec2 bump(rotation.y < 0 ? -bumpsX[size] : bumpsX[size], bumpsY[size]);
        player.doPlayerBump(bump, false);
        touchTimer = TOUCH_PAUSE;
    } else {
        (this->*hurtPlayer)(player);
    }
}

// Both are pushed away.
void Bowser::meetMegaPlayer(Player& player)
{
    SND::playSFX(SFX_MEGA_BUMP, &position);
    Vec3 place(((Game::getLocalPlayer()->position.x + position.x) >> 1) - FX32(3), mouth.y, position.z);
    spawnHitParticles(place);
    pushedRight = getHorizontalDirectionToPlayer(position);
    fx32 speed = player.velocity.x;
    if (speed < 0)
        speed = -speed;
    if (speed > FX32(3.5))
        stateArg = ARG_FAST;
    else
        stateArg = 0;
    switchState(&Bowser::pushedState);
    bumpPlayer(player);
}

void Bowser::squashByMegaPlayer(Player& player)
{
    getScorePointsRegular(6, 0, POINTS_Y, Game::localPlayerID);
    if (player.actionFlag & Player::ACTION_GROUND_POUNDING)
        SND::playSFX(SFX_MEGA_STOMP, &position);
    SND::playSFX(SFX_SQUASHED, &position);
    if (kind == DRY_BOWSER) {
        // It breaks where it stands when it is up in the air.
        u32 frame = model.frameController.currentFrame;
        bool inAir = false;
        if (isInState(&Bowser::jumpState))
            inAir = frame >= FX32(18);
        else if (isInState(&Bowser::hopFireState))
            inAir = frame >= FX32(24) && frame <= FX32(43);
        if (inAir) {
            spawnCrumbs(Vec3(position.x, position.y + FX32(54), position.z));
            switchState(&Bowser::shatterState);
            return;
        }
    }
    spawnCrumbs(Vec3(position.x, position.y + FX32(75), position.z));
    switchToSquashed();
}

bool Bowser::isMegaPlayerStomping(ActiveCollider& self, bool allowClippedJump)
{
    if (!(self.collidedGroups & AC_BIT(GROUP_PLAYER)))
        return false;
    return isPlayerStomping(self, *self.getPlayer(), allowClippedJump);
}

void Bowser::damagePlayer(ActiveCollider& self, Player& player)
{
    if (fallStatus != NOT_BEATEN)
        return;
    switch (player.currentPowerup) {
    case POWERUP_MEGA:
        if (isMegaPlayerStomping(self, true)) {
            fallStatus = FALLS;
            keepsInView = false;
            bodyCollider.unlink();
            headCollider.unlink();
            endFight();
            Game::addMegaDestructionScore(player.linkedPlayerID, 10);
            setFightStatus(FIGHT_WON);
            squashByMegaPlayer(player);
        } else {
            meetMegaPlayer(player);
        }
        break;
    case POWERUP_SHELL:
        meetShellPlayer(player);
        break;
    default:
        (this->*hurtPlayer)(player);
        break;
    }
}

bool Bowser::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    StageActor& actor = *other.owner;
    isBehindTarget(actor);
    if (actor.actorType != ACTOR_PLAYER)
        return false;
    Player& player = (Player&)actor;
    if (player.getShellState() == SHELL_SLIDING && setBlueShellCollision(player)) {
        repelShell(player);
        return true;
    }
    return false;
}
