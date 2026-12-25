// ov129
#include "Minigame/Games/VersusCoincentration.hpp"
#include "Game/Game.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/Spark.hpp"
#include "System/App.hpp"

namespace Minigame {

#define FILE_LOWER_MAP 0xED00           // of vs_wrecking_crew.narc
#define FILE_BACKGROUND_PALETTE 0xED01
#define FILE_UPPER_MAP 0xED02
#define FILE_SPRITE_TILES 0xED03
#define FILE_SPRITE_PALETTE 0xED04
#define FILE_BUTTON_MAP 0xED05
#define FILE_BACKGROUND_TILES 0xED06
#define BACKGROUND_TILES_START 0x4000   // behind those of the common screens, like the colors
#define BACKGROUND_PALETTE_START 0x120
#define BACKGROUND_PALETTE_SIZE 0xE0
#define EMPTY_ENTRY 0x200

#define COIN_JUMP_SPEED FX32(-4.5)
#define COIN_FLIGHT_FRAMES 32           // to the player's score

#define TURN_PAUSE 32                   // frames from one turn to the next
#define PASS_FRAMES 96
#define END_FRAMES 48                   // GAME_ENDS: until the banners go,
#define REACTION_FRAMES 64              // and from then on until Wario laughs or faints

const u32 VersusCoincentration::archives[] = { FS::Archive::ARCHIVE_VS_WRECKING_CREW, FS::Archive::ARCHIVE_END };

GameProfile versusCoincentrationProfile = {
    VersusCoincentration::create, SCENE_VS_COINCENTRATION, SCENE_VS_COINCENTRATION, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINICOIN, VersusCoincentration::archives
};

#define COIN_HEIGHTS { 16, 16, 16, 24, 24, 24 }     // of the coins' middle over the floors

const VersusCoincentration::StateFunction VersusCoincentration::stateFunctions[STATE_COUNT] = {
    &VersusCoincentration::updateNothing, &VersusCoincentration::updateCoinsFall, &VersusCoincentration::updatePlay,
    &VersusCoincentration::updateGameEnds, &VersusCoincentration::updateResult, &VersusCoincentration::updateShowBlocks
};

const VersusCoincentration::IndexFunction VersusCoincentration::coinFunctions[COIN_STATE_COUNT] = {
    &VersusCoincentration::updateCoinWaits, &VersusCoincentration::updateCoinBounces,
    &VersusCoincentration::updateCoinRolls, &VersusCoincentration::updateCoinDrops,
    &VersusCoincentration::updateCoinInside, &VersusCoincentration::updateCoinJumpsOut
};

VersusCoincentration::~VersusCoincentration()
{
}

// ---------------------------------------------------------------- who has touched a block

void VersusCoincentration::hideTouchMark(s32 player)
{
    touchMarks[player].visible = false;
}

void VersusCoincentration::showTouchMark(s32 player)
{
    touchMarks[player].visible = true;
    touchMarks[player].x = Touch::consoles[this->player].x;
    touchMarks[player].y = Touch::consoles[this->player].y;
    touchMarks[player].y -= 24;
}

void VersusCoincentration::drawTouchMarks()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (touchMarks[i].visible && i != Net::localAid)
            drawPictureOnLower(playerNamePictures[i], touchMarks[i].x, touchMarks[i].y, OWN_PALETTE, OWN_PRIORITY);
    }
}

void VersusCoincentration::setupTouchMarks()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            touchMarks[i].active = true;
    }
}

void VersusCoincentration::resetTouchMarks()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        touchMarks[i].active = false;
        touchMarks[i].visible = false;
    }
}

// ---------------------------------------------------------------- whose turn it is

