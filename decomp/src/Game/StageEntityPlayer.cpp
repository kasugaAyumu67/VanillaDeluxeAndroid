// ov000
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Physics/Pipe.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

const u8 StageEntity::stageBeatenPointsEffects[10] = { 3, 4, 5, 6, 7, 8, 8, 8, 8, 9 };
const u8 StageEntity::regularPointsEffects[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
const u8 StageEntity::enhancedPointsEffects[10] = { 4, 4, 5, 6, 7, 8, 8, 8, 8, 8 };
const fx32 StageEntity::pointsHeights[6] = { FX32(24), FX32(40), FX32(40), FX32(120), FX32(18), FX32(40) };
const s32 StageEntity::stageBeatenPoints[10] = { 800, 1000, 2000, 4000, 8000, 0, 0, 0, 0, 10 };
const s32 StageEntity::regularPoints[10] = { 100, 200, 400, 800, 1000, 2000, 4000, 8000, 0, 10 };
const fx32 StageEntity::stompDepths[2][5] = {
    { FX32(2), FX32(7), FX32(10), FX32(14), FX32(4) },      // on the way up
    { FX32(8), FX32(7), FX32(10), FX32(14), FX32(4) }
};
const s32 StageEntity::enhancedPoints[10] = { 1000, 1000, 2000, 4000, 8000 };

u8 StageEntity::stompGraceTimer;

bool Pipe::spawnPiece(fx32 x, fx32 y, u16 piece, u8 length, u8 pushLength, u8 direction, s8 playerID)
{
    Vec3 place(x, y, 0);
    u32 settings = length | pushLength << 8 | piece << 16 | direction << 28 | playerID << 31;
    return Actor::spawnActor(0xD3, settings, &place, NULL, NULL, NULL) != NULL;
}

u32 StageEntity::getRandom()
{
    return Net::getRandom();
}

bool StageEntity::tryAttachToPlayerHands(fx32 z, fx32 y, fx32 x)
{
    if (updateStateID != UPDATE_CARRIED || linkedPlayerID == -1 || carriedAction & CARRIED_RELEASE)
        return false;
    attachToPlayerHands(z, y, x);
    return true;
}

void StageEntity::attachToPlayerHands(fx32 z, fx32 y, fx32 x)
{
    if (linkedPlayerID == -1)
        return;
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 hands = player.getHandsPosition();
    hands.x &= Game::wrapX;
    Game::modelMatrix = player.handsMatrix;
    MTX::translate(Game::modelMatrix, x, y, z);
    position.x = hands.x + Game::modelMatrix.m[3][0];
    position.y = hands.y + Game::modelMatrix.m[3][1];
    position.z = hands.z + Game::modelMatrix.m[3][2];
    rotation.y = player.rotation.y;
}

u32 StageEntity::updateSolidActiveCollider(u32 push, u32 flags, u8 playerID)
{
    const SimplePlayerCollision& collision = simplePlayerCollision[playerID];
    if (collision.player == NULL)
        return 0;
    Player& player = *collision.player;
    fx32 dx = collision.dx;
    fx32 dy = collision.dy;
    const FxRect& box = activeCollider.config.rect;
    fx32 left = position.x + box.x - box.halfWidth;
    fx32 right = position.x + box.x + box.halfWidth;
    fx32 bottom = position.y + box.y - box.halfHeight;
    fx32 top = position.y + box.y + box.halfHeight;
    const FxRect& playerBox = player.activeCollider.config.rect;
    fx32 playerX = player.position.x + playerBox.x;
    fx32 playerY = player.position.y + playerBox.y;

    // Whether the player's middle is next to it, or above or below it.
    bool beside = playerY > bottom && playerY < top;
    bool inColumn = playerX > left && playerX < right;
    if (!beside && !inColumn) {     // at a corner
        if (MATH_ABS(dx) < MATH_ABS(dy))
            beside = true;
        else
            inColumn = true;
        fx32 feet = playerY - playerBox.halfHeight;
        if (feet > bottom && feet < top && player.velocity.y > 0) {
            beside = true;
            inColumn = false;
        }
    }

    u32 sides = 0;
    if (inColumn && dy != 0) {
        if (dy > 0) {
            if (player.velocity.y > 0) {
                if (!(flags & SOLID_NOT_BELOW))
                    player.position.y -= dy * 2;
                beside = false;
                player.velocity.y = FX32(-2);
            }
            sides |= SOLID_BELOW;
        } else {
            if (player.velocity.y < 0) {
                if (!(flags & SOLID_NOT_ABOVE))
                    player.position.y += MATH_ABS(dy * 2);
                beside = false;
                player.velocity.y = 0;
            }
            sides |= SOLID_ABOVE;
        }
    }
    if (beside) {
        if (!(flags & SOLID_NOT_SIDES)) {
            if (push)
                player.pushingHorizontalWarp(-dx * 2);
            else
                player.limitedHorizontalWarp(-dx * 2);
            if ((dx < 0 && player.velocity.x < 0) || (dx > 0 && player.velocity.x > 0)) {
                player.velH = 0;
                player.velocity.x = 0;
            }
        }
        sides |= dx > 0 ? SOLID_LEFT : SOLID_RIGHT;
    }
    return sides;
}

bool StageEntity::isPlayerStomping(ActiveCollider& collider, Player& player, bool allowClippedJump) const
{
    fx32 distance = collider.intersectionDistY[GROUP_PLAYER];
    bool falling = player.velocity.y <= 0;
    if (kickedInWall)
        return !(player.collisionFlag & Player::TOUCHES_GROUND) && player.position.y + FX32(10) > position.y;
    if (!allowClippedJump && !falling)
        return false;
    if (stompGraceTimer != 0)
        falling = true;
    return distance < 0 && -distance * 2 < stompDepths[falling][stompTriggerHeight];
}

void StageEntity::onPlayerStomp(Player& player, fx32 jumpVelocity, bool noPoints)
{
    if (jumpVelocity != 0)
        doPlayerJump(player, jumpVelocity);
    if (kickedInWall && player.velocity.y > 0)
        return;
    if (!noPoints) {
        s32 combo = player.cycleStandardScoreCombo();
        if (scoreType == SCORE_REGULAR)
            getScorePointsRegular(combo, 0, FX32(24), activeCollider.collidedPlayerID);
        else if (scoreType == SCORE_ENHANCED)
            getScorePointsEnhanced(combo, 0, FX32(24), activeCollider.collidedPlayerID);
    }
    playStompSFX();
}

void StageEntity::doPlayerJump(Player& player, fx32 velocity)
{
    fx32 force = velocity + player.constants->jumpVelocity;
    if (player.isMini())
        force = FX_Mul(force, FX32(0.8125));
    else if (player.getHigherJump())
        force = FX_Mul(force, FX32(0.84375));
    if (player.actionFlag & Player::ACTION_SPINNING) {
        Vec3 place = player.position;
        place.z = FX32(512);
        Particle::Handler::createParticle(0xF5, place);
        Particle::Handler::createParticle(0xF6, place);
        Particle::Handler::createParticle(0xF7, place);
    }
    player.doJump(force, 0, false, true, player.scoreJumpVariation);
    stompGraceTimer = 4;
}

PlayerStompType StageEntity::updatePlayerStomp(ActiveCollider& collider, fx32 jumpVelocity, bool allowClippedJump,
                                               bool noPoints)
{
    if (!(collider.collidedGroups & AC_BIT(GROUP_PLAYER)))
        return STOMP_NONE;
    Player& player = *collider.getPlayer();
    if (player.isMini()) {
        if (player.actionFlag & Player::ACTION_GROUND_POUNDING) {
            if (jumpVelocity != 0) {
                onPlayerStomp(player, jumpVelocity, noPoints);
                playStompSFX();
            }
            return STOMP_NORMAL;
        }
        if (!isPlayerStomping(collider, player, allowClippedJump))
            return STOMP_NONE;
        if (jumpVelocity != 0) {
            doPlayerJump(player, jumpVelocity);
            playStompSFX();
        }
        return STOMP_MINI;
    }
    if (!isPlayerStomping(collider, player, allowClippedJump))
        return STOMP_NONE;
    onPlayerStomp(player, jumpVelocity, noPoints);
    return STOMP_NORMAL;
}

void StageEntity::getScorePointsStageBeaten(u32 type, fx32 x, fx32 y, s32 playerID) const
{
    Vec3 place(0, 0, 0);
    place.x = x + position.x;
    place.y = y + position.y;
    getScorePointsStageBeaten(place, type, playerID);
}

void StageEntity::getScorePointsStageBeaten(const Vec3& position, u32 type, s32 playerID)
{
    if (playerID == -1)
        return;
    Effects::spawn(stageBeatenPointsEffects[type], position, playerID);
    if (type >= ENHANCED_ONE_UP) {
        SND::playSFX(SFX_ONE_UP, &position);
        Game::gainPlayerLife(playerID);
    } else {
        Game::addPlayerScore(playerID, stageBeatenPoints[type]);
    }
}

void StageEntity::getScorePointsEnhanced(u32 type, fx32 x, fx32 y, s32 playerID) const
{
    Vec3 place(0, 0, 0);
    place.x = x + position.x;
    place.y = y + position.y;
    getScorePointsEnhanced(place, type, playerID);
}

void StageEntity::getScorePointsEnhanced(const Vec3& position, u32 type, s32 playerID)
{
    if (playerID == -1)
        return;
    Effects::spawn(enhancedPointsEffects[type], position, playerID);
    if (type >= ENHANCED_ONE_UP) {
        SND::playSFX(SFX_ONE_UP, &position);
        Game::gainPlayerLife(playerID);
    } else {
        Game::addPlayerScore(playerID, enhancedPoints[type]);
    }
}

void StageEntity::spawnRedCoinNumber(const Vec3& position, u32 coins, s32 playerID)
{
    Effects::spawn(Effects::EFFECT_RED_COINS, position, 0, 0, playerID, coins);
}

void StageEntity::getCollectablePoints(u32 type, s32 playerID)
{
    Player& player = *Game::getPlayer(playerID);
    Vec3 place = player.getHeadPosition();
    place.y = player.position.y + pointsHeights[player.runtimePowerup];
    getScorePointsRegular(Vec3(place.x, place.y, 0), type, playerID);
}

void StageEntity::getScorePointsRegular(u32 type, fx32 x, fx32 y, s32 playerID) const
{
    if (Game::getPlayerCount() == 2)
        return;
    Vec3 place(0, 0, 0);
    place.x = x + position.x;
    place.y = y + position.y;
    getScorePointsRegular(place, type, playerID);
}

void StageEntity::getScorePointsRegular(const Vec3& position, u32 type, s32 playerID)
{
    if (Game::getPlayerCount() == 2 || playerID == -1)
        return;
    Effects::spawn(regularPointsEffects[type], position, playerID);
    if (type == REGULAR_ONE_UP) {
        SND::playSFX(SFX_ONE_UP, &position);
        Game::gainPlayerLife(playerID);
    } else {
        Game::addPlayerScore(playerID, regularPoints[type]);
    }
}

u8 StageEntity::getVerticalDirectionToPlayer(const Vec3& position) const
{
    s32 dy;
    getClosestPlayerFunction(position.x >> 12, position.y >> 12, NULL, &dy);
    return getDirectionOf(dy);
}

u8 StageEntity::getHorizontalDirectionToPlayer(const Vec3& position) const
{
    s32 dx;
    getClosestPlayerFunction(position.x >> 12, position.y >> 12, &dx, NULL);
    return getDirectionOf(dx);
}

bool StageEntity::skipRender()
{
    if (forceRender || updateStateID == UPDATE_CARRIED)
        return false;
    FxRect box = getBoxAround(renderSize);
    return Stage::isOutsideCamera(position, box, Game::localPlayerID);
}

bool StageEntity::destroyInactive(u32 flags)
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    if (collisionMgr.getActorGroundCollision())
        return false;
    FxRect box = getBoxAround(activeSize);
    if ((!(flags & INACTIVE_IN_VIEW) && Stage::isOutsidePlayerRange(position, box, viewID))
        || isOutOfView(position, box, viewID)) {
        if (!(flags & INACTIVE_KEEP)) {
            destroy(permanentDestroy);
            return true;
        }
    }
    return false;
}

bool StageEntity::isOutOfView(const Vec3& position, const FxRect& boundingBox, u8 viewID)
{
    Rectangle<fx32> view;
    if (StageView::get(viewID, &view) == NULL)
        return true;
    fx32 halfWidth = boundingBox.halfWidth + FX32(128);
    fx32 halfHeight = boundingBox.halfHeight + FX32(128);
    fx32 x = position.x + boundingBox.x - halfWidth - view.x;
    fx32 y = -(position.y + boundingBox.y + halfHeight) + view.y;
    fx32 width = halfWidth * 2;
    fx32 height = halfHeight * 2;
    if (!(Stage::requests & Stage::STAGE_WRAPS_AT_FULL_WIDTH) && !Stage::hasSetting(STAGE_WRAP_AROUND)
        && (u32)(x + width) > (u32)(view.width + width))
        return true;
    return (u32)(y + height) > (u32)(view.height + height);
}
