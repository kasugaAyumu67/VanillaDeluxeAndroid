#pragma once

#include "Actors/Item.hpp"
#include "Actors/KoopaTroopa.hpp"
#include "Actors/Spiny.hpp"
#include "Game/Block.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/StageItems.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/Fx.hpp"
#include "Physics/Collider.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// What the two flying blocks, FlyingBlock and WorldmapFlyingBlock, do in the same way. T is one of them.

enum { FILE_FLYING_BLOCK_ANIMATION = 0x5B3, FILE_FLYING_BLOCK_MODEL = 0x5B4 };
enum { FILE_USED_BLOCK_MODEL = 0xC50B0528 };

enum { OBJECT_PLAYER = 0x15, OBJECT_ITEM = 0x1F, OBJECT_BUZZY_BEETLE = 0x36 };

// Which way it was hit; also the bits that say so in the settings of its item.
enum FlyingBlockHit {
    HIT_UP = Block::UPWARDS << Item::SETTING_HIT_DIRECTION_SHIFT,
    HIT_DOWN = Block::DOWNWARDS << Item::SETTING_HIT_DIRECTION_SHIFT
};

enum { TOUCH_PASS_SIDE = 32, TOUCH_PASS_TOP = 24 };     // frames in which nothing touches it: who is squeezed gets out
enum { MEGA_SCORE = 10 };
enum { BROKEN_PIECES_NORMAL = 3 << 8, BROKEN_PIECES_USED = 6 << 8 };

#define FLIGHT_SPEED FX32(0.625)
#define WAVE_HEIGHT FX32(16)
#define ANIMATION_SPEED FX32(0.5)
#define HOP_SPEED FX32(2)
#define HOP_GRAVITY FX32(0.28125)
#define SMALL_PUSH FX32(0.5)

// Everything but the drawing.
inline void placeFlyingBlock(Model& model, const Vec3& place, const Vec3s& rotation)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    model.matrix = Game::modelMatrix;
}

template <class T> inline void initFlyingBlockCollider(T& block)
{
    ColliderInfo info;
    info.left = FX32(-8);
    info.top = FX32(15);
    info.right = FX32(6);
    info.bottom = 0;
    info.topCallback = T::topCallback;
    info.bottomCallback = T::bottomCallback;
    info.sideCallback = T::sideCallback;
    block.collider.init(&block, info, 0, 0, &block.scale);
    block.collider.tileType = TILE_QUESTION_BLOCK;
    block.collider.optionFlag = Collider::NO_BREAK_PARTICLES;
    block.collider.link();
}

template <class T> inline void startFlight(T& block)
{
    fx32 speed;
    if ((block.settings >> T::SETTING_FLIGHT_SHIFT & 0xF) == T::FLIGHT_STANDS)
        speed = 0;
    else if (block.settings >> T::SETTING_RIGHT_SHIFT & 1)
        speed = FLIGHT_SPEED;
    else
        speed = -FLIGHT_SPEED;
    block.flightSpeed = speed;
    block.velocity.x = speed;
    block.velocity.y = 0;
    block.velocity.z = 0;
}

template <class T> inline void initTurnTimer(T& block)
{
    u32 turnTime = block.settings >> T::SETTING_TURN_TIME_SHIFT & 0xF;
    if (turnTime == 1)
        block.turnTimer = 192;              // it begins in the middle of its way
    else if (turnTime == 2)
        block.turnTimer = 409;
}

template <class T> inline void turnAround(T& block)
{
    block.velocity.x = -block.velocity.x;
    block.flightSpeed = block.velocity.x;
}

template <class T> inline void updateTurnTimer(T& block)
{
    u32 turnTime = block.settings >> T::SETTING_TURN_TIME_SHIFT & 0xF;
    if (turnTime == 0)
        return;
    block.turnTimer--;
    if (block.turnTimer <= 0) {
        turnAround(block);
        block.turnTimer = T::turnTimes[turnTime];
    }
}

template <class T> inline fx32 getWave(const T& block)
{
    return FX_Mul(FX_SinCosTable_[(block.wavePhase >> 4) * 2], WAVE_HEIGHT);
}

// wave: how high it is above flightPosition.
template <class T> inline void flyOn(T& block, fx32 wave, s32 waveSpeed)
{
    VEC_Add(&block.flightPosition, &block.velocity, &block.flightPosition);
    block.position.x = block.flightPosition.x;
    block.position.y = block.flightPosition.y + wave;
    block.position.z = block.flightPosition.z;
    block.wavePhase = (block.wavePhase + waveSpeed) & 0xFFFF;
    if ((block.settings >> T::SETTING_FLIGHT_SHIFT & 0xF) == T::FLIGHT_TURNS
        && block.wavePhase >= 0x8000 && block.wavePhase - waveSpeed < 0x8000)
        turnAround(block);
}

