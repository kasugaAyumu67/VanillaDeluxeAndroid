// ov129
#include "Minigame/Games/VersusCoincentration.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/App.hpp"

namespace Minigame {

// Entries of the background with the blocks, four by four for each; its tiles are 32 to a row.
#define BLOCK_ENTRY 0xE380              // the first of the BlockTiles, the others follow to the right
#define NO_BLOCK_ENTRY 0x200
#define BLOCK_TILES 4                   // in both directions
#define ENTRIES_PER_ROW 32

#define TOUCH_FRAMES 128                // SHOW_BLOCKS: how long there is a hint; its time never gets that far

const VersusCoincentration::IndexFunction VersusCoincentration::blockFunctions[BLOCK_STATE_COUNT] = {
    &VersusCoincentration::updateBlockClosed, &VersusCoincentration::updateBlockBounces,
    &VersusCoincentration::updateBlockIsEmptied, &VersusCoincentration::updateBlockWithoutCoins,
    &VersusCoincentration::updateBlockEmpty
};

const VersusCoincentration::IndexFunction VersusCoincentration::bagFunctions[BAG_STATE_COUNT] = {
    &VersusCoincentration::updateBagLies, &VersusCoincentration::updateBagFlies, &VersusCoincentration::updateBagAway,
    &VersusCoincentration::updateBagFalls
};

const VersusCoincentration::IndexFunction VersusCoincentration::warioFunctions[WARIO_STATE_COUNT] = {
    &VersusCoincentration::updateWarioWaits, &VersusCoincentration::updateWarioPunches,
    &VersusCoincentration::updateWarioLaughs, &VersusCoincentration::updateWarioStands,
    &VersusCoincentration::updateWarioFaints
};

void VersusCoincentration::updateShake()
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
static inline void setBlockEntries(const VersusCoincentration::Block& block, u16 first)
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

void VersusCoincentration::drawEmptyBlockTiles(s32 index)
{
    static const u16 entries[Touch::CONSOLE_COUNT] = { 0xD300, 0xC304, 0xB308, 0xA30C };

    setBlockEntries(blocks[index], entries[blocks[index].player]);
}

void VersusCoincentration::drawBlockTiles(s32 index)
{
    Block& block = blocks[index];
    u16 first = BLOCK_ENTRY + block.tiles * BLOCK_TILES;
    if (block.tiles == NO_BLOCK)
        first = NO_BLOCK_ENTRY;
    setBlockEntries(block, first);
}

// ---------------------------------------------------------------- the bag

void VersusCoincentration::drawBag()
{
    if (!bag[0].visible)
        return;
    MtxFx22 matrix;
    setRotation(&matrix, bag[0].angle, FX32(1));
    drawSpriteOnBoth(bagPictures[bag[0].picture], bag[0].x >> 12, bag[0].y >> 12, OWN_PALETTE, &matrix);
}

void VersusCoincentration::updateBagFalls(s32 index)
{
    static const fx32 speeds[2] = { FX32(0.75), FX32(-0.75) };
    static const s32 floorY[FLOOR_COUNT] = COINCENTRATION_FLOORS;
    static const s32 heights[FLOOR_COUNT] = { 18, 18, 18, 26, 26, 26 };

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
    if (y < floorY[bag.bounceFloor] - heights[bag.bounceFloor])
        return;
    bag.speedX = speeds[getSharedRandomBelow(2)];
    bag.speedY = FX32(-3);
    bag.bounces--;
    Sound::playSFXAt(Sound::SFX_MGT_COIN_PUNCH, bag.x);
    if (bag.bounces == 0)
        bag.bounceFloor++;
}

void VersusCoincentration::updateBagAway(s32 index)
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

void VersusCoincentration::updateBagFlies(s32 index)
{
    bag[index].y += bag[index].speedY;
    bag[index].speedY -= FX32(0.0625);
    bag[index].angle += 0x400;
    if (bag[index].y >> 12 > ABOVE_SCREEN)
        return;
    bag[index].y = FX32(ABOVE_SCREEN);
    bag[index].state = BAG_AWAY;
    bag[index].timer = 48;
}

void VersusCoincentration::punchBag()
{
    bag[0].state = BAG_FLIES;
    bag[0].picture = 1;
    bag[0].speedX = 0;
    bag[0].speedY = FX32(-4);
}

void VersusCoincentration::updateBagLies(s32)
{
}

void VersusCoincentration::updateBag()
{
    if (bag[0].active)
        (this->*bagFunctions[bag[0].state])(0);
}

void VersusCoincentration::setupBag()
{
    bag[0].active = true;
    bag[0].visible = true;
    bag[0].picture = 0;
    bag[0].state = BAG_LIES;
    bag[0].angle = 0;
    bag[0].x = FX32(151);
    bag[0].y = FX32(-70);
}

void VersusCoincentration::removeBag()
{
    bag[0].active = false;
    bag[0].visible = false;
}

// ---------------------------------------------------------------- Wario

void VersusCoincentration::makeWarioFaint()
{
    wario[0].state = WARIO_FAINTS;
    wario[0].step = 0;
    wario[0].stepTimer = 0;
    warioFainted = true;
}

void VersusCoincentration::makeWarioLaugh()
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

void VersusCoincentration::drawWario()
{
    if (showsBlocksLeft)                // behind the banner
        drawNumber(App::region == 'U' ? 182 : 144, 88, blocksLeft, ON_UPPER, OWN_PRIORITY, -1, YELLOW_DIGITS);
    if (wario[0].visible)
        drawPictureOnUpper(warioPictures[wario[0].picture], wario[0].x >> 12, wario[0].y >> 12, OWN_PALETTE,
                           OWN_PRIORITY);
}

void VersusCoincentration::updateWarioFaints(s32 index)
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

void VersusCoincentration::updateWarioStands(s32 index)
{
    wario[index].picture = 0;
}

void VersusCoincentration::updateWarioLaughs(s32 index)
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
    if (state >= RESULT)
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

void VersusCoincentration::updateWarioPunches(s32 index)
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

void VersusCoincentration::updateWarioWaits(s32 index)
{
    if (!starterRoulette.isDone())
        return;
    if (wario[index].timer != 0) {
        wario[index].timer--;
        if (wario[index].timer == 24)
            Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_VO_0);
        return;
    }
    wario[index].state = WARIO_PUNCHES;
    wario[index].stepTimer = 0;
}

