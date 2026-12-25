// ov128
// The faces of Wanted!: the pattern of a level, where they are, and which one the player looks for.
#include "Minigame/Games/Wanted.hpp"
#include "Math/Math.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define TOUCH_SIZE 16                           // from the middle of a face to its sides
#define BLINK_FRAMES 64                         // of a wrong face

// The grid of placeFace(), in pixels: each place is up to 2 off.
#define CELL_SIZE 20
#define GRID_X 8
#define GRID_Y 16

#define ROW_DISTANCE 32                         // placeRows()

// ---------------------------------------------------------------- the patterns: one for each of the first 20 levels

enum Layout { IN_GRID, SQUARE, LARGE_SQUARE, WHOLE_SCREEN, TOP_ROW };

static const u8 layouts[Wanted::PATTERN_COUNT] = {
    SQUARE, LARGE_SQUARE, WHOLE_SCREEN, IN_GRID, IN_GRID, WHOLE_SCREEN, IN_GRID, IN_GRID, IN_GRID, TOP_ROW
};

// Motion - 1
static const u8 patternMotions[Wanted::PATTERN_COUNT] = {
    Wanted::STAND - 1, Wanted::STAND - 1, Wanted::STAND - 1, Wanted::STAND - 1, Wanted::STAND - 1,
    Wanted::MOVE_IN_COLUMNS - 1, Wanted::STAND - 1, Wanted::STAND - 1, Wanted::STAND - 1, Wanted::STAND - 1,
    Wanted::FLY_BY_KIND - 1, Wanted::SWING - 1, Wanted::STAND - 1, Wanted::BOUNCE - 1, Wanted::STAND - 1,
    Wanted::FLY_BY_KIND - 1, Wanted::STAND - 1, Wanted::STAND - 1, Wanted::SWING - 1, Wanted::STAND - 1
};

static const u8 wantedInFront[Wanted::PATTERN_COUNT] = { 0, 0, 0, 1, 1 };       // otherwise it is behind all others

static const u16 faceCounts[Wanted::PATTERN_COUNT] = {
    4, 16, 48, 80, 100, 48, 80, 100, 100, 8, 80, 80, 100, 80, 100, 90, 100, 110, 90, 110
};

const fx32 Wanted::bounceSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 Wanted::ownDirectionSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 Wanted::columnSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.875), FX32(0.875), FX32(0.875) };
const fx32 Wanted::rowSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.875), FX32(0.875), FX32(0.875) };
const fx32 Wanted::anyDirectionSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 Wanted::diagonalSpeeds[KIND_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };

// One of the others is right above the wanted face and hides a part of it.
static inline bool hidesWanted(s32 pattern)
{
    return pattern == 14 || pattern == 16 || pattern == 17 || pattern == 19;
}

void Wanted::updatePlaced(s32 face)
{
    faceVisible[face] = true;
    faceStarted[face] = false;
    faceMotions[face] = patternMotions[pattern] + 1;
}

// ---------------------------------------------------------------- the player's touch

void Wanted::end(s32 found)
{
    foundX = faceX[wantedNumber - 1] >> 12;
    foundY = faceY[wantedNumber - 1] >> 12;
    foundVisible = 96;
    state = END;
    endTimer = 200;
    if (getRound() != 4)
        endTimer += 8;
    if (!found)
        endTimer = 128;
    this->found = found;
    startWindow();
}

inline bool Wanted::touch(s32 face)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    s32 x = touch.x - (faceX[face] >> 12);
    s32 y = touch.y - (faceY[face] >> 12);
    return x <= TOUCH_SIZE && x >= -TOUCH_SIZE && y <= TOUCH_SIZE && y >= -TOUCH_SIZE;
}

void Wanted::touchFaces()
{
    static const u16 foundVoices[3] = {
        Sound::SFX_MGT_LUIGI_RIGHT_M0, Sound::SFX_MGT_LUIGI_RIGHT_M1, Sound::SFX_MGT_LUIGI_RIGHT_M2
    };

    if (!Touch::isPressed(Touch::consoles[Touch::localConsoleID]))
        return;
    if (touch(wantedNumber - 1)) {
        end(true);
        startBonus(wantedNumber - 1);
        s32 voice = 0;
        if ((s32)score >= 10)
            voice = 2;
        else if ((s32)score >= 5)
            voice = 1;
        Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
        Sound::playSFX(foundVoices[voice] + wantedKind * VOICES_PER_KIND);
        return;
    }
    for (s32 i = 0; i < MAX_FACES; i++) {
        if (faceActive[i] != true || faceMotions[i] == BLINK || !touch(i))
            continue;
        addPenalty(i);
        found = false;
        faceMotions[i] = BLINK;
        faceTimers[i] = BLINK_FRAMES;
        if (time == 0)
            return;

        // From where the right one is: that helps a little.
        s32 pan = ((faceX[wantedNumber - 1] >> 12) - 128) * 48 >> 7;
        if (pan >= 48)
            pan = 48;
        if (pan <= -48)
            pan = -48;
        s32 voiceID = Sound::SFX_MGT_LUIGI_WRONG_M + wantedKind * VOICES_PER_KIND;
        Sound::playSound(Sound::SFX_ARCHIVE, voiceID, ALL_TRACKS, pan);
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        return;
    }
}

