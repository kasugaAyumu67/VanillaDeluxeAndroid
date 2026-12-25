// ov129
#include "Minigame/Games/VersusWanted.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Wifi.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The files of vs_wanted.
#define FILE_WALL_TILES 0xD700          // with the four posters
#define FILE_WALL_PALETTE 0xD701
#define FILE_WALL_MAP 0xD702
#define FILE_LOWER_BACK_MAP 0xD703      // loaded, but BG3 is black instead
#define FILE_LOWER_TILES 0xD704         // also the black tile for the dark on the upper screen
#define FILE_LOWER_PALETTE 0xD705
#define FILE_LOWER_MAP 0xD706
#define FILE_SPRITE_TILES 0xD707
#define FILE_SPRITE_PALETTE 0xD708

#define SCREEN_DATA_SIZE 0x800
#define BLACK_TILE 0x3E1

#define START_TIME 30                   // seconds
#define TARGET_FRAMES 128               // how long the wanted one is shown at the end of a round
#define TOUCH_DISTANCE 16               // from the middle of a head
#define MAX_SOUND_PAN 48

#define LAYOUT_COUNT_0 7                // of level 0
#define LAYOUT_COUNT 10

// How far a head may move out of the screen before it comes in on the other side.
#define WRAP_BORDER 16

const fx32 VersusWanted::diagonalSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 VersusWanted::byFaceSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 VersusWanted::columnSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.875), FX32(0.875), FX32(0.875) };
const fx32 VersusWanted::rowSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.875), FX32(0.875), FX32(0.875) };
const fx32 VersusWanted::scatterSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };
const fx32 VersusWanted::swingSpeeds[FACE_COUNT] = { FX32(1), FX32(0.75), FX32(0.5), FX32(0.875) };
const fx32 VersusWanted::swingSpeedsY[FACE_COUNT] = { -FX32(0.875), FX32(0.625), FX32(0.5), FX32(0.75) };
const fx32 VersusWanted::swingAccelerations[FACE_COUNT] = {
    FX32(0.046875), FX32(0.03125), FX32(0.015625), FX32(0.0390625)
};
const fx32 VersusWanted::bounceSpeeds[FACE_COUNT] = { FX32(0.875), FX32(0.625), FX32(0.375), FX32(0.75) };

const u8 VersusWanted::targetInFront0[LAYOUT_COUNT_0] = { false, false, false, false, false, true, false };
const u8 VersusWanted::grids0[LAYOUT_COUNT_0] = { GRID_2X2, GRID_4X4, GRID_5X5, GRID_8X6, GRID_8X6, NO_GRID, GRID_8X6 };
const u8 VersusWanted::motions0[LAYOUT_COUNT_0] = { STILL, STILL, STILL, STILL, COLUMNS, STILL, ROWS };

const u32 VersusWanted::archives[] = { 0x17, 0x2F };

const u8 VersusWanted::targetInFront1[LAYOUT_COUNT] = {
    false, false, true, false, true, false, false, false, false, false
};
const u8 VersusWanted::targetInFront2[LAYOUT_COUNT] = {
    true, true, false, false, false, false, false, false, false, false
};
const u8 VersusWanted::grids1[LAYOUT_COUNT] = {
    GRID_5X5, GRID_8X6, NO_GRID, GRID_8X6, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID
};
const u8 VersusWanted::grids2[LAYOUT_COUNT] = {
    NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID, NO_GRID
};
const u8 VersusWanted::motions1[LAYOUT_COUNT] = {
    STILL, STILL, STILL, COLUMNS, STILL, BY_FACE, STILL, BY_FACE, STILL, STILL
};
const u8 VersusWanted::motions2[LAYOUT_COUNT] = {
    STILL, STILL, STILL, BY_FACE, STILL, SWINGING, STILL, BOUNCING, STILL, BOUNCING
};
const u16 VersusWanted::headCounts0[LAYOUT_COUNT_0] = { 4, 16, 25, 48, 48, 60, 48 };
const u16 VersusWanted::headCounts1[LAYOUT_COUNT] = { 25, 48, 80, 48, 100, 60, 80, 80, 100, 100 };
const u16 VersusWanted::headCounts2[LAYOUT_COUNT] = { 80, 100, 80, 80, 100, 80, 110, 80, 110, 90 };

