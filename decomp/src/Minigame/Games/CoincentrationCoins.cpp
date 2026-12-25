// ov128
#include "Minigame/Games/Coincentration.hpp"
#include "Game/Game.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Spark.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_LOWER_MAP 0xED00           // of vs_wrecking_crew.narc
#define FILE_BACKGROUND_PALETTE 0xED01
#define FILE_UPPER_MAP 0xED02
#define FILE_SPRITE_TILES 0xED03
#define FILE_SPRITE_PALETTE 0xED04
#define FILE_BACKGROUND_TILES 0xED06
#define BACKGROUND_TILES_START 0x4000   // behind those of the common screens, like the colors
#define BACKGROUND_PALETTE_START 0x120
#define BACKGROUND_PALETTE_SIZE 0xE0
#define EMPTY_ENTRY 0x200

#define COIN_JUMP_SPEED FX32(-4.5)
#define COIN_FLIGHT_FRAMES 32           // to the counter

static const s32 floorY[Coincentration::FLOOR_COUNT] = COINCENTRATION_FLOORS;
static const s32 coinHeights[Coincentration::FLOOR_COUNT] = { 16, 16, 16, 24, 24, 24 };  // of their middle

const Coincentration::StateFunction Coincentration::stateFunctions[STATE_COUNT] = {
    &Coincentration::updateNothing, &Coincentration::updateCoinsFall, &Coincentration::updatePlay,
    &Coincentration::updateGameEnds, &Coincentration::updateResult, &Coincentration::updateShowBlocks
};

const Coincentration::IndexFunction Coincentration::coinFunctions[COIN_STATE_COUNT] = {
    &Coincentration::updateCoinWaits, &Coincentration::updateCoinBounces, &Coincentration::updateCoinRolls,
    &Coincentration::updateCoinDrops, &Coincentration::updateCoinInside, &Coincentration::updateCoinJumpsOut
};

// ---------------------------------------------------------------- the coins

void Coincentration::throwCoinOut(s32 index)
{
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        if (!coin.active || coin.state != COIN_INSIDE || coin.block != index)
            continue;
        coin.y = blocks[index].y - FX32(32);
        coin.visible = true;
        coin.state = COIN_JUMPS_OUT;
        coin.speedY = COIN_JUMP_SPEED;
        coin.timer = 0;
        s32 pan = Sound::getTrackPan(blocks[index].x >> 12);
        Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_COIN_PUNCH, ALL_TRACKS, pan);
        return;
    }
}

void Coincentration::drawFallingCoins()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        if (!coin.visible)
            continue;
        s32 priority = coin.state >= COIN_DROPS ? 1 : 0;
        drawSpriteOnBoth(coinPictures[coin.picture], coin.x >> 12, coin.y >> 12, OWN_PALETTE, priority, NULL);
    }
}

void Coincentration::updateCoinJumpsOut(s32 index)
{
    Coin& coin = fallingCoins[index];
    fx32 speed = coin.speedY;
    coin.y += speed;
    coin.speedY += FX32(0.375);
    if (speed <= 0 && coin.speedY >= 0) {
        s32 pan = Sound::getTrackPan(coin.x >> 12);
        Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_COIN_COIN, ALL_TRACKS, pan);
    }
    if (coin.speedY < 0 || coin.y >> 12 <= floorY[coin.floor] - 32)
        return;
    coin.state = COIN_INSIDE;
    coin.visible = false;
    coin.active = false;
    counter.count++;
    Vec2 place(coin.x, coin.y);
    Vec2 target(FX32(108), FX32(-132));
    startSpark(Spark::PRIZE, COIN_FLIGHT_FRAMES, &place, &place, &target, onCoinArrival);
}

void Coincentration::onCoinArrival()
{
    giveCoins(1);
}

void Coincentration::updateCoinInside(s32)
{
}

void Coincentration::updateCoinDrops(s32 index)
{
    Coin& coin = fallingCoins[index];
    coin.y += coin.speedY;
    coin.speedY += COINCENTRATION_GRAVITY;
    s32 floor = floorY[coin.floor];
    if (coin.y >> 12 <= floor)
        return;
    coin.x = blocks[coin.block].x;
    coin.y = FX32(floor);
    coin.speedY = 0;
    coin.speedX = 0;
    coin.state = COIN_INSIDE;
    coin.visible = false;
}