// ---------------------------------------------------------------- where they are

// One of the others, or the wanted one if it is its turn.
inline void Wanted::placeInRow(s32 face, s32 x, s32 y)
{
    faceX[face] = x << 12;
    faceY[face] = y << 12;
    faceActive[face] = true;
    faceMotions[face] = PLACED;
    faceKinds[face] = getRandomBelow(KIND_COUNT);
    if (faceKinds[face] == wantedKind) {
        faceKinds[face] += getRandomBelow(KIND_COUNT - 1) + 1;
        faceKinds[face] &= KIND_COUNT - 1;
    }
    if (face == wantedNumber - 1)
        faceKinds[face] = wantedKind;
}

void Wanted::placeRows()
{
    s32 face = 0;
    switch (layouts[pattern]) {
    case SQUARE: {                              // one of each kind
        u32 firstKind = getRandomBelow(KIND_COUNT);
        wantedNumber = getRandomBelow(KIND_COUNT);
        for (s32 row = 0; row < 2; row++) {
            for (s32 column = 0; column < 2; column++) {
                faceX[face] = (112 + column * ROW_DISTANCE) << 12;
                faceY[face] = (80 + row * ROW_DISTANCE) << 12;
                faceActive[face] = true;
                faceMotions[face] = PLACED;
                faceKinds[face] = (firstKind + face) & (KIND_COUNT - 1);
                if (faceKinds[face] == wantedKind)
                    wantedNumber = face + 1;
                face++;
            }
        }
        break;
    }
    case LARGE_SQUARE:
        wantedNumber = getRandomBelow(4 * 4) + 1;
        for (s32 row = 0; row < 4; row++) {
            for (s32 column = 0; column < 4; column++) {
                placeInRow(face, 80 + column * ROW_DISTANCE, 48 + row * ROW_DISTANCE);
                face++;
            }
        }
        break;
    case WHOLE_SCREEN:
        wantedNumber = getRandomBelow(FACE_COLUMNS * FACE_ROWS) + 1;
        for (s32 row = 0; row < FACE_ROWS; row++) {
            for (s32 column = 0; column < FACE_COLUMNS; column++) {
                placeInRow(face, 16 + column * ROW_DISTANCE, 16 + row * ROW_DISTANCE);
                face++;
            }
        }
        break;
    default:                                    // TOP_ROW: they look in from above, only the lower part shows. No Yoshi
        wantedNumber = getRandomBelow(FACE_COLUMNS) + 1;
        for (s32 column = 0; column < FACE_COLUMNS; column++) {
            faceX[face] = (16 + column * ROW_DISTANCE) << 12;
            faceY[face] = -FX32(5);
            faceActive[face] = true;
            faceMotions[face] = PLACED;
            faceKinds[face] = getRandomBelow(YOSHI);
            if (faceKinds[face] == wantedKind) {
                faceKinds[face] += getRandomBelow(YOSHI - 1) + 1;
                if (faceKinds[face] >= YOSHI)
                    faceKinds[face] = MARIO;
            }
            if (face == wantedNumber - 1)
                faceKinds[face] = wantedKind;
            face++;
        }
        break;
    }
    for (s32 i = 0; i < FACE_COLUMNS; i++)
        columnDirections[i] = getRandomBelow(2);
    for (s32 i = 0; i < FACE_ROWS; i++)
        rowDirections[i] = getRandomBelow(2);
    placed++;
}

