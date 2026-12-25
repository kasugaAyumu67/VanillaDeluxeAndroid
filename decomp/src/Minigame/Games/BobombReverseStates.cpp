// ov129
#include "Minigame/Games/BobombReverse.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define CELL_SIZE 16

#define FALL_TIME 96                    // frames, like all that follow
#define TURN_TIME 112                   // of the first one in a line,
#define TURN_STEP 16                    // and for each further one
#define QUEUE_STEP_TIME 48              // for as many pixels
#define JUMP_TIME 64
#define EXPLOSION_TIME 32
#define IDLE_TIME 180

#define QUEUE_Y FX32(160)
#define QUEUE_END_X FX32(336)

// When something happens after a player has lost the last Bob-omb: outTimer.
#define OUT_TIME 288
#define OUT_BANNER_END 224
#define OUT_EXPLODE 192
#define OUT_BLACK 160
#define OUT_TEXT 152                    // comes up until OUT_TEXT_END
#define OUT_TEXT_END 128
#define OUT_LANDED 96
#define OUT_UPRIGHT 88
#define OUT_TEXT_LEAVES 24

bool BobombReverse::turnSoundPlayed;

inline bool BobombReverse::arePiecesTurning() const
{
    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++) {
            if (pieces[x][y].turnTimer > 0)
                return true;
        }
    }
    return false;
}

inline s32 BobombReverse::countPlayersOut()
{
    s32 count = 0;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (countPieces(i) <= 0)
            count++;
    }
    return count;
}

BobombReverse::~BobombReverse()
{
}

BobombReverse::Piece::~Piece()
{
}

void BobombReverse::updateNothing()
{
}

void BobombReverse::endGame()
{
    updateFunction = &BobombReverse::updateNothing;
    s32 aid = Wifi::getCurrentAid();
    VersusEndSequence::setSide(ON_UPPER);
    if (scoreboard.isDraw()) {
        VersusEndSequence::drawX = 128;
        VersusEndSequence::drawY = 96;
        startEndSequence(VersusEndSequence::DRAW);
    } else {
        VersusEndSequence::winX = 128;
        VersusEndSequence::winY = 96;
        VersusEndSequence::loseX = 128;
        VersusEndSequence::loseY = 96;
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(aid));
    }
}

void BobombReverse::updateExplosions()
{
    if (endTimer > 0)
        endTimer--;
    else
        updateFunction = &BobombReverse::endGame;
}

void BobombReverse::explodeLosers()
{
    bool exploded = false;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (!scoreboard.isFirst(i)) {
            pieceSprites[i].start(&pieceExplosionAnimation, BOTTOM_SCREEN, 1, true, true);
            if (VersusScoreboard::getPlayerScore(i) > 0)
                exploded = true;
        }
    }
    pieceSprites[BLACK].start(&pieceExplosionAnimation, BOTTOM_SCREEN, 1, true, true);
    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++) {
            if (pieces[x][y].color == BLACK)
                exploded = true;
        }
    }
    if (exploded)
        Sound::playGameSFX(Sound::SFX_VS_REV_EXPLOSION);
    endTimer = 90;
    updateFunction = &BobombReverse::updateExplosions;
}

void BobombReverse::updateSorting()
{
    if (arePiecesTurning())
        return;
    if (endTimer > 0) {
        endTimer--;
        if (endTimer != 0)
            return;
        for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
            if (scoreboard.isFirst(i))
                VersusScoreboard::blinkPlayer(i, 4);
        }
    } else if (sortTimer > 0) {
        sortTimer--;
    } else {
        updateFunction = &BobombReverse::explodeLosers;
    }
}

// The Bob-ombs walk to their places, row by row: first those of the first player, the black ones at the end.
void BobombReverse::sortPieces()
{
    s32 placed[COLOR_COUNT];
    s32 firstCells[COLOR_COUNT];

    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        finalScores[i] = VersusScoreboard::getPlayerScore(i);
    for (s32 i = 0; i < COLOR_COUNT; i++) {
        placed[i] = 0;
        firstCells[i] = 0;
    }
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (i == 0)
            firstCells[i] = 0;
        else
            firstCells[i] = firstCells[i - 1] + finalScores[i - 1];
    }
    s32 last = Net::connectedConsoleCount - 1;
    firstCells[BLACK] = firstCells[last] + finalScores[last];

    endTimer = 90;
    sortTimer = 120;
    unkFC = 0;
    unk184 = 0;
    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++) {
            Piece& piece = pieces[x][y];
            s32 color = piece.color;
            if (color < 0)
                continue;
            s32 cell = firstCells[color] + placed[color];
            piece.target.y = FX32(boardY + cell / boardSize * CELL_SIZE + CELL_SIZE / 2);
            piece.target.x = FX32(boardX + cell % boardSize * CELL_SIZE + CELL_SIZE / 2);
            placed[color]++;
        }
    }
    Sound::playGameSFX(Sound::SFX_VS_REV_LINEUP);
    updateFunction = &BobombReverse::updateSorting;
}

