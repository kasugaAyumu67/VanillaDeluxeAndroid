// ov129
#include "Minigame/VersusScoreboard.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

#define BLINK_FRAMES 16
#define BRACKET_FRAMES 50

VersusScoreboard* VersusScoreboard::current;

// By the player.
const s32 smallScoreDigits[4] = {
    VersusGame::RED_SMALL_DIGITS, VersusGame::GREEN_SMALL_DIGITS, VersusGame::YELLOW_SMALL_DIGITS,
    VersusGame::BLUE_SMALL_DIGITS
};
const s32 scoreDigits[4] = {
    VersusGame::RED_DIGITS, VersusGame::GREEN_DIGITS, VersusGame::YELLOW_DIGITS, VersusGame::BLUE_DIGITS
};

struct RowPlaces {
    s32 firstX;
    s32 distance;
};

const RowPlaces rowPlaces[5] = { { 0, 0 }, { 128, 128 }, { 80, 96 }, { 48, 80 }, { 32, 64 } };      // by the number of players

static inline bool isTakingPart(s32 player)
{
    return Net::consoleStates[player] & Net::CONSOLE_PAIRED;
}

// ---------------------------------------------------------------- the scores

bool VersusScoreboard::isDraw()
{
    s32 value = scores[0].value;
    for (s32 i = 1; i < 4; i++) {
        if (isTakingPart(i) && value != scores[i].value)
            return false;
    }
    return true;
}

bool VersusScoreboard::isFirst(s32 player)
{
    s32 value = scores[player].value;
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i) && i != player && value < scores[i].value)
            return false;
    }
    return true;
}

s32 VersusScoreboard::getPlace(s32 player)
{
    enum { UNKNOWN = -1, NOBODY = -2 };

    if (!isTakingPart(player))
        return 3;

    s32 values[4];
    s32 places[4];
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i)) {
            places[i] = UNKNOWN;
            values[i] = scores[i].value;
        } else {
            places[i] = NOBODY;
        }
    }

    s32 place = 0;
    while (true) {
        s32 best = 0;
        bool found = false;
        for (s32 i = 0; i < 4; i++) {
            if (places[i] == UNKNOWN) {
                found = true;
                best = values[i];
                break;
            }
        }
        if (!found)
            break;
        for (s32 i = 0; i < 4; i++) {
            if (places[i] == UNKNOWN && values[i] > best)
                best = values[i];
        }
        s32 count = 0;
        for (s32 i = 0; i < 4; i++) {
            if (places[i] != NOBODY && values[i] == best) {
                places[i] = place;
                count++;
            }
        }
        place += count;
    }
    return (u8)places[player];
}

void VersusScoreboard::blink(s32 player, s32 count)
{
    names[player].blinking = true;
    names[player].shown = true;
    names[player].blinkCount = count;
    names[player].blinkTimer = 0;
    scores[player].blinking = true;
    scores[player].shown = true;
    scores[player].blinkCount = count;
    scores[player].blinkTimer = 0;
}

void VersusScoreboard::hideScore(s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            scores[i].visible = false;
            if (i == Net::localAid)
                bracketsVisible = false;
        }
        return;
    }
    scores[player].visible = false;
    if (player == Net::localAid)
        bracketsVisible = false;
}

void VersusScoreboard::subtractScore(s32 player, s32 points)
{
    Score& score = scores[player];
    score.value -= points;
    if (!negativeScores) {
        if (score.value < 0)
            score.value = 0;
    } else if (score.value < LOWEST_SCORE) {
        score.value = LOWEST_SCORE;
    }
}

void VersusScoreboard::addScore(s32 player, s32 points)
{
    Score& score = scores[player];
    score.value += points;
    s32 max = MAX_SCORE;
    if (score.limit == 1)
        max = 99999;
    else if (score.limit == 2)
        max = 99999;
    if (score.value >= max)
        score.value = max;
}

// ---------------------------------------------------------------- every frame

void VersusScoreboard::updateFall()
{
    if (!falling)
        return;
    position.y += fallSpeed;
    fallSpeed += FX32(0.125);
    if (position.y >= fallEnd) {
        position.y = fallEnd;
        falling = false;
    }
}

template <class T> static inline void updateBlink(T& entry)
{
    if (!entry.blinking || ++entry.blinkTimer < BLINK_FRAMES)
        return;
    entry.blinkTimer = 0;
    entry.shown ^= 1;
    if (!entry.shown && entry.blinkCount != 0 && --entry.blinkCount == 0) {
        entry.blinking = false;
        entry.shown = false;
    }
}

void VersusScoreboard::updateBlinking()
{
    for (s32 i = 0; i < 4; i++) {
        updateBlink(names[i]);
        updateBlink(scores[i]);
    }
}

// ---------------------------------------------------------------- setting up