void Wanted::placeFace()
{
    if (placed)
        return;
    s32 pattern = this->pattern;
    if (layouts[pattern] != IN_GRID) {
        placeRows();
        return;
    }
    s32 count = faceCounts[pattern];
    s32 face = wantedNumber;
    faceKinds[face] = getRandomBelow(KIND_COUNT);
    if (faceKinds[face] == wantedKind) {
        faceKinds[face] += getRandomBelow(KIND_COUNT - 1) + 1;
        faceKinds[face] &= KIND_COUNT - 1;
    }

    s32 column;
    s32 row;
    if (face == 0) {
        // The wanted one comes first, but not into the middle.
        do {
            column = getRandomBelow(GRID_WIDTH);
            row = getRandomBelow(GRID_HEIGHT);
        } while (column >= 6 && column <= 10 && row >= 4 && row <= 8);
        s32 offsetX = getRandomBelow(5) - 2;
        s32 offsetY = getRandomBelow(5) - 2;
        if (wantedInFront[pattern]) {
            faceX[0] = (column * CELL_SIZE + (offsetX + GRID_X)) << 12;
            faceY[0] = (row * CELL_SIZE + (offsetY + GRID_Y)) << 12;
            faceActive[0] = true;
            faceMotions[0] = PLACED;
            faceKinds[0] = wantedKind;
            grid[column][row] = true;
            wantedNumber++;
            return;
        }
        s32 last = count - 1;
        faceX[last] = (column * CELL_SIZE + GRID_X) << 12;
        faceY[last] = (row * CELL_SIZE + GRID_Y) << 12;
        faceActive[last] = true;
        faceMotions[last] = PLACED;
        faceKinds[last] = wantedKind;
        grid[column][row] = true;
    }

    // Up to 100 tries, then the next free place. Rows 9 and 10 don't exist: they are the first two of the next column.
    for (s32 tries = 0;; tries++) {
        if (tries >= 100) {
            column++;
            if (column >= GRID_WIDTH - 1) {
                row++;
                column = 0;
                if (row >= GRID_HEIGHT + 2)
                    row = 0;
            }
        } else {
            column = getRandomBelow(GRID_WIDTH);
            row = getRandomBelow(GRID_HEIGHT);
        }
        if (!grid[column][row]) {
            s32 offsetX = getRandomBelow(5) - 2;
            s32 offsetY = getRandomBelow(5) - 2;
            faceX[face] = (column * CELL_SIZE + (offsetX + GRID_X)) << 12;
            faceY[face] = (row * CELL_SIZE + (offsetY + GRID_Y)) << 12;
            grid[column][row] = true;
            break;
        }
    }
    faceActive[face] = true;
    faceMotions[face] = PLACED;
    wantedNumber++;
    if (wantedNumber >= (wantedInFront[pattern] ? count : count - 1)) {
        if (hidesWanted(pattern)) {
            faceX[face] = faceX[count - 1];
            faceY[face] = faceY[count - 1] - FX32(20);
        }
        placed = true;
        wantedNumber = wantedInFront[pattern] ? 1 : count;
    }
    if (placed) {
        kindDirections[MARIO] = getRandomAngle();
        kindDirections[LUIGI] = getRandomAngle();
        kindDirections[WARIO] = getRandomAngle();
        kindDirections[YOSHI] = getRandomAngle();
    }
}

// ---------------------------------------------------------------- the level

#define POSTER_SIZE 8                           // tiles
#define MAP_WIDTH 32
#define POSTER_PLACE (7 * MAP_WIDTH + 12)

void Wanted::chooseWanted()
{
    // Ten for less than 10 seconds left, for less than 20 and for more.
    static const u8 wantedKinds[3 * 10] = {
        MARIO, YOSHI, LUIGI, WARIO, MARIO, YOSHI, LUIGI, WARIO, YOSHI, MARIO,
        WARIO, MARIO, YOSHI, LUIGI, WARIO, MARIO, LUIGI, YOSHI, WARIO, LUIGI,
        YOSHI, LUIGI, WARIO, LUIGI, MARIO, LUIGI, WARIO, LUIGI, LUIGI, MARIO
    };
    static const u16 posters[KIND_COUNT] = {    // places in the map, below what the screen shows
        24 * MAP_WIDTH + 8, 24 * MAP_WIDTH, 24 * MAP_WIDTH + 24, 24 * MAP_WIDTH + 16
    };

    s32 first = 0;
    if (time >= 20)
        first = 20;
    else if (time >= 10)
        first = 10;
    wantedKind = wantedKinds[first + getRandomBelow(10)];
    if (pattern == 9)
        wantedKind = LUIGI;
    if (hidesWanted(pattern) && wantedKind == YOSHI)
        wantedKind = getRandomBelow(YOSHI);

    for (s32 row = 0; row < POSTER_SIZE; row++) {
        u16* to = (u16*)G2_GetBG3ScrPtr() + POSTER_PLACE + row * MAP_WIDTH;
        u16 from = posters[wantedKind] + row * MAP_WIDTH;
        for (s32 column = 0; column < POSTER_SIZE; column++) {
            MIi_CpuClear16(((u16*)G2_GetBG3ScrPtr())[from], to, sizeof(u16));
            from++;
            to++;
        }
    }
}

void Wanted::choosePattern()
{
    lastPattern = pattern;
    s32 next = score;
    if (next >= PATTERN_COUNT) {
        s32 choice = getRandomBelow(10);
        if (choice + FIRST_HARD_PATTERN == lastPattern) {
            choice += getRandomBelow(9) + 1;
            if (choice >= 10)
                choice -= 10;
        }
        next = choice + FIRST_HARD_PATTERN;
    }
    pattern = next;
}

}
