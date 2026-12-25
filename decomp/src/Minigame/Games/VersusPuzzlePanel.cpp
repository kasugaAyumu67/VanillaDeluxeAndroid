// ov129
#include "Minigame/Games/VersusPuzzlePanel.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_PANEL_LOWER_SCREEN 0xDE00
#define FILE_PANEL_BG_TILES 0xDE01
#define FILE_PANEL_BG_PALETTE 0xDE02
#define FILE_PANEL_UPPER_SCREEN 0xDE03
#define FILE_PANEL_SPRITE_PALETTE 0xDE04
#define FILE_SURPRISED_SPHINX_SCREEN 0xDE05
#define FILE_SPHINX_SCREEN 0xDE06
#define FILE_PANEL_SPRITE_TILES 0xDE07

#define PANEL_BG_TILES_OFFSET 0x4000
#define PANEL_BG_PALETTE_OFFSET 0x1A0
#define PANEL_BG_PALETTE_SIZE 0x60
#define SCREEN_SIZE 0x800
#define EMPTY_TILE 0xF361               // in the backgrounds with the sphinxes

#define NO_PANEL 0xFF
#define NO_TOUCHES_LEFT 0xFF
#define NO_GOAL 0xFF

#define PANEL_RADIUS 16
#define FULL_TURN_FRAMES 5
#define BLINK_FRAMES 64
#define SCREEN_BOTTOM 192
#define SCORE_FALL_Y 40                 // on the lower screen, at the end

#define MARKER_ROUND 0                  // all consoles have come so far

#define LEVEL_COUNT 25                  // but every round takes one of the
#define USED_LEVELS 4                   // first ones: one touch each,
#define FIRST_LEVEL_5 2                 // 4 x 4 panels or from this one on 5 x 5
#define GOALS_PER_SIZE 8

static const u32 versusPanelArchives[] = { FS::Archive::ARCHIVE_PAZZLE_PANEL, FS::Archive::ARCHIVE_END };
GameProfile versusPuzzlePanelProfile = {
    VersusPuzzlePanel::create, SCENE_VS_PUZZLE_PANEL, SCENE_VS_PUZZLE_PANEL, GameScene::MUSIC_GOES_ON,
    Sound::BGM_PANEL, versusPanelArchives
};

static u8 versusGoal0[16] = {
    0, 0, 0, 0,
    0, 1, 1, 0,
    0, 1, 1, 0,
    0, 0, 0, 0
};

static u8 versusGoal1[16];

static u8 versusGoal2[16] = {
    0, 0, 0, 1,
    0, 0, 1, 1,
    0, 1, 1, 1,
    1, 1, 1, 1
};

static u8 versusGoal3[16] = {
    0, 1, 1, 0,
    1, 0, 0, 1,
    1, 0, 0, 1,
    0, 1, 1, 0
};

static u8 versusGoal4[16] = {
    1, 0, 0, 1,
    1, 1, 0, 1,
    1, 0, 1, 1,
    1, 0, 0, 1
};

static u8 versusGoal5[16] = {
    1, 0, 0, 1,
    0, 1, 1, 0,
    0, 1, 1, 0,
    1, 0, 0, 1
};

static u8 versusGoal6[16] = {
    0, 1, 1, 0,
    1, 0, 0, 1,
    1, 1, 1, 1,
    1, 0, 0, 1
};

static u8 versusGoal7[16] = {
    1, 0, 1, 0,
    0, 1, 0, 1,
    1, 0, 1, 0,
    0, 1, 0, 1
};

static u8 versusGoal8[25] = {
    0, 0, 0, 0, 0,
    0, 1, 1, 1, 0,
    0, 1, 1, 1, 0,
    0, 1, 1, 1, 0,
    0, 0, 0, 0, 0
};

static u8 versusGoal9[25] = {
    1, 0, 0, 0, 1,
    1, 1, 0, 0, 1,
    1, 0, 1, 0, 1,
    1, 0, 0, 1, 1,
    1, 0, 0, 0, 1
};

static u8 versusGoal10[25];

static u8 versusGoal11[25] = {
    1, 1, 1, 1, 1,
    1, 0, 0, 0, 1,
    1, 0, 1, 0, 1,
    1, 0, 0, 0, 1,
    1, 1, 1, 1, 1
};

