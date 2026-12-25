// ov128
#include "Minigame/Games/PuzzlePanel.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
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
#define EMPTY_TILE 0xF361                   // in the backgrounds with the sphinxes

#define MAX_HEARTS 3
#define NO_GOAL 0xFF

static u32 puzzlePanelArchives[] = { FS::Archive::ARCHIVE_PAZZLE_PANEL, FS::Archive::ARCHIVE_END };

GameProfile puzzlePanelProfile = {
    PuzzlePanel::create, SCENE_PUZZLE_PANEL, SCENE_PUZZLE_PANEL, GameScene::MUSIC_GOES_ON, Sound::BGM_PANEL,
    puzzlePanelArchives
};

const PuzzlePanel::PanelFunction PuzzlePanel::surpriseFunctions[] = {
    &PuzzlePanel::updateNoSurprise, &PuzzlePanel::updateSurpriseHop, &PuzzlePanel::updateSurpriseHopAgain
};

const PuzzlePanel::StateFunction PuzzlePanel::pointerFunctions[] = {
    &PuzzlePanel::updatePointerUp, &PuzzlePanel::updatePointerDown, &PuzzlePanel::updatePointerStill
};

const PuzzlePanel::PanelFunction PuzzlePanel::panelFunctions[] = {
    &PuzzlePanel::updatePanelStill, &PuzzlePanel::updatePanelTurn, &PuzzlePanel::updatePanelBlink,
    &PuzzlePanel::updatePanelFall
};

const PuzzlePanel::StateFunction PuzzlePanel::solutionFunctions[] = {
    &PuzzlePanel::waitForTouch, &PuzzlePanel::turnAll, &PuzzlePanel::turnToStart, &PuzzlePanel::turnSolution
};

const PuzzlePanel::StateFunction PuzzlePanel::signFunctions[] = {
    &PuzzlePanel::updateSignStart, &PuzzlePanel::updateSignComeIn, &PuzzlePanel::updateSignWait,
    &PuzzlePanel::updateSignLeave, &PuzzlePanel::updateSignInCorner
};

const PuzzlePanel::StateFunction PuzzlePanel::phaseFunctions[] = {
    &PuzzlePanel::updateStart, &PuzzlePanel::updateShowGoal, &PuzzlePanel::updatePlay,
    &PuzzlePanel::updateShowMistakes, &PuzzlePanel::updateTakeBack, &PuzzlePanel::updateShowSolution,
    &PuzzlePanel::updateFinish, &PuzzlePanel::updateGameOver
};

PuzzlePanel::~PuzzlePanel()
{
}

void PuzzlePanel::updateGameOver()
{
    updatePanels();
    if (finishTimer == 0)
        return;
    finishTimer--;
    if (finishTimer > 0)
        return;
    finishTimer = 0;
    startEndSequence(EndSequence::GAME_OVER);
    hidePauseHint();
    heartsVisible = false;
    hideSign();
}

void PuzzlePanel::updateFinish()
{
    updateSign();
    s32 moving = 0;
    for (s32 i = 0; i < panelCount; i++) {
        (this->*panelFunctions[panelStates[i]])(i);
        if (panelStates[i] != PANEL_STILL)
            moving++;
    }
    if (moving != 0)
        return;
    if (finishTimer != 0) {
        finishTimer--;
        if (!solved && Touch::isPressed(Touch::consoles[Touch::localConsoleID]))
            finishTimer = 0;
        if (finishTimer > 0)
            return;
        finishTimer = 0;
        if (solved) {
            startSphinxes();
            startEndSequence(EndSequence::CLEAR);
            hideSign();
            heartsVisible = false;
            hidePauseHint();
            addStar();
            setPoints(getStars());
        } else {
            finishTimer = 16;
            phase = GAME_OVER;
            dropPanels();
        }
        return;
    }
    updateSphinxes();
    unk2D86++;
}

void PuzzlePanel::updateShowSolution()
{
    updateSign();
    updateSolution();
    updatePanels();
}

void PuzzlePanel::updateTakeBack()
{
    updateSign();
    busy = 1;
    takeBackTouch();
    updatePanels();
}

void PuzzlePanel::updateShowMistakes()
{
    updateSign();
    s32 moving = 0;
    busy = 1;
    for (s32 i = 0; i < panelCount; i++) {
        s32 state = panelStates[i];
        (this->*panelFunctions[state])(i);
        if (state != PANEL_STILL)
            moving++;
    }
    if (moving != 0)
        return;
    phase = TAKE_BACK;
    waitTimer = 64;
}

