// ov010
#include "Player/Player.hpp"
#include "Game/Entrance.hpp"
#include "Game/Stage.hpp"
#include "Player/PlayerAnimations.hpp"

// Steps that several transitions share: through pipes and with a jump.

#define TO_FX32(x) ((x) << 12)

// Straight to the next bend of the pipe, 2 pixels a frame.
inline void Player::stepToPipeNode(const StagePathNode& node)
{
    Vec2 way(TO_FX32(node.x) - position.x, TO_FX32(-node.y) - position.y);
    fx32 length = way.length() & ~0xFFF;
    connectedPipeLength = length >> 13;
    fx32 stepY = FX_Div(way.y, length) * 2;
    connectedPipeStep.x = FX_Div(way.x, length) * 2;
    connectedPipeStep.y = stepY;
}

// The nodes' flags say how it is turned: they come back in targetDirection.
bool Player::transitUpdateConnectedPipe(u16& targetDirection)
{
    u8 reverse = Entrance::connectedPipeReversePath[linkedPlayerID];
    const StagePath* path = Stage::getPath(Entrance::connectedPipePath[linkedPlayerID]);
    const StagePathNode* node = &Stage::stageBlocks.pathNodes[path->nodeOffset + connectedPipeNodeID];
    targetDirection = node->flags;
    connectedPipeLength--;
    if (connectedPipeLength >= 0) {
        position.x += connectedPipeStep.x;
        position.y += connectedPipeStep.y;
        return false;
    }

    position.x = TO_FX32(node->x);
    position.y = TO_FX32(-node->y);
    if (reverse == true) {
        connectedPipeNodeID--;
        if (connectedPipeNodeID < 0)
            return true;
    } else {
        connectedPipeNodeID++;
        if (connectedPipeNodeID >= path->nodeCount)
            return true;
    }
    node = &Stage::stageBlocks.pathNodes[path->nodeOffset + connectedPipeNodeID];
    targetDirection = node->flags;
    stepToPipeNode(*node);
    return false;
}

void Player::transitBeginConnectedPipe()
{
    u8 reverse = Entrance::connectedPipeReversePath[linkedPlayerID];
    const StagePath* path = Stage::getPath(Entrance::connectedPipePath[linkedPlayerID]);
    connectedPipeNodeID = reverse == true ? path->nodeCount - 2 : 1;
    stepToPipeNode(Stage::stageBlocks.pathNodes[path->nodeOffset + connectedPipeNodeID]);
}

// To the entrance's height plus target.
bool Player::transitAdjustPipePositionY(fx32 step, fx32 target)
{
    fx32 goal = entrancePosition.y + target;
    if (position.y < goal) {
        position.y += step;
        if (position.y < goal)
            return false;
        position.y = goal;
    } else if (position.y > goal) {
        position.y -= step;
        if (position.y > goal)
            return false;
        position.y = goal;
    }
    return true;
}

// Not farther from the entrance's middle than target.
bool Player::transitAdjustPipePositionX(fx32 step, fx32 target)
{
    fx32 left = entrancePosition.x - target;
    fx32 right = entrancePosition.x + target;
    if (position.x < left) {
        position.x += step;
        if (position.x < left)
            return false;
        position.x = left;
    } else if (position.x > right) {
        position.x -= step;
        if (position.x > right)
            return false;
        position.x = right;
    }
    return true;
}

bool Player::transitAdjustPipePositionX(fx32 step)
{
    if (position.x < entrancePosition.x) {
        position.x += step;
        if (position.x < entrancePosition.x)
            return false;
        position.x = entrancePosition.x;
    } else if (position.x > entrancePosition.x) {
        position.x -= step;
        if (position.x > entrancePosition.x)
            return false;
        position.x = entrancePosition.x;
    }
    return true;
}

void Player::cutsceneBeginIdlePose()
{
    setAnimation(ANIM_WAIT, true, FRAME_RESTART, FX32(0.5), 0);
    velocity.y = 0;
    velH = 0;
    targetVelH = 0;
    targetVelV = 0;
}

// True once it falls.
bool Player::transitUpdateJump(bool touchGround)
{
    updateTallJumpGravity();
    updateVelocityClamped();
    applyVelocity();
    if (touchGround)
        collisionMgr.updatePlayerGroundCollision();
    return velocity.y < 0;
}

void Player::transitSpawnJump()
{
    velH = FX32(0.5);
    targetVelH = FX32(0.5);
    transitJump(FX32(5));
}

void Player::transitJump(fx32 jumpVelocity)
{
    setAnimation(ANIM_JUMP, false, FRAME_RESTART, FX32(0.5), 0);
    velocity.y = jumpVelocity;
    targetVelV = FX32(-4);
    updateTallJumpGravity();
}

bool Player::transitTurn()
{
    return Math::lerp(rotation.y, transitRotation, 0x100, 0x1000, 0x800) == 0;
}
