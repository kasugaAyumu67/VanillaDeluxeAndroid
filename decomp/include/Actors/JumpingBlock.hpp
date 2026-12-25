#pragma once

#include "Actors/HitBlock.hpp"

// What the blocks that jump by themselves when they are hit have in common, instead of making a HitBlock:
// RouletteBlock, SpikedBlock and EventBlock.

#define BLOCK_JUMP_SPEED FX32(2)            // the fastest, too
#define BLOCK_JUMP_GRAVITY FX32(0.25)
#define BLOCK_JUMP_SCALE FX32(1.28125)
#define BLOCK_JUMP_SCALE_STEP FX32(0.03125)

// Up to its largest size or back to its own.
inline void stretchBlock(HitBlockBase& block, bool grows, fx32 step)
{
    if (grows) {
        block.spriteScale.x += step;
        if (block.spriteScale.x >= BLOCK_JUMP_SCALE)
            block.spriteScale.x = BLOCK_JUMP_SCALE;
    } else {
        block.spriteScale.x -= step;
        if (block.spriteScale.x <= FX32(1))
            block.spriteScale.x = FX32(1);
    }
    block.spriteScale.y = block.spriteScale.x;
}

// A frame of the jump of one that was hit from below.
inline void moveBlockUp(HitBlockBase& block)
{
    block.velocity.y -= BLOCK_JUMP_GRAVITY;
    if (block.velocity.y <= -BLOCK_JUMP_SPEED)
        block.velocity.y = -BLOCK_JUMP_SPEED;
    stretchBlock(block, block.velocity.y > 0, BLOCK_JUMP_SCALE_STEP);
    block.applyVelocity();
}

// And of one that was hit from above. It only gets bigger on its way back.
inline void moveBlockDown(HitBlockBase& block)
{
    block.velocity.y += BLOCK_JUMP_GRAVITY;
    if (block.velocity.y >= BLOCK_JUMP_SPEED)
        block.velocity.y = BLOCK_JUMP_SPEED;
    stretchBlock(block, block.velocity.y > 0, BLOCK_JUMP_SCALE_STEP);
    block.applyVelocity();
}

// Back in its place.
inline void restBlock(HitBlockBase& block)
{
    block.position.y = block.restY;
    block.playersThrown[0] = false;
    block.playersThrown[1] = false;
    block.spriteScale.x = FX32(1);
    block.spriteScale.y = FX32(1);
}

// The callbacks note who touches it in each frame anew.
inline void forgetHits(HitBlockBase& block)
{
    block.knocksOff = false;
    block.hit = HitBlockBase::HIT_NONE;
    block.playersOnTop[0] = -1;
    block.playersOnTop[1] = -1;
    block.playersBelow[0] = -1;
    block.playersBelow[1] = -1;
}

inline void forgetMegaHits(HitBlockBase& block)
{
    block.megaPlayers[0] = -1;
    block.megaPlayers[1] = -1;
    block.megaHit = false;
}

// playerID stays as it is when nobody touches it there. touching: playersOnTop, playersBelow...
inline void noteToucher(s8& playerID, const s8 (&touching)[Game::PLAYER_MAX])
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (touching[i] != -1)
            playerID = touching[i];
    }
}

// The direction of the last mega player that touches it.
inline u8 noteMegaHit(const HitBlockBase& block, s8& playerID)
{
    u8 direction;                           // the game doesn't set it: there is always one after megaHit
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (block.megaPlayers[i] != -1) {
            playerID = block.megaPlayers[i];
            direction = block.megaDirections[i];
        }
    }
    return direction;
}