void VersusCoincentration::updateTurn()
{
    if (state != PLAY)
        return;
    if (turnState == PLAYER_HAS_CHOSEN)
        turnTimer = 0;
    if (turnState != TURN_OVER)
        return;
    if (turnTimer < TURN_PAUSE) {
        turnTimer++;
        return;
    }
    turnState = PLAYER_CHOOSES;
    hideTouchMark(player);
    do {
        player++;
        if (player >= Touch::CONSOLE_COUNT)
            player = 0;
    } while (!(Net::consoleStates[player] & Net::CONSOLE_PAIRED));
    scoreboard.startNameBlinking(player);
    showBanner(Banner::TURN + player, 128, 80, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
}

void VersusCoincentration::resetTurn()
{
    player = firstPlayer;
    turnState = PLAYER_CHOOSES;
}

bool VersusCoincentration::isInterrupted()
{
    return false;
}

// ---------------------------------------------------------------- the button "Pass"

void VersusCoincentration::drawPassButton()
{
    if (!passButtons[Net::localAid].active)
        return;
    if (Net::localAid == player)
        visiblePlanesSub |= GX_PLANE_BG0;
    else
        visiblePlanesSub &= ~GX_PLANE_BG0;
}

void VersusCoincentration::updatePassButtons()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        PassButton& button = passButtons[i];
        if (!button.active)
            continue;
        if (button.pressed) {
            button.timer++;
            if (button.timer >= PASS_FRAMES) {
                button.timer = 0;
                button.pressed = false;
                button.active = false;
                button.unk5 = 0;
                removeBanners(Banner::PASS);
                if (i == Net::localAid)
                    visiblePlanesSub &= ~GX_PLANE_BG0;
                turnState = TURN_OVER;
            }
            continue;
        }

        if (player != i || state != PLAY || turnState != PLAYER_CHOOSES || !Touch::isPressed(Touch::consoles[player]))
            continue;
        s32 x = Touch::consoles[player].x - button.x;
        s32 y = Touch::consoles[player].y - button.y;
        s32 halfWidth = App::region == 'U' ? 40 : 24;
        if (x <= -halfWidth || x >= halfWidth || y <= -12 || y >= 12)
            continue;
        passCount++;
        scoreboard.stopNameBlinking(player);
        removeBanners(Banner::TURN + player);
        if (passCount < Net::connectedConsoleCount)
            showBanner(Banner::PASS, 128, 80, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        turnState = PLAYER_HAS_CHOSEN;
        button.pressed++;
        button.timer = 0;
    }
}

void VersusCoincentration::showPassButtons()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        passButtons[i].active = true;
        passButtons[i].unk5 = 1;
        passButtons[i].pressed = false;
        passButtons[i].x = 224;
        if (App::region == 'U')
            passButtons[i].x -= 16;
        passButtons[i].y = 16;
        if (i == Net::localAid)
            visiblePlanesSub |= GX_PLANE_BG0;
    }
}

void VersusCoincentration::hidePassButtons()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        passButtons[i].active = false;
        passButtons[i].unk5 = 0;
        visiblePlanesSub &= ~GX_PLANE_BG0;
    }
    passCount = 0;
}

// ---------------------------------------------------------------- the lost points

void VersusCoincentration::drawMinusPoints()
{
    for (s32 i = 0; i < MINUS_POINTS_COUNT; i++) {
        if (!minusPoints[i].visible)
            continue;
        s32 x = minusPoints[i].x >> 12;
        s32 y = minusPoints[i].y >> 12;
        s32 player = minusPoints[i].player;
        drawSpriteOnLower(pictures[RED_MINUS + player], x - 8, y, NULL);
        drawSpriteOnLower(digitPictures[getPlayerDigits(player) + LOST_POINTS], x + 8, y, NULL);
    }
}

void VersusCoincentration::updateMinusPoints()
{
    for (s32 i = 0; i < MINUS_POINTS_COUNT; i++) {
        MinusPoints& points = minusPoints[i];
        if (!points.active)
            continue;
        if (points.step == 0) {
            points.timer--;
            if (points.timer <= 0) {
                points.timer = 48;
                points.step++;
            }
        } else if (points.step == 1) {
            points.timer--;
            if (points.timer <= 0) {
                points.timer = 0;
                points.step++;
            }
        } else if (points.left != 0) {
            points.stepTimer++;
            if (points.stepTimer >= 8) {
                points.left--;
                VersusScoreboard::subtractPlayerScore(points.player, 1);
                points.stepTimer = 0;
            }
        } else {
            points.active = false;
            points.visible = false;
        }
    }
}