void VersusScoreboard::resetVisibility()
{
    for (s32 i = 0; i < 4; i++) {
        names[i].visible = false;
        scores[i].visible = false;
    }
    ownNameVisible = false;
    falling = false;
    hasFallen = falling;
    smallDigits = false;
    negativeScores = false;
    bracketTimer = 0;
    bracketLook = 0;
    scoreOnly = false;
    bracketsVisible = false;
}

void VersusScoreboard::setupRow()
{
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (!isTakingPart(i))
            continue;
        const RowPlaces& places = rowPlaces[Net::connectedConsoleCount];
        names[i].x = FX32(count * places.distance + places.firstX);
        count++;
        names[i].y = FX32(16);
        names[i].side = ON_UPPER;
        names[i].unkE = 0;
        names[i].visible = true;
        scores[i].x = names[i].x;
        scores[i].y = names[i].y + FX32(16);
        scores[i].side = names[i].side;
        scores[i].unkE = names[i].unkE;
        scores[i].visible = true;
        scores[i].align = VersusGame::CENTERED;
        scores[i].limit = 0;
        scores[i].digits = scoreDigits[i];
    }
    bracketsVisible = true;
    s32 own = Net::localAid;
    leftBracketX = names[own].x;
    leftBracketY = names[own].y;
    rightBracketX = scores[own].x;
    rightBracketY = scores[own].y;
    bracketAlign = VersusGame::CENTERED;
}

void VersusScoreboard::moveToBottom()
{
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i)) {
            names[i].y = FX32(164);
            scores[i].y = FX32(180);
        }
    }
}

s32 VersusScoreboard::getScore(s32 player)
{
    return scores[player].value;
}

void VersusScoreboard::startFall(fx32 y)
{
    falling = true;
    hasFallen = falling;
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i) && names[i].side == ON_UPPER) {
            fx32 gap = FX32(getScreenGap());
            names[i].y = -(FX32(GX_LCD_HEIGHT) - names[i].y + gap);
            names[i].side = ON_BOTH;
            scores[i].y = -(FX32(GX_LCD_HEIGHT) - scores[i].y + gap);
            scores[i].side = ON_BOTH;
        }
    }
    fallSpeed = FX32(1);
    fallEnd = y + FX32(getScreenGap());
}

void VersusScoreboard::setLimit(s32 limit)
{
    for (s32 i = 0; i < 4; i++)
        scores[i].limit = limit;
}

void VersusScoreboard::setAlignment(s32 align, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            scores[i].align = align;
            if (i == Net::localAid)
                bracketAlign = align;
        }
        return;
    }
    scores[player].align = align;
    if (player == Net::localAid)
        bracketAlign = align;
}

void VersusScoreboard::blinkPlayer(s32 player, s32 count)
{
    if (current != NULL)
        current->blink(player, count);
}

void VersusScoreboard::stopNameBlinking(s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            names[i].blinking = false;
            names[i].shown = false;
        }
        return;
    }
    names[player].blinking = false;
    names[player].shown = false;
}

void VersusScoreboard::startNameBlinking(s32 player)
{
    names[player].blinking = true;
    names[player].shown = true;
    names[player].blinkTimer = 0;
}

s32 VersusScoreboard::getPlayerPlace(s32 player)
{
    if (current == NULL)
        return 3;
    return current->getPlace(player);
}

s32 VersusScoreboard::getPlayerScore(s32 player)
{
    if (current == NULL)
        return 0;
    return current->getScore(player);
}

void VersusScoreboard::hidePlayerScore(s32 player)
{
    if (current != NULL)
        current->hideScore(player);
}

void VersusScoreboard::subtractPlayerScore(s32 player, s32 points)
{
    if (current != NULL && isTakingPart(player))
        current->subtractScore(player, points);
}

void VersusScoreboard::addPlayerScore(s32 player, s32 points)
{
    if (current != NULL && isTakingPart(player))
        current->addScore(player, points);
}

void VersusScoreboard::useSmallDigits()
{
    smallDigits = true;
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i))
            scores[i].digits = smallScoreDigits[i];
    }
}

void VersusScoreboard::setScoreY(fx32 y, s32 side, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            scores[i].y = y;
            scores[i].side = side;
            if (i == Net::localAid)
                rightBracketY = y;
        }
        return;
    }
    scores[player].y = y;
    scores[player].side = side;
    if (player == Net::localAid)
        rightBracketY = y;
}

void VersusScoreboard::setNameY(fx32 y, s32 side, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            names[i].y = y;
            names[i].side = side;
            if (i == Net::localAid)
                leftBracketY = y;
        }
        return;
    }
    names[player].y = y;
    names[player].side = side;
    if (player == Net::localAid)
        leftBracketY = y;
}

void VersusScoreboard::setScoreX(fx32 x, s32 side, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            scores[i].x = x;
            scores[i].side = side;
            if (i == Net::localAid)
                rightBracketX = x;
        }
        return;
    }
    scores[player].x = x;
    scores[player].side = side;
    if (player == Net::localAid)
        rightBracketX = x;
}