const u8* const VersusWanted::gridTables[LEVEL_COUNT] = { grids0, grids1, grids2 };
const u8* const VersusWanted::motionTables[LEVEL_COUNT] = { motions0, motions1, motions2 };
const u16* const VersusWanted::headCountTables[LEVEL_COUNT] = { headCounts0, headCounts1, headCounts2 };
const u8* const VersusWanted::targetInFrontTables[LEVEL_COUNT] = { targetInFront0, targetInFront1, targetInFront2 };

GameProfile versusWantedProfile = {
    VersusWanted::create, SCENE_VS_WANTED, SCENE_VS_WANTED, GameScene::MUSIC_STARTS_OVER, Sound::BGM_CASINOM3,
    VersusWanted::archives
};

const VersusWanted::StateFunction VersusWanted::stateFunctions[] = {
    &VersusWanted::updateWaiting, &VersusWanted::updateSearchlights, &VersusWanted::updatePlaying,
    &VersusWanted::updateRoundEnd
};
const VersusWanted::IndexFunction VersusWanted::motionFunctions[HEAD_MOTION_COUNT] = {
    &VersusWanted::updateStarting, &VersusWanted::updateStill, &VersusWanted::updateDiagonal, &VersusWanted::updateByFace,
    &VersusWanted::updateColumns, &VersusWanted::updateRows, &VersusWanted::updateScattered, &VersusWanted::updateSwinging,
    &VersusWanted::updateBouncing, &VersusWanted::updateBlinking
};

// One of sixteen.
static inline u16 getRandomDirection()
{
    return getSharedRandomBelow(16) << 12;
}

// ---------------------------------------------------------------- the heads' motions

void VersusWanted::updateBlinking(s32 head)
{
    headTimers[head]--;
    if ((s16)headTimers[head] < 0)
        headTimers[head] = 0;
    headVisible[head] = (headTimers[head] >> 2 & 1) == 0;
    if (headTimers[head] == 0) {
        headMotions[head] = STARTING;
        headVisible[head] = true;
    }
}

void VersusWanted::updateBouncing(s32 head)
{
    if (headSteps[head] == 0) {
        angles[head] = getRandomDirection();
        headSteps[head]++;
        return;
    }
    moveHead(head, bounceSpeeds);

    s32 x = headX[head] >> 12;
    s32 y = headY[head] >> 12;
    if (x > 248) {
        angles[head] = 0x8000 - angles[head];
        headX[head] = FX32(248);
    } else if (x < 8) {
        angles[head] = 0x8000 - angles[head];
        headX[head] = FX32(8);
    }
    if (y > 184) {
        angles[head] = -angles[head];
        headY[head] = FX32(184);
    } else if (y < 8) {
        angles[head] = -angles[head];
        headY[head] = FX32(8);
    }
}

void VersusWanted::updateSwinging(s32 head)
{
    enum SwingPhase { SLOWING_DOWN, TO_THE_RIGHT, TO_THE_LEFT };        // angles[]

    if (headSteps[head] == 0) {
        angles[head] = SLOWING_DOWN;
        headSteps[head]++;
        if (faces[head] == MARIO)
            speedX[head] = swingSpeeds[faces[head]];
        else
            speedX[head] = -swingSpeeds[faces[head]];
        speedY[head] = swingSpeedsY[faces[head]];
        return;
    }

    headX[head] += speedX[head];
    headY[head] += speedY[head];
    if (angles[head] == SLOWING_DOWN) {
        if (speedX[head] > 0) {
            speedX[head] -= swingAccelerations[faces[head]];
            if (speedX[head] <= 0) {
                speedX[head] = 0;
                angles[head] = TO_THE_LEFT;
            }
        } else if (speedX[head] < 0) {
            speedX[head] += swingAccelerations[faces[head]];
            if (speedX[head] >= 0) {
                speedX[head] = 0;
                angles[head] = TO_THE_RIGHT;
            }
        }
    } else if (angles[head] == TO_THE_RIGHT) {
        speedX[head] += swingAccelerations[faces[head]];
        if (speedX[head] >= swingSpeeds[faces[head]])
            angles[head] = SLOWING_DOWN;
    } else {
        speedX[head] -= swingAccelerations[faces[head]];
        if (speedX[head] <= -swingSpeeds[faces[head]])
            angles[head] = SLOWING_DOWN;
    }
    wrapAround(head);
}

