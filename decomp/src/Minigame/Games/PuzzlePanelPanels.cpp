// ov128
#include "Minigame/Games/PuzzlePanel.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define NO_PANEL 0xFF
#define NO_TOUCHES_LEFT 0xFF
#define PANEL_RADIUS 16
#define FULL_TURN_FRAMES 5
#define BLINK_FRAMES 64
#define SCREEN_BOTTOM 192

#define LEVEL_COUNT 30                      // after them random ones
#define GOAL_COUNT 17
#define FIRST_GOAL_5 4                      // the first with 5 x 5 panels
#define FIRST_GOAL_6 9

static u8 goal0[16] = {
    0, 0, 0, 0,
    0, 1, 1, 0,
    0, 1, 1, 0,
    0, 0, 0, 0
};

static u8 goal1[16] = {
    1, 0, 0, 1,
    1, 1, 0, 1,
    1, 0, 1, 1,
    1, 0, 0, 1
};

static u8 goal2[16] = {
    1, 0, 0, 1,
    0, 1, 1, 0,
    0, 1, 1, 0,
    1, 0, 0, 1
};

static u8 goal3[16];

static u8 goal4[25] = {
    0, 0, 0, 0, 0,
    0, 1, 1, 1, 0,
    0, 1, 1, 1, 0,
    0, 1, 1, 1, 0,
    0, 0, 0, 0, 0
};

static u8 goal5[25] = {
    1, 0, 0, 0, 1,
    1, 1, 0, 0, 1,
    1, 0, 1, 0, 1,
    1, 0, 0, 1, 1,
    1, 0, 0, 0, 1
};

static u8 goal6[25] = {
    0, 1, 0, 1, 0,
    1, 0, 1, 0, 1,
    0, 1, 0, 1, 0,
    1, 0, 1, 0, 1,
    0, 1, 0, 1, 0
};

static u8 goal7[25];

static u8 goal8[25] = {
    1, 1, 1, 1, 1,
    1, 0, 0, 0, 1,
    1, 1, 1, 1, 1,
    1, 0, 0, 0, 1,
    1, 1, 1, 1, 1
};

static u8 goal9[36] = {
    0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 0,
    0, 0, 0, 0, 0, 0
};

static u8 goal10[36] = {
    1, 0, 0, 0, 0, 1,
    1, 1, 0, 0, 0, 1,
    1, 0, 1, 0, 0, 1,
    1, 0, 0, 1, 0, 1,
    1, 0, 0, 0, 1, 1,
    1, 0, 0, 0, 0, 1
};

static u8 goal11[36] = {
    0, 1, 0, 1, 0, 1,
    1, 0, 1, 0, 1, 0,
    0, 1, 0, 1, 0, 1,
    1, 0, 1, 0, 1, 0,
    0, 1, 0, 1, 0, 1,
    1, 0, 1, 0, 1, 0
};

static u8 goal12[36] = {
    0, 0, 0, 0, 0, 0,
    0, 0, 1, 1, 0, 0,
    0, 1, 1, 1, 1, 0,
    0, 1, 1, 1, 1, 0,
    0, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 0
};

static u8 goal13[36] = {
    0, 0, 0, 0, 0, 0,
    0, 0, 1, 1, 0, 0,
    0, 1, 0, 0, 1, 0,
    0, 1, 1, 1, 1, 0,
    0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 1, 0
};

static u8 goal14[36] = {
    1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 0, 1,
    1, 0, 1, 1, 0, 1,
    1, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 1, 1
};

static u8 goal15[36] = {
    0, 0, 0, 0, 0, 0,
    1, 1, 0, 0, 1, 1,
    1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1,
    0, 1, 1, 1, 1, 0,
    0, 0, 1, 1, 0, 0
};

static u8 goal16[36] = {
    0, 0, 1, 1, 0, 0,
    0, 1, 1, 1, 1, 0,
    1, 1, 1, 1, 1, 1,
    0, 0, 1, 1, 0, 0,
    0, 0, 1, 1, 0, 0,
    0, 0, 1, 1, 0, 0
};

static u8* goals[] = {
    goal0, goal1, goal2, goal3,
    goal4, goal5, goal6, goal7, goal8,
    goal9, goal10, goal11, goal12, goal13, goal14, goal15, goal16
};

static u16 panelsX4[16] = {
    80, 112, 144, 176,
    80, 112, 144, 176,
    80, 112, 144, 176,
    80, 112, 144, 176
};

