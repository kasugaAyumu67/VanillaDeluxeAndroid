// ov010
#include "Actors/PipePiece.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/Pipe.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum { SFX_PIPE_SHAKES = 0x89 };

enum { SHAKE_TIME = 180, BROKEN_SCORE = 100 };

#define HEAP_SIZE 0x40
#define TILE FX32(16)
#define TILE_SHIFT 16
#define HALF_TILE_SHIFT 15
#define PUSH_SPEED FX32(1)
#define SHAKE_WIDTH FX32(2)
#define SPIN_SPEED 0x800
#define EFFECT_SMALL 0x100

const AcConfig PipePiece::acConfig = {
    { 0, 0, FX32(16), FX32(16) }, GROUP_ENTITY, 7, 2, 0x18, 0, StageEntity::damagePlayerCallback
};
const u16 PipePiece::firstEnds[ENDS_COUNT] = {
    0, 2, 2, 0,
    0, 1, 0, 2, 1, 2, 0, 2, 1,
    0, 1, 0, 0,
    1, 0, 0, 1,
    1, 0, 0, 0
};
const u16 PipePiece::lastEnds[ENDS_COUNT] = {
    2, 0, 2, 0,
    1, 0, 0, 1, 2, 2, 2, 0, 1,
    1, 0, 0, 0,
    0, 1, 0, 1,
    0, 1, 0, 0
};
const ActorProfile PipePiece::profile = { PipePiece::construct, 0xD3, 0x101, NULL };

void PipePiece::onStageBeaten(Player&)
{
    collider.unlink();
    activeCollider.unlink();
    Base::destroy();
}

s32 PipePiece::onDestroy()
{
    collider.unlink();
    activeCollider.unlink();
    return 1;
}