void VersusWanted::updateScattered(s32 head)
{
    if (headSteps[head] == 0) {
        angles[head] = getRandomDirection();
        headSteps[head]++;
        return;
    }
    moveHead(head, scatterSpeeds);
    wrapAround(head);
}

void VersusWanted::updateRows(s32 head)
{
    if (headSteps[head] == 0) {
        headSteps[head]++;
        angles[head] = rowsLeft[head / 8] ? 0x8000 : 0;
        return;
    }
    moveHead(head, rowSpeeds);
    wrapAround(head);
}

void VersusWanted::updateColumns(s32 head)
{
    if (headSteps[head] == 0) {
        headSteps[head]++;
        angles[head] = columnsDown[head & 7] ? 0x4000 : 0xC000;
        return;
    }
    moveHead(head, columnSpeeds);
    wrapAround(head);
}

void VersusWanted::updateByFace(s32 head)
{
    if (headSteps[head] == 0) {
        angles[head] = faceAngles[faces[head]];
        headSteps[head]++;
        return;
    }
    moveHead(head, byFaceSpeeds);
    wrapAround(head);
}

void VersusWanted::updateDiagonal(s32 head)
{
    if (headSteps[head] == 0) {
        angles[head] = 0x6000;
        headSteps[head]++;
        return;
    }
    moveHead(head, diagonalSpeeds);
    wrapAround(head);
}

void VersusWanted::wrapAround(s32 head)
{
    s32 x = headX[head] >> 12;
    s32 y = headY[head] >> 12;
    if (x > GX_LCD_WIDTH + WRAP_BORDER)
        headX[head] = FX32(-WRAP_BORDER);
    if (x < -WRAP_BORDER)
        headX[head] = FX32(GX_LCD_WIDTH + WRAP_BORDER);
    if (y > GX_LCD_HEIGHT + WRAP_BORDER)
        headY[head] = FX32(-WRAP_BORDER);
    if (y < -WRAP_BORDER)
        headY[head] = FX32(GX_LCD_HEIGHT + WRAP_BORDER);
}

void VersusWanted::updateStill(s32 head)
{
    speedX[head] = 0;
    speedY[head] = 0;
}

void VersusWanted::updateStarting(s32 head)
{
    headVisible[head] = true;
    headSteps[head] = 0;
    headMotions[head] = FIRST_MOTION + motionTables[gameLevel][layout];
}

void VersusWanted::updateHeads()
{
    for (s32 i = 0; i < MAX_HEADS; i++) {
        if (headActive[i])
            (this->*motionFunctions[headMotions[i]])(i);
    }
}

// ---------------------------------------------------------------- the search

bool VersusWanted::endRound(bool found_)
{
    targetX = headX[target - 1] >> 12;
    targetY = headY[target - 1] >> 12;
    targetShown = true;
    state = ROUND_END;
    endTimer = TARGET_FRAMES;
    if (getRoundInGroup() != ROUNDS_PER_GROUP - 1)
        endTimer += 8;
    if (!found_)
        endTimer = TARGET_FRAMES;
    found = found_;
    startCircle();
    circles[0].step = Circle::GROWING;
    return true;
}

inline bool VersusWanted::isTouched(s32 head, s32 player) const
{
    s32 x = Touch::consoles[player].x - (headX[head] >> 12);
    s32 y = Touch::consoles[player].y - (headY[head] >> 12);
    return x <= TOUCH_DISTANCE && x >= -TOUCH_DISTANCE && y <= TOUCH_DISTANCE && y >= -TOUCH_DISTANCE;
}

