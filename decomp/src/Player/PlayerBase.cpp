// ov011
#include "Player/PlayerBase.hpp"
#include "Game/Game.hpp"
#include "Game/StageScene.hpp"
#include "Player/Player.hpp"

const s16 PlayerBase::ropeDirectionalRotationY[2] = { 0x4000, -0x4000 };
const s16 PlayerBase::megaDirectionalRotationY[2] = { 0x3800, -0x3800 };
const s16 PlayerBase::directionalRotationY[2] = { 0x3000, -0x3000 };
const s16 PlayerBase::shellDirectionalRotationY[2] = { 0x4000, -0x4000 };
const u8 PlayerBase::horizontalKeysDirection[4] = { RIGHT, RIGHT, LEFT, LEFT };
const s32 PlayerBase::unitDirection[2] = { 1, -1 };
const u32 PlayerBase::horizontalKeysMask[2] = { PAD_KEY_RIGHT, PAD_KEY_LEFT };
const u32 PlayerBase::wallClipCollisionMasks[2] = { CollisionMgr::WALL_CLIP_RIGHT, CollisionMgr::WALL_CLIP_LEFT };
const u32 PlayerBase::horizontalInvKeysMask[2] = { PAD_KEY_LEFT, PAD_KEY_RIGHT };
const u32 PlayerBase::wallCollisionFlags[2] = { TOUCHES_WALL_RIGHT, TOUCHES_WALL_LEFT };
const s32 PlayerBase::horizontalKeysUnitDirection[4] = { 0, 1, -1, -1 };

const FxRect PlayerBase::defaultBoundingBox = { 0, FX32(8), FX32(15), FX32(15) };

const fx32 PlayerBase::walkSpeedJumpModifier[16] = {
    0, 0, FX32(0.125), FX32(0.25),
    FX32(0.25), FX32(0.25), FX32(0.28125), FX32(0.28125),
    FX32(0.28125), FX32(0.28125), FX32(0.28125), FX32(0.28125),
    FX32(0.28125), FX32(0.28125), FX32(0.28125), FX32(0.28125)
};

const PlayerBase::Constants PlayerBase::constantsMini = {
    FX32(0.625),                                        // scale
    FX32(1.5), FX32(2.25), FX32(3), FX32(4.5),          // walking and dashing
    FX32(1.125), FX32(2.25), FX32(0.5625),              // in water
    FX32(3.65625), FX32(3), FX32(3.5), FX32(2),         // jumps
    FX32(2.25), FX32(8),
    FX32(1), FX32(1)                                    // width, height
};

const PlayerBase::Constants PlayerBase::constantsSmall = {
    FX32(1),
    FX32(1.5), FX32(2.25), FX32(3), FX32(4.5),
    FX32(1.125), FX32(2.25), FX32(0.5625),
    FX32(3.65625), FX32(3), FX32(3.5), FX32(2),
    FX32(2.25), FX32(16),
    FX32(1.125), FX32(1.125)
};

const PlayerBase::Constants PlayerBase::constantsSuper = {
    FX32(2),
    FX32(1.5), FX32(2.25), FX32(3), FX32(4.5),
    FX32(1.125), FX32(2.25), FX32(0.5625),
    FX32(3.65625), FX32(3), FX32(3.5), FX32(2),
    FX32(2.25), FX32(32),
    FX32(1), FX32(1)
};

const PlayerBase::Constants PlayerBase::constantsMega = {
    FX32(7),
    FX32(3), FX32(4), FX32(5), FX32(4.5),
    FX32(2.1), FX32(4.5), FX32(1.125),
    FX32(7), FX32(3), FX32(6), FX32(4),
    FX32(2.25), FX32(128),
    FX32(1), FX32(1)
};

const PlayerBase::Accelerations PlayerBase::accelerations = {
    0x90, 0xB0, 0x80, 0x60,
    0x300, 0x180, 0x140, 0x180,
    { 0x90, 0xB0, 0x80, 0x60 },
    0x120,
    0x10, 0x70, 0x40,
    0x180, 0x300, 0x300
};

bool PlayerBase::trySwitchPowerupDirect(PowerupState powerup)
{
    return false;
}

bool PlayerBase::bury()
{
    return false;
}

void PlayerBase::setJumpTables(u8 higherJump)
{
}

bool PlayerBase::paralyze()
{
    return false;
}

bool PlayerBase::isControllable()
{
    switch (constrainedMovement) {
    case CONSTRAINED_NONE:
    case CONSTRAINED_PUSHING:
    case CONSTRAINED_POLE:
    case CONSTRAINED_TORNADO:
        if (!transitioningFlag)
            return true;
        break;
    case CONSTRAINED_CARRIED:
    case CONSTRAINED_SHOCKED:
    case CONSTRAINED_DAMAGED:
    default:
        break;
    }
    return false;
}

bool PlayerBase::doLightningShock()
{
    return false;
}

void PlayerBase::enterPipeDown(const Vec3& pipePosition)
{
}

void PlayerBase::leaveCannon(const Vec3& cannonPosition)
{
}

void PlayerBase::enterCannon(const Vec3& cannonPosition)
{
}

bool PlayerBase::getCannonTrigger()
{
    return false;
}

bool PlayerBase::virt58()
{
    return false;
}

bool PlayerBase::virt57()
{
    return false;
}

bool PlayerBase::getDoorTrigger()
{
    return false;
}

void PlayerBase::setSpinBlock(fx32 positionX, s16 angle)
{
}

void PlayerBase::doDoorTransition(const Vec3& doorPosition)
{
}

void PlayerBase::doWarpZoneTransition()
{
}