void VersusScoreboard::setNameX(fx32 x, s32 side, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++) {
            names[i].x = x;
            names[i].side = side;
            if (i == Net::localAid)
                leftBracketX = x;
        }
        return;
    }
    names[player].x = x;
    names[player].side = side;
    if (player == Net::localAid)
        leftBracketX = x;
}

fx32 VersusScoreboard::getScoreY(s32 player)
{
    if (!hasFallen)
        return position.y + scores[player].y;
    return position.y + scores[player].y + FX32(GX_LCD_HEIGHT) + FX32(getScreenGap());
}

// ---------------------------------------------------------------- drawing

void VersusScoreboard::draw()
{
    if (ownNameVisible)
        VersusGame::drawPlayerName(Net::localAid, ownNameX >> 12, ownNameY >> 12, ownNameSide, OWN_PRIORITY);

    s32 side = ON_LOWER;
    for (s32 i = 0; i < 4; i++) {
        const Name& name = names[i];
        const Score& score = scores[i];
        if (name.visible && (!name.blinking || name.shown)) {
            side = name.side;
            VersusGame::drawPlayerName(i, (position.x + name.x) >> 12, (position.y + name.y) >> 12, side, OWN_PRIORITY);
        }

        s32 number = score.value;
        if (number < 0 && negativeScores)
            number = -number;
        s32 digitCount = 0;
        for (u32 rest = number; rest != 0; rest /= 10)
            digitCount++;

        if (score.visible && (!score.blinking || score.shown)) {
            s32 x = (position.x + score.x) >> 12;
            s32 y = (position.y + score.y) >> 12;
            side = score.side;
            if (digitCount == 0)
                digitCount = 1;
            if (negativeScores && score.value < 0) {
                const GXOamAttr* sign = VersusGame::pictures[VersusGame::RED_MINUS + i];
                if (smallDigits == true)
                    drawSpriteOn(sign, x - (digitCount * 4 + 2), y, side, OWN_PRIORITY);
                else
                    drawSpriteOn(sign, x - (digitCount * 8 + 2), y, side, OWN_PRIORITY);
                x += 4;
            }
            if (smallDigits == true)
                VersusGame::drawSmallNumber(x, y, number, side, OWN_PRIORITY, score.align, score.digits);
            else
                VersusGame::drawNumber(x, y, number, side, OWN_PRIORITY, score.align, score.digits);
        }

        if (!bracketsVisible || i != Net::localAid || (score.blinking && !score.shown))
            continue;
        if (++bracketTimer >= BRACKET_FRAMES) {
            bracketTimer = 0;
            bracketLook ^= 1;
        }
        s32 look = bracketLook;
        s32 leftX = (leftBracketX + position.x) >> 12;
        s32 y = (position.y + score.y) >> 12;
        if (!scoreOnly)
            y -= 16;
        if (smallDigits == true) {
            drawSpriteOn(VersusGame::bracketPictures[look], leftX - 16, y, side, OWN_PRIORITY);
            s32 rightX = (rightBracketX + position.x) >> 12;
            if (!scoreOnly)
                rightX += 8;
            else if (bracketAlign == VersusGame::CENTERED)
                rightX += digitCount * 4 + 2;
            else if (bracketAlign == VersusGame::RIGHT_ALIGNED)
                rightX += 8;
            else
                rightX += digitCount * 8;
            drawSpriteOn(VersusGame::bracketPictures[look + 2], rightX, y, side, OWN_PRIORITY);
        } else {
            if (scoreOnly)
                leftX -= 16;
            else
                leftX -= 14;
            drawSpriteOn(VersusGame::bracketPictures[look], leftX, y, side, OWN_PRIORITY);
            s32 rightX = (rightBracketX + position.x) >> 12;
            if (!scoreOnly)
                rightX += 12;
            else if (bracketAlign == VersusGame::CENTERED)
                rightX += digitCount * 8 + 2;
            else if (bracketAlign == VersusGame::RIGHT_ALIGNED)
                rightX += 12;
            else
                rightX += digitCount * 16;
            drawSpriteOn(VersusGame::bracketPictures[look + 2], rightX, y, side, OWN_PRIORITY);
        }
    }
}

void VersusScoreboard::update()
{
    updateBlinking();
    updateFall();
}

void VersusScoreboard::resetScores()
{
    for (s32 i = 0; i < 4; i++) {
        names[i].blinking = false;
        names[i].shown = false;
        names[i].blinkTimer = 0;
        scores[i].value = 0;
    }
    position.x = 0;
    position.y = 0;
}

void VersusScoreboard::setup()
{
    resetScores();
    resetVisibility();
    setupRow();
}

VersusScoreboard::~VersusScoreboard()
{
    current = NULL;
}

VersusScoreboard::VersusScoreboard()
{
    current = this;
}

}