void PuzzlePanel::updatePlay()
{
    checkTouch();
    updateSign();
    busy = 0;
    updatePanels();
    updateHitSound();
    checkSolved();
    checkMistake();
}

void PuzzlePanel::updateShowGoal()
{
    if (signDone == 0) {
        updateSign();
        goalTimer = 0;
        goalFrame = 2;
        return;
    }
    goalTimer++;
    if (goalTimer >= 8) {
        goalTimer = 0;
        goalFrame--;
    }
    if (goalFrame == 0)
        phase = PLAY;
}

void PuzzlePanel::updateStart()
{
    startSign();
    phase = SHOW_GOAL;
    signDone = 0;
}

void PuzzlePanel::restart(s32 step)
{
    if (step == EndSequence::CLEAR) {
        setScore(score + 1);
    } else {
        setScore(0);
        setStars(0);
        setPoints(getStars());
    }
    removeBanners(Banner::ALL_KINDS);
    clear();
    setupLevel();
    makePuzzle();
    showSurprise();
    hearts = MAX_HEARTS;
    phase = START;
    showBanner(Banner::LEVEL, 128, 64, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
    setSubBG0Offset(0, 0);
    visiblePlanesSub &= ~GX_PLANE_BG0;
}

s32 PuzzlePanel::onRender()
{
    drawStars();
    drawHearts();
    drawSign();
    drawDust();
    drawPointer();
    drawPanels();
    return 1;
}

s32 PuzzlePanel::onUpdate()
{
    (this->*phaseFunctions[phase])();
    updateSurprise();
    updateDust();
    return 1;
}

s32 PuzzlePanel::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 4, 0));
    void* file = FS::loadExtFile(FILE_PANEL_BG_TILES);
    MI_UncompressLZ16(file, (u8*)G2_GetBG3CharPtr() + PANEL_BG_TILES_OFFSET);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_PANEL_BG_PALETTE);
    GX_LoadBGPltt(file, PANEL_BG_PALETTE_OFFSET, 0x60);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_PANEL_UPPER_SCREEN);
    GX_LoadBG3Scr(file, 0, 0x800);
    FS::unloadFile(file);

    // The sphinxes start below the upper screen.
    visiblePlanes |= GX_PLANE_BG2;
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2Control(GX_BGCNT(2, 0, 20, 4, 0));
    MIi_CpuClear16(EMPTY_TILE, G2_GetBG2ScrPtr(), 0x1000);
    file = FS::loadExtFile(FILE_SPHINX_SCREEN);
    GX_LoadBG2Scr(file, 0x800, 0x800);
    FS::unloadFile(file);

    void* tiles = FS::loadExtFile(FILE_PANEL_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_PANEL_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, 0x100);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(1);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 4, 0));
    file = FS::loadExtFile(FILE_PANEL_BG_TILES);
    MI_UncompressLZ16(file, (u8*)G2S_GetBG3CharPtr() + PANEL_BG_TILES_OFFSET);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_PANEL_BG_PALETTE);
    GXS_LoadBGPltt(file, PANEL_BG_PALETTE_OFFSET, 0x60);
    FS::unloadFile(file);
    file = FS::loadExtFile(FILE_PANEL_LOWER_SCREEN);
    GXS_LoadBG3Scr(file, 0, 0x800);
    FS::unloadFile(file);

    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    G2S_SetBG2Control(GX_BGCNT(2, 0, 4, 4, 0));
    MIi_CpuClear16(EMPTY_TILE, G2S_GetBG2ScrPtr(), 0x1000);
    file = FS::loadExtFile(FILE_SPHINX_SCREEN);
    GXS_LoadBG2Scr(file, 0, 0x800);
    FS::unloadFile(file);

    G2S_SetBG0Priority(0);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 6, 4, 0));
    file = FS::loadExtFile(FILE_SURPRISED_SPHINX_SCREEN);
    GXS_LoadBG0Scr(file, 0, 0x800);
    FS::unloadFile(file);

    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    removeBanners(Banner::ALL_KINDS);
    clear();
    forgetSolutions();
    hasGoal = false;
    goal = NO_GOAL;
    setupLevel();
    makePuzzle();
    startSign();
    showSurprise();
    phase = SHOW_GOAL;
    signDone = 0;
    hearts = MAX_HEARTS;
    setScreenGap(32);
    showBanner(Banner::LEVEL, 128, 64, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
    stars = 0;
    return 1;
}

Object* PuzzlePanel::create()
{
    return new PuzzlePanel;
}

}
