// ov111
#include "Actors/GrowingBlock.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/OAM.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum { SFX_GROW = 0x132 };
enum { GROW_SOUND_COUNT = 3 };

enum { PICTURE_FIRST = 19 };                // in Stage::anmTilesOamTable
enum { USED_BLOCK_TILE = 1 };               // StageLayout::Replacement
enum { SHRINK_WAIT = 0x100 };

#define BLOCK_SIZE FX32(16)
#define HIT_SPEED FX32(2.5)
#define HIT_GRAVITY FX32(0.25)
#define MAX_FALL_SPEED FX32(2)
#define GROWTH_SPEED FX32(2)
#define MAX_STRETCH FX32(1.28125)
#define STRETCH_STEP FX32(0.0546875)

const fx32 GrowingBlock::growths[GROWTH_MAX + 1] = { 0, BLOCK_SIZE, BLOCK_SIZE * 2, BLOCK_SIZE * 3 };

const GrowingBlock::StateFunction GrowingBlock::restFunction = &GrowingBlock::restState;
const GrowingBlock::StateFunction GrowingBlock::waitFunction = &GrowingBlock::waitState;
const GrowingBlock::StateFunction GrowingBlock::growFunction = &GrowingBlock::growState;

const ActorProfile GrowingBlock::profile = { GrowingBlock::construct, 0x52, 0x68, NULL };

s32 GrowingBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 GrowingBlock::onRender()
{
    Vec3s angle(rotation);
    Vec3 place(position);
    wrapPosition(place, &angle, true);
    OAM::drawSprite(Stage::anmTilesOamTable[PICTURE_FIRST + picture], place.x, place.y + FX32(8), OAM::PRIORITY_2, 0, 0,
                    &spriteScale, 0, NULL, OAM::SETTINGS_NONE);
    for (fx32 y = growth; y > 0; y -= BLOCK_SIZE) {
        place.x = position.x;
        place.y = position.y + y;
        wrapPosition(place, &angle, true);
        OAM::drawSprite(Stage::anmTilesOamTable[PICTURE_FIRST], place.x, place.y + FX32(8), OAM::PRIORITY_2, 0, 0, NULL, 0,
                        NULL, OAM::SETTINGS_NONE);
    }
    return 1;
}

bool GrowingBlock::updateMain()
{
    updateState();
    collider.updatePosition();
    knocksOff = false;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    if (updateFunction == &restFunction)
        destroyInactive(0);
    return true;
}

s32 GrowingBlock::onCreate()
{
    kind = settings & SETTING_KIND;
    startY = position.y;
    unk4C0 = FX32(1);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    picture = 0;
    targetGrowth = 0;
    growth = 0;
    colliderScale.x = scale.x;
    colliderScale.y = scale.y;
    colliderScale.z = scale.z;
    colliderInfo.topCallback = topKnockCallback;
    colliderInfo.bottomCallback = bottomKnockCallback;
    colliderInfo.sideCallback = NULL;
    colliderInfo.left = FX32(-8);
    colliderInfo.top = BLOCK_SIZE;
    colliderInfo.right = FX32(8);
    colliderInfo.bottom = 0;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
    reset();
    activeSize.x = 32;
    activeSize.y = 128;
    viewOffset.x = 0;
    viewOffset.y = 64;
    unk4C4 = FX32(8);
    spriteScale.x = FX32(1);
    spriteScale.y = FX32(1);
    switchState(restFunction);
    return 1;
}

// After it grew.
bool GrowingBlock::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    if (kind == KIND_SHRINKS && shrinkTimer != 0) {
        shrinkTimer--;
        updateHits();
    } else if (kind == KIND_SHRINKS) {
        growth -= GROWTH_SPEED;
        if (growth <= 0) {
            growth = 0;
            switchState(restFunction);
        } else {
            updateHits();
        }
    } else {
        updateHits();
    }
    updateCollider();
    return true;
}

inline void GrowingBlock::stretch()
{
    if (velocity.y > 0) {
        spriteScale.x += STRETCH_STEP;
        if (spriteScale.x >= MAX_STRETCH)
            spriteScale.x = MAX_STRETCH;
    } else {
        knocksOff = false;
        spriteScale.x -= STRETCH_STEP;
        if (spriteScale.x <= FX32(1))
            spriteScale.x = FX32(1);
    }
    spriteScale.y = spriteScale.x;
}

inline void GrowingBlock::finishGrowing()
{
    spriteScale.x = FX32(1);
    spriteScale.y = FX32(1);
    picture = 0;
    position.y = startY;
    if (kind == KIND_SHRINKS || targetGrowth != GROWTH_MAX) {
        switchState(waitFunction);
        return;
    }
    Base::destroy();
    Vec2 place(position.x - FX32(8), position.y + BLOCK_SIZE);
    for (s32 i = 0; i < GROWTH_MAX + 1; i++) {
        Stage::stageLayout->changeTile(TILE_PIXEL(place.x), TILE_PIXEL_UP(place.y), USED_BLOCK_TILE);
        place.y += BLOCK_SIZE;
    }
}

bool GrowingBlock::growState()
{
    if (updateStep == 0) {
        velocity.y = HIT_SPEED;
        shrinkTimer = SHRINK_WAIT;
        updateStep++;
        targetGrowth = growth >> 16;
        lastGrowth = targetGrowth;
        u8 sound = targetGrowth;
        if (targetGrowth >= GROW_SOUND_COUNT)
            sound = GROW_SOUND_COUNT - 1;
        SND::playSFX(SFX_GROW, &position, sound);
        targetGrowth++;
        if (targetGrowth >= GROWTH_MAX)
            targetGrowth = GROWTH_MAX;
        picture = 1;
    } else if (updateStep != -1) {
        velocity.y -= HIT_GRAVITY;
        if (velocity.y <= -MAX_FALL_SPEED)
            velocity.y = -MAX_FALL_SPEED;
        if (lastGrowth != targetGrowth)
            stretch();
        applyVelocity();
        updateHits();
        growth += GROWTH_SPEED;
        if (growth >= growths[targetGrowth])
            growth = growths[targetGrowth];
        if (startY >= position.y)
            finishGrowing();
        updateCollider();
    }
    return true;
}

bool GrowingBlock::restState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        updateHits();
    return true;
}

void GrowingBlock::updateCollider()
{
    colliderInfo.top = growth + BLOCK_SIZE;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
}

bool GrowingBlock::updateHits()
{
    if (knocksOff) {
        hitterID = 0;
        for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
            if (playersBelow[i] != -1)
                hitterID = playersBelow[i];
        }
        if (updateFunction == &waitFunction || updateFunction == &restFunction) {
            if (shrinkTimer == 0)
                unk4C0 = scale.y & -FX32(1);
            switchState(growFunction);
        }
        SND::playSFX(SFX_HIT_BLOCK, &position);
    }
    bumpPlayers();
    return false;
}

bool GrowingBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(growFunction);
    return (this->**updateFunction)();
}

bool GrowingBlock::switchState(const StateFunction& function)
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

Object* GrowingBlock::construct()
{
    return new GrowingBlock;
}
