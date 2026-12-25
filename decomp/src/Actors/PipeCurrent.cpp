// ov087
#include "Actors/PipeCurrent.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteFiles.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { SFX_CURRENT = 0x9B };

enum { OAM_FILES = 0x12 };

enum {
    BUBBLE_INTERVAL = 16,
    BUBBLE_LIFE_TIME = 40
};

#define BUBBLE_FRICTION FX32(0.4375)
#define BUBBLE_DRIFT_SPEED FX32(1)

// It only pushes a player who is slower than that.
#define SIDE_SPEED_LIMIT FX32(2)
#define SPEED_LIMIT FX32(2)
#define UP_SPEED_LIMIT FX32(3.75)
#define DOWN_SPEED_LIMIT FX32(-3.6875)

#define MEGA_EXTRA 0x40

const s8 PipeCurrent::wobbleOffsets[4] = { 0, 1, 0, -1 };
const fx32 PipeCurrent::bubbleVelocitiesY[PIPE_DIRECTION_COUNT] = { FX32(8), FX32(-8), 0, 0 };
const s16 PipeCurrent::pushAccels[DISTANCE_COUNT] = { -0x180, -0x180, -0x100, -0x100, -0x80, -0x80, -0x80, -0x80 };
const fx32 PipeCurrent::pipeStepsX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(16), FX32(-16) };
const fx32 PipeCurrent::pipeStepsY[PIPE_DIRECTION_COUNT] = { FX32(16), FX32(-16), 0, 0 };
const fx32 PipeCurrent::bubbleVelocitiesX[PIPE_DIRECTION_COUNT] = { 0, 0, FX32(8), FX32(-8) };
const VecFx32Pair PipeCurrent::bubbleOffsets[PIPE_DIRECTION_COUNT] = {
    { FX32(-12), FX32(4) }, { FX32(-12), FX32(-4) }, { FX32(4), FX32(-12) }, { FX32(-4), FX32(-12) }
};
const AcConfig PipeCurrent::acConfigs[PIPE_DIRECTION_COUNT] = {
    { { 0, FX32(48), FX32(14), FX32(48) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL },
    { { 0, FX32(-48), FX32(14), FX32(48) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL },
    { { FX32(48), 0, FX32(48), FX32(14) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL },
    { { FX32(-48), 0, FX32(48), FX32(14) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL }
};

const ActorProfile PipeCurrentDown::profile = {
    PipeCurrentDown::construct, CURRENT_DOWN, 0x41, PipeCurrentDown::loadResources
};
const ActorProfile PipeCurrentLeft::profile = {
    PipeCurrentLeft::construct, CURRENT_LEFT, 0x43, PipeCurrentLeft::loadResources
};
const ActorProfile PipeCurrentRight::profile = {
    PipeCurrentRight::construct, CURRENT_RIGHT, 0x42, PipeCurrentRight::loadResources
};
const ActorProfile PipeCurrentUp::profile = {
    PipeCurrentUp::construct, CURRENT_UP, 0x40, PipeCurrentUp::loadResources
};

void PipeCurrent::Bubble::render() const
{
    Vec2 place(position);
    if (!active)
        return;
    fx32 wobble = wobbleOffsets[(Game::actorTimer & 0xC) >> 2] << 12;
    if (pipeDirection & PIPE_SIDEWAYS)
        place.y += wobble;
    else
        place.x += wobble;
    Vec2 scale(FX32(1), FX32(1));
    OAM::drawSprite(SpriteFiles::bubblePictures[0], place.x, place.y, OAM::PRIORITY_2, 0, 3, &scale, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void PipeCurrent::Bubble::update()
{
    if (!active)
        return;
    if (lifeTimer != 0) {
        lifeTimer--;
        if (lifeTimer == 0) {
            active = false;
            return;
        }
    }
    if (drifts) {
        driftTimer++;
        if ((driftTimer & 0x30) == 0)
            return;
        if (pipeDirection == PIPE_RIGHT)
            position.x -= BUBBLE_DRIFT_SPEED;
        else if (pipeDirection == PIPE_LEFT)
            position.x += BUBBLE_DRIFT_SPEED;
        else
            position.y += BUBBLE_DRIFT_SPEED;
        return;
    }

    position.x += velocity.x;
    position.y += velocity.y;
    if (pipeDirection == PIPE_UP) {
        if (velocity.y >= 0)
            velocity.y -= BUBBLE_FRICTION;
        else
            drifts++;
    } else if (pipeDirection == PIPE_DOWN) {
        if (velocity.y <= 0)
            velocity.y += BUBBLE_FRICTION;
        else
            drifts++;
    } else if (pipeDirection == PIPE_RIGHT) {
        if (velocity.x >= 0)
            velocity.x -= BUBBLE_FRICTION;
        else
            drifts++;
    } else {
        if (velocity.x <= 0)
            velocity.x += BUBBLE_FRICTION;
        else
            drifts++;
    }
}

bool PipeCurrent::Bubble::spawn(fx32 x, fx32 y, u32 pipeDirection, u8 lifeTime)
{
    if (active)
        return false;
    position.x = x;
    position.y = y;
    this->pipeDirection = pipeDirection;
    lifeTimer = lifeTime;
    driftTimer = Net::getRandomBelow(49);
    drifts = false;
    velocity.x = bubbleVelocitiesX[pipeDirection];
    velocity.y = bubbleVelocitiesY[pipeDirection];
    active = true;
    return true;
}

PipeCurrent::Bubble::Bubble() : active(false)
{
}

s32 PipeCurrent::onDestroy()
{
    return true;
}

void PipeCurrent::onCleanupResources()
{
}

s32 PipeCurrent::onRender()
{
    for (s32 i = 0; i < BUBBLE_COUNT; i++)
        bubbles[i].render();
    return true;
}

bool PipeCurrent::updateMain()
{
    for (s32 i = 0; i < BUBBLE_COUNT; i++)
        bubbles[i].update();
    if (hasPipe && CollisionMgr::getTileType(pipePosition.x, pipePosition.y) == 0) {        // it is gone
        permanentDestroy = true;
        destroyInactive(0);
        return true;
    }
    if (eventMask != 0 && !(Stage::events & eventMask)) {
        destroyInactive(0);
        return true;
    }
    SND::playSFXContinuous(SFX_CURRENT, &position);
    timer++;
    if (timer % BUBBLE_INTERVAL == 0)
        spawnBubble();
    pushPlayer();
    destroyInactive(0);
    return true;
}

bool PipeCurrent::pushPlayer()
{
    if (!(activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)))
        return false;
    Player* player = activeCollider.getPlayer();
    Vec3 source(position);
    if (pipeDirection & PIPE_SIDEWAYS) {
        fx32 speed = player->velH;
        if (MATH_ABS(speed) < SIDE_SPEED_LIMIT) {
            if (!(pipeDirection & PIPE_BACKWARDS))
                source.x += FX32(32);
            fx32 distance = player->getCenterX() - source.x;
            distance = MATH_ABS(distance);
            if (!(pipeDirection & PIPE_BACKWARDS))
                speed -= pushAccels[distance >> 16];
            else
                speed += pushAccels[distance >> 16];
            player->velH = speed;
        }
    } else {
        fx32 accel = 0;
        if (MATH_ABS(player->velocity.y) <= SPEED_LIMIT) {
            if (pipeDirection & PIPE_BACKWARDS)
                source.y -= FX32(32);
            fx32 distance = player->getCenterY() - source.y;
            distance = MATH_ABS(distance);
            if (pipeDirection != PIPE_UP) {
                if (player->velocity.y > DOWN_SPEED_LIMIT)
                    accel = pushAccels[distance >> 16];
            } else {
                u32 touched = player->collisionFlag;
                if (!(touched & PlayerBase::TOUCHES_CEILING) && player->velocity.y < UP_SPEED_LIMIT)
                    accel = -pushAccels[distance >> 16];
                if (touched & PlayerBase::TOUCHES_GROUND)
                    player->trySwim();
                if (player->isMega())
                    accel += MEGA_EXTRA;
            }
            player->velocity.y += accel;
        }
    }
    return true;
}

void PipeCurrent::spawnBubble()
{
    Vec3 place(position);
    place.x += bubbleOffsets[pipeDirection].x;
    place.y += bubbleOffsets[pipeDirection].y;
    if (pipeDirection & PIPE_SIDEWAYS)
        place.y += Net::getRandomBelow(24) << 12;
    else
        place.x += Net::getRandomBelow(24) << 12;
    for (s32 i = 0; i < BUBBLE_COUNT; i++) {
        if (bubbles[i].spawn(place.x, place.y, pipeDirection, BUBBLE_LIFE_TIME))
            break;
    }
}

s32 PipeCurrent::onCreate()
{
    if (id == CURRENT_UP)
        pipeDirection = PIPE_UP;
    else if (id == CURRENT_DOWN)
        pipeDirection = PIPE_DOWN;
    else if (id == CURRENT_RIGHT)
        pipeDirection = PIPE_RIGHT;
    else
        pipeDirection = PIPE_LEFT;

    hasPipe = false;
    pipePosition.x = position.x;
    pipePosition.y = position.y;
    pipePosition.x -= pipeStepsX[pipeDirection] >> 1;
    pipePosition.y -= pipeStepsY[pipeDirection] >> 1;
    for (s32 i = 0; i < 8; i++) {
        TileType type = CollisionMgr::getTileType(pipePosition.x, pipePosition.y);
        if (type & TILE_ENTRANCE && type & TILE_SOLID && !(type & 0x20)) {
            hasPipe = true;
            break;
        }
        pipePosition.x += pipeStepsX[pipeDirection];
        pipePosition.y += pipeStepsY[pipeDirection];
    }

    config = acConfigs[pipeDirection];
    activeCollider.init(this, config, 0);
    activeCollider.link();
    return true;
}

bool PipeCurrent::loadResources()
{
    OAM::loadFilesToVRAM(OAM_FILES);
    return true;
}

Object* PipeCurrentLeft::construct()
{
    return new PipeCurrent;
}

Object* PipeCurrentRight::construct()
{
    return new PipeCurrent;
}

Object* PipeCurrentDown::construct()
{
    return new PipeCurrent;
}

Object* PipeCurrentUp::construct()
{
    return new PipeCurrent;
}