static u8 versusGoal12[25] = {
    0, 1, 0, 1, 0,
    1, 0, 1, 0, 1,
    0, 1, 0, 1, 0,
    1, 0, 1, 0, 1,
    0, 1, 0, 1, 0
};

static u8 versusGoal13[25] = {
    1, 1, 1, 1, 1,
    1, 0, 0, 0, 1,
    1, 1, 1, 1, 1,
    1, 0, 0, 0, 1,
    1, 1, 1, 1, 1
};

static u8 versusGoal14[25] = {
    0, 0, 1, 0, 0,
    0, 1, 1, 1, 0,
    1, 1, 1, 1, 1,
    0, 1, 1, 1, 0,
    0, 1, 1, 1, 0
};

static u8 versusGoal15[25] = {
    0, 0, 1, 0, 0,
    0, 1, 1, 1, 0,
    1, 1, 1, 1, 1,
    0, 1, 1, 1, 0,
    0, 0, 1, 0, 0
};

static u8* versusGoals[] = {
    versusGoal0, versusGoal1, versusGoal2, versusGoal3,
    versusGoal4, versusGoal5, versusGoal6, versusGoal7,
    versusGoal8, versusGoal9, versusGoal10, versusGoal11,
    versusGoal12, versusGoal13, versusGoal14, versusGoal15
};

static u16 versusPanelsX4[16] = {
    80, 112, 144, 176,
    80, 112, 144, 176,
    80, 112, 144, 176,
    80, 112, 144, 176
};

static u16 versusPanelsX5[25] = {
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192,
    64, 96, 128, 160, 192
};

static u16 versusPanelsX6[36] = {
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208,
    48, 80, 112, 144, 176, 208
};

static u16 versusPanelsY4[16] = {
    48, 48, 48, 48,
    80, 80, 80, 80,
    112, 112, 112, 112,
    144, 144, 144, 144
};

static u16 versusPanelsY5[25] = {
    32, 32, 32, 32, 32,
    64, 64, 64, 64, 64,
    96, 96, 96, 96, 96,
    128, 128, 128, 128, 128,
    160, 160, 160, 160, 160
};

static u16 versusPanelsY6[36] = {
    16, 16, 16, 16, 16, 16,
    48, 48, 48, 48, 48, 48,
    80, 80, 80, 80, 80, 80,
    112, 112, 112, 112, 112, 112,
    144, 144, 144, 144, 144, 144,
    176, 176, 176, 176, 176, 176
};

// By size, from 4.
static u16* versusPanelsX[] = { versusPanelsX4, versusPanelsX5, versusPanelsX6 };
static u16* versusPanelsY[] = { versusPanelsY4, versusPanelsY5, versusPanelsY6 };

// Whether a level has a goal of its own, 0: that of the level before. But keepsGoal is never set, so they all have.
static u8 versusNewGoals[LEVEL_COUNT] = {
    1, 1, 1, 1, 1, 2, 0, 2, 0, 2, 1, 0, 0, 1, 0, 2, 0, 0, 2, 0, 1, 0, 2, 0, 0
};

static u8 versusLevelTurns[LEVEL_COUNT] = {
    1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4
};

static u8 versusLevelSizes[LEVEL_COUNT] = {
    4, 4, 5, 5, 4, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 4, 4, 5, 5, 5
};

// The pictures of a panel that turns to the front and to the back.
static u8 versusTurningPictures[2][FULL_TURN_FRAMES] = { { 3, 4, 5, 1, 0 }, { 0, 1, 2, 4, 3 } };

// Both sides, three pictures each: full, turned half, turned to the edge.
static const GXOamAttr* versusPanelPictures[] = {
    panelFrontPictures[0], panelFrontPictures[1], panelFrontPictures[2],
    panelBackPictures[0], panelBackPictures[1], panelBackPictures[2]
};

const VersusPuzzlePanel::PanelFunction VersusPuzzlePanel::panelFunctions[] = {
    &VersusPuzzlePanel::updatePanelStill, &VersusPuzzlePanel::updatePanelTurn, &VersusPuzzlePanel::updatePanelBlink,
    &VersusPuzzlePanel::updatePanelFall
};

const VersusPuzzlePanel::StateFunction VersusPuzzlePanel::stateFunctions[] = {
    &VersusPuzzlePanel::updateStart, &VersusPuzzlePanel::updateShowGoal, &VersusPuzzlePanel::updatePlay,
    &VersusPuzzlePanel::updateShowMistakes, &VersusPuzzlePanel::updateTakeBack, &VersusPuzzlePanel::updateRoundOver,
    &VersusPuzzlePanel::updateShowSolution, &VersusPuzzlePanel::updateSolved,
    &VersusPuzzlePanel::updateWaitForOthers, &VersusPuzzlePanel::updateGameOver
};