Vec3 PlayerBase::getHandsPosition()
{
    const MtxFx43& hand = model.nodeTransforms.rightWrist;
    return Vec3(hand.m[3][0], hand.m[3][1], hand.m[3][2]);
}

void PlayerBase::setVictoryTarget(fx32 x, fx32 y, fx32 z)
{
}

void PlayerBase::doVictoryTransition(u32 playerID)
{
}

s32 PlayerBase::doTurntableTransition()
{
    return -1;
}

s32 PlayerBase::doTurntableTurnTransition(fx32 x)
{
    return -1;
}

void PlayerBase::setPerspectiveTransform(fx32 scale, const Vec3s& rotation, const Vec3& position)
{
}

bool PlayerBase::leaveTransition()
{
    return true;
}

bool PlayerBase::tryEnterTransition(bool visible)
{
    return false;
}

bool PlayerBase::stomp()
{
    return false;
}

void PlayerBase::updatePosition(const Vec3& position, s16 rotationY, u8 direction)
{
}

void PlayerBase::updateCollision(bool damagePlayer)
{
}

bool PlayerBase::trySlide()
{
    return false;
}

bool PlayerBase::isNotClimbing()
{
    return false;
}

bool PlayerBase::virt39()
{
    return false;
}

bool PlayerBase::grabPendulum()
{
    return false;
}

bool PlayerBase::shootFromCannon(StageActor& cannon, fx32 velocity, s16 angle, s16 direction, u32 worldCannon,
                                 u32 straight, s16 straightFrames)
{
    return false;
}

bool PlayerBase::waitInCannon(StageActor& cannon, const Vec3& position, s16 angleX, s16 angleY)
{
    return false;
}

bool PlayerBase::dropFromCeiling()
{
    return false;
}

bool PlayerBase::hangToCeiling(StageActor& actor)
{
    return false;
}

bool PlayerBase::dropMiniFromCeiling()
{
    return false;
}

bool PlayerBase::hangMiniToCeiling(StageActor& actor)
{
    return false;
}

bool PlayerBase::carry(StageActor& actor)
{
    return false;
}

bool PlayerBase::doBump(const Vec2& velocity)
{
    return false;
}

bool PlayerBase::doPlayerBump(const Vec2& velocity, bool groundPounded)
{
    return false;
}

bool PlayerBase::tryPlayerBump(const Vec2& velocity)
{
    return false;
}

bool PlayerBase::tryBump(const Vec2& velocity)
{
    return false;
}

bool PlayerBase::tryCrouch()
{
    return false;
}

bool PlayerBase::dealDamage(StageActor& actor, fx32 velocityX, fx32 velocityY, PlayerDamageType type)
{
    return false;
}

bool PlayerBase::doTornadoWhirl()
{
    return false;
}

bool PlayerBase::doBounceWhirl()
{
    return false;
}

bool PlayerBase::doSpinJump(fx32 force)
{
    return false;
}

bool PlayerBase::doJumpEx(fx32 force, u16 duration, u8 lockHorizontalDuration, bool playSFX, bool noConsecutive, s8 variation)
{
    return false;
}

bool PlayerBase::doJump(fx32 force, u16 duration, bool playSFX, bool noConsecutive, s8 variation)
{
    return false;
}

void PlayerBase::unfreezeStage()
{
    Stage::requests |= Stage::REQUEST_UNLOCK_PLAYER_0;
    signalUnlocked();
}

void PlayerBase::freezeStage()
{
    if (!(Game::flags & Game::FLAG_SINGLE_PLAYER))
        return;
    Stage::requests |= Stage::REQUEST_LOCK_PLAYER_0;
    signalLocked();
}

void PlayerBase::signalUnlocked()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::players[i];
        if (player != NULL && player->linkedPlayerID != linkedPlayerID)
            player->updateLocked = false;
    }
}

void PlayerBase::signalLocked()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        Player* player = Game::players[i];
        if (player != NULL && player->linkedPlayerID != linkedPlayerID)
            player->updateLocked = true;
    }
}

// What the player has in the next area or stage: a mega player is only super again on the map.
void PlayerBase::saveCurrentPowerup() const
{
    switch (currentPowerup) {
    case POWERUP_SMALL:
    case POWERUP_SUPER:
    case POWERUP_FIRE:
    case POWERUP_MINI:
    case POWERUP_SHELL:
        Game::setPlayerPowerup(linkedPlayerID, currentPowerup);
        return;
    case POWERUP_MEGA:
        if (!(Stage::status & Stage::STATUS_LEAVING)) {
            Game::setPlayerPowerup(linkedPlayerID, currentPowerup);
            return;
        }
        break;
    }
    Game::setPlayerPowerup(linkedPlayerID, POWERUP_SUPER);
}

s16 PlayerBase::getDirectionalRotation(u8 direction) const
{
    switch (currentPowerup) {
    case POWERUP_MEGA:
        return megaDirectionalRotationY[direction];
    case POWERUP_SHELL:
        if (subActionFlag & SUB_ACTION_CARRYING)
            return directionalRotationY[direction];
        return shellDirectionalRotationY[direction];
    }
    return directionalRotationY[direction];
}

PlayerBase::~PlayerBase()
{
}

PlayerBase::PlayerBase()
{
    actorType = ACTOR_PLAYER;
    actorCategory = ACTOR_CATEGORY(actorType);
    characterID = (settings & 0xF0) >> 4;
    transitioningFlag = false;
    s8 id = settings & 0xF;
    linkPlayer(id);
    playerID = id;
    collisionMgr.playerID = id;
    updateLocked = false;
}
