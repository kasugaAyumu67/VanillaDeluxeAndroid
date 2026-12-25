// ov054
#include "Actors/SpikedBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/JumpingBlock.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Player/Player.hpp"

enum { SPIKES_UP = 0, SPIKES_DOWN = 0x8000, FULL_TURN = 0x10000 };
enum { TURN_STEP = 0x800 };
enum { PIECES_SPIKED_BLOCK = 5, PIECES_USED = 6 };
enum { MEGA_SCORE = 10 };

#define HIT_SPEED FX32(2.5)
#define PUSH_SPEED FX32(3)

const SpikedBlock::StateFunction SpikedBlock::upFunction = &SpikedBlock::upState;
const SpikedBlock::StateFunction SpikedBlock::mainFunction = &SpikedBlock::mainState;
const SpikedBlock::StateFunction SpikedBlock::downFunction = &SpikedBlock::downState;

const u16 SpikedBlock::pieces[2] = { PIECES_SPIKED_BLOCK, PIECES_USED };
const u32 SpikedBlock::turnEnds[2] = { SPIKES_DOWN, FULL_TURN };
const s32 SpikedBlock::pictures[3] = { 9, 9, 4 };
const s32 SpikedBlock::items[4] = { 0, 1, 3, 3 };
const ActorProfile SpikedBlock::profile = { SpikedBlock::construct, 0xFB, 0x69, NULL };
const ActorProfile SpikedBlock252::profile = { SpikedBlock252::construct, 0xFC, 0x6B, NULL };
const ActorProfile SpikedBlock253::profile = { SpikedBlock253::construct, 0xFD, 0x6C, NULL };
const ColliderInfo SpikedBlock::colliderInfo = {
    FX32(-8), FX32(8), FX32(8), FX32(-8),
    HitBlockBase::topKnockCallback, HitBlockBase::bottomKnockCallback, HitBlockBase::sideCallback
};

s32 SpikedBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 SpikedBlock::onRender()
{
    u16 shown = picture;
    if (used)
        shown = PICTURE_USED;
    OAM::drawSprite(Stage::anmTilesOamTable[pictures[shown]], position.x, position.y, OAM::PRIORITY_2, 0, 0,
                    &spriteScale, rotation.z, NULL, OAM::SETTINGS_NONE);
    return 1;
}

bool SpikedBlock::updateMain()
{
    updateState();
    collider.updatePosition();
    forgetHits(*this);
    playersAtSide[0] = -1;
    playersAtSide[1] = -1;
    forgetMegaHits(*this);
    destroyInactive(0);
    return true;
}

// It stays there for good, so it can go away and come back.
inline void SpikedBlock::becomeUsed()
{
    used = true;
    pushedDown = true;
    activeSize.x = 416;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 64;
    renderSize.y = 64;
}

s32 SpikedBlock::onCreate()
{
    picture = id == SPIKED_BLOCK_252 ? PICTURE_252 : PICTURE_OTHERS;
    if (*Stage::spawningFlags & SPAWN_FLAG_USED)
        becomeUsed();
    else
        used = false;
    tile.x = position.x >> 12;
    tile.y = -(position.y >> 12);
    if (Stage::stageLayout->isTileCleared((u16)tile.x, (u16)tile.y))
        becomeUsed();

    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    u32 bits = settings;
    item = bits & SETTING_ITEM;
    clockwise = bits >> SETTING_CLOCKWISE_SHIFT & 0xF;
    colliderScale.x = scale.x;
    colliderScale.y = scale.y;
    colliderScale.z = scale.z;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.tileType = TILE_BREAKABLE;
    collider.optionFlag = Collider::NO_BREAK_PARTICLES;
    collider.link();
    restY = position.y;
    turnedOver = false;
    angle = SPIKES_UP;
    pause = 0;
    reset();
    scoreCombo = 1;
    switchState(mainFunction);
    return 1;
}