static u16 panelsX5[25] = {
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192
};

static u16 panelsX6[36] = {
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208
};

static u16 panelsY4[16] = {
    48, 48, 48, 48,
    80, 80, 80, 80,
    112, 112, 112, 112,
    144, 144, 144, 144
};

static u16 panelsY5[25] = {
    32, 32, 32, 32, 32,
    64, 64, 64, 64, 64,
    96, 96, 96, 96, 96,
    128, 128, 128, 128, 128,
    160, 160, 160, 160, 160
};

static u16 panelsY6[36] = {
    16, 16, 16, 16, 16, 16,
    48, 48, 48, 48, 48, 48,
    80, 80, 80, 80, 80, 80,
    112, 112, 112, 112, 112, 112,
    144, 144, 144, 144, 144, 144,
    176, 176, 176, 176, 176, 176
};

// By size, from 4.
static u16* panelsX[] = { panelsX4, panelsX5, panelsX6 };
static u16* panelsY[] = { panelsY4, panelsY5, panelsY6 };

// The pictures of a panel that turns to the front and to the back.
static u8 turningPictures[2][FULL_TURN_FRAMES] = { { 3, 4, 5, 1, 0 }, { 0, 1, 2, 4, 3 } };

// Whether a level has a goal of its own, 0: that of the level before. 1 and 2 make no difference.
static u8 newGoals[LEVEL_COUNT] = {
    1, 0, 1, 0, 1, 2, 0, 2, 0, 2, 1, 0, 1, 0, 0, 2, 0, 0, 2, 0, 1, 0, 0, 2, 0, 2, 0, 0, 2, 0
};

static u8 levelTurns[LEVEL_COUNT] = {
    1, 1, 1, 2, 2, 1, 1, 1, 2, 2, 1, 1, 1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
};

static u8 levelSizes[LEVEL_COUNT] = {
    4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6
};

// Both sides, three pictures each: full, turned half, turned to the edge.
static const GXOamAttr* panelPictures[] = {
    panelFrontPictures[0], panelFrontPictures[1], panelFrontPictures[2],
    panelBackPictures[0], panelBackPictures[1], panelBackPictures[2]
};

// ---------------------------------------------------------------- the panels

inline PuzzlePanel::Area PuzzlePanel::getArea(s32 panel) const
{
    s32 column = panel % size;
    s32 row = panel / size;
    Area area;
    area.width = column == 0 || column == size - 1 ? 2 : 3;
    area.height = row == 0 || row == size - 1 ? 2 : 3;
    area.left = column - 1 < 0 ? 0 : column - 1;
    area.top = row - 1 < 0 ? 0 : row - 1;
    return area;
}

// The panel itself has to wait too until the caller changes turnDelays.
inline void PuzzlePanel::turnAround(s32 panel, bool fast)
{
    Area area = getArea(panel);
    for (s32 y = 0; y < area.height; y++) {
        for (s32 x = 0; x < area.width; x++) {
            s32 i = size * (area.top + y) + area.left + x;
            panelStates[i] = PANEL_TURN;
            panelSides[i] ^= 1;
            turnDelays[i] = 8;
            if (fast)
                panelsDone[i] = true;
        }
    }
}

inline bool PuzzlePanel::isTurning() const
{
    s32 count = 0;
    for (s32 i = 0; i < panelCount; i++) {
        if (panelStates[i] != PANEL_STILL) {
            count++;
            break;
        }
    }
    return count != 0;
}

inline bool PuzzlePanel::isGoalReached() const
{
    s32 count = 0;
    for (s32 i = 0; i < panelCount; i++) {
        if (panelSides[i] != goalSides[i]) {
            count++;
            break;
        }
    }
    return count == 0;
}

inline bool PuzzlePanel::isWaiting()
{
    if (waitTimer == 0)
        return false;
    waitTimer--;
    if (waitTimer < 0)
        waitTimer = 0;
    return true;
}

void PuzzlePanel::checkMistake()
{
    if (busy || phase == FINISH)
        return;
    if (usedTurns < solutionLength)
        return;
    Sound::playSFX(Sound::SFX_SYS_BUZZER);
    startSurprise();
    if (hearts > 1) {
        phase = SHOW_MISTAKES;
        blinkMistakes();
    } else {
        solved = false;
        blinkMistakes();
        phase = FINISH;
        finishTimer = 80;
    }
}