void Coincentration::updateCoinRolls(s32 index)
{
    enum { CATCH_DISTANCE = 6 };

    Coin& coin = fallingCoins[index];
    coin.x += coin.speedX;
    coin.y += coin.speedY;
    coin.speedY += COINCENTRATION_GRAVITY;
    keepCoinInside(index);
    s32 y = floorY[coin.floor] - coinHeights[coin.floor];
    if (coin.y >> 12 > y) {
        coin.y = FX32(y);
        coin.speedY = 0;
        if (coin.speedX == 0) {
            if (getRandomBelow(2) & 1)
                coin.speedX = FX32(0.75);
            else
                coin.speedX = FX32(-0.75);
        }
    }
    if (coin.y != FX32(y))
        return;

    s32 x = coin.x >> 12;
    for (s32 column = 0; column < BLOCK_COLUMNS; column++) {
        s32 blockID = (coin.floor - (FLOOR_COUNT - BLOCK_ROWS)) * BLOCK_COLUMNS + column;
        Block& block = blocks[blockID];
        s32 distance = (block.x >> 12) - x;
        if (distance > -CATCH_DISTANCE && distance < CATCH_DISTANCE && !block.blocked
            && block.coins < MAX_BLOCK_COINS) {
            block.coins++;
            coin.state = COIN_DROPS;
            coin.speedY = FX32(0.125);
            coin.block = blockID;
            return;
        }
    }
}

void Coincentration::updateCoinBounces(s32 index)
{
    static const fx32 speeds[3] = { 0, FX32(0.75), FX32(-0.75) };

    Coin& coin = fallingCoins[index];
    coin.x += coin.speedX;
    coin.y += coin.speedY;
    coin.speedY += COINCENTRATION_GRAVITY;
    keepCoinInside(index);
    if (coin.bounces == 0) {
        // Once on most floors, sometimes twice.
        coin.bounces = 1;
        u32 random = getRandomBelow(8);
        if (random == 2 || random == 5)
            coin.bounces++;
        return;
    }
    s32 y = floorY[coin.bounceFloor] - coinHeights[coin.bounceFloor];
    if (coin.y >> 12 < y)
        return;
    coin.speedX = speeds[getRandomBelow(3)];
    coin.speedY = FX32(-2.875);
    coin.y = FX32(y);
    coin.bounces--;
    s32 pan = Sound::getTrackPan(coin.x >> 12);
    Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGM_COIN_BOUNCE, ALL_TRACKS, pan);
    if (coin.bounces == 0)
        coin.bounceFloor++;
    if (coin.bounceFloor > coin.floor)
        coin.state = COIN_ROLLS;
}

void Coincentration::updateCoinWaits(s32 index)
{
    Coin& coin = fallingCoins[index];
    if (coin.timer != 0) {
        coin.timer--;
        if ((s16)coin.timer < 0)
            coin.timer = 0;
        return;
    }
    coin.state = COIN_BOUNCES;
    coin.bounces = 1;
}

void Coincentration::keepCoinInside(s32 index)
{
    enum { LEFT = 8, RIGHT = 248 };

    Coin& coin = fallingCoins[index];
    s32 x = coin.x >> 12;
    if (x < LEFT) {
        coin.x = FX32(LEFT);
        coin.speedX = -coin.speedX;
    } else if (x > RIGHT) {
        coin.x = FX32(RIGHT);
        coin.speedX = -coin.speedX;
    }
}

void Coincentration::updateFallingCoins()
{
    s32 movingCount = 0;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        if (!coin.active)
            continue;
        (this->*coinFunctions[coin.state])(i);
        if (coin.state != COIN_INSIDE)
            movingCount++;
        animateCoin(i);
    }
    if (movingCount == 0) {
        state = PLAY;
        counter.active = true;
        Sound::playGameSFX(Sound::SFX_MGM_C_CHANGE);
    }
}

