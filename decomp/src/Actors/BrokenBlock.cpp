// ov010
#include "Actors/BrokenBlock.hpp"
#include "Actors/Timer.hpp"
#include "Game/Effect.hpp"
#include "Player/Player.hpp"

const CollisionMgr::PointSensor BrokenBlock::topSensor(CollisionMgr::SENSOR_THROUGH_BROKEN | CollisionMgr::SENSOR_BUMP_COINS,
                                                       0, FX32(17));

const ActorProfile BrokenBlock::profile = { BrokenBlock::construct, 0xF1, 0x115, NULL };

s32 BrokenBlock::onDestroy()
{
    if (hasCollider)
        collider.unlink();
    return 1;
}

void BrokenBlock::onCleanupResources()
{
}

s32 BrokenBlock::onRender()
{
    return 1;
}

s32 BrokenBlock::onUpdate()
{
    updateState(stateSlot);
    if (hasCollider)
        collider.updatePosition();
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    unk3E0 = false;
    unk3E1 = 0;
    simplePlayerCollisionResult = 0;
    return 1;
}

s32 BrokenBlock::onCreate()
{
    u32 bits = settings;
    u8 hitter = bits >> SETTING_PLAYER_SHIFT & 3;
    hitDirection = bits >> SETTING_DIRECTION_SHIFT & 3;
    unk3D3 = bits >> SETTING_ACTOR_TYPE_SHIFT & 3;
    position.x += FX32(8);
    position.y -= FX32(16);
    collisionMgr.init(this, NULL, &topSensor, NULL, NULL);
    linkedPlayerID = hitter;
    collisionMgr.playerID = hitter;

    bool mega = hitter != NOBODY && Game::getPlayer(hitter)->currentPowerup == POWERUP_MEGA;
    u16 pieces = mega ? 2 : 0;
    if (getRandom() & 0x80000000)
        pieces++;
    unk4E0 = pieces;
    stateSlot = STATE_SLOT;
    hasCollider = false;
    scoreCombo = 1;
    if ((bits >> 12 & 0xF) == 0) {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        if (hitDirection != Block::DOWNWARDS) {
            colliderScale = scale;
            colliderInfo.topCallback = topKnockCallback;
            colliderInfo.bottomCallback = bottomKnockCallback;
            colliderInfo.sideCallback = NULL;
            colliderInfo.left = FX32(-8);
            colliderInfo.top = FX32(16);
            colliderInfo.right = FX32(8);
            colliderInfo.bottom = 0;
            collider.init(this, colliderInfo, 0, 0, &colliderScale);
            collider.optionFlag = Collider::NO_DESTRUCTION;
            collider.link();
            velocity.y = FX32(1);
            hasCollider = true;
        }
    }
    reset();
    switchState(&BrokenBlock::breakState, stateSlot);
    Effects::spawn(Effects::EFFECT_BLOCK_PIECES, position, 0, 0, hitter,
                   hitDirection | (bits >> SETTING_PIECES_SHIFT & 0xF) << 8);
    return 1;
}

bool BrokenBlock::breakState(u8 slot)
{
    s8& step = updateSteps[slot];
    if (step == 0) {
        timer = LIFE_TIME;
        step++;
        knocksOff = true;
    } else if (step != -1) {
        collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        if (timer != 0) {
            timer--;
            pushPlayers();
        } else {
            Base::destroy();
        }
    }
    return true;
}

void BrokenBlock::pushPlayers()
{
    if (unk3D3 == ACTOR_STAGE_ENTITY)
        throwPlayers();
    else
        bumpPlayers();
}

void BrokenBlock::onBlockHit()
{
}

bool BrokenBlock::updateState(u8 slot)
{
    if (!isSet(updateFunctions[slot]))
        switchState(&BrokenBlock::breakState, slot);
    return (this->*updateFunctions[slot])(slot);
}

bool BrokenBlock::switchState(StateFunction function, u8 slot)
{
    if (updateFunctions[slot] == function)
        return true;
    if (isSet(updateFunctions[slot])) {
        updateSteps[slot] = -1;
        (this->*updateFunctions[slot])(slot);
    }
    updateFunctions[slot] = function;
    updateSteps[slot] = 0;
    (this->*updateFunctions[slot])(slot);
    return true;
}

Object* BrokenBlock::construct()
{
    return new BrokenBlock;
}