inline void SpikedBlock::finish()
{
    if (item != ITEM_AT_ONCE)
        dropBlockItem();
    spriteScale.x = FX32(1);
    spriteScale.y = FX32(1);
    position.y = restY;
    rotation.z = 0;
    becomeUsed();
    *objectSpawnFlags |= SPAWN_FLAG_USED;
    switchState(mainFunction);
}

bool SpikedBlock::downState()
{
    if (updateStep == 0) {
        velocity.y = -HIT_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        moveBlockDown(*this);
        if (position.y >= restY)
            finish();
    }
    return true;
}

bool SpikedBlock::upState()
{
    if (updateStep == 0) {
        velocity.y = HIT_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        moveBlockUp(*this);
        if (position.y <= restY)
            finish();
    }
    return true;
}

bool SpikedBlock::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateHits();
        if (used)
            return true;
        if (pause != 0) {
            pause--;
        } else {
            angle += TURN_STEP;
            if (angle >= turnEnds[turnedOver]) {
                angle = turnedOver == 1 ? SPIKES_UP : turnEnds[turnedOver];
                turnedOver = (turnedOver + 1) & 1;
                pause = TURN_PAUSE;
            }
        }
        rotation.z = clockwise ? -angle : angle;

        if (pause == 0) {
            // Who stands on it slides off.
            s8 standing = -1;
            noteToucher(standing, playersOnTop);
            if (standing >= 0) {
                Player* player = Game::getPlayer(standing);
                fx32 speed = clockwise ? -PUSH_SPEED : PUSH_SPEED;
                player->velocity.x = speed;
                player->velH = speed;
            }
        }
    }
    return true;
}

inline void SpikedBlock::hurtPlayers(const s8 (&touching)[Game::PLAYER_MAX])
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (touching[i] != -1)
            hurt(Game::getPlayer(touching[i]));
    }
}

void SpikedBlock::updateHits()
{
    if (megaHit) {
        u8 megaDirection = noteMegaHit(*this, playerID);
        Block::spawnDebris(position.x, position.y, megaDirection, Block::QUESTION, ACTOR_PLAYER, playerID,
                           pieces[used]);
        Game::addMegaDestructionScore(playerID, MEGA_SCORE);
        Base::destroy();
        return;
    }
    if (used)
        return;

    if (knocksOff) {
        noteToucher(playerID, playersBelow);
        if (rotation.z <= 0x4000 && rotation.z >= -0x4000) {
            switchState(upFunction);
            hitDirection = Block::UPWARDS;
            if (item == ITEM_AT_ONCE)
                dropBlockItem();
        } else {
            hurtPlayers(playersBelow);
        }
    }
    if (hit == HIT_GROUND_POUND) {
        if (angle >= 0x6000 && angle < 0xA000) {
            hitDirection = Block::DOWNWARDS;
            switchState(downFunction);
            if (item == ITEM_AT_ONCE)
                dropBlockItem();
        }
        hurtPlayers(playersBelow);
    }
    if (angle <= 0x2000 || angle >= 0xE000)
        hurtPlayers(playersOnTop);
}

void SpikedBlock::hurt(Player* player)
{
    player->dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void SpikedBlock::dropBlockItem()
{
    Vec3 place(position.x, position.y - FX32(8), 0);
    dropItem(place, items[item], playerID, hitDirection << Item::SETTING_HIT_DIRECTION_SHIFT, false, false);
    if (item == ITEM_ONLY_ONCE)
        Stage::stageLayout->setTileCleared((u16)tile.x, (u16)tile.y);
}

void SpikedBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    (this->**updateFunction)();
}

bool SpikedBlock::switchState(const StateFunction& function)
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

Object* SpikedBlock253::construct()
{
    return new SpikedBlock253;
}

Object* SpikedBlock252::construct()
{
    return new SpikedBlock252;
}

Object* SpikedBlock::construct()
{
    return new SpikedBlock;
}
