// ov128
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Sound.hpp"
#include "System/Save.hpp"

namespace Minigame {

#define FRAMES_PER_SECOND 60

// ---------------------------------------------------------------- the results in the save

s32 OnePlayerGame::getRank()
{
    return rank;
}

s32 OnePlayerGame::findRank(s32 points)
{
    if (singleGame.recordKind == RECORD_TIME) {
        if (points <= 0)
            return -1;
        for (s32 i = 0; i < SCORE_COUNT; i++) {
            if (Save::readMGScore(getRecordID(), i) > (u32)points)
                return i;
        }
    } else {
        for (s32 i = 0; i < SCORE_COUNT; i++) {
            if (Save::readMGScore(getRecordID(), i) < (u32)points)
                return i;
        }
    }
    return -1;
}

void OnePlayerGame::saveCoins(s32 coins, s32 mostStars)
{
    if (current == NULL)
        return;
    if (coins <= 0) {
        coins = singleGame.defaultScores[0];
        mostStars = singleGame.defaultScores[1];
    } else if (coins > MAX_COINS) {
        coins = MAX_COINS;
    }
    if (mostStars <= 0)
        mostStars = singleGame.defaultScores[1];
    else if (mostStars > MAX_STARS)
        mostStars = MAX_STARS;
    if (coins == getSavedCoins() && mostStars == getSavedStars())
        return;
    Save::writeMGScore(current->getRecordID(), 0, coins);
    Save::writeMGScore(current->getRecordID(), 1, mostStars);
    scoresChanged = true;
}

s32 OnePlayerGame::getSavedStars()
{
    if (current == NULL)
        return 0;
    return Save::readMGScore(current->getRecordID(), 1);
}

s32 OnePlayerGame::getSavedCoins()
{
    if (current == NULL)
        return 0;
    s32 coins = Save::readMGScore(current->getRecordID(), 0);
    if (coins == 0)
        coins = singleGame.defaultScores[0];
    return coins;
}

void OnePlayerGame::saveResult()
{
    if (current != NULL)
        current->saveResultInList();
}

void OnePlayerGame::saveResultInList()
{
    if (singleGame.savesItself)
        return;
    rank = findRank(getBestPoints());
    if (rank >= 0) {
        for (s32 i = SCORE_COUNT - 1; i > rank; i--)
            Save::writeMGScore(getRecordID(), i, Save::readMGScore(getRecordID(), i - 1));
        Save::writeMGScore(getRecordID(), rank, getPoints());
        scoresChanged = true;
    }
    clearNewRecord();
    listPoints = getBestPoints();
    setBestPoints(0);
}

// ---------------------------------------------------------------- points

void OnePlayerGame::clearNewRecord()
{
    if (current != NULL)
        current->newRecord = false;
}

void OnePlayerGame::setBestPoints(u32 points)
{
    if (current == NULL)
        return;
    current->bestPoints = points;
    if (singleGame.recordKind == RECORD_TIME) {
        if (points == 0 || (getRecord() != 0 && points >= getRecord()))
            return;
    } else if (points <= getRecord()) {
        return;
    }
    setRecord(points);
    current->newRecord = true;
}

u32 OnePlayerGame::getBestPoints()
{
    return current != NULL ? current->bestPoints : 0;
}

void OnePlayerGame::setPoints(u32 points)
{
    if (current == NULL)
        return;
    if (singleGame.recordKind == RECORD_TIME) {
        current->points = points;
        if (getBestPoints() == 0 || points < getBestPoints())
            setBestPoints(points);
    } else {
        if (singleGame.maxScore != 0 && points > (u32)singleGame.maxScore)
            points = singleGame.maxScore;
        current->points = points;
        if (points > getBestPoints())
            setBestPoints(points);
    }
}

u32 OnePlayerGame::getPoints()
{
    return current != NULL ? current->points : 0;
}

u8 OnePlayerGame::isNewRecord()
{
    return current != NULL ? current->newRecord : false;
}

void OnePlayerGame::setRecord(u32 points)
{
    if (current != NULL)
        current->record = points;
}

u32 OnePlayerGame::getRecord()
{
    return current != NULL ? current->record : 0;
}

u32 OnePlayerGame::getRecordID()
{
    return (settings & 0xFF00) >> 8;
}

// ---------------------------------------------------------------- stars

#define STAR_SOUND_FRAMES 32            // the five stars become a big one
#define STARS_X 240
#define STARS_Y 160
#define BIG_STAR_Y 168
#define STAR_DISTANCE 16
#define STARS_PER_BIG_STAR 5

static inline bool isStarHidden(s32 timer)      // the new one blinks
{
    return timer > 0 && timer % FRAMES_PER_SECOND >= FRAMES_PER_SECOND / 2;
}

static inline void drawStar(s32 y)
{
    drawPictureOnUpper(OnePlayerGame::pictures[OnePlayerGame::STAR], STARS_X, y, OWN_PALETTE, OWN_PRIORITY);
}

static inline void drawBigStar(s32 count)
{
    OnePlayerGame::drawSmallNumber(STARS_X, BIG_STAR_Y, count, ON_UPPER, 0, OnePlayerGame::CENTERED,
                                   OnePlayerGame::RED_DIGITS);
    drawPictureOnUpper(OnePlayerGame::pictures[OnePlayerGame::BIG_STAR], STARS_X, BIG_STAR_Y, OWN_PALETTE,
                       OWN_PRIORITY);
}

void OnePlayerGame::drawStars(s32 count)
{
    if (shownStars < count) {
        starTimer = 1;
        shownStars = count;
        Sound::playSFX(Sound::SFX_MGS_STAR2);
    } else {
        if (shownStars > count) {
            starTimer = 0;
            shownStars = count;
        }
        if (starTimer > 0) {
            if (get3DMode() == DOUBLE_3D)
                starTimer += 2;
            else
                starTimer++;
        }
    }

    if (count < STARS_PER_BIG_STAR) {
        s32 y = STARS_Y;
        for (s32 i = 0; i < count; i++) {
            if (i == count - 1 && isStarHidden(starTimer))
                break;
            drawStar(y);
            y -= STAR_DISTANCE;
        }
        if (starTimer >= starFrames)
            starTimer = 0;
    } else if (count % STARS_PER_BIG_STAR == 0) {
        bool first = count == STARS_PER_BIG_STAR;           // no big star before
        if (starTimer == 0) {
            drawBigStar(count);
        } else if (starTimer < starFrames) {
            if (!first)
                drawBigStar(count - STARS_PER_BIG_STAR);
            s32 y = first ? STARS_Y : STARS_Y - STAR_DISTANCE;
            for (s32 i = 0; i < STARS_PER_BIG_STAR; i++) {
                if (i == STARS_PER_BIG_STAR - 1 && isStarHidden(starTimer))
                    break;
                drawStar(y);
                y -= STAR_DISTANCE;
            }
        } else {
            // They slide together.
            if (!first)
                drawBigStar(count - STARS_PER_BIG_STAR);
            s32 rest = starFrames + STAR_SOUND_FRAMES - starTimer;
            s32 y = BIG_STAR_Y - rest / 4;
            for (s32 i = 0; i < STARS_PER_BIG_STAR; i++) {
                if (!first)
                    y -= rest / 2;
                drawStar(y);
                if (first)
                    y -= rest / 2;
            }
        }
        s32 step = get3DMode() == DOUBLE_3D ? 2 : 1;
        if (starTimer >= starFrames && starTimer < starFrames + step)
            Sound::playSFX(Sound::SFX_MGS_STAR1);
        if (starTimer >= starFrames + STAR_SOUND_FRAMES)
            starTimer = 0;
    } else {
        drawBigStar(count / STARS_PER_BIG_STAR * STARS_PER_BIG_STAR);
        s32 y = STARS_Y - STAR_DISTANCE;
        s32 rest = count % STARS_PER_BIG_STAR;
        for (s32 i = 0; i < rest; i++) {
            if (i == rest - 1 && isStarHidden(starTimer))
                break;
            drawStar(y);
            y -= STAR_DISTANCE;
        }
        if (starTimer >= starFrames)
            starTimer = 0;
    }
}

// ---------------------------------------------------------------- the list

#define LIST_X 168
#define LIST_Y 40
#define LINE_HEIGHT 24
#define LINE_FRAMES 20                          // from one line to the next, from the last one on
#define LIST_FRAMES (SCORE_COUNT * LINE_FRAMES)

void OnePlayerGame::drawResults()
{
    if (++listTimer >= LIST_FRAMES + 40)
        listTimer = LIST_FRAMES;

    s32 y = LIST_Y;
    s32 rank = getRank();
    if (rank >= 0) {
        for (s32 i = 0; i < rank; i++) {
            if (listTimer >= (SCORE_COUNT - i) * LINE_FRAMES)
                drawResult(LIST_X, y, Save::readMGScore(getRecordID(), i));
            y += LINE_HEIGHT;
        }
        if (listTimer >= (SCORE_COUNT - rank) * LINE_FRAMES) {
            if (listTimer < LIST_FRAMES || listTimer - LIST_FRAMES < 20)
                drawResult(LIST_X, y, listPoints);
            else
                drawResult(LIST_X, y, -1);
        }
        y += LINE_HEIGHT;
        for (s32 i = rank + 1; i < SCORE_COUNT; i++) {
            if (listTimer >= (SCORE_COUNT - i) * LINE_FRAMES)
                drawResult(LIST_X, y, Save::readMGScore(getRecordID(), i));
            y += LINE_HEIGHT;
        }
        return;
    }

    for (s32 i = 0; i < SCORE_COUNT; i++) {
        if (listTimer >= (SCORE_COUNT - i) * LINE_FRAMES)
            drawResult(LIST_X, y, Save::readMGScore(getRecordID(), i));
        y += LINE_HEIGHT;
    }
    if (listTimer < LIST_FRAMES)
        return;
    y += 16;
    if (listTimer - LIST_FRAMES < 20)
        drawResult(LIST_X, y, -1);
    else
        drawResult(LIST_X, y, listPoints);
}

void OnePlayerGame::drawResult(s32 x, s32 y, s32 points)
{
    if (singleGame.recordKind == RECORD_TIME) {
        if (points < 0)
            return;
        drawSmallNumber(x - 24, y, points / FRAMES_PER_SECOND, ON_LOWER, OWN_PRIORITY, RIGHT_ALIGNED,
                        WHITE_SMALL_DIGITS);
        drawPictureOnLower(pictures[SECOND], x - 16, y, OWN_PALETTE, OWN_PRIORITY);
        s32 rest = points % FRAMES_PER_SECOND * 100;
        drawSmallNumber(x - 8, y, rest / (FRAMES_PER_SECOND * 10), ON_LOWER, OWN_PRIORITY, RIGHT_ALIGNED,
                        WHITE_SMALL_DIGITS);
        drawSmallNumber(x, y, rest / FRAMES_PER_SECOND % 10, ON_LOWER, OWN_PRIORITY, RIGHT_ALIGNED, WHITE_SMALL_DIGITS);
        return;
    }

    bool small = false;
    switch (singleGame.recordKind) {
    case RECORD_POINTS:
        drawPictureOnLower(pictures[STAR], 88, y, OWN_PALETTE, OWN_PRIORITY);
        drawPictureOnLower(pictures[TIMES], 104, y, OWN_PALETTE, OWN_PRIORITY);
        break;
    case RECORD_COINS:
        drawPictureOnLower(pictures[COIN], 88, y, OWN_PALETTE, OWN_PRIORITY);
        drawPictureOnLower(pictures[TIMES], 104, y, OWN_PALETTE, OWN_PRIORITY);
        break;
    case RECORD_COUNT:
        small = true;
        break;
    }
    if (small)
        x -= 4;
    if (points < 0)
        return;
    if (small)
        drawSmallNumber(x, y, points, ON_LOWER, OWN_PRIORITY, RIGHT_ALIGNED, WHITE_SMALL_DIGITS);
    else
        drawNumber(x, y, points, ON_LOWER, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
}

// ---------------------------------------------------------------- at the top of the upper screen

const s32 maxPoints[7] = { 0, 9, 99, 999, 9999, 99999, 999999 };       // by the number of digits

void OnePlayerGame::drawRecord(s32 points)
{
    drawPictureOnUpper(pictures[RECORD], 32, 12, OWN_PALETTE, OWN_PRIORITY);
    drawSmallNumber(72, 12, points, ON_UPPER, OWN_PRIORITY, LEFT_ALIGNED, WHITE_SMALL_DIGITS);
}

void OnePlayerGame::drawPoints(s32 points, s32 digitCount)
{
    if (points > maxPoints[digitCount])
        points = maxPoints[digitCount];
    drawSmallNumber(244, 12, points, ON_UPPER, OWN_PRIORITY, RIGHT_ALIGNED, WHITE_SMALL_DIGITS);
    drawPictureOnUpper(pictures[POINTS], 244 - (68 - (6 - digitCount) * 8), 12, OWN_PALETTE, OWN_PRIORITY);
}

// ---------------------------------------------------------------- coins

static inline s32 clampCoins(s32 count)
{
    if (count < 0)
        return 0;
    return count > MAX_COINS ? MAX_COINS : count;
}

void OnePlayerGame::takeCoins(s32 count)
{
    if (current != NULL)
        current->removeCoins(count);
}

void OnePlayerGame::giveCoins(s32 count)
{
    if (current != NULL)
        current->addCoins(count);
}

void OnePlayerGame::removeCoins(s32 count)
{
    coins = clampCoins(coins - count);
}

void OnePlayerGame::addCoins(s32 count)
{
    coins = clampCoins(coins + count);
}

void OnePlayerGame::drawCoins(s32 x, s32 y, s32 side)
{
    drawCoin(x, y, side, OWN_PRIORITY);
    if (shownCoins < 100)
        drawNumber(x + 18, y, shownCoins, side, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_DIGITS);
    else
        drawSmallNumber(x + 12, y, shownCoins, side, OWN_PRIORITY, LEFT_ALIGNED, YELLOW_SMALL_DIGITS);
}

void OnePlayerGame::drawStars()
{
    drawStars(stars);
}

}