void VersusCoincentration::updateWario()
{
    if (wario[0].active)
        (this->*warioFunctions[wario[0].state])(0);
}

void VersusCoincentration::setupWario()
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

void VersusCoincentration::removeWario()
{
    wario[0].active = false;
    wario[0].visible = true;
}

// ---------------------------------------------------------------- the hint and the numbers

void VersusCoincentration::drawHint()
{
    if (state == SHOW_BLOCKS && timer <= TOUCH_FRAMES && timer != 0)
        drawTouchHint(224, 160);
}

void VersusCoincentration::drawNumbers()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (numbers[i].visible)
            drawNumber(numbers[i].x >> 12, numbers[i].y >> 12, numbers[i].number, ON_LOWER, OWN_PRIORITY, CENTERED,
                       WHITE_DIGITS);
    }
}

void VersusCoincentration::updateNumbers()
{
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (numbers[i].active && numbers[i].delay != 0) {
            numbers[i].delay--;
            if (numbers[i].delay <= 0)
                numbers[i].visible = true;
        }
    }
}

void VersusCoincentration::startNumber(s32 block)
{
    numbers[block].x = blocks[block].x;
    numbers[block].y = blocks[block].y;
    numbers[block].number = blocks[block].coins;
    numbers[block].player = blocks[block].player;
    numbers[block].active = true;
    numbers[block].delay = 24;
}

// ---------------------------------------------------------------- a block without coins bursts

void VersusCoincentration::drawPieces()
{
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        if (pieces[i].visible)
            drawPictureOnBoth(brickPiecePictures[pieces[i].picture], pieces[i].x >> 12, pieces[i].y >> 12, OWN_PALETTE,
                              OWN_PRIORITY);
    }
}

void VersusCoincentration::updatePieces()
{
    enum { PICTURE_FRAMES = 4, PICTURE_COUNT = 6 };

    for (s32 i = 0; i < PIECE_COUNT; i++) {
        Piece& piece = pieces[i];
        if (!piece.active)
            continue;
        piece.timer++;
        if (piece.timer < PICTURE_FRAMES)
            continue;
        piece.timer = 0;
        piece.picture++;
        if (piece.picture >= PICTURE_COUNT) {
            piece.visible = false;
            piece.active = false;
        }
    }
}

void VersusCoincentration::startPiece(s32 block)
{
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        if (pieces[i].active)
            continue;
        pieces[i].active = true;
        pieces[i].visible = true;
        pieces[i].x = blocks[block].x;
        pieces[i].y = blocks[block].y;
        pieces[i].timer = 0;
        pieces[i].picture = 0;
        return;
    }
}

// ---------------------------------------------------------------- the blocks

