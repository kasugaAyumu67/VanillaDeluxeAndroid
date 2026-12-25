// ov098
#include "Actors/HangingBlock.hpp"
#include "Actors/RopeBlock.hpp"
#include "Actors/Timer.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/StageObjects.hpp"
#include "System/Heap.hpp"

#define LINK_LONG FX32(4.5)                 // of the rope: the block is down
#define LINK_SHORT FX32(1)
#define END_DISTANCE FX32(1)                // from the end of the rope to the block

enum { WHIP_TIME = 4 };
enum { UP_TIME = 240 };                     // when it comes back

const u16 HangingBlock::pieces[2] = { 3, 6 };
const u8 HangingBlock::upDelays[4] = { 7, 15, 23, 31 };
const fx32 HangingBlock::whipForces[2] = { FX32(2), FX32(-2) };
const ActorProfile HangingBlock::profile = { construct, 0x102, 0xAB, loadResources };
const ColliderInfo HangingBlock::colliderInfo = {
    FX32(-8), FX32(8), FX32(8), FX32(-8), topCallback, bottomCallback, sideCallback
};

const HangingBlock::StateFunction HangingBlock::whipFunction = &HangingBlock::whipState;
const HangingBlock::StateFunction HangingBlock::goneFunction = &HangingBlock::goneState;
const HangingBlock::StateFunction HangingBlock::mainFunction = &HangingBlock::mainState;

s32 HangingBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 HangingBlock::onRender()
{
    rope.render();
    if (!gone)
        drawRopeBlock(*this, usedModel, used);
    return 1;
}

bool HangingBlock::updateMain()
{
    countDown(timer);
    rope.update();
    fx32 x;
    fx32 y;
    s16 angle;
    rope.getEnd(x, y, angle, END_DISTANCE);
    position.x = x;
    position.y = y;
    updateState();
    updateEvent();
    updateGoingUp();
    rope.targetLinkLength = linkLength;
    updateItem();
    collider.updatePosition();
    knocksOff = false;
    side = HitBlockBase::SIDE_NONE;
    isStoodOn = false;
    hit = HitBlockBase::HIT_NONE;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    playersAtSide[0] = -1;
    playersAtSide[1] = -1;
    megaPlayers[0] = -1;
    megaPlayers[1] = -1;
    megaHit = false;
    if (!staysActive)
        destroyInactive(0);
    return true;
}

s32 HangingBlock::onCreate()
{
    tile.x = position.x >> 12;
    tile.y = -(position.y >> 12);
    place.x = position.x;
    place.y = position.y;
    if (Stage::stageLayout->isTileCleared((u16)tile.x, (u16)tile.y))
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    prepareRopeBlockModel(model);
    prepareRopeBlockModel(usedModel);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    u32 bits = settings;
    if (ObjectMemory::load(place.x, place.y) != 0)      // its item was taken
        itemIndex = 0;
    else
        itemIndex = bits & SETTING_ITEM;
    staysActive = false;
    comesBack = false;
    bool isDown = Stage::eventData[0] == 0 || Stage::events & Stage::spawningEvents;
    if (comesBack)
        isDown = false;
    position.y += FX32(128);
    Vec3 top(position.x, position.y + FX32(8), position.z);
    rope.init(top, true);
    if (isDown) {
        linkLength = LINK_LONG;
    } else {
        visible = false;
        linkLength = LINK_SHORT;
    }
    endLength = linkLength;
    rope.targetLinkLength = linkLength;
    fx32 x;
    fx32 y;
    s16 angle;
    rope.getEnd(x, y, angle, END_DISTANCE);
    position.x = x;
    position.y = y;
    initRopeBlockCollider(*this, colliderInfo);
    startY = position.y;
    unkA80 = 0;
    unkA68 = 0;
    whipTimer = 0;
    used = false;
    gone = false;
    whip = WHIP_PULL;
    itemComesOut = HitBlockBase::HIT_NONE;
    goesUp = false;
    hit = HitBlockBase::HIT_NONE;
    scoreCombo = 1;
    activeSize.x = 192;
    activeSize.y = 256;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 0;
    renderSize.y = 0;
    if (*Stage::spawningFlags & ROPE_BLOCK_SPAWN_FLAG_USED)
        used = true;
    switchState(&mainFunction);
    return 1;
}

bool HangingBlock::onPrepareResources()
{
    return createRopeBlockModels(*this, usedModel);
}

void HangingBlock::updateGoingUp()
{
    if (!goesUp || cooldownA != 0)
        return;
    linkLength -= FX32(0.25);
    if (linkLength > LINK_SHORT)
        return;
    linkLength = LINK_SHORT;
    goesUp = false;
    staysActive = false;
    if (comesBack)
        return;
    if (itemComesOut != HitBlockBase::HIT_NONE) {
        item = static_cast<Item*>(ProcessManager::getObjectByID(itemGUID));
        if (item != NULL)
            item->triggered = true;
    }
    Base::destroy();
}