void PuzzlePanel::turnSolution()
{
    if (isWaiting())
        return;
    if (shownTurns >= solutionLength) {
        finishTimer = 80;
        phase = FINISH;
        solved = false;
        return;
    }
    s32 panel = solution[shownTurns];
    turnAround(panel, false);
    startPointer(panel);
    turnDelays[panel] = 0;
    waitTimer = 48;
    shownTurns++;
}

void PuzzlePanel::turnToStart()
{
    if (isWaiting() || isTurning())
        return;
    s32 sides[MAX_PANELS];
    for (s32 i = 0; i < MAX_PANELS; i++)
        sides[i] = 0;
    for (s32 i = 0; i < panelCount; i++)
        sides[i] = goals[goal][i];
    for (s32 i = 0; i < solutionLength; i++) {
        Area area = getArea(solution[i]);
        for (s32 y = 0; y < area.height; y++) {
            for (s32 x = 0; x < area.width; x++)
                sides[size * (area.top + y) + area.left + x] ^= 1;
        }
    }
    for (s32 i = 0; i < panelCount; i++) {
        if (panelSides[i] != sides[i]) {
            panelStates[i] = PANEL_TURN;
            panelSides[i] ^= 1;
            panelsDone[i] = true;
        }
    }
    waitTimer = 64;
    solutionStep = TURN_SOLUTION;
    shownTurns = 0;
}

void PuzzlePanel::turnAll()
{
    if (isWaiting())
        return;
    for (s32 i = 0; i < panelCount; i++) {
        panelStates[i] = PANEL_TURN;
        panelSides[i] ^= 1;
        panelsDone[i] = true;
    }
    solutionStep = TURN_TO_START;
    waitTimer = 32;
}

void PuzzlePanel::waitForTouch()
{
    if (busy)
        return;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch))
        return;
    s32 x = touch.x - 232;
    s32 y = touch.y - 16;
    if (x < -15 || x > 15 || y < -12 || y > 12)
        return;
    solutionStep = TURN_ALL;
    phase = SHOW_SOLUTION;
    waitTimer = 32;
}

void PuzzlePanel::updateSolution()
{
    (this->*solutionFunctions[solutionStep])();
    updatePointer();
}

void PuzzlePanel::takeBackTouch()
{
    if (isWaiting() || isTurning())
        return;
    if (touchCount == NO_TOUCHES_LEFT) {
        touchCount = 0;
        phase = PLAY;
        showSign();
        resetTurnsLeft();
        return;
    }
    touchCount--;
    if (touchCount == NO_TOUCHES_LEFT) {
        touchCount = 0;
        phase = PLAY;
        usedTurns = 0;
        showSign();
        resetTurnsLeft();
        return;
    }
    s32 panel = touches[touchCount];
    turnAround(panel, true);
    turnDelays[panel] = 0;
    Sound::playGameSFX(Sound::SFX_MGS_PNLBACK);
}

void PuzzlePanel::drawPanels()
{
    for (s32 i = 0; i < panelCount; i++) {
        if (!panelsVisible[i])
            continue;
        s32 priority = 0;
        if (phase == FINISH)
            priority = 1;
        s32 x = panelX[i] >> 12;
        s32 y = panelY[i] >> 12;
        s32 picture = panelSides[i] * 3;
        if (panelStates[i] == PANEL_TURN)
            picture = turningPictures[panelSides[i]][turnFrames[i]];
        drawSpriteOnLower(panelPictures[picture], x, y, OWN_PALETTE, priority, NULL);
        if (phase == SHOW_GOAL)
            drawSpriteOnUpper(panelPictures[goalSides[i] * 3 + goalFrame], x, y, NULL);
        else
            drawSpriteOnUpper(panelPictures[goalSides[i] * 3], x, y, NULL);
    }
}

void PuzzlePanel::blinkMistakes()
{
    for (s32 i = 0; i < panelCount; i++) {
        if (panelSides[i] != goalSides[i]) {
            panelStates[i] = PANEL_BLINK;
            panelTimers[i] = 0;
        }
    }
}

void PuzzlePanel::checkSolved()
{
    if (busy || !isGoalReached())
        return;
    phase = FINISH;
    solved = true;
    finishTimer = 64;
}

