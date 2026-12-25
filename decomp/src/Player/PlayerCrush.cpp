// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Sound/SNDInternal.hpp"

// Between something solid that moves and a wall, the ground or the ceiling.

bool Player::crushRightWall()
{
    if (crushMegaRightWall())
        return true;
    if (powerupSwitchStep == 0) {
        if (collisionFlag & TOUCHES_WALL_RIGHT && damage(NULL, 0, 0, DAMAGE_DEATH))
            return true;
        if (position.x >= Stage::scrollLimitRight[linkedPlayerID])
            return damage(NULL, 0, 0, DAMAGE_DEATH);
    }
    return false;
}

bool Player::crushMegaRightWall()
{
    if (powerupSwitchStep == 0 && collisionFlag & TOUCHES_WALL_RIGHT)
        return tryDisableMegaPower();
    return false;
}

bool Player::crushLeftWall()
{
    if (crushMegaLeftWall())
        return true;
    if (powerupSwitchStep == 0) {
        if (collisionFlag & TOUCHES_WALL_LEFT && damage(NULL, 0, 0, DAMAGE_DEATH))
            return true;
        if (position.x <= Stage::scrollLimitLeft[linkedPlayerID])
            return damage(NULL, 0, 0, DAMAGE_DEATH);
    }
    return false;
}

bool Player::crushMegaLeftWall()
{
    if (powerupSwitchStep == 0 && collisionFlag & TOUCHES_WALL_LEFT)
        return tryDisableMegaPower();
    return false;
}

bool Player::crushGround()
{
    if (crushMegaGround())
        return true;
    if (powerupSwitchStep == 0) {
        if (!(collisionFlag & TOUCHES_GROUND))
            return true;
        return damage(NULL, 0, FX32(4), DAMAGE_HIT);
    }
    return false;
}

bool Player::crushMegaGround()
{
    if (powerupSwitchStep == 0 && collisionFlag & TOUCHES_GROUND)
        return tryDisableMegaPower();
    return false;
}

bool Player::crushCeiling()
{
    if (crushMegaCeiling())
        return true;
    if (powerupSwitchStep == 0 && collisionFlag & TOUCHES_CEILING && !(environmentFlag & ENVIRONMENT_DESTROYED_CEILING))
        return damage(NULL, 0, FX32(4), DAMAGE_HIT);
    return false;
}

bool Player::crushMegaCeiling()
{
    if (powerupSwitchStep == 0 && collisionFlag & TOUCHES_CEILING && !(environmentFlag & ENVIRONMENT_DESTROYED_CEILING))
        return tryDisableMegaPower();
    return false;
}

void Player::disableMegaPower()
{
    Game::playerMegaTimer[linkedPlayerID] = 0;
    if (!isLocal())
        return;
    if (Game::playerStarmanTimer[linkedPlayerID] <= 60) {
        disableInvincibility();
        diffuse.set(GFX::diffuseColor);
        ambient.set(GFX::ambientColor);
    } else {
        enableInvincibility(BGM_MUTEKI);
    }
}

bool Player::tryDisableMegaPower()
{
    if (!isMega())
        return false;
    disableMegaPower();
    return true;
}