void HangingBlock::updateEvent()
{
    if (gone)
        return;
    bool hasEvents = events.first != 0 || events.second != 0;
    if (endLength == LINK_LONG) {
        if (comesBack) {
            if (!goesUp) {
                endLength = LINK_SHORT;
                goesUp = true;
                cooldownA = UP_TIME;
            }
        } else if (hasEvents && (Stage::events & eventMask) == 0) {
            endLength = LINK_SHORT;
            goesUp = true;
            cooldownA = upDelays[StageEntity::getRandom() >> 16 & 3];
        }
    }
    if (endLength != LINK_SHORT || comesBack || !hasEvents || (Stage::events & eventMask) == 0)
        return;
    visible = true;
    linkLength = LINK_LONG;
    endLength = linkLength;
    goesUp = false;
    cooldownA = 0;
    staysActive = true;
}

bool HangingBlock::goneState()
{
    if (updateStep == 0) {
        updateStep++;
        comesBack = false;
    }
    return true;
}

bool HangingBlock::whipState()
{
    if (updateStep == 0) {
        updateStep++;
        whipTimer = WHIP_TIME;
    } else if (updateStep != -1) {
        updateHits();
        if (whipTimer != 0) {
            whipTimer--;
            if (whip != WHIP_PULL)
                rope.whipForce = whipForces[whip - WHIP_RIGHT];
            else
                rope.pull();
        } else {
            if (whip != WHIP_PULL)
                rope.whipForce = 0;
            else
                rope.pull();
            switchState(&mainFunction);
        }
    }
    return true;
}

bool HangingBlock::mainState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        updateHits();
    return true;
}

bool HangingBlock::updateHits()
{
    if (megaHit) {
        u8 direction = noteMegaHit(*this);
        endLength = LINK_SHORT;
        goesUp = true;
        cooldownA = 0;
        gone = true;
        collider.unlink();
        switchState(&goneFunction);
        breakRopeBlock(*this, direction, playerID, pieces[used]);
        return false;
    }
    if (hit != HitBlockBase::HIT_NONE) {
        if (!used) {
            noteToucher(playerID, playersBelow);
            itemComesOut = hit;
            itemOffset = 0;
            releaseItem();
            used = true;
            *objectSpawnFlags |= ROPE_BLOCK_SPAWN_FLAG_USED;
            if (itemIndex == 0)
                itemComesOut = HitBlockBase::HIT_NONE;
        }
        if (hit == HitBlockBase::HIT_FROM_BELOW) {
            whip = WHIP_PULL;
            rope.pull();
            bumpPlayers();
            switchState(&whipFunction);
            return true;
        }
    }
    if (side != HitBlockBase::SIDE_NONE) {
        whip = side == HitBlockBase::SIDE_RIGHT ? WHIP_LEFT : WHIP_RIGHT;
        switchState(&whipFunction);
        if (cooldownB == 0) {
            cooldownB = 16;
            SND::playSFX(SFX_HIT, &position);
        }
        return true;
    }
    return false;
}

void HangingBlock::bumpPlayers()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (playersOnTop[i] != -1)
            bumpPlayer(playersOnTop[i]);
    }
}

void HangingBlock::bumpPlayer(s32 playerID)
{
    bumpPlayerOffRopeBlock(*this, playerID);
}

void HangingBlock::updateItem()
{
    updateRopeBlockItem(*this);
}

void HangingBlock::releaseItem()
{
    dropRopeBlockItem(*this);
    ObjectMemory::store(place.x, place.y, 1);
    clearRopeBlockTile(*this);
}

bool HangingBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(&mainFunction);
    return (this->**updateFunction)();
}

bool HangingBlock::switchState(const StateFunction* function)
{
    if (updateFunction != function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool HangingBlock::loadResources()
{
    return loadRopeBlockFiles();
}

void HangingBlock::sideCallback(StageActor& self, StageActor& other)
{
    HangingBlock& block = static_cast<HangingBlock&>(self);
    const Player* player = touchRopeBlockSide(block, other);
    if (player != NULL)
        block.playersAtSide[player->linkedPlayerID] = player->linkedPlayerID;
}

void HangingBlock::bottomCallback(StageActor& self, StageActor& other)
{
    touchRopeBlockBottom(static_cast<HangingBlock&>(self), other);
}

void HangingBlock::topCallback(StageActor& self, StageActor& other)
{
    HangingBlock& block = static_cast<HangingBlock&>(self);
    if (other.actorType == ACTOR_PLAYER) {
        block.isStoodOn = true;
        noteOnTopOfRopeBlock(block, static_cast<const Player&>(other));
    }
    knockOffRopeBlock(block, other);
}

Object* HangingBlock::construct()
{
    return new HangingBlock;
}