void PuzzlePanel::updateHitSound()
{
    if (!busy || hitTimer == 0)
        return;
    hitTimer--;
    if (hitTimer == 0 && isGoalReached())
        Sound::playGameSFX(Sound::SFX_MGS_SITAHIT);
}

void PuzzlePanel::checkTouch()
{
    if (busy)
        return;
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch))
        return;
    for (s32 i = 0; i < panelCount; i++) {
        s32 x = touch.x - (panelX[i] >> 12);
        s32 y = touch.y - (panelY[i] >> 12);
        if (x < -PANEL_RADIUS || x > PANEL_RADIUS || y < -PANEL_RADIUS || y > PANEL_RADIUS)
            continue;
        touches[touchCount] = i;
        touchCount++;
        turnAround(i, false);
        turnDelays[i] = 0;
        hitTimer = 40;
        usedTurns++;
        Sound::playGameSFX(Sound::SFX_MGS_PNLTURN);
        countTurn();
        return;
    }
}

void PuzzlePanel::showPanels()
{
    for (s32 i = 0; i < panelCount; i++)
        panelsVisible[i] = true;
}

void PuzzlePanel::flipAround(s32 panel)
{
    Area area = getArea(panel);
    for (s32 y = 0; y < area.height; y++) {
        for (s32 x = 0; x < area.width; x++)
            panelSides[size * (area.top + y) + area.left + x] ^= 1;
    }
}

// Turns random panels over, from the goal on. Again when one comes twice, when nothing has changed or it is a puzzle that
// the player had not long ago.
void PuzzlePanel::makePuzzle()
{
    bool usable;
    do {
        solutionLength = 0;
        for (s32 i = 0; i < panelCount; i++) {
            panelX[i] = FX32(panelsX[size - 4][i]);
            panelY[i] = FX32(panelsY[size - 4][i]);
            panelSides[i] = goals[goal][i];
            goalSides[i] = goals[goal][i];
        }
        for (s32 i = 0; i < turnCount; i++) {
            u32 panel = getRandomBelow(panelCount);
            flipAround(panel);
            solution[solutionLength] = panel;
            solutionLength++;
        }
        usable = !isGoalReached();
        s32 twice = 0;
        for (s32 i = 0; i < turnCount; i++) {
            for (s32 j = i + 1; j < turnCount; j++) {
                if (solution[i] == solution[j]) {
                    twice++;
                    break;
                }
            }
        }
        if (twice != 0)
            usable = false;
    } while (!rememberSolution() || !usable);
}

void PuzzlePanel::setupLevel()
{
    s32 number = score;
    while (number >= LEVEL_COUNT) {
        number = getRandomBelow(LEVEL_COUNT);
        if (number == level) {
            number += getRandomBelow(LEVEL_COUNT - 1) + 1;
            if (number >= LEVEL_COUNT)
                number -= LEVEL_COUNT;
        }
        hasGoal = false;
    }
    if (newGoals[number] != 0 || !hasGoal) {
        if (!hasGoal)
            hasGoal++;
        s32 newGoal = getRandomBelow(FIRST_GOAL_5);
        if (levelSizes[number] == 5)
            newGoal = getRandomBelow(FIRST_GOAL_6 - FIRST_GOAL_5) + FIRST_GOAL_5;
        if (levelSizes[number] == 6)
            newGoal = getRandomBelow(GOAL_COUNT - FIRST_GOAL_6) + FIRST_GOAL_6;
        if (newGoal == goal) {              // another one of the same size
            if (levelSizes[number] == 4) {
                newGoal = newGoal + getRandomBelow(3) + 1 & 3;
            } else if (levelSizes[number] == 6) {
                newGoal += getRandomBelow(7) + 1;
                if (newGoal >= GOAL_COUNT)
                    newGoal -= GOAL_COUNT - FIRST_GOAL_6;
            } else {
                newGoal += getRandomBelow(4) + 1;
                if (newGoal >= FIRST_GOAL_6)
                    newGoal -= FIRST_GOAL_6 - FIRST_GOAL_5;
            }
        }
        goal = newGoal;
    }
    size = levelSizes[number];
    panelCount = size * size;
    turnCount = levelTurns[number];
    level = number;
}

