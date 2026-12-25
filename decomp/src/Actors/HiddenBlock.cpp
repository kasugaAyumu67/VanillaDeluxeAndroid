// ov010
#include "Actors/HiddenBlock.hpp"
#include "Game/Block.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/Player.hpp"

enum { HIDDEN_BLOCK_TILE = 0x20040033, HIT_PAUSE = 16 };

#define TILE_SHIFT 16

const AcConfig HiddenBlock::acConfig = { { 0, 0, FX32(8), FX32(8) }, GROUP_ENTITY, 0, 3, 0, 0, HiddenBlock::hitCallback };
const ActorProfile HiddenBlock::profile = { HiddenBlock::construct, 0x10C, 0x9D, NULL };

HiddenBlock::State HiddenBlock::main = &HiddenBlock::mainState;

bool HiddenBlock::updateMain()
{
    updateState();
    destroyInactive(0);
    hit = false;
    return true;
}

s32 HiddenBlock::onCreate()
{
    u32 bits = settings;
    unk3F8 = bits & 0xF;
    tileDistanceY = bits >> 4 & 0xF;
    tileIsBelow = bits >> 8 & 0xF;
    tileDistanceX = bits >> 12 & 0xF;
    tileOnRight = bits >> 16 & 0xF;
    hit = false;
    waits = false;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    switchState(main);
    collisionType = COLLISION_UNK1;
    return 1;
}

bool HiddenBlock::mainState()
{
    if (step == 0) {
        step++;
    } else if (step != -1) {
        if (timer != 0)
            timer--;
        waits = false;
        if (!isTileGone())
            waits = true;
        if (CollisionMgr::getTileType(position.x, position.y) == 0 && timer == 0 && hit && !waits) {
            Block::hit(position.x - FX32(8), position.y + FX32(8), HIDDEN_BLOCK_TILE, Block::QUESTION, Block::UPWARDS, false,
                       0, ACTOR_PLAYER);
            timer = HIT_PAUSE;
        }
    }
    return true;
}

bool HiddenBlock::isTileGone()
{
    if ((tileDistanceX | tileDistanceY) == 0)
        return true;
    Vec3 place = position;
    if (tileDistanceX != 0) {
        if (tileOnRight)
            place.x += tileDistanceX << TILE_SHIFT;
        else
            place.x -= tileDistanceX << TILE_SHIFT;
    }
    if (tileDistanceY != 0) {
        if (tileIsBelow)
            place.y -= tileDistanceY << TILE_SHIFT;
        else
            place.y += tileDistanceY << TILE_SHIFT;
    }
    return CollisionMgr::getTileType(place.x, place.y) == 0;
}

bool HiddenBlock::updateState()
{
    if (state == NULL)
        switchState(main);
    return (this->**state)();
}

bool HiddenBlock::switchState(const State& newState)
{
    if (state != &newState) {
        if (state != NULL) {
            step = -1;
            (this->**state)();
        }
        state = &newState;
        step = 0;
        (this->**state)();
    }
    return true;
}

// Pushes a player that rises into it back out below.
void HiddenBlock::hitCallback(ActiveCollider& self, ActiveCollider& other)
{
    HiddenBlock& block = *static_cast<HiddenBlock*>(self.owner);
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    Player& player = *static_cast<Player*>(other.owner);
    fx32 depth = self.intersectionDistY[0];
    if (player.velocity.y <= 0 || depth <= 0 || player.isMega() || block.waits)
        return;
    block.hit = true;
    Vec3 place = player.position;
    place.y -= depth << 1;
    player.position.x = place.x;
    player.position.y = place.y;
    player.position.z = place.z;
}

HiddenBlock::~HiddenBlock()
{
}

Object* HiddenBlock::construct()
{
    return new HiddenBlock;
}
