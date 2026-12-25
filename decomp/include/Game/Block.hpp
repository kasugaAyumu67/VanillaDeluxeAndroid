#pragma once

#include "Physics/CollisionMgr.hpp"
#include "Physics/Pipe.hpp"

// What becomes of the blocks and pipes that somebody hits. x and y are the block's top left corner.
namespace Block {

enum Kind {
    QUESTION,
    BRICK,
    BREAKABLE           // TILE_BREAKABLE
};

enum HitDirection {     // the way the one who hits it moves
    RIGHTWARDS,
    LEFTWARDS,
    UPWARDS,
    DOWNWARDS
};

// It is gone at once, with what was in it. id: the low byte of its tile type.
bool destroy(fx32 x, fx32 y, s32 id, s32 kind, u8 direction, s32 playerID, u8 actorType);

// It bounces and what is in it comes out; bricks break unless small. false when nothing is left of it.
bool hit(fx32 x, fx32 y, s32 id, s32 kind, u8 direction, u8 small, s32 playerID, u32 actorType);

void hitCoin(fx32 x, fx32 y, s32 playerID);         // from below: it flies up
void dropDonut(fx32 x, fx32 y, s32 id);             // the block starts to shake and falls

// The pieces that fly off a block, with the sound and points for the player; what is left can still hit who stands on top.
void spawnDebris(fx32 x, fx32 y, s32 direction, s32 kind, u32 actorType, s8 playerID, u16 pieces);

}