void Coincentration::animateCoin(s32 index)
{
    enum { PICTURE_COUNT = 6 };
    static const u16 times[PICTURE_COUNT + 1] = { 4, 4, 4, 4, 4, 4, 4 };

    Coin& coin = fallingCoins[index];
    coin.pictureTimer++;
    if (coin.pictureTimer < times[coin.picture])
        return;
    coin.picture++;
    if (coin.picture >= PICTURE_COUNT)
        coin.picture = 0;
    coin.pictureTimer = 0;
}

// Called twice: when the bag is above the screen, and when it falls down again.
void Coincentration::releaseCoins()
{
    u8 row = 0;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        coin.x = FX32(getRandomBelow(BLOCK_COLUMNS) * 32 + 16);
        coin.y = FX32(ABOVE_SCREEN);
        coin.active = true;
        coin.visible = true;
        coin.timer = (i & 15) * 8 + getRandomBelow(16) * 16;
        coin.floor = FLOOR_COUNT - BLOCK_ROWS + row;
        row++;
        if (row >= BLOCK_ROWS)
            row = 0;
    }
}

// ---------------------------------------------------------------- the game

void Coincentration::reset()
{
    for (s32 i = 0; i < COIN_COUNT; i++) {
        fallingCoins[i].x = 0;
        fallingCoins[i].y = 0;
        fallingCoins[i].speedX = 0;
        fallingCoins[i].speedY = 0;
        fallingCoins[i].timer = 0;
        fallingCoins[i].pictureTimer = 0;
        fallingCoins[i].floor = 0;
        fallingCoins[i].state = COIN_WAITS;
        fallingCoins[i].visible = false;
        fallingCoins[i].active = false;
        fallingCoins[i].picture = 0;
        fallingCoins[i].bounces = 0;
        fallingCoins[i].bounceFloor = 0;
        fallingCoins[i].block = 0;
    }
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        blocks[i].x = 0;
        blocks[i].y = 0;
        blocks[i].state = BLOCK_CLOSED;
        blocks[i].present = false;
        blocks[i].visible = false;
        blocks[i].coins = 0;
        blocks[i].blocked = false;
        blocks[i].touched = false;
    }
    counter.x = 0;
    counter.y = 0;
    counter.count = 0;
    counter.shownCount = 0;
    counter.timer = 0;
    counter.active = false;
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        pieces[i].active = false;
        pieces[i].visible = false;
    }
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        numbers[i].active = false;
        numbers[i].visible = false;
    }
    state = WARIO_COMES;
    timer = 0;
    recordBeaten = false;
    unk315E = 0;
    unk314C = 0;
    warioFainted = false;
    removeWario();
    removeBag();
    perfect = false;
    shakeTimer = 0;
    unk3158 = 16;
    unk315A = 0;
}

void Coincentration::updateShowBlocks()
{
    if (timer == 0)
        return;
    timer--;
    if (Touch::isPressed(Touch::consoles[Touch::localConsoleID]) && timer <= TOUCH_FRAMES) {
        timer = 0;
        Sound::playGameSFX(Sound::SFX_SYS_TITLE_BUTTON);
    } else if (timer < TOUCH_FRAMES) {
        timer = TOUCH_FRAMES;
    }
    if (timer > 0)
        return;

    timer = 0;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        blocks[i].tiles = NO_BLOCK;
        drawBlockTiles(i);
    }
    if (perfect) {
        removeBanners(Banner::PERFECT);
        stopJingle();
    }
    startEndSequence(EndSequence::SCORES);
    hidePauseHint();
}

void Coincentration::updateResult()
{
    if (timer != 0) {
        timer--;
        if (timer < 0)
            timer = 0;
        return;
    }
    if (getCoins() != 0) {
        warioFainted = false;
        makeWarioLaugh();
    }
    timer = SHOW_FRAMES;
    state = SHOW_BLOCKS;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (blocks[i].present) {
            blocks[i].tiles = NO_BLOCK;
            drawBlockTiles(i);
        }
    }
}