void VersusCoincentration::startMinusPoints(fx32 x, fx32 y, s32 player)
{
    for (s32 i = 0; i < MINUS_POINTS_COUNT; i++) {
        if (minusPoints[i].active)
            continue;
        minusPoints[i].active = true;
        minusPoints[i].visible = true;
        minusPoints[i].x = x;
        minusPoints[i].y = y;
        minusPoints[i].speedY = FX32(-1);
        minusPoints[i].player = player;
        minusPoints[i].timer = 16;
        minusPoints[i].step = 0;
        minusPoints[i].left = LOST_POINTS;
        minusPoints[i].stepTimer = 0;
        return;
    }
}

void VersusCoincentration::resetMinusPoints()
{
    for (s32 i = 0; i < MINUS_POINTS_COUNT; i++) {
        minusPoints[i].active = false;
        minusPoints[i].visible = false;
    }
}

// ---------------------------------------------------------------- the coins

void VersusCoincentration::throwCoinOut(s32 index)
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
        coin.player = blocks[index].player;
        s32 pan = Sound::getTrackPan(blocks[index].x >> 12);
        Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_COIN_PUNCH, ALL_TRACKS, pan);
        return;
    }
}

void VersusCoincentration::drawFallingCoins()
{
    if (state == SHOW_BLOCKS && timer == 0)
        return;
    for (s32 i = 0; i < COIN_COUNT; i++) {
        Coin& coin = fallingCoins[i];
        if (!coin.visible)
            continue;
        s32 priority = coin.state >= COIN_DROPS ? 1 : 0;
        if (coin.state == COIN_JUMPS_OUT && coin.speedY >= FX32(-3.75))
            priority = 0;               // it has come out of the block
        drawSpriteOnBoth(coinPictures[coin.picture], coin.x >> 12, coin.y >> 12, OWN_PALETTE, priority, NULL);
    }
}

void VersusCoincentration::updateCoinJumpsOut(s32 index)
{
    // By the number of players: where the first one's score is on the upper screen, and how far they are apart.
    static const s32 scorePlaces[Touch::CONSOLE_COUNT + 1][2] = {
        { 0, 0 }, { 128, 128 }, { 80, 96 }, { 48, 80 }, { 32, 64 }
    };
    static const s32 floorY[FLOOR_COUNT] = COINCENTRATION_FLOORS;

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

    Vec2 place(coin.x, coin.y);
    s32 column = 0;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED) {
            if (i == coin.player)
                break;
            column++;
        }
    }
    const s32* scorePlace = scorePlaces[Net::connectedConsoleCount];
    Vec2 target(FX32(column * scorePlace[1] + scorePlace[0]), FX32(-192));
    startSpark(Spark::PRIZE, COIN_FLIGHT_FRAMES, &place, &place, &target, NULL);
}

void VersusCoincentration::updateCoinInside(s32)
{
}