void BobombReverse::updateLastTurn()
{
    if (!arePiecesTurning())
        updateFunction = &BobombReverse::sortPieces;
}

void BobombReverse::finish()
{
    removeBanners(Banner::ALL_KINDS);
    idleTimer = 0;
    Sound::lowerMusic();
    updateFunction = &BobombReverse::updateLastTurn;
}

// The Bob-ombs of the player who is out explode in the queue and come down again as black ones.
void BobombReverse::updatePlayerOut()
{
    updateQueue();
    if (arePiecesTurning())
        return;

    bool landed = false;
    if (outTimer == OUT_BANNER_END) {
        removeBanners(Banner::ALL_KINDS);
    } else if (outTimer <= OUT_TEXT && outTimer >= OUT_TEXT_END) {
        if (outTextY > 184)
            outTextY--;
    } else if (outTimer <= OUT_TEXT_LEAVES) {
        if (outTextY < 200)
            outTextY++;
    }
    if (outTimer == OUT_TEXT)
        Sound::playGameSFX(Sound::SFX_VS_REV_GAMEOVER);
    if (outTimer > 0)
        outTimer--;

    if (outTimer > OUT_EXPLODE) {
        // nothing yet
    } else if (outTimer == OUT_EXPLODE) {
        for (s32 i = 0; i < QUEUE_LENGTH; i++) {
            if (queueOut[i] == true) {
                queue[i].start(&queueExplosionAnimation, TOP_SCREEN, 1, true, true);
                queueColors[i] = BLACK;
                Sound::playGameSFX(Sound::SFX_VS_REV_EXPLOSION);
                queueShadows[i] = false;
            }
        }
    } else if (outTimer > OUT_BLACK) {
        // the explosion
    } else if (outTimer == OUT_BLACK) {
        for (s32 i = 0; i < QUEUE_LENGTH; i++) {
            if (queueOut[i] == true) {
                queue[i].start(&walkAnimations[BLACK], TOP_SCREEN, SpriteAnimation::FOREVER, true, true);
                queuePositions[i].y = -FX32(96);
                queue[i].rotation -= 0x4000;
            }
        }
    } else if (outTimer >= OUT_LANDED) {
        for (s32 i = 0; i < QUEUE_LENGTH; i++) {
            if (queueOut[i] == true) {
                queuePositions[i].y += hopSpeed;
                if (queuePositions[i].y >= FX32(128))
                    queueShadows[i] = true;
                if (queuePositions[i].y >= QUEUE_Y) {
                    landed = true;
                    hopSpeed = -hopSpeed;
                }
            }
        }
    } else if (outTimer > 0) {
        hopSpeed += FX32(0.25);
        if (hopSpeed > FX32(4))
            hopSpeed = FX32(4);
        for (s32 i = 0; i < QUEUE_LENGTH; i++) {
            if (queueOut[i] == true) {
                if (outTimer >= OUT_UPRIGHT)
                    queue[i].rotation += 0x800;
                queuePositions[i].y += hopSpeed;
                if (queuePositions[i].y >= QUEUE_Y) {
                    queuePositions[i].y = QUEUE_Y;
                    landed = true;
                    queueOut[i] = false;
                }
            }
        }
    } else {
        for (s32 i = 0; i < QUEUE_LENGTH; i++)
            queueOut[i] = false;
        for (s32 i = 0; i < Net::connectedConsoleCount; i++)
            justOut[i] = false;
        updateFunction = &BobombReverse::startQueueMoving;
    }
    if (landed)
        Sound::playGameSFX(Sound::SFX_VS_REV_PIECE_LAND);
}

void BobombReverse::startPlayerOut()
{
    updateFunction = &BobombReverse::updatePlayerOut;
    outTimer = OUT_TIME;
    hopSpeed = FX32(4);
    outTextY = 208;
}