void Coincentration::updateGameEnds()
{
    enum { REACTION_TIME = 32 };

    s32 movingCount = 0;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        if (!coin.active)
            continue;
        (this->*coinFunctions[coin.state])(i);
        if (coin.state != COIN_INSIDE)
            movingCount++;
        if (coin.visible)
            animateCoin(i);
    }
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (blocks[i].state == BLOCK_BOUNCES && blocks[i].present)
            movingCount++;
    }
    updateBlocks();
    updatePieces();
    if (movingCount != 0)
        return;

    if (timer != 0) {
        timer--;
        if (timer == REACTION_TIME && !perfect)
            makeWarioFaint();
        if (timer == REACTION_TIME && perfect) {
            showBanner(Banner::PERFECT, 128, -128, ON_BOTH, OWN_PRIORITY, Banner::USUAL_MOTION);
            playJingle(Sound::BGM_PERFECT);
        }
        if (timer <= 0)
            timer = 0;
        return;
    }
    setPoints(getCoins());
    timer = 112;
    state = RESULT;
}

void Coincentration::updatePlay()
{
    for (s32 i = 0; i < COIN_COUNT; i++) {
        if (fallingCoins[i].active) {
            (this->*coinFunctions[fallingCoins[i].state])(i);
            animateCoin(i);
        }
    }
    updateBlocks();
    updatePieces();
    if (state == GAME_ENDS)
        return;

    s32 leftCount = 0;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (blocks[i].coins != 0 && !blocks[i].touched) {
            leftCount++;
            break;
        }
    }
    if (leftCount != 0)
        return;
    state = GAME_ENDS;
    timer = END_FRAMES;
    perfect = true;
    compareWithRecord();
}

void Coincentration::updateCoinsFall()
{
    showPauseHint();
    updateFallingCoins();
    updateBlocks();
}

void Coincentration::updateNothing()
{
}

void Coincentration::restart(s32)
{
    if (recordBeaten)
        recordsInRow++;
    else
        recordsInRow = 0;
    coins = 0;
    shownCoins = coins;
    reset();
    removeBanners(Banner::ALL_KINDS);
    setupBlocks();
    setupWario();
    setupBag();
    recordBefore = getRecord();
    state = WARIO_COMES;
}

s32 Coincentration::onRender()
{
    drawRecordCoins();
    drawCoinCount();
    drawHint();
    drawFallingCoins();
    drawWario();
    drawBag();
    drawPieces();
    drawNumbers();
    drawBlocks();
    return 1;
}

s32 Coincentration::onUpdate()
{
    (this->*stateFunctions[state])();
    updateWario();
    updateBag();
    updateNumbers();
    updateCounter();
    updateShake();
    return 1;
}

s32 Coincentration::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(0);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 4, 0));
    loadGraphics(FILE_BACKGROUND_TILES, G2_GetBG3CharPtr, BACKGROUND_TILES_START);
    loadPalette(FILE_BACKGROUND_PALETTE, GX_LoadBGPltt, BACKGROUND_PALETTE_START, BACKGROUND_PALETTE_SIZE);
    loadGraphics(FILE_UPPER_MAP, G2_GetBG3ScrPtr);
    void* tiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(3);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 18, 4, 0));
    loadGraphics(FILE_BACKGROUND_TILES, G2S_GetBG3CharPtr, BACKGROUND_TILES_START);
    loadPalette(FILE_BACKGROUND_PALETTE, GXS_LoadBGPltt, BACKGROUND_PALETTE_START, BACKGROUND_PALETTE_SIZE);
    loadGraphics(FILE_LOWER_MAP, G2S_GetBG3ScrPtr);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    // The blocks' background.
    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_SetBG2Priority(0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 20, 4, 0));
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG2ScrPtr(), 0x800);

    coins = 0;
    shownCoins = coins;
    Game::setFrameLength(1);
    reset();
    setupBlocks();
    setupWario();
    setupBag();
    recordsInRow = 0;
    unk315D = 2;
    setScreenGap(32);
    recordBefore = getRecord();
    unk68 = 1;
    return 1;
}

static const u32 coincentrationArchives[] = { FS::Archive::ARCHIVE_VS_WRECKING_CREW, FS::Archive::ARCHIVE_END };

GameProfile coincentrationProfile = {
    Coincentration::create, SCENE_COINCENTRATION, SCENE_COINCENTRATION, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINICOIN, coincentrationArchives
};

Object* Coincentration::create()
{
    return new Coincentration;
}

}