void VersusCoincentration::updateCoinDrops(s32 index)
{
    static const s32 floorY[FLOOR_COUNT] = COINCENTRATION_FLOORS;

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

void VersusCoincentration::updateCoinRolls(s32 index)
{
    enum { CATCH_DISTANCE = 6 };
    static const s32 floorY[FLOOR_COUNT] = COINCENTRATION_FLOORS;
    static const s32 heights[FLOOR_COUNT] = COIN_HEIGHTS;

    Coin& coin = fallingCoins[index];
    coin.x += coin.speedX;
    coin.y += coin.speedY;
    coin.speedY += COINCENTRATION_GRAVITY;
    keepCoinInside(index);
    s32 y = floorY[coin.floor] - heights[coin.floor];
    if (coin.y >> 12 > y) {
        coin.y = FX32(y);
        coin.speedY = 0;
        if (coin.speedX == 0) {
            if (getSharedRandomBelow(2) & 1)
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
        s32 mostCoins = 2;              // that are in it before this one
        if (coinAmount == MORE_COINS)
            mostCoins = 3;
        else if (coinAmount == ALL_COINS)
            mostCoins = 5;
        s32 distance = (block.x >> 12) - x;
        if (distance > -CATCH_DISTANCE && distance < CATCH_DISTANCE && !block.blocked && block.coins <= mostCoins) {
            block.coins++;
            coin.state = COIN_DROPS;
            coin.speedY = FX32(0.125);
            coin.block = blockID;
            return;
        }
    }
}

void VersusCoincentration::updateCoinBounces(s32 index)
{
    static const fx32 speeds[3] = { 0, FX32(0.75), FX32(-0.75) };
    static const s32 floorY[FLOOR_COUNT] = COINCENTRATION_FLOORS;
    static const s32 heights[FLOOR_COUNT] = COIN_HEIGHTS;

    Coin& coin = fallingCoins[index];
    coin.x += coin.speedX;
    coin.y += coin.speedY;
    coin.speedY += COINCENTRATION_GRAVITY;
    keepCoinInside(index);
    if (coin.bounces == 0) {
        // Once on most floors, sometimes twice.
        coin.bounces = 1;
        u32 random = getSharedRandomBelow(8);
        if (random == 2 || random == 5)
            coin.bounces++;
        return;
    }
    s32 y = floorY[coin.bounceFloor] - heights[coin.bounceFloor];
    if (coin.y >> 12 < y)
        return;
    coin.speedX = speeds[getSharedRandomBelow(3)];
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

void VersusCoincentration::updateCoinWaits(s32 index)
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

void VersusCoincentration::keepCoinInside(s32 index)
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

void VersusCoincentration::updateFallingCoins()
{
    if (!coinsReleased)
        return;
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
    if (movingCount != 0)
        return;
    state = PLAY;
    Sound::playGameSFX(Sound::SFX_MGM_C_CHANGE);
    scoreboard.startNameBlinking(player);
    showBanner(Banner::TURN + player, 128, 80, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
    showBanner(Banner::REMAINING_BLOCKS, 128, 72, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
    showsBlocksLeft = true;
    showPassButtons();
    setupTouchMarks();
}

void VersusCoincentration::animateCoin(s32 index)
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

void VersusCoincentration::releaseCoins()
{
    coinAmount = getSharedRandomBelow(COIN_AMOUNT_COUNT);
    s32 count;
    if (coinAmount == FEW_COINS)
        count = 16;
    else if (coinAmount == MORE_COINS)
        count = 28;
    else
        count = COIN_COUNT;

    u8 row = 0;
    for (s32 i = 0; i < count; i++) {
        Coin& coin = fallingCoins[i];
        coin.x = FX32(getSharedRandomBelow(BLOCK_COLUMNS) * 32 + 16);
        coin.y = FX32(ABOVE_SCREEN);
        coin.active = true;
        coin.visible = true;
        coin.timer = (i & 15) * 8 + getSharedRandomBelow(16) * 16;
        coin.floor = FLOOR_COUNT - BLOCK_ROWS + row;
        row++;
        if (row >= BLOCK_ROWS)
            row = 0;
    }
    coinsReleased = true;
}

// ---------------------------------------------------------------- the game

void VersusCoincentration::reset()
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
    for (s32 i = 0; i < PIECE_COUNT; i++) {
        pieces[i].active = false;
        pieces[i].visible = false;
    }
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        numbers[i].active = false;
        numbers[i].visible = false;
    }
    coinsReleased = false;
    coinAmount = FEW_COINS;
    state = WARIO_COMES;
    timer = 0;
    warioFainted = false;
    removeWario();
    removeBag();
    resetMinusPoints();
    hidePassButtons();
    resetTurn();
    resetTouchMarks();
    shakeTimer = 0;
    unk1092 = 16;
    unk1095 = 0;
    showsBlocksLeft = false;
    blocksLeft = 0;
    endTimer = 0;
}

void VersusCoincentration::updateShowBlocks()
{
    if (timer == 0)
        return;
    timer--;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        blocks[i].tiles = NO_BLOCK;
        drawBlockTiles(i);
    }
    s32 player = Net::localAid;
    if (scoreboard.isDraw())
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(player));
}

void VersusCoincentration::updateResult()
{
    if (timer != 0) {
        timer--;
        if (timer < 0)
            timer = 0;
        return;
    }
    timer = 1;
    state = SHOW_BLOCKS;
    for (s32 i = 0; i < BLOCK_COUNT; i++) {
        if (blocks[i].present) {
            blocks[i].tiles = NO_BLOCK;
            drawBlockTiles(i);
        }
    }
}

void VersusCoincentration::updateGameEnds()
{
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

    if (endTimer != 0) {
        endTimer--;
        if (endTimer != 0)
            return;
        timer = REACTION_FRAMES;
        removeBanners(Banner::ALL_KINDS);
        resetTouchMarks();
        Sound::lowerMusic();
        showsBlocksLeft = false;
        return;
    }
    if (movingCount != 0)
        return;

    if (timer != 0) {
        timer--;
        if (timer > 0)
            return;
        if (VersusScoreboard::getPlayerPlace(Net::localAid) == 0) {
            warioFainted = false;
            makeWarioLaugh();
            Sound::playGameSFX(Sound::SFX_VS_COIN_WARIO_WIN);
        } else {
            makeWarioFaint();
            Sound::playGameSFX(Sound::SFX_MGT_COIN_WARIO_VO_1);
        }
        timer = 0;
        return;
    }
    timer = 112;
    state = RESULT;
    scoreboard.startFall(FX32(192));
}

void VersusCoincentration::updatePlay()
{
    if (isInterrupted())
        return;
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
        if (blocks[i].coins != 0 && blocks[i].state != BLOCK_EMPTY)
            leftCount++;
    }
    blocksLeft = leftCount;
    if (leftCount != 0)
        return;
    state = GAME_ENDS;
    scoreboard.stopNameBlinking(ALL_PLAYERS);
    hidePassButtons();
    endTimer = END_FRAMES;
}

