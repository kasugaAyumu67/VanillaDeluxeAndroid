// ov127
#include "Minigame/Banner.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Spark.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/App.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define MAIN_SPRITE_TILES 0x6400000     // the hardware's addresses
#define SUB_SPRITE_TILES 0x6600000

#define TILE_SIZE 32
#define SLOT_COUNT 3
#define TALL_SLOT 0                     // the others are half as large and next to each other
#define SMALL_SLOT_1 1
#define SMALL_SLOT_2 2

#define BUTTON_HALF_WIDTH 64
#define BUTTON_HALF_HEIGHT 19

Banner banners[MAX_BANNERS];
s16 bannerSpeed = 16;
s32 buttonsEnabled = true;
s32 quitPressed;
u32 bannerWinners;

bool usedSlotsUpper[SLOT_COUNT];        // of the upper screen; with 3D on both screens the only ones
bool usedSlotsLower[SLOT_COUNT];

const Banner::Function bannerStartFunctions[Banner::USUAL_MOTION] = {
    NULL, &Banner::startFromAbove, &Banner::startFromBelow, &Banner::startFromLeft, &Banner::startFromRight,
    &Banner::startGrowSparkle, &Banner::startGrowSparkle, &Banner::startShrinkRock, &Banner::startGrow,
    &Banner::startGrowSparkle, &Banner::startShrinkRock, &Banner::startSpread, &Banner::startDrop, &Banner::startLevel,
    &Banner::startSlideIn, &Banner::startBounceIn
};

const Banner::Function bannerUpdateFunctions[Banner::USUAL_MOTION] = {
    NULL, &Banner::updateFromAbove, &Banner::updateFromBelow, &Banner::updateFromLeft, &Banner::updateFromRight,
    &Banner::updateGrow, &Banner::updateGrow, &Banner::updateShrinkRock, &Banner::updateGrow, &Banner::updateGrow,
    &Banner::updateShrinkRock, &Banner::updateSpread, &Banner::updateDrop, NULL, &Banner::updateSlideIn,
    &Banner::updateBounceIn
};

const Banner::Function bannerDrawFunctions[Banner::USUAL_MOTION] = {
    NULL, NULL, NULL, NULL, NULL, &Banner::drawGrow, &Banner::drawGrowLarge, &Banner::drawShrinkRock, &Banner::drawGrow,
    &Banner::drawGrow2, &Banner::drawShrinkRock2, &Banner::drawSpread, NULL, &Banner::drawLevel, NULL,
    &Banner::drawBounceIn
};

// ---------------------------------------------------------------- for the games

void setBannerVisible(s32 kind, bool visible)
{
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind == kind)
            banners[i].visible = visible;
    }
}

void removeBanners(s32 kind)
{
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (kind == Banner::ALL_KINDS ? banners[i].kind != Banner::NO_KIND : banners[i].kind == kind)
            banners[i].remove();
    }
}

bool isButtonPressed(s32 kind)
{
    u32 console;
    if (Touch::getFirstConsolePressed(&console)) {
        s32 x = Touch::consoles[console].x;
        s32 y = Touch::consoles[console].y;
        for (s32 i = 0; i < MAX_BANNERS; i++) {
            Banner& banner = banners[i];
            if (banner.kind != kind || !banner.arrived || banner.side == ON_UPPER)
                continue;
            s32 distanceX = banner.position.x - x;
            s32 distanceY = banner.position.y - y;
            if (distanceX <= BUTTON_HALF_WIDTH && distanceX >= -BUTTON_HALF_WIDTH && distanceY <= BUTTON_HALF_HEIGHT &&
                distanceY >= -BUTTON_HALF_HEIGHT && buttonsEnabled) {
                banner.press();
                if (kind == Banner::QUIT_BUTTON || kind == Banner::QUIT_BUTTON_2)
                    quitPressed = true;
            }
        }
        return false;
    }
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind == kind && banners[i].isPressDone()) {
            if (kind != Banner::QUIT_BUTTON && kind != Banner::QUIT_BUTTON_2)
                buttonsEnabled = true;
            return true;
        }
    }
    return false;
}

