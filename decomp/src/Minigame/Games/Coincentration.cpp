// ov128
#include "Minigame/Games/Coincentration.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Entries of the background with the blocks, four by four for each; its tiles are 32 to a row.
#define BLOCK_ENTRY 0xE380              // the first of the BlockTiles, the others follow to the right
#define EMPTY_BLOCK_ENTRY 0xE310
#define NO_BLOCK_ENTRY 0x200
#define BLOCK_TILES 4                   // in both directions
#define ENTRIES_PER_ROW 32

static const s32 floorY[Coincentration::FLOOR_COUNT] = COINCENTRATION_FLOORS;
static const s32 bagHeights[Coincentration::FLOOR_COUNT] = { 18, 18, 18, 26, 26, 26 };

const Coincentration::IndexFunction Coincentration::blockFunctions[BLOCK_STATE_COUNT] = {
    &Coincentration::updateBlockClosed, &Coincentration::updateBlockBounces, &Coincentration::updateBlockEmpty
};

const Coincentration::IndexFunction Coincentration::bagFunctions[BAG_STATE_COUNT] = {
    &Coincentration::updateBagLies, &Coincentration::updateBagFlies, &Coincentration::updateBagAway,
    &Coincentration::updateBagFalls
};

const Coincentration::IndexFunction Coincentration::warioFunctions[WARIO_STATE_COUNT] = {
    &Coincentration::updateWarioWaits, &Coincentration::updateWarioPunches, &Coincentration::updateWarioLaughs,
    &Coincentration::updateWarioStands, &Coincentration::updateWarioFaints
};

Coincentration::~Coincentration()
{
}

void Coincentration::updateShake()
{
    if (shakeTimer == 0)
        return;
    shakeTimer--;
    s32 offset = 0;
    if (shakeTimer != 0) {
        s32 shift;
        if (shakeTimer >= 48) {
            offset = 2;
            shift = 3;
        } else if (shakeTimer >= 32) {
            offset = 1;
            shift = 3;
        } else {
            offset = 1;
            shift = 2;
        }
        if ((shakeTimer >> shift & 1) == 0)
            offset = -offset;
    }
    setBG3Offset(0, offset);
}

// ---------------------------------------------------------------- the blocks' tiles

// Four by four entries of the background around the middle of a block. With NO_BLOCK_ENTRY all are the same.
static inline void setBlockEntries(const Coincentration::Block& block, u16 first)
{
    s32 left = (block.x >> 15) - 2;     // whole tiles
    s32 top = (block.y >> 15) - 2;
    u16 place = left + top * ENTRIES_PER_ROW;
    for (s32 y = 0; y < BLOCK_TILES; y++) {
        u16* row = (u16*)G2S_GetBG2ScrPtr() + y * ENTRIES_PER_ROW + place;
        for (s32 x = 0; x < BLOCK_TILES; x++) {
            u16 entry = first != NO_BLOCK_ENTRY ? first + y * ENTRIES_PER_ROW + x : NO_BLOCK_ENTRY;
            MIi_CpuClear16(entry, &row[x], sizeof(u16));
        }
    }
}

void Coincentration::drawEmptyBlockTiles(s32 index)
{
    setBlockEntries(blocks[index], EMPTY_BLOCK_ENTRY);
}

void Coincentration::drawBlockTiles(s32 index)
{
    Block& block = blocks[index];
    u16 first = BLOCK_ENTRY + block.tiles * BLOCK_TILES;
    if (block.tiles == NO_BLOCK)
        first = NO_BLOCK_ENTRY;
    setBlockEntries(block, first);
}

// ---------------------------------------------------------------- the bag

void Coincentration::drawBag()
{
    if (!bag[0].visible)
        return;
    MtxFx22 matrix;
    setRotation(&matrix, bag[0].angle, FX32(1));
    drawSpriteOnBoth(bagPictures[bag[0].picture], bag[0].x >> 12, bag[0].y >> 12, OWN_PALETTE, &matrix);
}