void VersusCoincentration::updateCoinsFall()
{
    updateFallingCoins();
    updateBlocks();
}

void VersusCoincentration::updateNothing()
{
}

void VersusCoincentration::restart(s32)
{
    reset();
    scoreboard.resetScores();
    removeBanners(Banner::ALL_KINDS);
    setupBlocks();
    setupWario();
    setupBag();
    state = WARIO_COMES;
}

s32 VersusCoincentration::onRender()
{
    starterRoulette.draw();
    scoreboard.draw();
    drawHint();
    drawPassButton();
    drawFallingCoins();
    drawMinusPoints();
    drawWario();
    drawBag();
    drawPieces();
    drawNumbers();
    drawTouchMarks();
    drawBlocks();
    return 1;
}

s32 VersusCoincentration::onUpdate()
{
    starterRoulette.update();
    (this->*stateFunctions[state])();
    scoreboard.update();
    updateWario();
    updateBag();
    updateNumbers();
    updateMinusPoints();
    updatePassButtons();
    updateTurn();
    updateShake();
    return 1;
}

s32 VersusCoincentration::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(3);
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

    // The blocks' background.
    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_SetBG2Priority(0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 20, 4, 0));
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG2ScrPtr(), 0x800);

    // The button's; it gets visible with it.
    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 22, 4, 0));
    loadGraphics(FILE_BUTTON_MAP, G2S_GetBG0ScrPtr);

    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    Game::setFrameLength(1);
    reset();
    setupBlocks();
    setupWario();
    setupBag();
    setScreenGap(32);
    unk68 = 1;
    scoreboard.setup();
    scoreboard.negativeScores = true;
    bannerSpeed = 8;
    starterRoulette.start(firstPlayer);
    return 1;
}

Object* VersusCoincentration::create()
{
    return new VersusCoincentration;
}

}
