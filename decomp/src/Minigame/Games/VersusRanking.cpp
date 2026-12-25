// ov129
#include "Minigame/VersusRanking.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

#define LINE_FRAMES 48                  // from one place to the next
#define BLINK_FRAMES 24
#define FRAMES_PER_SECOND 60

#define METER_TILE 0x218
#define METER_PALETTE 10

struct ListPlaces {
    s32 firstY;
    s32 distance;
};

const ListPlaces listPlaces[5] = { { 0, 0 }, { 0, 0 }, { 84, 24 }, { 72, 24 }, { 68, 24 } };        // by the number of players

static inline bool isTakingPart(s32 player)
{
    return Net::consoleStates[player] & Net::CONSOLE_PAIRED;
}

static inline s32 showLines(VersusRanking* ranking, s32 place)
{
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (ranking->lines[i].place == place && isTakingPart(i)) {
            ranking->lines[i].visible = true;
            ranking->shownCount++;
            Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
            count++;
        }
    }
    return count;
}

// ---------------------------------------------------------------- one place after the other

void VersusRanking::updateBlink()
{
    if (timer != 0) {
        timer--;
        return;
    }
    if (++blinkTimer >= BLINK_FRAMES) {
        blinkTimer = 0;
        lines[Net::localAid].visible ^= 1;
    }
    done = true;
}

void VersusRanking::updateLast()
{
    if (timer != 0) {
        timer--;
        return;
    }
    timer = showLines(this, 3) == 0 ? 0 : LINE_FRAMES;
    updateFunction = &VersusRanking::updateThird;
}

void VersusRanking::updateThird()
{
    if (timer != 0) {
        timer--;
        return;
    }
    timer = LINE_FRAMES;
    if (showLines(this, 2) == 0)
        timer = 0;
    updateFunction = &VersusRanking::updateSecond;
}

void VersusRanking::updateSecond()
{
    if (timer != 0) {
        timer--;
        return;
    }
    timer = showLines(this, 1) == 0 ? 0 : LINE_FRAMES;
    updateFunction = &VersusRanking::updateFirst;
}

void VersusRanking::updateFirst()
{
    if (timer != 0) {
        timer--;
        return;
    }
    timer = LINE_FRAMES;
    showLines(this, 0);
    updateFunction = &VersusRanking::updateBlink;
}

// ---------------------------------------------------------------- the places

#define UNKNOWN (-1)
#define NOT_THERE 4

// The most points first. The count isn't set back to 0 after a place, so the places are wrong from the third group on: with
// four different scores 0, 1, 3 and 6. The games give the places themselves then: setPlace().
static inline void findPlacesByPoints(VersusRanking* ranking)
{
    s32 scores[4];
    s32 places[4];
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i))
            scores[i] = VersusScoreboard::getPlayerScore(i);
        else
            scores[i] = 0;
        if (ranking->lines[i].score != 0)
            scores[i] = ranking->lines[i].score;
        else
            ranking->lines[i].score = scores[i];
        places[i] = UNKNOWN;
    }

    s32 place = 0;
    s32 count = 0;
    while (true) {
        s32 best = 0;
        bool found = false;
        for (s32 i = 0; i < 4; i++) {
            if (places[i] == UNKNOWN) {
                found = true;
                best = scores[i];
                break;
            }
        }
        if (!found)
            break;
        for (s32 i = 0; i < 4; i++) {
            if (scores[i] > best && places[i] == UNKNOWN)
                best = scores[i];
        }
        for (s32 i = 0; i < 4; i++) {
            if (scores[i] == best) {
                places[i] = place;
                count++;
            }
        }
        place += count;
    }

    if (!ranking->placesGiven) {
        for (s32 i = 0; i < 4; i++)
            ranking->lines[i].place = places[i];
    }
}

// The shortest time first; those without a time share the place after the others.
static inline void findPlacesByTime(VersusRanking* ranking)
{
    s32 times[4];
    s32 places[4];
    for (s32 i = 0; i < 4; i++) {
        if (isTakingPart(i)) {
            times[i] = ranking->lines[i].score;
            places[i] = UNKNOWN;
        } else {
            times[i] = 0;
            places[i] = NOT_THERE;
        }
    }

    s32 place = 0;
    while (true) {
        s32 best = 0;
        bool found = false;
        for (s32 i = 0; i < 4; i++) {
            if (places[i] == UNKNOWN && times[i] > 0) {
                found = true;
                best = times[i];
                break;
            }
        }
        if (!found)
            break;
        for (s32 i = 0; i < 4; i++) {
            if (times[i] < best && times[i] > 0 && places[i] == UNKNOWN)
                best = times[i];
        }
        s32 count = 0;
        for (s32 i = 0; i < 4; i++) {
            if (times[i] == best) {
                places[i] = place;
                count++;
            }
        }
        place += count;
    }
    for (s32 i = 0; i < 4; i++) {
        if (places[i] == UNKNOWN && times[i] == VersusRanking::NO_TIME)
            places[i] = place;
    }

    if (!ranking->placesGiven) {
        for (s32 i = 0; i < 4; i++)
            ranking->lines[i].place = places[i];
    }
}