void Coincentration::updateBagFalls(s32 index)
{
    static const fx32 speeds[2] = { FX32(0.75), FX32(-0.75) };

    Bag& bag = this->bag[index];
    bag.x += bag.speedX;
    bag.y += bag.speedY;
    bag.speedY += COINCENTRATION_GRAVITY;
    if (bag.speedX <= 0)
        bag.angle -= 0x400;
    else
        bag.angle += 0x400;

    s32 y = bag.y >> 12;
    if (bag.bounceFloor >= FLOOR_COUNT) {
        if (y >= 208) {
            bag.visible = false;
            bag.active = false;
        }
        return;
    }
    if (bag.bounces == 0) {
        bag.bounces = 1;
        return;
    }
    if (y < floorY[bag.bounceFloor] - bagHeights[bag.bounceFloor])
        return;
    bag.speedX = speeds[getRandomBelow(2)];
    bag.speedY = FX32(-3);
    bag.bounces--;
    Sound::playSFXAt(Sound::SFX_MGT_COIN_PUNCH, bag.x);
    if (bag.bounces == 0)
        bag.bounceFloor++;
}

void Coincentration::updateBagAway(s32 index)
{
    if (bag[index].timer != 0) {
        bag[index].timer--;
        return;
    }
    bag[index].state = BAG_FALLS;
    bag[index].speedY = 0;
    bag[index].bounces = 1;
    bag[index].bounceFloor = 0;
    releaseCoins();
}

void Coincentration::updateBagFlies(s32 index)
{
    bag[index].y += bag[index].speedY;
    bag[index].speedY -= FX32(0.0625);
    bag[index].angle += 0x400;
    if (bag[index].y >> 12 > ABOVE_SCREEN)
        return;
    bag[index].y = FX32(ABOVE_SCREEN);
    bag[index].state = BAG_AWAY;
    bag[index].timer = 48;
    releaseCoins();
}

void Coincentration::punchBag()
{
    bag[0].state = BAG_FLIES;
    bag[0].picture = 1;
    bag[0].speedX = 0;
    bag[0].speedY = FX32(-4);
}

void Coincentration::updateBagLies(s32)
{
}

void Coincentration::updateBag()
{
    if (bag[0].active)
        (this->*bagFunctions[bag[0].state])(0);
}

void Coincentration::setupBag()
{
    bag[0].active = true;
    bag[0].visible = true;
    bag[0].picture = 0;
    bag[0].state = BAG_LIES;
    bag[0].angle = 0;
    bag[0].x = FX32(151);
    bag[0].y = FX32(-70);
}

void Coincentration::removeBag()
{
    bag[0].active = false;
    bag[0].visible = false;
}

// ---------------------------------------------------------------- Wario

void Coincentration::makeWarioFaint()
{
    wario[0].state = WARIO_FAINTS;
    wario[0].step = 0;
    wario[0].stepTimer = 0;
    warioFainted = true;
}

void Coincentration::makeWarioLaugh()
{
    if (warioFainted)
        return;
    wario[0].timer = 60;
    if (wario[0].state == WARIO_LAUGHS)
        return;
    wario[0].state = WARIO_LAUGHS;
    wario[0].step = 0;
    wario[0].stepTimer = 0;
}

void Coincentration::drawWario()
{
    if (wario[0].visible)
        drawPictureOnUpper(warioPictures[wario[0].picture], wario[0].x >> 12, wario[0].y >> 12, OWN_PALETTE,
                           OWN_PRIORITY);
}