VersusPuzzlePanel::~VersusPuzzlePanel()
{
}

// ---------------------------------------------------------------- the panels

inline VersusPuzzlePanel::Area VersusPuzzlePanel::getArea(s32 panel) const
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
inline void VersusPuzzlePanel::turnAround(s32 panel, bool fast)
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

inline void VersusPuzzlePanel::updatePanels()
{
    for (s32 i = 0; i < panelCount; i++)
        (this->*panelFunctions[panelStates[i]])(i);
}

inline bool VersusPuzzlePanel::isTurning() const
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

inline bool VersusPuzzlePanel::isGoalReached() const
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

void VersusPuzzlePanel::checkMistake()
{
    if (busy || solved || state == ROUND_OVER || usedTurns < solutionLength)
        return;
    Sound::playSFX(Sound::SFX_SYS_BUZZER);
    startSurprise();
    state = SHOW_MISTAKES;
    blinkMistakes();
}

void VersusPuzzlePanel::takeBackTouch()
{
    if (waitTimer != 0) {
        waitTimer--;
        if (waitTimer < 0)
            waitTimer = 0;
        return;
    }
    if (isTurning())
        return;
    if (touchCount == NO_TOUCHES_LEFT) {
        touchCount = 0;
        state = PLAY;
        showSign();
        resetTurnsLeft();
        return;
    }
    touchCount--;
    if (touchCount == NO_TOUCHES_LEFT) {
        touchCount = 0;
        state = PLAY;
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

void VersusPuzzlePanel::drawPanels()
{
    bool visible = true;
    if (state == SOLVED && (blinkTimer >> 3 & 1) != 0)
        visible = false;
    if (!visible)
        return;
    for (s32 i = 0; i < panelCount; i++) {
        if (!panelsVisible[i])
            continue;
        s32 priority = 0;
        if (state == ROUND_OVER)
            priority = 1;
        s32 x = panelX[i] >> 12;
        s32 y = panelY[i] >> 12;
        s32 picture = panelSides[i] * 3;
        if (panelStates[i] == PANEL_TURN)
            picture = versusTurningPictures[panelSides[i]][turnFrames[i]];
        drawSpriteOnLower(versusPanelPictures[picture], x, y, OWN_PALETTE, priority, NULL);
        if (state == SHOW_GOAL)
            drawSpriteOnUpper(versusPanelPictures[goalSides[i] * 3 + goalFrame], x, y, NULL);
        else
            drawSpriteOnUpper(versusPanelPictures[goalSides[i] * 3], x, y, NULL);
    }
}

void VersusPuzzlePanel::blinkMistakes()
{
    for (s32 i = 0; i < panelCount; i++) {
        if (panelSides[i] != goalSides[i]) {
            panelStates[i] = PANEL_BLINK;
            panelTimers[i] = 0;
        }
    }
}

void VersusPuzzlePanel::checkSolved()
{
    if (busy || !isGoalReached())
        return;
    solvedPacket.write(1);
    solved = true;
}

void VersusPuzzlePanel::updateHitSound()
{
    if (!busy || hitTimer == 0)
        return;
    hitTimer--;
    if (hitTimer == 0 && isGoalReached())
        Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
}

// A panel belongs to the first one who touches it, and everybody has only one until a mistake is undone. Only the own touch
// turns the panels.
void VersusPuzzlePanel::checkTouches()
{
    if (state < PLAY || state >= ROUND_OVER || seconds == 0)
        return;
    for (s32 player = 0; player < NET_CONSOLE_COUNT; player++) {
        const Touch::State& touch = Touch::consoles[player];
        if (!Touch::isPressed(touch))
            continue;
        for (s32 i = 0; i < panelCount; i++) {
            if (touchedBy[i] != 0)
                continue;
            s32 x = touch.x - (panelX[i] >> 12);
            s32 y = touch.y - (panelY[i] >> 12);
            if (x < -PANEL_RADIUS || x > PANEL_RADIUS || y < -PANEL_RADIUS || y > PANEL_RADIUS)
                continue;
            s32 count = 0;
            for (s32 j = 0; j < panelCount; j++) {
                if (touchedBy[j] == player + 1) {
                    count++;
                    break;
                }
            }
            if (count != 0)
                continue;
            touchedBy[i] = player + 1;
            if (player != Net::localAid) {
                Sound::playGameSFX(Sound::SFX_VS_PANEL_OTHER_TOUCH);
                cursors.setPosition(player, (u16)(panelX[i] >> 12), (u16)(panelY[i] >> 12));
            }
            if (player == Net::localAid && !busy) {
                cursors.setPosition(player, (u16)(panelX[i] >> 12), (u16)(panelY[i] >> 12));
                touches[touchCount] = i;
                touchCount++;
                turnAround(i, false);
                turnDelays[i] = 0;
                hitTimer = 40;
                usedTurns++;
                Sound::playGameSFX(Sound::SFX_MGS_PNLTURN);
                countTurn();
                break;
            }
        }
    }
}

void VersusPuzzlePanel::showPanels()
{
    for (s32 i = 0; i < panelCount; i++)
        panelsVisible[i] = true;
}

void VersusPuzzlePanel::flipAround(s32 panel)
{
    Area area = getArea(panel);
    for (s32 y = 0; y < area.height; y++) {
        for (s32 x = 0; x < area.width; x++)
            panelSides[size * (area.top + y) + area.left + x] ^= 1;
    }
}

// Turns random panels over, from the goal on. Again when one comes twice, when nothing has changed or it is a puzzle that
// was there not long ago.
void VersusPuzzlePanel::makePuzzle()
{
    bool usable;
    do {
        solutionLength = 0;
        for (s32 i = 0; i < panelCount; i++) {
            panelX[i] = FX32(versusPanelsX[size - 4][i]);
            panelY[i] = FX32(versusPanelsY[size - 4][i]);
            panelSides[i] = versusGoals[goal][i];
            goalSides[i] = versusGoals[goal][i];
            touchedBy[i] = 0;
        }
        for (s32 i = 0; i < turnCount; i++) {
            u32 panel = getSharedRandomBelow(panelCount);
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

void VersusPuzzlePanel::setupLevel()
{
    s32 number = score;                 // the rounds so far
    if (number >= USED_LEVELS)
        number = getSharedRandomBelow(USED_LEVELS);
    if (versusNewGoals[number] != 0 || !keepsGoal) {
        s32 newGoal = getSharedRandomBelow(GOALS_PER_SIZE);
        if (number >= FIRST_LEVEL_5)
            newGoal += GOALS_PER_SIZE;
        if (newGoal == goal) {          // another one of the same size
            newGoal += getSharedRandomBelow(GOALS_PER_SIZE - 1) + 1;
            if (number >= FIRST_LEVEL_5) {
                if (newGoal >= 2 * GOALS_PER_SIZE)
                    newGoal -= GOALS_PER_SIZE;
            } else {
                if (newGoal >= GOALS_PER_SIZE)
                    newGoal -= GOALS_PER_SIZE;
            }
        }
        goal = newGoal;
    }
    size = versusLevelSizes[number];
    panelCount = size * size;
    turnCount = versusLevelTurns[number];
}

bool VersusPuzzlePanel::rememberSolution()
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

void VersusPuzzlePanel::forgetSolutions()
{
    for (s32 i = 0; i < REMEMBERED_PUZZLES; i++) {
        for (s32 j = 0; j < REMEMBERED_TURNS; j++)
            lastSolutions[i][j] = NO_PANEL;
    }
}

void VersusPuzzlePanel::clear()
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
    state = START;
    busy = 0;
    timer = 0;
    unkDFE = 0;
    solutionLength = 0;
    usedTurns = 0;
    for (s32 i = 0; i < 32; i++)
        solution[i] = NO_PANEL;
    for (s32 i = 0; i < 16; i++)
        touches[i] = 0;
    touchCount = 0;
    unkF44 = 0;
    signX = 0;
    signY = 0;
    signSpeed = 0;
    unk5B8 = 0;
    signTimer = 0;
    signState = SIGN_START;
    signVisible = false;
    signActive = false;
    solvedHere = false;
    blinkTimer = 0;
    solved = false;
    hideSurprise();
    resetSphinxes();
    clearDust();
    solvedPacket.write(0);
    readyPacket.write(0);
    mistakePacket.write(0);
    Net::clearMarker(MARKER_ROUND);
    sphinxesActive = false;
    cursors.disable(ALL_PLAYERS);
}

// Only the first touch, but there never is another one. When the time is up the panels fall down.
void VersusPuzzlePanel::showSolution()
{
    cursors.disable(ALL_PLAYERS);
    turnAround(solution[0], false);
    if (seconds == 0) {
        for (s32 i = 0; i < size; i++)
            panelStates[i] = PANEL_FALL;
    } else {
        Sound::playGameSFX(Sound::SFX_MGS_PNLTURN);
    }
}

// The first row falls onto the second one, which then falls too, and so on.
void VersusPuzzlePanel::updatePanelFall(s32 panel)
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

void VersusPuzzlePanel::updatePanelBlink(s32 panel)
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

void VersusPuzzlePanel::updatePanelTurn(s32 panel)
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

void VersusPuzzlePanel::updatePanelStill(s32 panel)
{
    panelsDone[panel] = false;
}

// ---------------------------------------------------------------- the states

void VersusPuzzlePanel::updateGameOver()
{
    updateSphinxes();
    timer++;
    if (timer >= 128)
        timer = 128;
    if (timer != 48)
        return;
    s32 player = Net::localAid;
    if (scoreboard.isDraw())
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(player));
}

void VersusPuzzlePanel::updateWaitForOthers()
{
    if (!Net::checkMarker(MARKER_ROUND))
        return;
    if (seconds != 0) {
        if (timer == 0) {
            timer++;
            startEndSequence(VersusEndSequence::FADE_TO_NEXT_ROUND);
            setScore(score + 1);
        }
        return;
    }
    state = GAME_OVER;
    timer = 0;
    Net::clearMarker(MARKER_ROUND);
    scoreboard.startFall(FX32(SCORE_FALL_Y));
    if (!scoreboard.isDraw() && scoreboard.isFirst(Net::localAid))
        startSphinxes();
}

void VersusPuzzlePanel::updateSolved()
{
    blinkTimer++;
    if (timer != 0) {
        timer--;
        return;
    }
    Net::setMarker(MARKER_ROUND);
    state = WAIT_FOR_OTHERS;
    timer = 0;
}

void VersusPuzzlePanel::updateShowSolution()
{
    updatePanels();
    if (timer != 0) {
        timer--;
        return;
    }
    Net::setMarker(MARKER_ROUND);
    state = WAIT_FOR_OTHERS;
    timer = 0;
}

void VersusPuzzlePanel::updateRoundOver()
{
    s32 moving = 0;
    for (s32 i = 0; i < panelCount; i++) {
        (this->*panelFunctions[panelStates[i]])(i);
        if (panelStates[i] != PANEL_STILL)
            moving++;
    }
    if (moving != 0)
        return;
    Net::setMarker(MARKER_ROUND);
    if (!Net::checkMarker(MARKER_ROUND))
        return;
    if (timer == 0)
        return;
    timer--;
    if ((s16)timer > 0)
        return;
    timer = 64;
    Net::clearMarker(MARKER_ROUND);
    if (solvedHere) {
        state = SOLVED;
        cursors.disable(ALL_PLAYERS);
    } else {
        state = SHOW_SOLUTION;
        showSolution();
    }
}

void VersusPuzzlePanel::updateTakeBack()
{
    busy = 1;
    mistakePacket.write(0);
    takeBackTouch();
    if (state == PLAY)
        readyPacket.write(1);
    else
        updatePanels();
}

void VersusPuzzlePanel::updateShowMistakes()
{
    s32 moving = 0;
    busy = 1;
    for (s32 i = 0; i < panelCount; i++) {
        s32 panelState = panelStates[i];
        (this->*panelFunctions[panelState])(i);
        if (panelState != PANEL_STILL)
            moving++;
    }
    if (moving != 0)
        return;
    state = TAKE_BACK;
    unkF43 = 1;
    waitTimer = 64;
    mistakePacket.write(1);
}

void VersusPuzzlePanel::updatePlay()
{
    if (checkRoundOver())
        return;
    updateSign();
    busy = 0;
    updatePanels();
    updateHitSound();
    checkSolved();
    checkMistake();
}

void VersusPuzzlePanel::updateShowGoal()
{
    if (goalStep == 0) {
        timer++;
        if (timer < 32)
            return;
        timer = 0;
        goalStep++;
        showPanels();
        Sound::playGameSFX(Sound::SFX_MGS_PNLBACK);
        goalTimer = 0;
        goalFrame = 2;
        return;
    }
    goalTimer++;
    if (goalTimer >= 8) {
        goalTimer = 0;
        goalFrame--;
    }
    if (goalFrame == 0) {
        state = PLAY;
        startClock();
    }
}

void VersusPuzzlePanel::updateStart()
{
    state = SHOW_GOAL;
    goalStep = 0;
}

void VersusPuzzlePanel::restart(s32 step)
{
    Net::syncRandomFast();
    clear();
    setupLevel();
    makePuzzle();
    showSurprise();
    state = START;
    setSubBG0Offset(0, 0);
    visiblePlanesSub &= ~GX_PLANE_BG0;
}

s32 VersusPuzzlePanel::onRender()
{
    drawClock();
    plusPool.draw();
    minusPool.draw();
    scoreboard.draw();
    cursors.draw();
    drawDust();
    drawPanels();
    return 1;
}

s32 VersusPuzzlePanel::onUpdate()
{
    stopClockWhenSolved();
    releasePanels();
    checkTouches();
    handleMistakes();
    (this->*stateFunctions[state])();
    scoreboard.update();
    cursors.update();
    plusPool.update();
    minusPool.update();
    updateSurprise();
    updateDust();
    updateClock();
    return 1;
}

s32 VersusPuzzlePanel::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 4, 0));
    loadGraphics(FILE_PANEL_BG_TILES, G2_GetBG3CharPtr, PANEL_BG_TILES_OFFSET);
    loadPalette(FILE_PANEL_BG_PALETTE, GX_LoadBGPltt, PANEL_BG_PALETTE_OFFSET, PANEL_BG_PALETTE_SIZE);
    loadPalette(FILE_PANEL_UPPER_SCREEN, GX_LoadBG3Scr, 0, SCREEN_SIZE);

    // The sphinxes start below the upper screen.
    visiblePlanes |= GX_PLANE_BG2;
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2Control(GX_BGCNT(2, 0, 20, 4, 0));
    MIi_CpuClear16(EMPTY_TILE, G2_GetBG2ScrPtr(), 2 * SCREEN_SIZE);
    loadPalette(FILE_SPHINX_SCREEN, GX_LoadBG2Scr, SCREEN_SIZE, SCREEN_SIZE);

    void* tiles = FS::loadExtFile(FILE_PANEL_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_PANEL_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(1);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 4, 0));
    loadGraphics(FILE_PANEL_BG_TILES, G2S_GetBG3CharPtr, PANEL_BG_TILES_OFFSET);
    loadPalette(FILE_PANEL_BG_PALETTE, GXS_LoadBGPltt, PANEL_BG_PALETTE_OFFSET, PANEL_BG_PALETTE_SIZE);
    loadPalette(FILE_PANEL_LOWER_SCREEN, GXS_LoadBG3Scr, 0, SCREEN_SIZE);

    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    G2S_SetBG2Control(GX_BGCNT(2, 0, 4, 4, 0));
    MIi_CpuClear16(EMPTY_TILE, G2S_GetBG2ScrPtr(), 2 * SCREEN_SIZE);
    loadPalette(FILE_SPHINX_SCREEN, GXS_LoadBG2Scr, 0, SCREEN_SIZE);

    G2S_SetBG0Priority(0);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 6, 4, 0));
    loadPalette(FILE_SURPRISED_SPHINX_SCREEN, GXS_LoadBG0Scr, 0, SCREEN_SIZE);

    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    removeBanners(Banner::ALL_KINDS);
    cursors.init();
    cursors.setLook(PlayerCursors::HAND_WITH_NAME);
    plusPool.setup(plusPoints, sizeof(PlusPoint), NET_CONSOLE_COUNT);
    minusPool.setup(minusPoints, sizeof(MinusPoint), NET_CONSOLE_COUNT);
    clear();
    scoreboard.setup();
    scoreboard.moveToBottom();
    scoreboard.negativeScores = true;
    forgetSolutions();
    keepsGoal = false;
    unkF4D = 0;
    goal = NO_GOAL;
    setupLevel();
    makePuzzle();
    showSurprise();
    state = SHOW_GOAL;
    goalStep = 0;
    setScreenGap(32);
    resetClock();
    return 1;
}

Object* VersusPuzzlePanel::create()
{
    return new VersusPuzzlePanel;
}

}