// It jumps where it is. True when it is back.
template <class T> inline bool hop(T& block)
{
    if (block.updateStep == 0) {
        block.velocity.x = 0;
        block.velocity.y = HOP_SPEED;
        block.velocity.z = 0;
        block.flightPosition.x = block.position.x;
        block.flightPosition.y = block.position.y;
        block.flightPosition.z = block.position.z;
        block.updateStep++;
    } else if (block.updateStep != -1) {
        block.velocity.y -= HOP_GRAVITY;
        if (block.velocity.y <= -HOP_SPEED)
            block.velocity.y = -HOP_SPEED;
        block.position.y += block.velocity.y;
        if (block.position.y <= block.flightPosition.y) {
            block.position.x = block.flightPosition.x;
            block.position.y = block.flightPosition.y;
            block.position.z = block.flightPosition.z;
            return true;
        }
    }
    return false;
}

// While touchTimer runs: a block that turned around goes on as before, one that lets a player through is not there.
template <class T> inline void updateTouchTimer(T& block)
{
    block.touchTimer--;
    if (!block.letsThrough) {
        block.collider.updatePosition();
        if (block.touchTimer == 0)
            block.velocity.x = block.flightSpeed;
    } else {
        block.collider.unlink();
        if (block.touchTimer == 0)
            block.initCollider();
    }
}

// Mega Mario broke it.
template <class T> inline void breakFlyingBlock(T& block)
{
    u32 direction = block.getHorizontalDirectionToPlayer(block.position) ^ 1;
    u32 pieces = block.updateFunction == &T::usedState ? BROKEN_PIECES_USED : BROKEN_PIECES_NORMAL;
    Game::addMegaDestructionScore(Game::localPlayerID, MEGA_SCORE);
    Effects::spawn(Effects::EFFECT_BLOCK_PIECES, block.position, 0, 0, block.linkedPlayerID, pieces | direction);
    SND::playSFX(SFX_BLOCK_PIECES, &block.position);
}

// These hit it when they come from the side, as shells.
inline bool isShellActor(const StageActor& actor)
{
    return actor.id == OBJECT_BUZZY_BEETLE || actor.id == Spiny::SPINY || actor.id == Spiny::CEILING_SPINY
        || actor.id == KoopaTroopa::KOOPA_TROOPA || actor.id == KoopaTroopa::KOOPA_PARATROOPA;
}

// A player in its way who can't get out because of a wall: it turns back for a moment, or is gone for a while.
template <class T> inline void squeezePlayer(T& block, const Player& player)
{
    if (block.flightSpeed < 0) {
        if (player.position.x + FX32(4) >= block.position.x + FX32(8))
            return;
        if (!(player.lastCollisionFlag & PlayerBase::TOUCHES_WALL_LEFT))
            return;
        if (!block.letsThrough) {
            block.velocity.x = FLIGHT_SPEED;
            block.touchTimer = 1;
        } else {
            block.touchTimer = TOUCH_PASS_SIDE;
        }
    } else if (block.flightSpeed > 0) {
        if (player.position.x - FX32(4) <= block.position.x - FX32(8))
            return;
        if (!(player.lastCollisionFlag & PlayerBase::TOUCHES_WALL_RIGHT))
            return;
        if (!block.letsThrough) {
            block.velocity.x = -FLIGHT_SPEED;
            block.touchTimer = 1;
        } else {
            block.touchTimer = TOUCH_PASS_SIDE;
        }
    }
}

template <class T> inline void touchFlyingBlockTop(T& block, StageActor& other)
{
    if (block.touchTimer > 0)
        return;
    switch (other.id) {
    case OBJECT_PLAYER: {
        Player& player = static_cast<Player&>(other);
        block.playerID = player.linkedPlayerID;
        if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING && !player.isMega()) {
            block.hit(HIT_DOWN);
            return;
        }
        if (!(player.lastCollisionFlag & PlayerBase::TOUCHES_CEILING))
            return;
        if (player.isMega()) {
            player.tryDisableMegaPower();
            return;
        }
        // It carries the player against the ceiling.
        block.touchTimer = TOUCH_PASS_TOP;
        block.letsThrough = true;
        fx32 push;
        if (block.flightSpeed > 0)
            push = -SMALL_PUSH;
        else if (block.flightSpeed < 0)
            push = SMALL_PUSH;
        else
            push = block.getHorizontalDirectionToPlayer(block.position) == StageActor::RIGHT ? SMALL_PUSH : -SMALL_PUSH;
        player.velH = push;
        player.targetVelH = push;
        break;
    }
    case OBJECT_BUZZY_BEETLE:
    case Spiny::CEILING_SPINY:
        if (other.linkedPlayerID >= 0)
            block.hit(HIT_DOWN);
        break;
    case OBJECT_ITEM:
        other.position.y = block.position.y + FX32(8);
        break;
    }
}

template <class T> inline void touchFlyingBlockBottom(T& block, StageActor& other)
{
    if (block.touchTimer > 0 || other.id != OBJECT_PLAYER)
        return;
    Player& player = static_cast<Player&>(other);
    block.playerID = player.linkedPlayerID;
    if (!player.isMega() && player.velocity.y >= 0) {
        block.hit(HIT_UP);
        return;
    }
    if (player.lastCollisionFlag & PlayerBase::TOUCHES_CEILING) {
        block.letsThrough = true;
        block.touchTimer = 1;
    }
}
