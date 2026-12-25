// ov057
#include "Actors/ChainChompChain.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"

enum { FILE_CHAIN_MODEL = 0x60F };

#define LINK_LENGTH FX32(8)
#define LINK_GRAVITY FX32(-0.1875)
#define LINK_FALL_SPEED FX32(-8)

const fx32 ChainChompChain::defaultLinkScale = FX32(1);
const fx32 ChainChompChain::defaultLooseDistance = 0;

inline void ChainChompChain::putInTrail(u32 index, const Vec3& position)
{
    trail[index].x = position.x;
    trail[index].y = position.y + looseDistanceY;
}

void ChainChompChainLink::explode()
{
    velocity.y = Net::getRandomBelow(FX32(4)) + FX32(4);
    velocity.x = Net::getRandomBelow(FX32(4)) - FX32(2);
    offsetY = 0;
    updateFunction = &ChainChompChainLink::moveState;
}

void ChainChompChainLink::update()
{
    (this->*updateFunction)();
    position = origin;
    position.y += offsetY;
}

void ChainChompChainLink::create()
{
    offsetY = 0;
    velocity.x = 0;
    velocity.y = 0;
    updateFunction = &ChainChompChainLink::idleState;
}

void ChainChompChainLink::moveState()
{
    velocity.y = Math::atLeast(velocity.y + LINK_GRAVITY, LINK_FALL_SPEED);
    origin.x += velocity.x;
    origin.y += velocity.y;
}

void ChainChompChainLink::idleState()
{
}

void ChainChompChain::explode()
{
    for (ChainChompChainLink* link = links; link < linksEnd(); link++)
        link->explode();
    updateFunction = &ChainChompChain::explodeState;
}

// The trail begins with the way the links lie now: for each one the place halfway to the one before it, then its own.
void ChainChompChain::loosen(const Vec3& position)
{
    for (u32 i = 0; i < TRAIL_LENGTH; i++)
        putInTrail(i, position);
    trailIndex = 0;
    putInTrail(0, position);
    u32 index = TRAIL_LENGTH - 1;
    const Vec3* previous = &position;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        link->offsetY = 0;
        Vec3 middle(link->origin);
        middle -= *previous;
        middle.x >>= 1;
        middle.y >>= 1;
        middle += *previous;
        putInTrail(index--, middle);
        putInTrail(index--, link->origin);
        previous = &link->origin;
    }
    updateFunction = &ChainChompChain::looseState;
}

void ChainChompChain::tighten()
{
    reboundStrength = FX32(8);
    reboundAngle = 0;
    updateFunction = &ChainChompChain::tightState;
}

void ChainChompChain::render()
{
    if (!visible)
        return;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        MTX::setTranslation(Game::modelMatrix, link->position.x, link->position.y, link->position.z);
        linkModel.drawAt(Game::modelMatrix, &linkScale);
    }
}

void ChainChompChain::update(const Vec3& position)
{
    (this->*updateFunction)(position);
    for (ChainChompChainLink* link = links; link < linksEnd(); link++)
        link->update();
}

void ChainChompChain::create(const Vec3& origin)
{
    updateFunction = &ChainChompChain::pulledState;
    this->origin = origin;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        link->create();
        link->origin = origin;
    }
    linkScale.x = defaultLinkScale;
    linkScale.y = defaultLinkScale;
    linkScale.z = defaultLinkScale;
    looseDistanceY = defaultLooseDistance;
}

void ChainChompChain::explodeState(const Vec3& position)
{
}

void ChainChompChain::looseState(const Vec3& position)
{
    updateLinkDistance(position, FX32(4));
    trailIndex = (trailIndex + 1) % TRAIL_LENGTH;
    putInTrail(trailIndex, position);
    u32 index = (trailIndex + TRAIL_LENGTH - 1) % TRAIL_LENGTH;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        Vec3 place = getLinkPosition(index);
        link->origin.y = place.y;
        link->origin.z = origin.z;
        index = (index - 2) % TRAIL_LENGTH;
    }
}

Vec3 ChainChompChain::getLinkPosition(u8 index) const
{
    return Vec3(trail[index].x, trail[index].y, FX32(-64));
}

void ChainChompChain::defaultState(const Vec3& position)
{
    updateLinkGravity(position);
    updateLinkDistance(position, LINK_LENGTH);
}

void ChainChompChain::tightState(const Vec3& position)
{
    // Half a wave between the two ends.
    fx32 height = FX_Sin(reboundAngle) * reboundStrength >> 12;
    s32 angle = 0x8000 / LINK_COUNT / 2;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        link->offsetY = FX_Mul(height, FX_Sin(angle));
        angle += 0x8000 / LINK_COUNT;
    }
    reboundAngle += 0x2000;
    reboundStrength -= (reboundStrength >> 4) + FX32(0.125);
    if (reboundStrength < 0)
        reboundStrength = 0;
}

void ChainChompChain::pulledState(const Vec3& position)
{
    u16 angle = FX_Atan2Idx(origin.y - position.y, origin.x - position.x);
    Vec3 step(FX_Mul(FX_Cos(angle), LINK_LENGTH), FX_Mul(FX_Sin(angle), LINK_LENGTH), 0);
    Vec3 place(position);
    Vec3 previous(position);
    place.x += step.x >> 1;
    place.y += step.y >> 1;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        if (place.y >= origin.y) {
            link->origin = place;
        } else {                                // it would be in the ground
            link->origin.y = origin.y;
            fx32 distance = previous.x - link->origin.x;
            if (distance < -LINK_LENGTH)
                link->origin.x = previous.x + LINK_LENGTH;
            else if (distance > LINK_LENGTH)
                link->origin.x = previous.x - LINK_LENGTH;
        }
        previous = link->origin;
        link->velocity.y = 0;
        place += step;
    }
}

// Each link is at most length away from the one before it, the first one half of that from the Chain Chomp.
void ChainChompChain::updateLinkDistance(const Vec3& position, fx32 length)
{
    fx32 left = position.x - (length >> 1);
    fx32 right = position.x + (length >> 1);
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        if (link->origin.x < left)
            link->origin.x = left;
        else if (link->origin.x > right)
            link->origin.x = right;
        left = link->origin.x - length;
        right = link->origin.x + length;
    }
}

void ChainChompChain::updateLinkGravity(const Vec3& position)
{
    fx32 bottom = position.y - LINK_LENGTH / 2;
    for (ChainChompChainLink* link = links; link < linksEnd(); link++) {
        fx32 velocityY = Math::atLeast(link->velocity.y + LINK_GRAVITY, LINK_FALL_SPEED);
        fx32 y = link->origin.y + velocityY;
        if (bottom < origin.y)
            bottom = origin.y;
        if (y < bottom) {
            velocityY = 0;
            y = bottom;
        }
        link->velocity.y = velocityY;
        link->origin.y = y;
        bottom = y - LINK_LENGTH;
    }
}

bool ChainChompChain::prepareModel()
{
    visible = linkModel.create(FS::Cache::getFile(FILE_CHAIN_MODEL), 0, 0);
    return visible;
}

void ChainChompChain::loadModel()
{
    FS::Cache::loadFile(FILE_CHAIN_MODEL, false);
}