void BobombReverse::updateChoosing()
{
    if (idleTimer < IDLE_TIME)
        idleTimer++;
    if (!Touch::isPressed(Touch::consoles[player]))
        return;
    Vec2 touched(Touch::consoles[player].x, Touch::consoles[player].y);
    Vec2 cell = getCellAt(touched);
    Vec2 middle = getCellPosition(cell);
    if (!canPlace(cell.x, cell.y, colors[player]))
        return;

    for (s32 x = 0; x < MAX_CELLS; x++) {
        for (s32 y = 0; y < MAX_CELLS; y++)
            pieces[x][y].finishTurning();
    }
    setPiece(cell.x, cell.y, colors[player], FALL_TIME);

    cellPosition.x = middle.x - CELL_SIZE / 2;
    cellPosition.y = middle.y - CELL_SIZE / 2;
    for (s32 row = 0; row < 2; row++) {
        for (s32 column = 0; column < 2; column++) {
            const u16* tiles = (const u16*)G2S_GetBG2ScrPtr() + cellPosition.y * 32 / 8 + cellPosition.x / 8;
            cellTiles[row][column] = tiles[row * 32 + column];
        }
    }
    pressing.setFrame(1);
    pressing.playing = true;
    cellPressed = true;

    fallingPiece.start(&pieceAnimations[colors[player]], BOTTOM_SCREEN, SpriteAnimation::FOREVER, true, true);
    fallPosition.x = middle.x;
    fallPosition.y = middle.y;
    fallTimer = FALL_TIME;
    turnLines(cell.x, cell.y, colors[player]);
    Sound::playSFXAt(Sound::SFX_VS_REV_PIECE, FX32(middle.x));
    idleTimer = 0;
    pointing.setFrame(1);
    pointing.playing = true;
    throwFirst();

    bool somebodyOut = false;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (countPieces(i) <= 0 && colors[i] != BLACK) {
            colors[i] = BLACK;
            justOut[i] = true;
            somebodyOut = true;
            if (i == Net::localAid && countPlayersOut() <= Net::connectedConsoleCount - 2)
                hintState = HINT_WANTED;
            for (s32 k = 0; k < QUEUE_LENGTH; k++) {
                if (queueColors[k] == i)
                    queueOut[k] = true;
            }
        }
    }
    if (!somebodyOut)
        updateFunction = &BobombReverse::startQueueMoving;
    else
        updateFunction = &BobombReverse::startPlayerOut;
}

void BobombReverse::startChoosing()
{
    idleTimer = 0;
    updateFunction = &BobombReverse::updateChoosing;
}

void BobombReverse::updateBanner()
{
    if (turnTimer > 0)
        turnTimer--;
    if (turnTimer > 0)
        return;
    if (isBoardFull()) {
        updateFunction = &BobombReverse::finish;
    } else if (isOnePlayerLeft()) {
        updateFunction = &BobombReverse::finish;
    } else if (passes >= Net::connectedConsoleCount) {
        updateFunction = &BobombReverse::finish;
    } else if (!hasToPass(player)) {
        updateFunction = &BobombReverse::startChoosing;
    } else {
        explodeFirst();
        updateFunction = &BobombReverse::startQueueMoving;
    }
}

void BobombReverse::nextTurn()
{
    player++;
    if (player >= Net::connectedConsoleCount)
        player = 0;
    if (isBoardFull()) {
        turnTimer = 60;
    } else if (isOnePlayerLeft()) {
        turnTimer = 60;
    } else if (hasToPass(player)) {
        showPassBanner(player);
        passes++;
        turnTimer = 60;
    } else {
        showTurnBanner(player);
        passes = 0;
        turnTimer = 5;
    }
    if (player == Net::localAid && hintState == HINT_WANTED) {
        hintState = HINT_COMING;
        hintX = 384;
        hintTimer = 0;
        Sound::playGameSFX(Sound::SFX_VS_REV_BLACKBOMB);
    }
    updateFunction = &BobombReverse::updateBanner;
}

void BobombReverse::updateQueueMoving()
{
    updateQueue();
    if (queueTimer > 0 || jumpTimer > 0 || explosionTimer > 0)
        return;
    removeBanners(Banner::ALL_KINDS);
    updateFunction = &BobombReverse::nextTurn;
}

void BobombReverse::startQueueMoving()
{
    idleTimer = 0;
    updateFunction = &BobombReverse::updateQueueMoving;
}