void VersusWanted::updateTouches()
{
    // Of the wanted one: it is happier in the later rounds.
    static const u16 foundSounds[] = {
        Sound::SFX_MGT_LUIGI_RIGHT_M0, Sound::SFX_MGT_LUIGI_RIGHT_M1, Sound::SFX_MGT_LUIGI_RIGHT_M2
    };

    for (s32 i = 0; i < 4; i++) {
        s32 player = getPlayerInOrder(i);
        if (penalties[player].timer != 0)
            continue;
        if (!Touch::isPressed(Touch::consoles[player]) || !(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
            continue;

        if (isTouched(target - 1, player)) {
            endRound(true);
            s32 joy = 0;
            if ((s32)score >= 10)
                joy = 2;
            else if ((s32)score >= 5)
                joy = 1;
            if (player == Net::localAid)
                Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
            else
                Sound::playSFX(Sound::SFX_VS_RIVAL_POINT);
            Sound::playSFX(foundSounds[joy] + wantedFace * 8);
            plusPool.spawn(Vec2(headX[target - 1], headY[target - 1]), player);
            return;
        }

        for (s32 head = 0; head < MAX_HEADS; head++) {
            if (headActive[head] != true || headMotions[head] == BLINKING || !isTouched(head, player))
                continue;
            found = false;
            headMotions[head] = BLINKING;
            headTimers[head] = 64;
            if (timeLeft == 0)
                break;

            // The wanted one complains, and gives a hint: the sound comes from where it is.
            s32 pan = ((headX[target - 1] >> 12) - 128) * MAX_SOUND_PAN >> 7;
            if (pan >= MAX_SOUND_PAN)
                pan = MAX_SOUND_PAN;
            if (pan <= -MAX_SOUND_PAN)
                pan = -MAX_SOUND_PAN;
            Sound::playSound(Sound::SFX_ARCHIVE, Sound::SFX_MGT_LUIGI_WRONG_M + wantedFace * 8, ALL_TRACKS, pan);
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
            startPenalty(Touch::consoles[player].x, Touch::consoles[player].y, player);
            minusPool.spawn(Vec2(headX[head], headY[head]), player);
            break;
        }
    }
}

// ---------------------------------------------------------------- a new round

// Any but the wanted one.
inline void VersusWanted::giveOtherFace(s32 head)
{
    faces[head] = getSharedRandomBelow(FACE_COUNT);
    if (wantedFace == faces[head]) {
        faces[head] += getSharedRandomBelow(FACE_COUNT - 1) + 1;
        faces[head] &= FACE_COUNT - 1;
    }
}

// left and top: the middle of the first head.
inline void VersusWanted::placeGrid(s32 columns, s32 rows, s32 left, s32 top)
{
    target = getSharedRandomBelow(columns * rows) + 1;
    s32 head = 0;
    for (s32 row = 0; row < rows; row++) {
        for (s32 column = 0; column < columns; column++) {
            headX[head] = (left + column * 32) << 12;
            headY[head] = (top + row * 32) << 12;
            headActive[head] = true;
            headMotions[head] = STARTING;
            giveOtherFace(head);
            if (head == target - 1)
                faces[head] = wantedFace;
            head++;
        }
    }
}

void VersusWanted::placeInGrid()
{
    switch (gridTables[gameLevel][layout]) {
    case GRID_2X2: {
        s32 head = 0;
        s32 firstFace = getSharedRandomBelow(FACE_COUNT);
        target = getSharedRandomBelow(FACE_COUNT);              // for nothing
        for (s32 row = 0; row < 2; row++) {
            for (s32 column = 0; column < 2; column++) {
                headX[head] = (112 + column * 32) << 12;
                headY[head] = (80 + row * 32) << 12;
                headActive[head] = true;
                headMotions[head] = STARTING;
                faces[head] = (firstFace + head) & (FACE_COUNT - 1);
                if (wantedFace == faces[head])
                    target = head + 1;
                head++;
            }
        }
        break;
    }
    case GRID_4X4:
        placeGrid(4, 4, 80, 48);
        break;
    case GRID_8X6:
        placeGrid(8, 6, 16, 16);
        break;
    default:
        placeGrid(5, 5, 64, 32);
    }

    for (s32 i = 0; i < 8; i++)
        columnsDown[i] = getSharedRandomBelow(2);
    for (s32 i = 0; i < 6; i++)
        rowsLeft[i] = getSharedRandomBelow(2);
    ready++;
}

// Once in a frame until ready. Without a grid the first head gets its place in a frame of its own if it is the wanted one.
void VersusWanted::placeHeads()
{
    if (ready)
        return;
    if (gridTables[gameLevel][layout] != NO_GRID) {
        placeInGrid();
        return;
    }

    bool inFront = targetInFrontTables[gameLevel][layout];
    s32 count = headCountTables[gameLevel][layout];
    s32 head;
    do {
        s32 column;
        s32 row;
        head = target;
        giveOtherFace(head);
        if (head == 0) {
            // The wanted one, but not in the middle on the right.
            do {
                column = getSharedRandomBelow(13);
                row = getSharedRandomBelow(9);
            } while (column >= 6 && column <= 10 && row >= 4 && row <= 8);

            s32 offsetX = getSharedRandomBelow(5) - 2;
            s32 offsetY = getSharedRandomBelow(5) - 2;
            if (inFront) {
                headX[0] = (column * 20 + offsetX + 8) << 12;
                headY[0] = (row * 20 + offsetY + 16) << 12;
                headActive[0] = true;
                headMotions[0] = STARTING;
                faces[0] = wantedFace;
                cells[column][row] = true;
                target++;
                return;
            }

            // Behind all others. It gets another place right below, and this one stays empty; so does head 0.
            head = count - 1;
            headX[head] = (column * 20 + 8) << 12;
            headY[head] = (row * 20 + 16) << 12;
            headActive[head] = true;
            headMotions[head] = STARTING;
            faces[head] = wantedFace;
            cells[column][row] = true;
        }

        for (s32 tries = 0;; tries++) {
            if (tries >= 100) {
                column++;
                if (column >= 12) {
                    row++;
                    column = 0;
                    if (row >= 11)
                        row = 0;
                }
            } else {
                column = getSharedRandomBelow(13);
                row = getSharedRandomBelow(9);
            }
            if (!cells[column][row]) {
                s32 offsetX = getSharedRandomBelow(5) - 2;
                s32 offsetY = getSharedRandomBelow(5) - 2;
                headX[head] = (column * 20 + offsetX + 8) << 12;
                headY[head] = (row * 20 + offsetY + 16) << 12;
                cells[column][row] = true;
                break;
            }
        }
        headActive[head] = true;
        headMotions[head] = STARTING;
        target++;
    } while (target < (inFront ? count : count - 1));

    // The last one covers the wanted one's cap.
    if ((gameLevel == 1 && layout == 9) || (gameLevel == 2 && (layout == 4 || layout == 6 || layout == 9))) {
        headX[head] = headX[count - 1];
        headY[head] = headY[count - 1] - FX32(20);
    }

    ready = true;
    if (inFront)
        target = 1;
    else
        target = count;
    for (s32 i = 0; i < FACE_COUNT; i++)
        faceAngles[i] = getRandomDirection();
}

void VersusWanted::chooseWanted()
{
    // The more time is left, the more often it is Luigi.
    static const u8 wantedFaces[30] = {
        MARIO, YOSHI, LUIGI, WARIO, MARIO, YOSHI, LUIGI, WARIO, YOSHI, MARIO,                   // less than 10 seconds
        WARIO, MARIO, YOSHI, LUIGI, WARIO, MARIO, LUIGI, YOSHI, WARIO, LUIGI,
        YOSHI, LUIGI, WARIO, LUIGI, MARIO, LUIGI, WARIO, LUIGI, LUIGI, MARIO                    // 20 and more
    };
    static const u16 posters[FACE_COUNT] = { 0x308, 0x300, 0x318, 0x310 };      // 8 x 8 tiles in the map, below the screen

    s32 first = 0;
    if (timeLeft >= 20)
        first = 20;
    else if (timeLeft >= 10)
        first = 10;
    wantedFace = wantedFaces[first + getSharedRandomBelow(10)];

    // Yoshi has no cap to be covered. But in level 2 it is 9, not 8, where that happens.
    if ((gameLevel == 1 && layout == 9) || (gameLevel == 2 && (layout == 4 || layout == 6 || layout == 8))) {
        if (wantedFace == YOSHI)
            wantedFace = getSharedRandomBelow(FACE_COUNT - 1);
    }

    for (s32 row = 0; row < 8; row++) {
        u16* to = (u16*)G2_GetBG3ScrPtr() + 32 * (7 + row) + 12;
        u16 from = posters[wantedFace] + 32 * row;
        for (s32 column = 0; column < 8; column++) {
            MIi_CpuClear16(((u16*)G2_GetBG3ScrPtr())[from], to, sizeof(u16));
            from++;
            to++;
        }
    }
}

// Each of the level's in turn, and then random ones, but never the same again.
void VersusWanted::chooseLayout()
{
    lastLayout = layout;
    s32 count = gameLevel == 0 ? LAYOUT_COUNT_0 : LAYOUT_COUNT;
    s32 next = score;
    if (next >= count) {
        next = getSharedRandomBelow(count);
        if (next == lastLayout) {
            next += getSharedRandomBelow(count - 1) + 1;
            if (next >= count)
                next -= count;
        }
    }
    layout = next;
}

void VersusWanted::clear()
{
    for (s32 i = 0; i < MAX_HEADS; i++) {
        headX[i] = 0;
        headY[i] = 0;
        speedX[i] = 0;
        speedY[i] = 0;
        headMotions[i] = STARTING;
        headActive[i] = false;
        faces[i] = MARIO;
        headTimers[i] = 0;
        angles[i] = 0;
        headVisible[i] = false;
    }
    for (s32 i = 0; i < 16; i++) {
        fallingThings[i].unk0 = 0;
        fallingThings[i].y = 0;
        fallingThings[i].timer = 0;
        fallingThings[i].active = false;
        fallingThings[i].unk11 = 0;
    }
    for (s32 i = 0; i < SPOTLIGHT_COUNT; i++) {
        spotlights[i].active = false;
        spotlights[i].visible = false;
    }
    timeBonus.active = false;
    timeBonus.unk13 = 0;
    circles[0].active = false;
    circles[0].x = 0;
    circles[0].y = 0;
    circles[0].step = Circle::CLOSED;
    circles[0].radius = 0;
    for (s32 column = 0; column < 13; column++) {
        for (s32 row = 0; row < 9; row++)
            cells[column][row] = false;
    }
    clearPenalties();
    targetShown = false;
    targetX = 128;
    targetY = 96;
    endTimer = 0;
    target = 0;
    unk1387 = 1;
    found = false;
    ready = false;
    resultTimer = 0;
}

// ---------------------------------------------------------------- the states

void VersusWanted::updateRoundEnd()
{
    updatePenalties();
    updateCircle();
    updateFallingThings();
    updateTimeBonus();

    s32 blinkingCount = 0;
    for (s32 i = 0; i < MAX_HEADS; i++) {
        if (headActive[i] && headMotions[i] == BLINKING) {
            blinkingCount++;
            (this->*motionFunctions[headMotions[i]])(i);
        }
    }
    if (blinkingCount != 0)
        return;
    for (s32 i = 0; i < MAX_HEADS; i++) {
        if (headVisible[i] == true)
            headVisible[i] = false;
    }

    if (endTimer != 0) {
        targetShown = true;
        endTimer--;
        if ((s16)endTimer > 0)
            return;
        endTimer = 0;
        targetShown = false;
        clearPenalties();
        if (!found) {
            scoreboard.startFall(FX32(40));
            resultTimer = 0;
        }
        return;
    }

    if (found) {
        if (getRoundInGroup() != ROUNDS_PER_GROUP - 1) {
            restart(VersusEndSequence::NONE);
        } else if (resultTimer == 0) {
            startEndSequence(VersusEndSequence::NEXT_ROUND);
            resultTimer++;
        }
        return;
    }

    resultTimer++;
    if (resultTimer == 32) {
        VersusEndSequence::winnersX = 128;
        VersusEndSequence::winnersY = 160;
        s32 player = Net::localAid;
        if (scoreboard.isDraw())
            startEndSequence(VersusEndSequence::DRAW);
        else
            startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(player));
    }
    if (resultTimer >= 128)
        resultTimer = 128;
}

void VersusWanted::updatePlaying()
{
    updateTime();
    if (timeLeft == 0)
        return;
    updateHeads();
    updateTouches();
    updateFallingThings();
    updatePenalties();
}

void VersusWanted::updateSearchlights()
{
    placeHeads();
    if (updateSpotlights() && ready) {
        state = PLAYING;
        unk1387 = 0;
    }
}

void VersusWanted::updateWaiting()
{
    if (waitTimer != 0) {
        waitTimer--;
        return;
    }
    startSpotlights();
    state = SEARCHLIGHTS;
    chooseWanted();
}

// ---------------------------------------------------------------- the game

void VersusWanted::restart(s32 step)
{
    if (found)
        setScore(score + 1);
    removeBanners(Banner::ALL_KINDS);
    clear();
    chooseLayout();
    state = WAITING;
    waitTimer = 2;
    visiblePlanes |= GX_PLANE_BG2;
    visiblePlanesSub &= ~GX_PLANE_BG2;
}

s32 VersusWanted::onRender()
{
    drawPenalties();
    plusPool.draw();
    minusPool.draw();
    drawSpotlights();
    scoreboard.draw();
    drawTarget();
    drawTime();
    drawHeads();
    return 1;
}

s32 VersusWanted::onUpdate()
{
    (this->*stateFunctions[state])();
    scoreboard.update();
    plusPool.update();
    minusPool.update();
    return 1;
}

s32 VersusWanted::onCreate()
{
    void* tiles = FS::loadExtFile(FILE_WALL_TILES);
    if (tiles == NULL)
        return 0;

    // The upper screen: BG3 the wall with the poster, BG2 the dark in front of it.
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 6, 0));
    MI_UncompressLZ16(tiles, G2_GetBG3CharPtr());
    loadPalette(FILE_WALL_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    void* map = FS::loadExtFile(FILE_WALL_MAP);
    GX_LoadBG3Scr(map, 0, SCREEN_DATA_SIZE);
    FS::unloadFile(map);
    visiblePlanes |= GX_PLANE_BG2;
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Control(GX_BGCNT(0, 0, 0x14, 4, 0));
    loadGraphics(FILE_LOWER_TILES, G2_GetBG2CharPtr, 0x4000);
    loadPalette(FILE_LOWER_PALETTE, GX_LoadBGPltt, 0x40, 0x20);
    MIi_CpuClear16(2 << 12 | BLACK_TILE, G2_GetBG2ScrPtr(), SCREEN_DATA_SIZE);
    void* spriteTiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* spritePalette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);

    // The lower screen: black, and BG2 only shows after a round.
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_LOWER_TILES, G2S_GetBG2CharPtr, 0x4000);
    loadPalette(FILE_LOWER_PALETTE, GXS_LoadBGPltt, 0x1E0, 0x20);
    map = FS::loadExtFile(FILE_LOWER_MAP);
    GXS_LoadBG2Scr(map, 0, SCREEN_DATA_SIZE);
    FS::unloadFile(map);
    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(0);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x14, 4, 0));
    map = FS::loadExtFile(FILE_LOWER_BACK_MAP);
    MIi_CpuClear16(15 << 12 | BLACK_TILE, G2S_GetBG3ScrPtr(), SCREEN_DATA_SIZE);
    FS::unloadFile(map);
    MI_UncompressLZ16(spriteTiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);

    clear();
    scoreboard.setup();
    scoreboard.moveToBottom();
    scoreboard.negativeScores = true;
    layout = 0xFF;
    chooseLayout();
    state = WAITING;
    FS::unloadFile(tiles);
    setScreenGap(48);
    timeLeft = START_TIME;
    secondFrames = 0;
    plusPool.setup(plusMarks, sizeof(PlusMark), 4);
    minusPool.setup(minusMarks, sizeof(MinusMark), 4);
    bannerSpeed = 8;
    return 1;
}

Object* VersusWanted::create()
{
    return new VersusWanted;
}

VersusWanted::MinusMark::MinusMark()
{
}

VersusWanted::PlusMark::PlusMark()
{
}

}