void VersusCoincentration::drawBlocks()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        s32 priority = state == SHOW_BLOCKS || blocks[i].state == BLOCK_EMPTY ? 1 : 0;
        s32 x = blocks[i].x >> 12;
        s32 y = blocks[i].y >> 12;
        if (state != SHOW_BLOCKS) {
            if (blocks[i].visible)
                drawPictureOnBoth(brickBlockPicture, x, y, OWN_PALETTE, priority);
        } else if (!blocks[i].touched && blocks[i].coins != 0) {
            drawNumber(x, y, blocks[i].coins, ON_LOWER, OWN_PRIORITY, CENTERED, WHITE_DIGITS);
        }
    }
}

void VersusCoincentration::updateBlockEmpty(s32 index)
{
    blocks[index].present = false;
}

void VersusCoincentration::updateBlockWithoutCoins(s32 index)
{
    Block& block = blocks[index];
    if (block.timer != 0) {
        block.timer--;
        return;
    }
    block.state = BLOCK_EMPTY;
    block.visible = false;
    turnState = TURN_OVER;
}

void VersusCoincentration::updateBlockIsEmptied(s32 index)
{
    Block& block = blocks[index];
    if (block.timer != 0) {
        block.timer--;
        return;
    }
    block.state = BLOCK_EMPTY;
    block.visible = false;
    startNumber(index);
    drawEmptyBlockTiles(index);
}

void VersusCoincentration::updateBlockBounces(s32 index)
{
    Block& block = blocks[index];
    block.y += block.speedY;
    block.speedY += COINCENTRATION_GRAVITY;
    if (block.y < block.startY)
        return;
    block.y = block.startY;
    block.coinsOut++;
    VersusScoreboard::addPlayerScore(block.player, 1);
    makeWarioLaugh();
    if (block.coins == block.coinsOut) {
        block.state = BLOCK_IS_EMPTIED;
        block.timer = 16;
        turnState = TURN_OVER;
    } else {
        block.speedY = FX32(-3);
        throwCoinOut(index);
    }
}

void VersusCoincentration::updateBlockClosed(s32 index)
{
    Block& block = blocks[index];
    if (block.tiles != WHOLE_BLOCK && block.tiles != NO_BLOCK) {
        block.tilesTimer++;
        if (block.tilesTimer >= 4) {
            block.tilesTimer = 0;
            block.tiles++;
            if (block.tiles >= BLOCK_GLEAM_END)
                block.tiles = WHOLE_BLOCK;
            drawBlockTiles(index);
        }
    }

    if (state != PLAY || turnState != PLAYER_CHOOSES)
        return;
    const Touch::State& touch = Touch::consoles[player];
    if (!Touch::isPressed(touch) || !(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
        return;
    s32 x = touch.x - (block.x >> 12);
    s32 y = touch.y - (block.y >> 12);
    if (x <= -16 || x >= 16 || y <= -16 || y >= 16)
        return;

    passCount = 0;
    turnState = PLAYER_HAS_CHOSEN;
    showTouchMark(player);
    if (block.coins != 0) {
        block.state = BLOCK_BOUNCES;
        block.startY = block.y;
        block.speedY = FX32(-3);
        block.coinsOut = 0;
        block.player = player;
        block.visible = true;
        throwCoinOut(index);
        Sound::playGameSFX(Sound::SFX_VS_COIN_WARIO_OK);
    } else {
        startMinusPoints(block.x, block.y, player);
        startPiece(index);
        block.visible = false;
        s32 pan = Sound::getTrackPan(block.x >> 12);
        Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_COIN_BLOCK, ALL_TRACKS, pan);
        Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_VO_1);
        block.state = BLOCK_WITHOUT_COINS;
        block.timer = 32;
        makeWarioFaint();
    }
    scoreboard.stopNameBlinking(player);
    removeBanners(Banner::TURN + player);
    block.tiles = NO_BLOCK;
    drawBlockTiles(index);
}

void VersusCoincentration::updateBlocks()
{
    for (s32 i = 0; i < BLOCK_COUNT; i++)
        (this->*blockFunctions[blocks[i].state])(i);
}

void VersusCoincentration::setupBlocks()
{
    static const s32 rowY[BLOCK_ROWS] = { 48, 112, 176 };

    // Two of every row stay without coins.
    s32 blocked1[BLOCK_ROWS];
    s32 blocked2[BLOCK_ROWS];
    for (s32 i = 0; i < BLOCK_ROWS; i++)
        blocked1[i] = getSharedRandomBelow(BLOCK_COLUMNS);
    for (s32 i = 0; i < BLOCK_ROWS; i++)
        blocked2[i] = (blocked1[i] + getSharedRandomBelow(BLOCK_COLUMNS - 2) + 1) & (BLOCK_COLUMNS - 1);

    s32 column = 0;
    s32 row = 0;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        blocks[i].x = FX32(column * 32 + 16);
        blocks[i].y = FX32(rowY[row]);
        blocks[i].present = true;
        blocks[i].visible = false;
        blocks[i].unk1D = 0;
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