void BobombReverse::startFirstTurn()
{
    updateFunction = &BobombReverse::nextTurn;
}

void BobombReverse::updateReady()
{
    updateFunction = &BobombReverse::startFirstTurn;
}

void BobombReverse::updateQueueArriving()
{
    queueX -= FX32(1);
    beltSound = Sound::runSound(beltSound, Sound::SFX_ARCHIVE, Sound::SFX_VS_REV_START_LV, 0);
    if (queueX < 0) {
        queueX = 0;
        updateFunction = &BobombReverse::updateReady;
    }
}

void BobombReverse::startQueueArriving()
{
    updateFunction = &BobombReverse::updateQueueArriving;
}

void BobombReverse::updateRoulette()
{
    if (roulette.timer < 0)
        updateFunction = &BobombReverse::startQueueArriving;
}

void BobombReverse::startRoulette()
{
    updateFunction = &BobombReverse::updateRoulette;
}

void BobombReverse::addScore(s32 color, s32 points)
{
    VersusScoreboard::addPlayerScore(color, (s16)points);
}

void BobombReverse::playTurnSound()
{
    if (turnSoundPlayed)
        return;
    turnSoundPlayed = true;
    Sound::playGameSFX(Sound::SFX_VS_REV_REVERSE);
}

Vec2 BobombReverse::getCellPosition(Vec2 cell)
{
    return Vec2(boardX + (cell.x - 1) * CELL_SIZE + CELL_SIZE / 2, boardY + (cell.y - 1) * CELL_SIZE + CELL_SIZE / 2);
}

Vec2 BobombReverse::getCellAt(Vec2 position)
{
    return Vec2((position.x - boardX) / CELL_SIZE + 1, (position.y - boardY) / CELL_SIZE + 1);
}

void BobombReverse::showPassBanner(s32 player)
{
    bannerPlayer = player;
    removeBanners(Banner::ALL_KINDS);
    showBanner(Banner::PASS, 128, 184, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
}

void BobombReverse::showTurnBanner(s32 player)
{
    bannerPlayer = player;
    removeBanners(Banner::ALL_KINDS);
    showBanner(Banner::TURN + this->player, 128, 184, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
}

inline void BobombReverse::moveUpQueue()
{
    queueColors[first] = colors[getPlayerAfter(QUEUE_LENGTH)];
    queue[first].start(&walkAnimations[queueColors[first]], TOP_SCREEN, SpriteAnimation::FOREVER, true, true);
    queue[first].priority = 0;
    queuePositions[first].x = QUEUE_END_X;
    queuePositions[first].y = QUEUE_Y;
    first++;
    if (first >= QUEUE_LENGTH)
        first = 0;
}

void BobombReverse::updateQueue()
{
    if (jumpTimer > 0) {
        jumpTimer--;
        jumpVelocity.y += FX32(0.125);
        queue[first].rotation -= 0x200;
        if (jumpVelocity.y >= 0)
            queue[first].priority = 1;
        queuePositions[first].x += jumpVelocity.x;
        queuePositions[first].y += jumpVelocity.y;
        if (jumpTimer != 0)
            return;
        queueTimer = QUEUE_STEP_TIME;
        Sound::playGameSFX(Sound::SFX_VS_REV_GOAHEAD);
        moveUpQueue();
    } else if (outTimer > 0) {
        return;
    } else if (explosionTimer > 0) {
        explosionTimer--;
        if (explosionTimer != 0)
            return;
        queueTimer = QUEUE_STEP_TIME;
        moveUpQueue();
    } else if (queueTimer > 0) {
        queueTimer--;
        for (s32 i = 0; i < QUEUE_LENGTH; i++)
            queuePositions[i].x -= FX32(1);
    }
}

void BobombReverse::explodeFirst()
{
    explosionTimer = EXPLOSION_TIME;
    queue[first].start(&queueExplosionAnimation, TOP_SCREEN, 1, true, true);
}

void BobombReverse::throwFirst()
{
    jumpTimer = JUMP_TIME;
    jumpVelocity.x = -FX32(1);
    jumpVelocity.y = -FX32(3);
}

inline void BobombReverse::turnLine(s32 x, s32 y, s32 color, s32 stepX, s32 stepY, s32 count)
{
    for (s32 i = 1; i < count; i++)
        setPiece(x + i * stepX, y + i * stepY, color, TURN_TIME + (i - 1) * TURN_STEP);
}

void BobombReverse::turnLines(s32 x, s32 y, s32 color)
{
    turnLine(x, y, color, -1, 0, countLeft(x, y, color));
    turnLine(x, y, color, 1, 0, countRight(x, y, color));
    turnLine(x, y, color, 0, -1, countUp(x, y, color));
    turnLine(x, y, color, 0, 1, countDown(x, y, color));
    turnLine(x, y, color, -1, -1, countUpLeft(x, y, color));
    turnLine(x, y, color, 1, -1, countUpRight(x, y, color));
    turnLine(x, y, color, -1, 1, countDownLeft(x, y, color));
    turnLine(x, y, color, 1, 1, countDownRight(x, y, color));
}

bool BobombReverse::canPlace(s32 x, s32 y, s32 color)
{
    if (!isOnBoard(x, y))
        return false;
    if (board[x][y] != NO_COLOR)
        return false;
    // The first black one can go next to any other.
    if (color == BLACK && countPieces(color) == 0) {
        return board[x - 1][y - 1] != NO_COLOR || board[x - 1][y] != NO_COLOR || board[x - 1][y + 1] != NO_COLOR
            || board[x][y - 1] != NO_COLOR || board[x][y + 1] != NO_COLOR
            || board[x + 1][y - 1] != NO_COLOR || board[x + 1][y] != NO_COLOR || board[x + 1][y + 1] != NO_COLOR;
    }
    return countLeft(x, y, color) > 0 || countRight(x, y, color) > 0 || countUp(x, y, color) > 0
        || countDown(x, y, color) > 0 || countUpLeft(x, y, color) > 0 || countUpRight(x, y, color) > 0
        || countDownLeft(x, y, color) > 0 || countDownRight(x, y, color) > 0;
}

s32 BobombReverse::getPlayerAfter(s32 turns)
{
    s32 result = player;
    for (s32 i = 0; i < turns; i++) {
        result++;
        if (result >= Net::connectedConsoleCount)
            result = 0;
    }
    return result;
}

s32 BobombReverse::countDownRight(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, 1, 1);
}

s32 BobombReverse::countDownLeft(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, -1, 1);
}