bool PuzzlePanel::rememberSolution()
{
    for (s32 i = 0; i < REMEMBERED_PUZZLES; i++) {
        bool different = false;
        for (s32 j = 0; j < REMEMBERED_TURNS; j++) {
            if (solution[j] != lastSolutions[i][j]) {
                different = true;
                break;
            }
        }
        if (!different)
            return false;
    }
    // Meant to move them down by one, but the first one gets copied to all the others.
    for (s32 i = 0; i < REMEMBERED_PUZZLES - 1; i++) {
        for (s32 j = 0; j < REMEMBERED_TURNS; j++)
            lastSolutions[i + 1][j] = lastSolutions[i][j];
    }
    for (s32 j = 0; j < REMEMBERED_TURNS; j++)
        lastSolutions[0][j] = solution[j];
    return true;
}

void PuzzlePanel::forgetSolutions()
{
    for (s32 i = 0; i < REMEMBERED_PUZZLES; i++) {
        for (s32 j = 0; j < REMEMBERED_TURNS; j++)
            lastSolutions[i][j] = NO_PANEL;
    }
}

void PuzzlePanel::clear()
{
    for (s32 i = 0; i < MAX_PANELS; i++) {
        panelX[i] = 0;
        panelY[i] = 0;
        turnFrames[i] = 0;
        panelTimers[i] = 0;
        turnDelays[i] = 0;
        panelSides[i] = 0;
        panelStates[i] = PANEL_STILL;
        goalSides[i] = 0;
        panelsVisible[i] = false;
        panelsDone[i] = false;
    }
    phase = START;
    busy = 0;
    finishTimer = 0;
    unk2D82 = 0;
    solutionLength = 0;
    usedTurns = 0;
    hearts = 0;
    for (s32 i = 0; i < 32; i++)
        solution[i] = NO_PANEL;
    for (s32 i = 0; i < 16; i++)
        touches[i] = 0;
    touchCount = 0;
    solutionStep = WAIT_FOR_TOUCH;
    signX = 0;
    signY = 0;
    signSpeed = 0;
    unk252C = 0;
    signTimer = 0;
    signState = SIGN_START;
    signVisible = false;
    signActive = false;
    pointerX = 0;
    pointerY = 0;
    pointerTimer = 0;
    pointerActive = false;
    pointerVisible = false;
    pointerState = 0;
    solved = false;
    unk2D86 = 0;
    hideSurprise();
    resetSphinxes();
    clearDust();
}

void PuzzlePanel::dropPanels()
{
    for (s32 i = 0; i < size; i++)
        panelStates[i] = PANEL_FALL;
}

// The first row falls onto the second one, which then falls too, and so on.
void PuzzlePanel::updatePanelFall(s32 panel)
{
    panelY[panel] += FX32(16);
    if ((panelY[panel] >> 12) >= SCREEN_BOTTOM + PANEL_RADIUS) {
        panelStates[panel] = PANEL_STILL;
        panelsVisible[panel] = false;
    }
    if (panelsDone[panel])
        return;
    s32 row = 0;
    s32 column = panel;
    while (column >= size) {
        column -= size;
        row++;
    }
    if (row == size - 1) {
        panelsDone[panel] = true;
        return;
    }
    s32 below = (row + 1) * size + column;
    if (((panelY[below] - panelY[panel]) >> 12) > 0)
        return;
    panelsDone[panel] = true;
    panelStates[below] = PANEL_FALL;
}

void PuzzlePanel::updatePanelBlink(s32 panel)
{
    panelTimers[panel]++;
    if ((panelTimers[panel] >> 3 & 1) == 0)
        panelsVisible[panel] = false;
    else
        panelsVisible[panel] = true;
    if (panelTimers[panel] < BLINK_FRAMES)
        return;
    panelTimers[panel] = 0;
    panelStates[panel] = PANEL_STILL;
    panelsVisible[panel] = true;
}

void PuzzlePanel::updatePanelTurn(s32 panel)
{
    busy++;
    if (turnDelays[panel] != 0) {
        turnDelays[panel]--;
        if (turnDelays[panel] < 0)
            turnDelays[panel] = 0;
        return;
    }
    panelTimers[panel]++;
    s32 duration = panelsDone[panel] ? 4 : 8;
    if (panelTimers[panel] < duration)
        return;
    panelTimers[panel] = 0;
    turnFrames[panel]++;
    if (turnFrames[panel] >= FULL_TURN_FRAMES) {
        turnFrames[panel] = 0;
        panelStates[panel] = PANEL_STILL;
    }
}

void PuzzlePanel::updatePanelStill(s32 panel)
{
    panelsDone[panel] = false;
}

}