void VersusRanking::updateStart()
{
    if (byTime == false)
        findPlacesByPoints(this);
    else if (byTime == true)
        findPlacesByTime(this);

    bool different = false;
    for (s32 i = 1; i < 4; i++) {
        if (isTakingPart(i) && lines[0].place != lines[i].place) {
            different = true;
            break;
        }
    }
    if (!different)
        isDraw = true;

    s32 count = 0;
    for (s32 place = 0; place < 4; place++) {
        for (s32 i = 0; i < 4; i++) {
            if (lines[i].place == place && isTakingPart(i)) {
                s32 players = Net::connectedConsoleCount;
                lines[i].y = count * listPlaces[players].distance + listPlaces[players].firstY;
                count++;
            }
        }
    }
    for (s32 i = 0; i < 4; i++)
        lines[i].x = 128;

    updateFunction = &VersusRanking::updateLast;
    timer = LINE_FRAMES;
    shownCount = 0;
}

// ---------------------------------------------------------------- for the game

void VersusRanking::setPlace(s32 place, s32 player)
{
    lines[player].place = place;
    placesGiven = true;
}

void VersusRanking::setDigits(s32 digits, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++)
            lines[i].digits = digits;
        return;
    }
    lines[player].digits = digits;
}

void VersusRanking::setAlignment(s32 align, s32 player)
{
    if (player == ALL_PLAYERS) {
        for (s32 i = 0; i < 4; i++)
            lines[i].align = align;
        return;
    }
    lines[player].align = align;
}

void VersusRanking::setScore(s32 player, s32 score)
{
    lines[player].score = score;
}

void VersusRanking::start()
{
    updateFunction = &VersusRanking::updateStart;
}

void VersusRanking::setupTimes()
{
    byTime = true;
    setDigits(VersusGame::WHITE_SMALL_DIGITS, ALL_PLAYERS);
    setAlignment(VersusGame::RIGHT_ALIGNED, ALL_PLAYERS);
}

void VersusRanking::draw()
{
    for (s32 i = 0; i < 4; i++) {
        const Line& line = lines[i];
        if (!line.visible)
            continue;
        s32 x = line.x;
        s32 y = line.y;
        s32 side = line.side;
        s32 digits = line.digits;
        s32 priority = line.priority;
        s32 align = line.align;
        if (isDraw == true)
            x -= 32;
        else
            drawPictureOn(VersusGame::placePictures[line.place], x - 48, y, side, priority);
        VersusGame::drawPlayerName(i, x, y, side, OWN_PRIORITY);

        if (byTime != true) {
            VersusGame::drawNumber(x + 48, y, line.score, side, priority, align, digits);
            continue;
        }
        s32 time = line.score;
        s32 hundredths = time % FRAMES_PER_SECOND * 100 / FRAMES_PER_SECOND;
        if (line.showsMeters) {
            VersusGame::drawSmallNumber(x + 64, y, line.meters, side, priority, align, digits);
            drawSprite(BOTTOM_SCREEN, x + 80, y, METER_TILE, METER_PALETTE, SPRITE_16X16, 0);
            continue;
        }
        if (time == NO_TIME)
            drawPictureOn(VersusGame::pictures[VersusGame::WHITE_MINUS], x + 46, y, side, priority);
        else
            VersusGame::drawSmallNumber(x + 48, y, time / FRAMES_PER_SECOND, side, priority, align, digits);
        drawPictureOn(VersusGame::pictures[VersusGame::WHITE_MINUTE], x + 56, y - 6, side, priority);
        if (line.score == NO_TIME) {
            drawPictureOn(VersusGame::pictures[VersusGame::WHITE_MINUS], x + 70, y, side, priority);
        } else {
            if (hundredths < 10)
                VersusGame::drawSmallNumber(x + 64, y, 0, side, priority, align, digits);
            VersusGame::drawSmallNumber(x + 72, y, hundredths, side, priority, align, digits);
        }
        drawPictureOn(VersusGame::pictures[VersusGame::WHITE_SECOND], x + 80, y - 6, side, priority);
    }
}

void VersusRanking::update()
{
    if (isSet(updateFunction))
        (this->*updateFunction)();
}

void VersusRanking::reset()
{
    for (s32 i = 0; i < 4; i++) {
        lines[i].unk14 = 0;
        lines[i].visible = false;
        lines[i].score = 0;
        lines[i].unk4 = 0;
        lines[i].unk8 = 0;
        lines[i].place = 0;
        lines[i].showsMeters = false;
        lines[i].meters = 0;
    }
    updateFunction = NULL;
    done = false;
    isDraw = false;
    placesGiven = false;
    blinkTimer = 0;
}

void VersusRanking::init()
{
    reset();
    for (s32 i = 0; i < 4; i++) {
        lines[i].side = ON_LOWER;
        lines[i].digits = VersusGame::YELLOW_DIGITS;
        lines[i].priority = 0;
        lines[i].align = VersusGame::CENTERED;
    }
    byTime = false;
}

}