s32 BobombReverse::countUpRight(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, 1, -1);
}

s32 BobombReverse::countUpLeft(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, -1, -1);
}

s32 BobombReverse::countDown(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, 0, 1);
}

s32 BobombReverse::countUp(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, 0, -1);
}

s32 BobombReverse::countRight(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, 1, 0);
}

s32 BobombReverse::countLeft(s32 x, s32 y, s32 color)
{
    return countLine(x, y, color, -1, 0);
}

s32 BobombReverse::countLine(s32 x, s32 y, s32 color, s32 stepX, s32 stepY)
{
    if (!isOnBoard(x, y))
        return 0;
    x += stepX;
    y += stepY;
    if (board[x][y] == NO_COLOR || board[x][y] == color)
        return 0;
    for (s32 distance = 2;; distance++) {
        x += stepX;
        y += stepY;
        if (!isOnBoard(x, y))
            return 0;
        if (board[x][y] == NO_COLOR)
            return 0;
        if (board[x][y] == color)
            return distance;
    }
}

bool BobombReverse::isOnBoard(s32 x, s32 y)
{
    return x > 0 && y > 0 && x <= boardSize && y <= boardSize;
}

s32 BobombReverse::countPieces(s32 color)
{
    s32 count = 0;
    for (s32 x = 1; x <= boardSize; x++) {
        for (s32 y = 1; y <= boardSize; y++) {
            if (board[x][y] == color)
                count++;
        }
    }
    return count;
}

bool BobombReverse::isOnePlayerLeft()
{
    return countPlayersOut() >= Net::connectedConsoleCount - 1;
}

bool BobombReverse::isBoardFull()
{
    for (s32 x = 1; x <= boardSize; x++) {
        for (s32 y = 1; y <= boardSize; y++) {
            if (board[x][y] == NO_COLOR)
                return false;
        }
    }
    return true;
}

bool BobombReverse::hasToPass(s32 player)
{
    for (s32 x = 1; x <= boardSize; x++) {
        for (s32 y = 1; y <= boardSize; y++) {
            if (canPlace(x, y, colors[player]))
                return false;
        }
    }
    return true;
}

void BobombReverse::setPiece(s32 x, s32 y, s32 color, s32 delay)
{
    board[x][y] = color;
    pieces[x][y].turn(color, delay);
}

}
