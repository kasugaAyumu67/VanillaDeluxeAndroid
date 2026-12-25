// ov054
#include "Actors/RouletteBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/JumpingBlock.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Nitro/Fx.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_ITEM = 0x1F };
enum { SFX_COIN_OUT = 0x16C, SFX_ITEM_OUT = 0x174 };
enum { ROULETTE_PICTURE = 8 };              // of Stage::anmTilesOamTable
enum { ITEM_TIME = 9 };
enum { USED_BLOCK_TILE = 1 };               // for changeTile()
enum { PIECES_USED_BLOCK = 1 };
enum { MEGA_SCORE = 10 };

const RouletteBlock::StateFunction RouletteBlock::upFunction = &RouletteBlock::upState;
const RouletteBlock::StateFunction RouletteBlock::rollFunction = &RouletteBlock::rollState;
const RouletteBlock::StateFunction RouletteBlock::downFunction = &RouletteBlock::downState;

const u16 RouletteBlock::itemPictures[KIND_COUNT * ITEM_COUNT] = {
    0, 2, 1, 4,
    0, 2, 1, 20
};
const s32 RouletteBlock::items[KIND_COUNT * ITEM_COUNT] = {
    ITEM_MULTI_COIN_MUSHROOM, ITEM_FLOWER, ITEM_STAR, ITEM_BLUE_SHELL,
    ITEM_MULTI_COIN_MUSHROOM, ITEM_FLOWER, ITEM_STAR, ITEM_MINI_MUSHROOM
};
const ActorProfile RouletteBlock::profile = { RouletteBlock::construct, 0x101, 0x89, NULL };
const ColliderInfo RouletteBlock::colliderInfo = {
    FX32(-11), FX32(19), FX32(10), 0,
    HitBlockBase::topKnockCallback, HitBlockBase::bottomKnockCallback, HitBlockBase::sideCallback
};

s32 RouletteBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 RouletteBlock::onRender()
{
    OAM::drawSprite(Stage::anmTilesOamTable[ROULETTE_PICTURE], position.x, position.y + spriteScale.y * 8,
                    OAM::PRIORITY_2, 0, 0, &spriteScale, 0, NULL, OAM::SETTINGS_NONE);
    if (!used) {
        OAM::drawSprite(Item::pictures[itemPicture], position.x, position.y + FX_Mul(itemScale.y, FX32(8)),
                        OAM::PRIORITY_2, 0, 3, &itemScale, 0, NULL, OAM::SETTINGS_NONE);
    }
    return 1;
}

s32 RouletteBlock::onUpdate()
{
    updateState();
    collider.updatePosition();
    forgetHits(*this);
    forgetMegaHits(*this);
    return 1;
}

inline void RouletteBlock::becomeUsed()
{
    Stage::stageLayout->changeTile(TILE_PIXEL(position.x - FX32(8)), TILE_PIXEL_UP(position.y + FX32(16)),
                                   USED_BLOCK_TILE);
}

s32 RouletteBlock::onCreate()
{
    startPosition.x = position.x;
    startPosition.y = position.y;
    startPosition.z = position.z;
    if (ObjectMemory::load(position.x, position.y)) {
        used = true;
        *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
        becomeUsed();
        return 0;
    }
    kind = settings & SETTING_KIND;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale.x = scale.x;
    colliderScale.y = scale.y;
    colliderScale.z = scale.z;
    itemScale.x = FX32(1);
    itemScale.y = FX32(1);
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
    scoreCombo = 1;
    restY = position.y;
    itemIndex = 0;
    itemPicture = 0;
    reset();
    switchState(rollFunction);
    RouletteBlock::onRender();
    return 1;
}

inline void RouletteBlock::finish()
{
    restBlock(*this);
    becomeUsed();
    ObjectMemory::store(startPosition.x, startPosition.y, true);
    used = true;
    if (getItem() != ITEM_COIN)
        releaseItem();
    Base::destroy();
}

bool RouletteBlock::downState()
{
    if (updateStep == 0) {
        velocity.y = -BLOCK_JUMP_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        moveBlockDown(*this);
        updateHits();
        if (position.y >= restY)
            finish();
    }
    return true;
}

bool RouletteBlock::upState()
{
    if (updateStep == 0) {
        velocity.y = BLOCK_JUMP_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        moveBlockUp(*this);
        updateHits();
        if (position.y <= restY)
            finish();
    }
    return true;
}

bool RouletteBlock::rollState()
{
    if (updateStep == 0) {
        updateStep++;
        itemTimer = ITEM_TIME;
    } else if (updateStep != -1) {
        if (updateHits())
            return true;
        if (!used) {
            if (itemTimer != 0) {
                itemTimer--;
            } else {
                itemTimer = ITEM_TIME;
                itemIndex = (itemIndex + 1) % ITEM_COUNT;
                itemPicture = itemPictures[getItemIndex()];
            }
        }
    }
    return true;
}

void RouletteBlock::releaseItem()
{
    Vec3 place(position.x, position.y, position.z);
    s32 item = getItem();
    u32 itemSettings = item | Block::UPWARDS << Item::SETTING_HIT_DIRECTION_SHIFT
        | itemDirection << ITEM_DIRECTION_SHIFT | hitDirection << Item::SETTING_OUT_MODE_SHIFT;
    Actor::spawnActor(OBJECT_ITEM, itemSettings, &place, NULL, NULL, NULL);
    if (item != ITEM_COIN)
        SND::playSFX(SFX_ITEM_OUT, &position);
    else
        SND::playSFX(SFX_COIN_OUT, &position);
}

bool RouletteBlock::updateHits()
{
    if (updateFunction != &rollFunction)
        return false;
    if (megaHit) {
        u8 megaDirection = noteMegaHit(*this, playerID);
        collider.unlink();
        Block::spawnDebris(position.x, position.y + FX32(8), megaDirection, Block::QUESTION, ACTOR_PLAYER, playerID,
                           PIECES_USED_BLOCK);
        Game::addMegaDestructionScore(playerID, MEGA_SCORE);
        destroy(false);
        return true;
    }

    s32 newHit = HIT_NONE;
    if (knocksOff) {
        playerID = 0;
        noteToucher(playerID, playersBelow);
        hitDirection = Block::UPWARDS;
        newHit = HIT_FROM_BELOW;
    }
    if (hit == HIT_GROUND_POUND) {
        playerID = 0;
        noteToucher(playerID, playersOnTop);
        hitDirection = Block::DOWNWARDS;
        newHit = HIT_GROUND_POUND;
    }
    if (newHit == HIT_NONE)
        return false;
    itemDirection = 0;
    if (newHit == HIT_FROM_BELOW)
        switchState(upFunction);
    else
        switchState(downFunction);
    if (!used && getItem() == ITEM_COIN) {      // none of the lists has one
        releaseItem();
        used = true;
    }
    return true;
}

bool RouletteBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(upFunction);
    return (this->**updateFunction)();
}

bool RouletteBlock::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

Object* RouletteBlock::construct()
{
    return new RouletteBlock;
}