s32 PipePiece::onCreate()
{
    if (!prepareResourcesSafe(HEAP_SIZE, Memory::gameHeapPtr))
        return 0;
    properties = 0x10;
    u32 bits = settings;
    miniFlag = 0;
    length = (u8)bits;
    pushLength = (u8)(bits >> 8);
    color = bits >> 22 & 3;
    piece = bits >> 16 & 0x3F;
    direction = bits >> 28 & 3;
    playerID = bits >> 31;
    start.x = position.x;
    start.y = position.y;
    start.z = position.z;

    fx32 half;
    if ((length & 1) != 0)
        half = (length >> 1 << TILE_SHIFT) + TILE / 2;
    else
        half = length >> 1 << TILE_SHIFT;

    switch (piece) {
    case Pipe::BROKEN_TOP:
    case Pipe::BROKEN_BOTTOM:
    case Pipe::BROKEN_MIDDLE:
    case Pipe::BROKEN_WHOLE:
    case Pipe::VERTICAL_MOUTH_CUT:
    case Pipe::VERTICAL_CUT_MOUTH:
    case Pipe::VERTICAL_MOUTH_MOUTH:
    case Pipe::VERTICAL_TORN_CUT:
    case Pipe::VERTICAL_CUT_TORN:
    case Pipe::VERTICAL_TORN_TORN:
    case Pipe::VERTICAL_MOUTH_TORN:
    case Pipe::VERTICAL_TORN_MOUTH:
    case Pipe::VERTICAL_CUT_CUT:
    case Pipe::PUSHED_TOP:
    case Pipe::PUSHED_BOTTOM:
    case Pipe::PUSHED_WHOLE_DOWN:
    case Pipe::PUSHED_WHOLE_UP:
        position.x += TILE;
        position.y -= half;
        collider.initEx(this, -TILE, half, TILE, -half, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        activeSize.x = activeSize.y = renderSize.x = renderSize.y = half >> 12 << 1;
        break;
    case Pipe::MINI_BROKEN_TOP:
    case Pipe::MINI_BROKEN_BOTTOM:
    case Pipe::MINI_BROKEN_MIDDLE:
    case Pipe::MINI_BROKEN_WHOLE:
    case Pipe::MINI_VERTICAL_MOUTH_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_MOUTH_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_MOUTH_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_CUT:
    case Pipe::MINI_PUSHED_TOP:
    case Pipe::MINI_PUSHED_BOTTOM:
    case Pipe::MINI_PUSHED_WHOLE_DOWN:
    case Pipe::MINI_PUSHED_WHOLE_UP:
        position.x += TILE / 2;
        position.y -= half;
        collider.initEx(this, -TILE / 2, half, TILE / 2, -half, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        miniFlag = EFFECT_SMALL;
        activeSize.x = activeSize.y = renderSize.x = renderSize.y = half >> 12 << 1;
        break;
    case Pipe::HORIZONTAL_CUT_MOUTH:
    case Pipe::HORIZONTAL_MOUTH_CUT:
    case Pipe::HORIZONTAL_MOUTH_MOUTH:
    case Pipe::HORIZONTAL_CUT_CUT:
    case Pipe::PUSHED_RIGHT_END:
    case Pipe::PUSHED_LEFT_END:
    case Pipe::PUSHED_WHOLE_LEFT:
    case Pipe::PUSHED_WHOLE_RIGHT:
        position.x += half;
        position.y -= TILE;
        collider.initEx(this, -half, TILE, half, -TILE, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        activeSize.x = activeSize.y = renderSize.x = renderSize.y = half >> 12 << 1;
        break;
    case Pipe::MINI_HORIZONTAL_CUT_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_MOUTH_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_MOUTH_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_CUT_CUT:
    case Pipe::MINI_PUSHED_RIGHT_END:
    case Pipe::MINI_PUSHED_LEFT_END:
    case Pipe::MINI_PUSHED_WHOLE_LEFT:
    case Pipe::MINI_PUSHED_WHOLE_RIGHT:
        position.x += half;
        position.y -= TILE / 2;
        collider.initEx(this, -half, TILE / 2, half, -TILE / 2, topCallback, bottomCallback, sideCallback, 0, 0, NULL);
        miniFlag = EFFECT_SMALL;
        activeSize.x = activeSize.y = renderSize.x = renderSize.y = half >> 12 << 1;
        break;
    }
    middle.x = position.x;
    middle.y = position.y;
    middle.z = position.z;
    rotation.z = 0;

    u32 flags = 0;
    u16 ends = piece;
    if (ends > Pipe::PUSHED_WHOLE_UP && ends <= Pipe::PUSHED_WHOLE_RIGHT)
        flags = PipeRenderer::HORIZONTAL;
    if (ends > Pipe::PUSHED_WHOLE_RIGHT) {
        if (ends <= Pipe::MINI_PUSHED_WHOLE_UP)
            flags = PipeRenderer::MINI;
        else
            flags = PipeRenderer::MINI | PipeRenderer::HORIZONTAL;
    }
    if (ends >= Pipe::MINI_BROKEN_TOP)
        ends -= Pipe::MINI_BROKEN_TOP;
    pipe.setup(length << TILE_SHIFT, color, flags, firstEnds[ends], lastEnds[ends], false);
    if (piece == Pipe::PUSHED_RIGHT_END || piece == Pipe::MINI_PUSHED_RIGHT_END)
        pipe.fromRight = true;

    shake = 0;
    switch (piece) {
    case Pipe::BROKEN_TOP:
    case Pipe::BROKEN_BOTTOM:
    case Pipe::BROKEN_MIDDLE:
    case Pipe::BROKEN_WHOLE:
    case Pipe::MINI_BROKEN_TOP:
    case Pipe::MINI_BROKEN_BOTTOM:
    case Pipe::MINI_BROKEN_MIDDLE:
    case Pipe::MINI_BROKEN_WHOLE:
        switchState(&PipePiece::flyingState, 0);
        break;
    case Pipe::VERTICAL_MOUTH_CUT:
    case Pipe::VERTICAL_CUT_MOUTH:
    case Pipe::VERTICAL_MOUTH_MOUTH:
    case Pipe::VERTICAL_TORN_CUT:
    case Pipe::VERTICAL_CUT_TORN:
    case Pipe::VERTICAL_TORN_TORN:
    case Pipe::VERTICAL_MOUTH_TORN:
    case Pipe::VERTICAL_TORN_MOUTH:
    case Pipe::VERTICAL_CUT_CUT:
    case Pipe::HORIZONTAL_CUT_MOUTH:
    case Pipe::HORIZONTAL_MOUTH_CUT:
    case Pipe::HORIZONTAL_MOUTH_MOUTH:
    case Pipe::HORIZONTAL_CUT_CUT:
    case Pipe::MINI_VERTICAL_MOUTH_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_MOUTH_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_MOUTH_TORN:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_TORN_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::VERTICAL_CUT_CUT:
    case Pipe::MINI_HORIZONTAL_CUT_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_MOUTH_CUT:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_MOUTH_MOUTH:
    case Pipe::MINI_BROKEN_TOP + Pipe::HORIZONTAL_CUT_CUT:
        collider.link();
        switchState(&PipePiece::shakingState, 0);
        break;
    case Pipe::PUSHED_RIGHT_END:
    case Pipe::PUSHED_LEFT_END:
    case Pipe::PUSHED_WHOLE_LEFT:
    case Pipe::PUSHED_WHOLE_RIGHT:
    case Pipe::MINI_PUSHED_RIGHT_END:
    case Pipe::MINI_PUSHED_LEFT_END:
    case Pipe::MINI_PUSHED_WHOLE_LEFT:
    case Pipe::MINI_PUSHED_WHOLE_RIGHT:
        collider.tileType = TILE_ENTRANCE;
        collider.link();
        collider.optionFlag = Collider::NO_CARRY_SIDEWAYS;
        switchState(&PipePiece::pushedState, 0);
        break;
    case Pipe::PUSHED_TOP:
    case Pipe::PUSHED_BOTTOM:
    case Pipe::PUSHED_WHOLE_DOWN:
    case Pipe::PUSHED_WHOLE_UP:
    case Pipe::MINI_PUSHED_TOP:
    case Pipe::MINI_PUSHED_BOTTOM:
    case Pipe::MINI_PUSHED_WHOLE_DOWN:
    case Pipe::MINI_PUSHED_WHOLE_UP:
        collider.tileType = TILE_ENTRANCE;
        collider.link();
        switchState(&PipePiece::pushedState, 0);
        break;
    }
    return 1;
}

s32 PipePiece::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place = position;
    place.x += shake;
    place.z += FX32(1);
    pipe.render(place, rotation.z);
    return 1;
}

bool PipePiece::updateMain()
{
    (this->*updateFunction)(0);
    return true;
}

bool PipePiece::pushedState(s32)
{
    if (step == 0) {
        pushedTiles = 1;
        moved = 1;
        step++;
        return true;
    }
    if (step == -1) {
        collider.unlink();
        return true;
    }

    fx32 distance;
    switch (direction) {
    case Pipe::PUSH_RIGHT:
        distance = position.x - middle.x;
        break;
    case Pipe::PUSH_LEFT:
        distance = middle.x - position.x;
        break;
    case Pipe::PUSH_DOWN:
        distance = middle.y - position.y;
        break;
    case Pipe::PUSH_UP:
        distance = position.y - middle.y;
        break;
    }
    if (distance >= pushedTiles << HALF_TILE_SHIFT) {
        if ((collider.updateFlag & Collider::GROUND_POUNDED) == 0) {
            u8 left = length - pushedTiles;
            switch (direction) {
            case Pipe::PUSH_RIGHT:
                Pipe::restore(start.x + (pushedTiles << TILE_SHIFT), start.y, left, piece, color);
                break;
            case Pipe::PUSH_LEFT:
                Pipe::restore(start.x - (pushedTiles << TILE_SHIFT), start.y, left, piece, color);
                break;
            case Pipe::PUSH_DOWN:
                Pipe::restore(start.x, start.y - (pushedTiles << TILE_SHIFT), left, piece, color);
                break;
            case Pipe::PUSH_UP:
                Pipe::restore(start.x, start.y + (pushedTiles << TILE_SHIFT), left, piece, color);
                break;
            }
            StageEntity::destroy(true);
        } else {
            pushedTiles++;
            if (pushLength <= pushedTiles) {
                Pipe::restore(start.x, start.y - (pushLength << TILE_SHIFT), length - pushLength, piece, color);
                StageEntity::destroy(true);
            }
        }
    } else if ((collider.updateFlag & Collider::GROUND_POUNDED) == 0) {
        switch (direction) {
        case Pipe::PUSH_RIGHT:
            position.x += PUSH_SPEED;
            break;
        case Pipe::PUSH_LEFT:
            position.x -= PUSH_SPEED;
            break;
        case Pipe::PUSH_DOWN:
            position.y -= PUSH_SPEED;
            break;
        case Pipe::PUSH_UP:
            position.y += PUSH_SPEED;
            break;
        }
        // Its other end stays where the rest of the pipe is.
        if (direction < Pipe::PUSH_DOWN) {
            moved++;                                    // in pixels here
            pipe.length = (length << TILE_SHIFT) - (moved << 12);
        } else {
            moved = middle.y - position.y;
            pipe.length = (length << TILE_SHIFT) - moved;
        }
    }
    collider.updatePosition();
    return true;
}

bool PipePiece::shakingState(s32)
{
    if (step == 0) {
        activeCollider.init(this, acConfig, 0);
        timer = SHAKE_TIME;
        SND::playSFX(SFX_PIPE_SHAKES, &position);
        step++;
        return true;
    }
    if (step == -1) {
        activeCollider.unlink();
        return true;
    }
    timer--;
    if (timer == 0) {
        Pipe::restore(start.x, start.y, length, piece, color);
        position.x = middle.x;
        StageEntity::destroy(true);
    } else {
        shake = (timer & 2) != 0 ? SHAKE_WIDTH : -SHAKE_WIDTH;
    }
    return true;
}

bool PipePiece::flyingState(s32)
{
    if (step == 0) {
        velocity.y = FX32(6);
        slowdown.y = FX32(0.25);
        if (direction == Pipe::PUSH_RIGHT) {
            velocity.x = FX32(7);
            slowdown.x = -FX32(0.0625);
        } else {
            velocity.x = -FX32(7);
            slowdown.x = FX32(0.0625);
        }
        if ((u32)playerID < Game::PLAYER_MAX)
            Game::addPlayerScore(playerID, BROKEN_SCORE);
        Vec3 place = start;
        place.x += TILE;
        fx32 height;
        if ((length & 1) != 0)
            height = (length << TILE_SHIFT) + TILE / 2;
        else
            height = length << TILE_SHIFT;
        if (piece != Pipe::BROKEN_BOTTOM && piece != Pipe::MINI_BROKEN_BOTTOM)
            place.y -= height;
        Effects::spawn(Effects::EFFECT_PIPE_SHARDS, place, 0, direction, playerID, miniFlag | color);
        step++;
    } else if (step != -1) {
        if (piece == Pipe::BROKEN_BOTTOM || piece == Pipe::MINI_BROKEN_BOTTOM) {
            if (direction == Pipe::PUSH_RIGHT)
                rotation.z += SPIN_SPEED;
            else
                rotation.z -= SPIN_SPEED;
        } else {
            if (direction == Pipe::PUSH_RIGHT)
                rotation.z -= SPIN_SPEED;
            else
                rotation.z += SPIN_SPEED;
        }
        velocity.x += slowdown.x;
        velocity.y -= slowdown.y;
        applyMovement();
    }
    destroyInactive(0);
    return true;
}

bool PipePiece::switchState(StateFunction function, s32 unused)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        step = -1;
        (this->*updateFunction)(unused);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        step = 0;
        (this->*updateFunction)(unused);
    }
    return true;
}

void PipePiece::sideCallback(StageActor&, StageActor&)
{
}

void PipePiece::bottomCallback(StageActor&, StageActor&)
{
}

void PipePiece::topCallback(StageActor&, StageActor&)
{
}

bool PipePiece::onPrepareResources()
{
    return pipe.setupTextures();
}

PipePiece::~PipePiece()
{
}

Object* PipePiece::construct()
{
    return new PipePiece;
}