void showBanner(s32 kind, s32 x, s32 y, s32 side, s32 priority, s16 motion)
{
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind == Banner::NO_KIND) {
            banners[i].setup(kind, x, y, side, priority, motion);
            return;
        }
    }
}

void initBanners()
{
    removeBanners(Banner::ALL_KINDS);
    for (s32 i = 0; i < MAX_SPARKS; i++)
        sparks[i].timer = 0;
    for (s32 i = 0; i < SLOT_COUNT; i++) {
        usedSlotsUpper[i] = false;
        usedSlotsLower[i] = false;
    }
    bannerSpeed = 16;
    buttonsEnabled = true;
    quitPressed = false;
}

void drawBanners()
{
    // The large slot's text comes first, so it is in front.
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind != Banner::NO_KIND && banners[i].tileSlot == TALL_SLOT)
            banners[i].draw();
    }
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind != Banner::NO_KIND && banners[i].tileSlot != TALL_SLOT)
            banners[i].draw();
    }
}

void updateBanners()
{
    for (s32 i = 0; i < MAX_BANNERS; i++) {
        if (banners[i].kind != Banner::NO_KIND)
            banners[i].update();
    }
}

// ---------------------------------------------------------------- the room for graphics

static inline void setSlotUsed(s32 side, s32 slot, bool used)
{
    if (currentGame->get3DMode() == GameScene::DOUBLE_3D) {
        usedSlotsUpper[slot] = used;
    } else if (side == ON_BOTH) {
        usedSlotsUpper[slot] = used;
        usedSlotsLower[slot] = used;
    } else if (side == ON_LOWER) {
        usedSlotsLower[slot] = used;
    } else {
        usedSlotsUpper[slot] = used;
    }
}

void Banner::freeSlot(s32 side, s32 slot)
{
    setSlotUsed(side, slot, false);
}

void Banner::useSlot(s32 side, s32 slot)
{
    setSlotUsed(side, slot, true);
}

bool Banner::isSlotUsed(s32 side, s32 slot)
{
    if (currentGame->get3DMode() == GameScene::DOUBLE_3D)
        return usedSlotsUpper[slot];
    if (side == ON_BOTH)
        return usedSlotsUpper[slot] || usedSlotsLower[slot];
    return side == ON_LOWER ? usedSlotsLower[slot] : usedSlotsUpper[slot];
}

// ---------------------------------------------------------------- one banner

Banner::Banner()
{
    kind = NO_KIND;
}

Banner::~Banner()
{
}

void Banner::remove()
{
    if (kind != QUIT_BUTTON && kind != QUIT_BUTTON_2) {
        freeSlot(side, tileSlot);
        if (tall && tileSlot != TALL_SLOT)
            freeSlot(side, tileSlot + 1);
    }
    kind = NO_KIND;
}

void Banner::draw()
{
    if (kind == NO_KIND || !visible)
        return;
    if (isSet(drawFunction))
        (this->*drawFunction)();
    else
        drawPicture();
}

void Banner::update()
{
    if (kind != NO_KIND && isSet(updateFunction))
        (this->*updateFunction)();
}

// first and second: the tiles of the screens it is for, or 0.
static inline void loadTiles(s32 kind, u32 first, u32 second, s32 tile)
{
    if (first != 0)
        MI_UncompressLZ16(bannerTiles[kind], (void*)(first + tile * TILE_SIZE));
    if (second != 0)
        MI_UncompressLZ16(bannerTiles[kind], (void*)(second + tile * TILE_SIZE));
}