void Coincentration::updateWarioFaints(s32 index)
{
    enum { STEP_COUNT = 12, FIRST_LYING_STEP = 7 };
    static const u8 times[STEP_COUNT] = { 30, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 120 };
    static const u8 pictures[STEP_COUNT] = { 0, 10, 11, 12, 13, 14, 13, 14, 13, 14, 13, 14 };

    Wario& wario = this->wario[index];
    wario.stepTimer++;
    if (wario.stepTimer < times[wario.step])
        return;
    wario.stepTimer = 0;
    wario.step++;
    if (wario.step < STEP_COUNT) {
        wario.picture = pictures[wario.step];
        return;
    }
    if (state == SHOW_BLOCKS) {
        wario.step = FIRST_LYING_STEP;
        return;
    }
    wario.state = WARIO_STANDS;
    wario.step = 0;
    wario.stepTimer = 0;
    wario.timer = 0;
    warioFainted = false;
}

void Coincentration::updateWarioStands(s32 index)
{
    wario[index].picture = 0;
}

void Coincentration::updateWarioLaughs(s32 index)
{
    enum { STEP_COUNT = 4 };
    static const u8 times[STEP_COUNT] = { 4, 4, 6, 4 };
    static const u8 pictures[STEP_COUNT] = { 0, 8, 9, 8 };

    Wario& wario = this->wario[index];
    wario.stepTimer++;
    if (wario.stepTimer >= times[wario.step]) {
        wario.stepTimer = 0;
        wario.step++;
        wario.step &= STEP_COUNT - 1;
    }
    wario.picture = pictures[wario.step];
    if (state == SHOW_BLOCKS)
        return;
    if (wario.timer != 0) {
        wario.timer--;
        return;
    }
    wario.state = WARIO_STANDS;
    wario.step = 0;
    wario.stepTimer = 0;
    wario.timer = 0;
}

void Coincentration::updateWarioPunches(s32 index)
{
    enum { STEP_COUNT = 14, SHAKE_STEP = 4, HIT_STEP = 5 };
    static const u16 times[STEP_COUNT] = { 60, 6, 4, 2, 2, 2, 2, 2, 2, 3, 3, 4, 40, 4 };
    static const u8 pictures[STEP_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 5, 6, 5, 6, 5, 6, 7 };

    Wario& wario = this->wario[index];
    wario.stepTimer++;
    if (wario.stepTimer < times[wario.step])
        return;
    wario.stepTimer = 0;
    wario.step++;
    if (wario.step == SHAKE_STEP)
        shakeTimer = 64;
    if (wario.step == HIT_STEP) {
        punchBag();
        Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_PUNCH);
    }
    if (wario.step < STEP_COUNT) {
        wario.picture = pictures[wario.step];
        return;
    }
    wario.timer = 180;
    wario.state = WARIO_LAUGHS;
    wario.step = 0;
    wario.stepTimer = 0;
    state++;
}

void Coincentration::updateWarioWaits(s32 index)
{
    if (wario[index].timer != 0) {
        wario[index].timer--;
        if (wario[index].timer == 24)
            Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_VO_0);
        return;
    }
    wario[index].state = WARIO_PUNCHES;
    wario[index].stepTimer = 0;
}

void Coincentration::updateWario()
{
    if (wario[0].active)
        (this->*warioFunctions[wario[0].state])(0);
}

void Coincentration::setupWario()
{
    wario[0].active = true;
    wario[0].state = WARIO_WAITS;
    wario[0].visible = true;
    wario[0].timer = 40;
    wario[0].stepTimer = 0;
    wario[0].picture = 0;
    wario[0].step = 0;
    wario[0].x = FX32(112);
    wario[0].y = FX32(142);
}

void Coincentration::removeWario()
{
    wario[0].active = false;
    wario[0].visible = true;
}

// ---------------------------------------------------------------- the hint and the numbers

void Coincentration::drawHint()
{
    if (state == SHOW_BLOCKS && timer <= TOUCH_FRAMES && timer != 0)
        drawTouchHint(224, 160);
}

void Coincentration::drawNumbers()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (numbers[i].visible)
            drawNumber(numbers[i].x >> 12, numbers[i].y >> 12, numbers[i].number, ON_LOWER, OWN_PRIORITY, CENTERED,
                       YELLOW_DIGITS);
    }
}

