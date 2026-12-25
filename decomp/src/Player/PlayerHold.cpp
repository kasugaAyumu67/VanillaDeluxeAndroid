// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"

// What others make the player do: hang on them, sit in them, carry them.

bool Player::shootFromCannon(StageActor& cannon, fx32 velocity, s16 angle, s16 direction, u32 worldCannon,
                             u32 straight, s16 straightFrames)
{
    if (mainState == &Player::waitCannonState) {
        ShootCannonArg arg;
        arg.velocity = velocity;
        arg.straight = straight;
        arg.angle = 0x4000 - angle;
        arg.direction = direction;
        arg.straightFrames = straightFrames;
        setLinkedActor(NULL);
        if (worldCannon)
            transitWorldCannon(&arg);
        else
            switchMainState(&Player::shootCannonState, &arg);
        return true;
    }
    return false;
}

// It looks out of the barrel, 8 units from where that turns.
void Player::updateCannonTransform(const Vec3& position, s16 angleX, s16 angleY)
{
    rotation.x = 0x4000 - angleX;
    rotation.y = angleY;
    fx32 forward = FX_Mul(FX32(8), FX_Sin(rotation.x));
    fx32 up = FX_Mul(FX32(-8), FX_Cos(rotation.x));
    this->position.x = position.x + FX_Mul(forward, FX_Sin(rotation.y));
    this->position.y = position.y + up;
    this->position.z = position.z + FX_Mul(forward, FX_Cos(rotation.y));
}

bool Player::waitInCannon(StageActor& cannon, const Vec3& position, s16 angleX, s16 angleY)
{
    if (isHoldingActor()) {
        if (linkedActor == &cannon) {
            updateCannonTransform(position, angleX, angleY);
            return true;
        }
        return false;
    }
    spinState.position = position;
    updateCannonTransform(position, angleX, angleY);
    switchMainState(&Player::waitCannonState, NULL);
    setLinkedActor(&cannon);
    return true;
}

bool Player::dropFromCeiling()
{
    if (mainState == &Player::hangState) {
        setLinkedActor(NULL);
        switchMainState(&Player::jumpState, NULL);
        return true;
    }
    return false;
}

bool Player::hangToCeiling(StageActor& actor)
{
    if (!isHoldingActor()) {
        switchMainState(&Player::hangState, NULL);
        setLinkedActor(&actor);
        return true;
    }
    return false;
}

bool Player::dropMiniFromCeiling()
{
    if (mainState == &Player::hangMiniState) {
        setLinkedActor(NULL);
        switchMainState(&Player::jumpState, NULL);
        return true;
    }
    return false;
}

bool Player::hangMiniToCeiling(StageActor& actor)
{
    if (isMini() && !isHoldingActor()) {
        switchMainState(&Player::hangMiniState, NULL);
        setLinkedActor(&actor);
        return true;
    }
    return false;
}

bool Player::carry(StageActor& actor)
{
    if (&actor == NULL)
        return false;
    if (isMega() || isMini())
        return false;

    if (actor.actorType == ACTOR_PLAYER) {
        Player& other = (Player&)actor;
        if (other.constrainedMovement != CONSTRAINED_NONE && other.constrainedMovement != CONSTRAINED_PUSHING)
            return false;
        if (constrainedMovement != CONSTRAINED_NONE && constrainedMovement != CONSTRAINED_PUSHING)
            return false;
        if (isHoldingActor())
            return false;
        if (mainState == &Player::idleState || mainState == &Player::pushState || mainState == &Player::jumpState) {
            u32 wants = Game::holdKeyMode == Game::HOLD_MODE_3 ? carryKeyTimer : getActionKeysHeld();
            if (wants) {
                startCarrying(actor, false);
                return true;
            }
        }
        return false;
    }

    if (isHoldingActor())
        return false;
    if (mainState == &Player::swimState) {
        if (actor.carryWeight == CARRY_HEAVY)
            return false;
        if (getCarryKeysHeld()) {
            startCarrying(actor, false);
            return true;
        }
    } else if (mainState == &Player::idleState || mainState == &Player::pushState || mainState == &Player::jumpState) {
        if (getCarryKeysHeld()) {
            startCarrying(actor, false);
            return true;
        }
    }
    return false;
}