void Banner::setup(s32 kind, s32 x, s32 y, s32 side, s32 priority, s16 motion)
{
    const s32 slotTiles[SLOT_COUNT] = { 0x380, 0x300, 0x340 };

    u32 tiles;
    u32 otherTiles = 0;
    if (currentGame->get3DMode() == GameScene::DOUBLE_3D) {
        tiles = MAIN_SPRITE_TILES;
    } else if (side == ON_LOWER) {
        tiles = GX_GetDispSelect() == 1 ? SUB_SPRITE_TILES : MAIN_SPRITE_TILES;
    } else if (side == ON_UPPER) {
        tiles = GX_GetDispSelect() == 1 ? MAIN_SPRITE_TILES : SUB_SPRITE_TILES;
    } else {
        tiles = SUB_SPRITE_TILES;
        otherTiles = MAIN_SPRITE_TILES;
    }

    switch (kind) {
    case PLAY_AGAIN_BUTTON:
        tall = true;
        loadTiles(kind, tiles, otherTiles, slotTiles[SMALL_SLOT_1]);
        tileSlot = SMALL_SLOT_1;
        useSlot(side, SMALL_SLOT_1);
        useSlot(side, SMALL_SLOT_2);
        break;

    case QUIT_BUTTON:
    case QUIT_BUTTON_2:
        break;

    case CLEAR:
    case GOAL:
    case HIGH_SCORE:
    case PERFECT:
    case GAME_OVER:
    case YOU_WIN:
    case YOU_LOSE:
    case TOO_BAD:
    case DRAW:
    case START:
    case TIMES_UP:
    case LOVES_ME:
    case REALLY_LOVES_ME_NOT:
    case REALLY_LOVES_ME:
    case LOVES_ME_NOT:
    case NO_PLAYABLE_CARDS:
    case REMAINING_BLOCKS:
    case WINNERS:
        tall = true;
        if (!isSlotUsed(side, TALL_SLOT)) {
            loadTiles(kind, tiles, otherTiles, slotTiles[TALL_SLOT]);
            tileSlot = TALL_SLOT;
            useSlot(side, TALL_SLOT);
        } else {
            if (isSlotUsed(side, SMALL_SLOT_1) || isSlotUsed(side, SMALL_SLOT_2))
                return;
            loadTiles(kind, tiles, otherTiles, slotTiles[SMALL_SLOT_1]);
            tileSlot = SMALL_SLOT_1;
            useSlot(side, SMALL_SLOT_1);
            useSlot(side, SMALL_SLOT_2);
        }
        break;

    default:
        tall = false;
        if (!isSlotUsed(side, SMALL_SLOT_1)) {
            loadTiles(kind, tiles, otherTiles, slotTiles[SMALL_SLOT_1]);
            tileSlot = SMALL_SLOT_1;
            useSlot(side, SMALL_SLOT_1);
        } else if (!isSlotUsed(side, SMALL_SLOT_2)) {
            loadTiles(kind, tiles, otherTiles, slotTiles[SMALL_SLOT_2]);
            tileSlot = SMALL_SLOT_2;
            useSlot(side, SMALL_SLOT_2);
        } else {
            if (isSlotUsed(side, TALL_SLOT))
                return;
            loadTiles(kind, tiles, otherTiles, slotTiles[TALL_SLOT]);
            tileSlot = TALL_SLOT;
            useSlot(side, TALL_SLOT);
        }
        break;
    }

    visible = true;
    this->kind = kind;
    position.x = x;
    position.y = y;
    target = position;
    this->side = side;
    this->priority = priority;
    arrived = false;

    if (motion != USUAL_MOTION) {
        this->motion = motion;
    } else {
        switch (kind) {
        case DRAW:
            this->motion = GROW;
            break;
        case CLEAR:
        case GOAL:
        case HIGH_SCORE:
        case PERFECT:
            this->motion = GROW_SPARKLE_2;
            break;
        case GAME_OVER:
        case TIMES_UP:
            this->motion = SHRINK_ROCK_2;
            break;
        case PLAY_AGAIN_BUTTON:
            this->motion = FROM_LEFT;
            break;
        case QUIT_BUTTON:
        case QUIT_BUTTON_2:
            this->motion = FROM_RIGHT;
            break;
        case LEVEL:
            this->motion = LEVEL_NUMBER;
            break;
        default:
            this->motion = STILL;
            break;
        }
    }

    const GXOamAttr* picture = bannerPictures[this->kind];
    if (isPlayerTurn()) {
        s32 player = this->kind - TURN;
        if (player == Net::localAid) {
            Sound::playGameSFX(Sound::SFX_VS_PLAYER_YOU);
            picture = turnPictures[player];
        } else {
            Sound::playGameSFX(Sound::SFX_VS_PLAYER_OTHERS);
            picture = otherTurnPictures[player];
        }
    } else if (this->kind == PASS) {
        Sound::playGameSFX(Sound::SFX_VS_PLAYER_PASS);
    }

    spriteCount = copyPicture(picture, sprites, slotTiles[tileSlot]);
    if (isSet(bannerStartFunctions[this->motion]))
        (this->*bannerStartFunctions[this->motion])();
    updateFunction = bannerUpdateFunctions[this->motion];
    drawFunction = bannerDrawFunctions[this->motion];

    if (isPlayerTurn()) {
        if (this->kind - TURN != Net::localAid)
            drawFunction = &Banner::drawTurn;
        return;
    }
    if (this->kind >= PLAY_AGAIN_BUTTON && this->kind <= QUIT_BUTTON_2) {
        drawFunction = &Banner::drawButton;
        return;
    }
    if (this->kind != WINNERS)
        return;

    drawFunction = &Banner::drawWinners;
    u32 winners = bannerWinners;
    s32 tile = slotTiles[tileSlot];
    s32 winnerCount = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (winners & 1 << i)
            winnerCount++;
    }
    spriteCount = copyPicture(winnerPictures[winnerCount > 1 ? WINNERS_WIN : WINNER_WINS], sprites, tile);

    // The names follow, "&" behind the last but one, and at the end the comma.
    s16 next = spriteCount;
    s32 named = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!(winners & 1 << i))
            continue;
        nameSpriteCounts[i] = copyPicture(winnerPictures[WINNER_NAMES + i], &sprites[next], tile);
        named++;
        next += nameSpriteCounts[i];
        if (App::region != 'J' && named == winnerCount - 1) {
            andSpriteCount = copyPicture(winnerPictures[WINNER_AND], &sprites[next], tile);
            next += andSpriteCount;
        }
    }
    if (App::region != 'J' && winnerCount > 2) {
        commaSprite = next;
        copyPicture(winnerPictures[WINNER_COMMA], &sprites[next], tile);
    }
}

// ---------------------------------------------------------------- the buttons

bool Banner::isPressDone()
{
    return updateFunction == &Banner::updatePress && time == endTime;
}

void Banner::drawPressedButton()
{
    drawPictureOn(buttonPictures[kind == PLAY_AGAIN_BUTTON ? 1 : 3], position.x, position.y, side, priority);
}

void Banner::drawButton()
{
    drawPictureOn(buttonPictures[kind == PLAY_AGAIN_BUTTON ? 0 : 2], position.x, position.y, side, priority);
}

void Banner::updatePress()
{
    Math::stepFx(time, endTime, FX32(1));
}

void Banner::press()
{
    buttonsEnabled = false;
    switch (kind) {
    case PLAY_AGAIN_BUTTON:
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
        break;
    case QUIT_BUTTON:
    case QUIT_BUTTON_2:
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
        break;
    }
    time = 0;
    endTime = FX32(16);
    updateFunction = &Banner::updatePress;
    drawFunction = &Banner::drawPressedButton;
}

void Banner::drawPicture()
{
    drawPictureOn(sprites, position.x, position.y, side, priority);
}

}