void Coincentration::updateNumbers()
{
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (numbers[i].active && numbers[i].delay != 0) {
            numbers[i].delay--;
            if (numbers[i].delay <= 0)
                numbers[i].visible = true;
        }
    }
}

void Coincentration::startNumber(s32 block)
{
    numbers[block].x = blocks[block].x;
    numbers[block].y = blocks[block].y;
    numbers[block].number = blocks[block].coins;
    numbers[block].active = true;
    numbers[block].delay = 24;
}

// ---------------------------------------------------------------- the pieces of a broken block

void Coincentration::drawPieces()
{
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        if (pieces[i].visible)
            drawSpriteOnBoth(brickPiecePictures[pieces[i].picture], pieces[i].x >> 12, pieces[i].y >> 12, NULL);
    }
}

void Coincentration::updatePieces()
{
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        Piece& piece = pieces[i];
        if (!piece.active)
            continue;
        if (piece.timer == 0) {
            piece.active = false;
            piece.visible = false;
            return;                     // the others miss this frame
        }
        piece.timer--;
        piece.x += piece.speedX;
        piece.y += piece.speedY;
        piece.speedY += FX32(0.09375);
        if (piece.speedX > FX32(0.1875))
            piece.speedX -= FX32(0.09375);
        else if (piece.speedX < FX32(-0.1875))
            piece.speedX += FX32(0.09375);
    }
}

void Coincentration::startPieces(s32 block)
{
    enum { NEW_PIECES = 4 };
    static const u16 angles[NEW_PIECES] = { 0xB000, 0xD000, 0x9000, 0xF000 };
    static const s32 offsets[NEW_PIECES][2] = { { -4, -4 }, { 4, -4 }, { -4, 4 }, { 4, 4 } };

    for (s32 i = 0; i < NEW_PIECES; i++) {
        if (pieces[i].active)
            continue;
        pieces[i].active = true;
        pieces[i].visible = true;
        pieces[i].x = blocks[block].x + offsets[i][0] * FX32(1);
        pieces[i].y = blocks[block].y + offsets[i][1] * FX32(1);
        pieces[i].speedX = FX_Mul(FX_Cos(angles[i]), FX32(2));
        pieces[i].speedY = FX_Mul(FX_Sin(angles[i]), FX32(2));
        pieces[i].timer = 24;
    }
}

// ---------------------------------------------------------------- the coins that the player has

