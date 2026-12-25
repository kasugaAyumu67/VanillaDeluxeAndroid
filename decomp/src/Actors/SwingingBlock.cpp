// ov098
#include "Actors/SwingingBlock.hpp"
#include "Actors/RopeBlock.hpp"
#include "Actors/Timer.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "System/Heap.hpp"

const u16 SwingingBlock::pieces[2] = { 3, 6 };
const ActorProfile SwingingBlock::profile = { construct, 0xFA, 0x6A, loadResources };
const ColliderInfo SwingingBlock::colliderInfo = {
    FX32(-8), FX32(8), FX32(8), FX32(-8), topCallback, bottomCallback, sideCallback
};

const SwingingBlock::StateFunction SwingingBlock::goneFunction = &SwingingBlock::goneState;
const SwingingBlock::StateFunction SwingingBlock::mainFunction = &SwingingBlock::mainState;
const SwingingBlock::StateFunction SwingingBlock::waitFunction = &SwingingBlock::waitState;

s32 SwingingBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 SwingingBlock::onRender()
{
    rope.render();
    if (!gone)
        drawRopeBlock(*this, usedModel, used);
    return 1;
}

inline void SwingingBlock::placeOnRope()
{
    Vec2 place;
    rope.getBlockPosition(place);
    position.x = place.x + ropeTop.x;
    position.y = place.y + ropeTop.y - FX32(7);
}

bool SwingingBlock::updateMain()
{
    countDown(timer);
    rope.update();
    placeOnRope();
    updateState();
    updateItem();
    collider.updatePosition();
    knocksOff = false;
    side = HitBlockBase::SIDE_NONE;
    hit = HitBlockBase::HIT_NONE;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    megaPlayers[0] = -1;
    megaPlayers[1] = -1;
    megaHit = false;
    destroyInactive(0);
    return true;
}

s32 SwingingBlock::onCreate()
{
    tile.x = position.x >> 12;
    tile.y = -(position.y >> 12);
    if (Stage::stageLayout->isTileCleared((u16)tile.x, (u16)tile.y))
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    prepareRopeBlockModel(model);
    prepareRopeBlockModel(usedModel);
    u32 bits = settings;
    itemIndex = bits & SETTING_ITEM;
    setting4 = bits >> SETTING_4_SHIFT & 1;
    setting8 = bits >> SETTING_8_SHIFT & 1;
    startHeight = (u8)(bits >> SETTING_START_HEIGHT_SHIFT) << 16;
    fullHeight = (u8)(bits >> SETTING_FULL_HEIGHT_SHIFT) << 16;
    position.y += FX32(80);
    ropeTop.x = position.x;
    ropeTop.y = position.y + FX32(8);
    ropeTop.z = position.z - FX32(32);
    rope.init(ropeTop, startHeight, fullHeight);
    bool drops = false;
    if (Stage::eventData[0] == 0 || Stage::events & Stage::spawningEvents) {
        rope.drop(false, false);
        drops = true;
    }
    placeOnRope();
    item = NULL;
    itemGUID = 0;
    unk6E4 = 0;
    unk6D8 = 0;
    unk6E6 = 0;
    used = false;
    unk6E2 = 0;
    itemOffset = 0;
    gone = false;
    itemComesOut = HitBlockBase::HIT_NONE;
    knocksOff = false;
    hit = HitBlockBase::HIT_NONE;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    megaPlayers[0] = -1;
    megaPlayers[1] = -1;
    megaHit = false;
    if (*Stage::spawningFlags & ROPE_BLOCK_SPAWN_FLAG_USED) {
        rope.hit();
        used = true;
    }
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeSize.x = 192;
    activeSize.y = 512;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 0;
    renderSize.y = 0;
    initRopeBlockCollider(*this, colliderInfo);
    if (!drops)
        switchState(&waitFunction);
    else
        switchState(&mainFunction);
    return 1;
}

bool SwingingBlock::onPrepareResources()
{
    return createRopeBlockModels(*this, usedModel);
}

bool SwingingBlock::goneState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (rope.gone)
            Base::destroy();
    }
    return true;
}

bool SwingingBlock::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask) {
            switchState(&mainFunction);
            rope.drop(false, false);
        }
    }
    return true;
}

bool SwingingBlock::mainState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        updateHits();
    return true;
}

bool SwingingBlock::updateHits()
{
    if (megaHit) {
        u8 direction = noteMegaHit(*this);
        rope.withdraw();
        gone = true;
        collider.unlink();
        switchState(&goneFunction);
        breakRopeBlock(*this, direction, playerID, pieces[used]);
        return false;
    }
    if (hit == HitBlockBase::HIT_NONE)
        return false;
    if (!used) {
        playerID = 0;
        noteToucher(playerID, playersBelow);
        itemComesOut = hit;
        itemOffset = 0;
        releaseItem();
        used = true;
        *objectSpawnFlags |= ROPE_BLOCK_SPAWN_FLAG_USED;
        if (itemIndex == 0)
            itemComesOut = HitBlockBase::HIT_NONE;
    }
    rope.hit();
    if (hit != HitBlockBase::HIT_FROM_BELOW)
        return false;
    bumpPlayers();
    unk6E2 = 0;
    return true;
}

void SwingingBlock::bumpPlayers()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (playersOnTop[i] != -1)
            bumpPlayer(playersOnTop[i]);
    }
}

void SwingingBlock::bumpPlayer(s32 playerID)
{
    bumpPlayerOffRopeBlock(*this, playerID);
}

void SwingingBlock::updateItem()
{
    updateRopeBlockItem(*this);
}

void SwingingBlock::releaseItem()
{
    dropRopeBlockItem(*this);
    clearRopeBlockTile(*this);
}

bool SwingingBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(&mainFunction);
    return (this->**updateFunction)();
}

bool SwingingBlock::switchState(const StateFunction* function)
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

bool SwingingBlock::loadResources()
{
    return loadRopeBlockFiles();
}

void SwingingBlock::sideCallback(StageActor& self, StageActor& other)
{
    touchRopeBlockSide(static_cast<SwingingBlock&>(self), other);
}

void SwingingBlock::bottomCallback(StageActor& self, StageActor& other)
{
    touchRopeBlockBottom(static_cast<SwingingBlock&>(self), other);
}

void SwingingBlock::topCallback(StageActor& self, StageActor& other)
{
    SwingingBlock& block = static_cast<SwingingBlock&>(self);
    if (other.actorType == ACTOR_PLAYER)
        noteOnTopOfRopeBlock(block, static_cast<const Player&>(other));
    knockOffRopeBlock(block, other);
}

Object* SwingingBlock::construct()
{
    return new SwingingBlock;
}