void Coincentration::drawRecordCoins()
{
    if (state < PLAY)
        return;
    drawPictureOnUpper(pictures[RECORD], 128, 12, OWN_PALETTE, OWN_PRIORITY);
    drawCoin(104, 28, ON_UPPER, OWN_PRIORITY);
    drawSpriteOnUpper(pictures[TIMES], 122, 28, NULL);
    drawNumber(140, 28, recordBefore, ON_UPPER, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
}

void Coincentration::drawCoinCount()
{
    if (state < PLAY)
        return;
    drawPictureOnUpper(pictures[POINTS], 128, 76, OWN_PALETTE, OWN_PRIORITY);
    drawCoin(108, 92, ON_UPPER, OWN_PRIORITY);
    drawSpriteOnUpper(pictures[TIMES], 126, 92, NULL);
    drawNumber(144, 92, getShownCoins(), ON_UPPER, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
}

void Coincentration::updateCounter()
{
    if (!counter.active || counter.count == counter.shownCount)
        return;
    counter.timer++;
    if (counter.timer >= 8) {
        counter.timer = 0;
        counter.shownCount++;
    }
}

// ---------------------------------------------------------------- the blocks

void Coincentration::drawBlocks()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        bool empty = blocks[i].state == BLOCK_EMPTY;
        s32 priority = empty || state == SHOW_BLOCKS ? 1 : 0;
        s32 x = blocks[i].x >> 12;
        s32 y = blocks[i].y >> 12;
        if (state != SHOW_BLOCKS) {
            if (blocks[i].visible)      // never when it is empty: there is no second picture
                drawPictureOnBoth((&brickBlockPicture)[empty], x, y, OWN_PALETTE, priority);
        } else if (!blocks[i].touched && blocks[i].coins != 0) {
            drawNumber(x, y, blocks[i].coins, ON_LOWER, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
        }
    }
}

void Coincentration::updateBlockEmpty(s32 index)
{
    blocks[index].present = false;
}

void Coincentration::updateBlockBounces(s32 index)
{
    Block& block = blocks[index];
    block.y += block.speedY;
    block.speedY += COINCENTRATION_GRAVITY;
    if (block.y < block.startY)
        return;
    block.y = block.startY;
    block.coinsOut++;
    makeWarioLaugh();
    if (block.coins == block.coinsOut) {
        block.state = BLOCK_EMPTY;
        block.visible = false;
        drawEmptyBlockTiles(index);
        startNumber(index);
    } else {
        block.speedY = FX32(-3);
        throwCoinOut(index);
    }
}

void Coincentration::updateBlockClosed(s32 index)
{
    Block& block = blocks[index];
    if (block.tiles != WHOLE_BLOCK) {
        block.tilesTimer++;
        if (block.tilesTimer >= 4) {
            block.tilesTimer = 0;
            block.tiles++;
            if (block.tiles >= BLOCK_GLEAM_END)
                block.tiles = WHOLE_BLOCK;
            drawBlockTiles(index);
        }
    }

    if (state != PLAY)
        return;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch))
        return;
    s32 x = touch.x - (block.x >> 12);
    s32 y = touch.y - (block.y >> 12);
    if (x <= -16 || x >= 16 || y <= -16 || y >= 16)
        return;

    block.touched = true;
    if (block.coins != 0) {
        block.state = BLOCK_BOUNCES;
        block.startY = block.y;
        block.speedY = FX32(-3);
        block.coinsOut = 0;
        block.visible = true;
        throwCoinOut(index);
    } else {
        startPieces(index);
        block.visible = false;
        state = GAME_ENDS;
        timer = END_FRAMES;
        s32 pan = Sound::getTrackPan(block.x >> 12);
        Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_COIN_BLOCK, ALL_TRACKS, pan);
        Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_VO_1);
        block.state = BLOCK_EMPTY;
        compareWithRecord();
    }
    block.tiles = NO_BLOCK;
    drawBlockTiles(index);
}

void Coincentration::updateBlocks()
{
    for (s32 i = 0; i < BLOCK_COUNT; i++)
        (this->*blockFunctions[blocks[i].state])(i);
}

void Coincentration::setupBlocks()
{
    static const s32 rowY[BLOCK_ROWS] = { 48, 112, 176 };

    // Two of every row stay without coins.
    s32 blocked1[BLOCK_ROWS];
    s32 blocked2[BLOCK_ROWS];
    for (s32 i = 0; i < BLOCK_ROWS; i++)
        blocked1[i] = getRandomBelow(BLOCK_COLUMNS);
    for (s32 i = 0; i < BLOCK_ROWS; i++)
        blocked2[i] = (blocked1[i] + getRandomBelow(BLOCK_COLUMNS - 2) + 1) & (BLOCK_COLUMNS - 1);

    s32 column = 0;
    s32 row = 0;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        blocks[i].x = FX32(column * 32 + 16);
        blocks[i].y = FX32(rowY[row]);
        blocks[i].present = true;
        blocks[i].visible = false;
        blocks[i].tiles = WHOLE_BLOCK;
        blocks[i].tilesTimer = 0;
        drawBlockTiles(i);
        column++;
        if (column >= BLOCK_COLUMNS) {
            column = 0;
            row++;
        }
    }
    for (s32 i = 0; i < BLOCK_ROWS; i++) {
        blocks[i * BLOCK_COLUMNS + blocked1[i]].blocked = true;
        blocks[i * BLOCK_COLUMNS + blocked2[i]].blocked = true;
    }
}

}
