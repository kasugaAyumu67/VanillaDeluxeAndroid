// ov130
#include "Minigame/ShuffleScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameChoice.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_TITLE_SCREEN 0xD801
#define FILE_GENRE_SCREEN 0xD814
#define FILE_ICONS_SCREEN 0xD80B
#define FILE_ICONS_BOX_SCREEN 0xD80E

#define GENRE_SCROLL 256                    // moves the box for the genre out
#define ICON_PALETTE 7                      // the first one

#define DRAW_GAME_FRAMES 120                // and up to as many more
#define DRAW_OTHER_FRAMES 90
#define SHOW_FRAMES 120

#define NOT_DRAWN_YET 5                     // no genre

u8 starStake;

ShuffleScene::~ShuffleScene()
{
}

void ShuffleScene::drawRound(bool fixed)
{
    s32 scroll = fixed ? 0 : subBG0X;
    s32 priority = fixed ? 1 : 0;
    if (round != getRoundCount()) {
        s32 x = 152 - scroll;
        drawBottomPicture(menuSprites[MENU_ROUND], x, 72, OWN_PALETTE, priority);
        drawBottomPicture(menuSprites[MENU_SMALL_YELLOW_DIGITS + round], x, 72, OWN_PALETTE, priority);
        drawBottomPicture(menuSprites[MENU_SMALL_YELLOW_DIGITS + getRoundCount()], 176 - scroll, 80, OWN_PALETTE,
                          priority);
    } else {
        drawBottomPicture(menuSprites[MENU_FINAL_ROUND], 124 - scroll, 76, OWN_PALETTE, priority);
    }
}

void ShuffleScene::drawStarPoints()
{
    if (step < DRAW_STAR_POINTS)
        return;
    if (step < LEAVE) {
        drawBottomPicture(menuSprites[MENU_STAR], 104, 112, OWN_PALETTE, 1);
        u8 number = Net::getRandom() % 100;
        drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + number / 10], 136, 112, OWN_PALETTE, 1);
        drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + number % 10], 152, 112, OWN_PALETTE, 1);
        return;
    }
    u8 x = starStake + 1 == 10 ? 100 : 104;
    drawBottomPicture(menuSprites[MENU_STAR], x, 112, OWN_PALETTE, 1);
    if (starStake + 1 != 10)
        x += 32;
    if (starStake + 1 == 10) {
        drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + 1], (u8)(x + 24), 112, OWN_PALETTE, 1);
        x += 40;
    }
    drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + (starStake + 1) % 10], x, 112, OWN_PALETTE, 1);
    drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS], (u8)(x + 16), 112, OWN_PALETTE, 1);
}

// For the six games of a genre, then for the eight of the last one.
extern const u8 shuffleCursorPictures[4] = {
    MENU_SELECTION, MENU_SELECTION + 1, MENU_SELECTION + 2, MENU_SELECTION + 1
};
extern const u8 shuffleCursorY[14] = { 96, 160, 160, 96, 32, 32, 64, 128, 160, 160, 128, 64, 32, 32 };
extern const u8 shuffleCursorX[14] = { 32, 88, 168, 224, 168, 88, 32, 32, 96, 160, 224, 224, 160, 96 };

void ShuffleScene::drawCursor()
{
    u8 first = genre == GENRE_ONE_ON_ONE ? 6 : 0;
    if (step >= SHOW_GAME) {
        cursorTimer++;
        if ((cursorTimer & 7) == 0) {
            cursorFrame++;
            cursorFrame &= 3;
        }
    }
    if (step == WAIT_FOR_FADER)
        return;
    s32 place = first + cursor;
    drawBottomPicture(menuSprites[shuffleCursorPictures[cursorFrame]], shuffleCursorX[place], shuffleCursorY[place],
                      OWN_PALETTE, 1);
}

void ShuffleScene::drawGenre()
{
    if (getMatchGenre() == GENRE_RANDOM) {
        drawBottomPicture(menuSprites[MENU_TITLE_ACTION + genreCursor], 128 - subBG0X, 112);
        drawRound(false);
    }
}

void ShuffleScene::updateGenreColors()
{
}

void ShuffleScene::loadIconPalette(bool normal)
{
    u8* palettes = (u8*)FS::loadExtFile(genreIconPalettes[genre]);
    if (!normal)
        GXS_LoadBGPltt(palettes + (cursor * 2 + 1) * 32, (cursor + ICON_PALETTE) * 32, 32);
    else
        GXS_LoadBGPltt(palettes + cursor * 2 * 32, (cursor + ICON_PALETTE) * 32, 32);
    FS::unloadFile(palettes);
}

void ShuffleScene::loadIconPalettes()
{
    u8* palettes;
    if (genre != GENRE_RANDOM) {
        palettes = (u8*)FS::loadExtFile(genreIconPalettes[genre]);
        s32 count = genre == GENRE_ONE_ON_ONE ? 8 : 6;
        for (s32 i = 0; i < count; i++)
            GXS_LoadBGPltt(palettes + i * 2 * 32, (i + ICON_PALETTE) * 32, 32);
    } else {
        palettes = (u8*)FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
        GXS_LoadBGPltt(palettes + 12 * 32, 3 * 32, 3 * 32);
    }
    FS::unloadFile(palettes);
}

s32 getStarStake()
{
    return starStake;
}

void ShuffleScene::showGenre()
{
    setSubBG1Offset(genreMapX[genre], genreMapY[genre]);
    if (genre == GENRE_ONE_ON_ONE)
        setSubBG2Offset(256, 0);
    else
        setSubBG2Offset(0, 0);
}

s32 ShuffleScene::onDestroy()
{
    return 1;
}

s32 ShuffleScene::onRender()
{
    for (s32 i = Net::connectedConsoleCount - 1; i >= 0; i--)
        plates[playersByPlace[(u8)i]].show();
    drawGenre();
    drawCursor();
    drawStarPoints();
    drawRound(true);
    return 1;
}

// Never the same one twice in a row.
inline void ShuffleScene::drawRandomGenre(u32 count)
{
    genreCursor = (Net::getRandom() >> 18) % count;
    if (lastGenreCursor == genreCursor) {
        genreCursor++;
        if (genreCursor == count)
            genreCursor = 0;
    }
    lastGenreCursor = genreCursor;
    updateGenreColors();
}

inline void ShuffleScene::blinkGenre()
{
    blinkTimer++;
    if (blinkTimer >= 8) {
        blinkTimer = 0;
        blinkFrame++;
        if (blinkFrame >= 6)
            blinkFrame = 0;
        updateGenreColors();
    }
}

// In the order of the cursor's places.
extern const u16 shuffleGames[26] = {
    SCENE_VS_SNOWBALL_SLALOM, SCENE_VS_LAKITU_LAUNCH, SCENE_VS_RUN_BOB_OMB_RUN,
    SCENE_VS_WHACK_A_MONTY, SCENE_VS_BALLOON_RACING, SCENE_VS_SNOWBALL_SLAM,

    SCENE_VS_WANTED, SCENE_VS_WHICH_WIGGLER, SCENE_VS_HIDE_AND_BOO_SEEK,
    SCENE_VS_PUZZLE_PANEL, SCENE_VS_LOVES_ME, SCENE_VS_COINCENTRATION,

    SCENE_VS_SPEED, SCENE_VS_MEMORY_MATCH, SCENE_VS_PICTURE_POKER,
    SCENE_VS_LUIGIS_THRILLING_CARDS, SCENE_VS_LUIGI_JACK, SCENE_VS_BOB_OMB_REVERSE,

    SCENE_VS_MARIOS_SLIDES, SCENE_VS_BOB_OMB_SUDDEN_DEATH, SCENE_VS_JUMPING_BROTHERS, SCENE_VS_LAKITU_LAUNCH_1_ON_1,
    SCENE_VS_JUMPING_SUDDEN_DEATH, SCENE_VS_TRAMPOLINE_TIME, SCENE_VS_BOB_OMB_TRAMPOLINE, SCENE_VS_PAIR_A_GONE
};

s32 ShuffleScene::onUpdate()
{
    u8 lastPlace = genre == GENRE_ONE_ON_ONE ? 7 : 5;

    switch (step) {
    case SYNCHRONIZE:
        if (Net::syncRandomFull())
            step = WAIT_FOR_FADER;
        break;
    case WAIT_FOR_FADER:
        if (currentFader->isFadedIn()) {
            if (genre != GENRE_RANDOM) {
                frameCount = (Net::getRandom() >> 16) % DRAW_GAME_FRAMES + DRAW_GAME_FRAMES;
                frames = 0;
                moveTimer = 0;
                turns = 0;
                moveFrames = 6;
                step = DRAW_GAME;
            } else {
                frameCount = DRAW_OTHER_FRAMES;
                frames = 0;
                moveTimer = 0;
                turns = 0;
                moveFrames = 6;
                genreCursor = 0;
                lastGenreCursor = NOT_DRAWN_YET;
                step = DRAW_GENRE;
            }
        }
        break;
    case DRAW_GENRE: {
        u8 count = Net::connectedConsoleCount == 2 ? 4 : 3;
        frames++;
        moveTimer++;
        if (frames < frameCount) {
            if (moveTimer == moveFrames) {
                moveTimer = 0;
                turns++;
                drawRandomGenre(count);
                if (turns >= 1 && moveFrames < 19)
                    moveFrames += 2;
                Sound::playSFX(Sound::SFX_VS_MENU_GAMESELECT);
            }
        } else if (moveTimer == moveFrames) {
            moveTimer = 0;
            drawRandomGenre(count);
            genre = genreCursor;
            loadIconPalettes();
            showGenre();
            Sound::playSFX(Sound::SFX_VS_MENU_GAMEDECISION);
            Sound::playMusic(Sound::BGM_VS_SHUFFLE_B);
            timer = SHOW_FRAMES;
            blinkTimer = 0;
            blinkFrame = 0;
            updateGenreColors();
            step = SHOW_GENRE;
        }
        break;
    }
    case SHOW_GENRE:
        blinkGenre();
        timer--;
        if (timer == 0)
            step = SCROLL_GENRE_OUT;
        break;
    case SCROLL_GENRE_OUT:
        blinkGenre();
        setSubBG0Offset(subBG0X - 32, 0);
        if (subBG0X <= -GENRE_SCROLL) {
            setSubBG0Offset(-GENRE_SCROLL, 0);
            if (round != 1) {
                TileText::drawMessage(MESSAGE_DRAW_NEXT_GAME, 0, 0, true, 0);
                Sound::playMusic(Sound::BGM_VS_DICISION);
            } else {
                TileText::drawMessage(MESSAGE_DRAW_FIRST_GAME, 0, 0, true, 0);
            }
            Sound::playMusic(Sound::BGM_VS_DICISION_A);
            step = WAIT_FOR_FADER;
        }
        break;
    case DRAW_GAME:
        frames++;
        moveTimer++;
        if (frames < frameCount) {
            if (moveTimer == moveFrames) {
                moveTimer = 0;
                cursor--;
                if (cursor == 0xFF) {
                    cursor = lastPlace;
                    turns++;
                }
                if (turns >= 1 && moveFrames < 21)
                    moveFrames += 2;
                Sound::playSFX(Sound::SFX_VS_MENU_GAMESELECT);
            }
        } else if (moveTimer == moveFrames) {
            moveTimer = 0;
            cursor--;
            if (cursor == 0xFF)
                cursor = lastPlace;
            if (!shuffledGames[cursor]) {
                shuffledGames[cursor] = true;
                Sound::playSFX(Sound::SFX_VS_MENU_GAMEDECISION);
                frameCount = DRAW_OTHER_FRAMES;
                frames = 0;
                u16 sceneID = shuffleGames[genre * 6 + cursor];
                for (u32 i = 0; i < multiplayerGamesSize / sizeof(MultiplayerGame); i++) {
                    if (sceneID == multiplayerGames[i].sceneID) {
                        chooseMultiplayerGame(i);
                        break;
                    }
                }
                loadIconPalette(false);
                starStake = 0;
                TileText::drawMessage(MESSAGE_DRAW_STAR_POINTS, 0, 0, true, 0);
                soundID = 0;
                timer = 90;
                step = SHOW_GAME;
            } else {
                Sound::playSFX(Sound::SFX_VS_MENU_GAMESELECT);
            }
        }
        break;
    case SHOW_GAME:
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                loadIconPalette(true);
                step = DRAW_STAR_POINTS;
            }
        }
        break;
    case DRAW_STAR_POINTS:
        frames++;
        if (frames != frameCount) {
            soundID = Sound::runSFX(soundID, Sound::SFX_VS_MENU_STARSLOT_LV, 0);
        } else {
            // The last round is worth more.
            if (round == getRoundCount()) {
                if (getRoundCount() < 3)
                    starStake = (Net::getRandom() >> 16) % 3;
                else if (getRoundCount() < 5)
                    starStake = (Net::getRandom() >> 16) % 4 + 4;
                else
                    starStake = (Net::getRandom() >> 16) % 5 + 5;
            } else if (getRoundCount() > 2) {
                starStake = (Net::getRandom() >> 16) % 3 + 1;
            } else {
                starStake = (Net::getRandom() >> 16) % 3;
            }
            Sound::playSFX(Sound::SFX_VS_MENU_STARDECISION);
            TileText::drawMessage(MESSAGE_GOOD_LUCK, 0, 0, true, 0);
            Sound::playMusic(Sound::BGM_VS_DICISION_C);
            timer = SHOW_FRAMES;
            step = LEAVE;
        }
        break;
    case LEAVE:
        if (timer != 0)
            timer--;
        if (timer == 0) {
            setRound(round);
            setShuffleCursor(cursor);
            setFader(&shapeFader);
            shapeFader.setShape(ShapeFader::STAR);
            switchScene(SCENE_GAME_INTRO, 0, 0);
            shapeFadeStarted = true;
        }
        break;
    }
    return 1;
}

s32 ShuffleScene::onCreate()
{
    initMenuDisplay();
    genre = getMatchGenre();

    G2_SetBG1Control(GX_BGCNT(0, 0, 2, 6, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 4, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 0, 4, 0));
    u8* tiles = (u8*)G2_GetBG1CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    round = getRound();
    if (genre == GENRE_RANDOM) {
        if (round != 0)
            TileText::drawMessage(MESSAGE_DRAW_NEXT_GENRE, 0, 0, true, 0);
        else
            TileText::drawMessage(MESSAGE_DRAW_FIRST_GENRE, 0, 0, true, 0);
    } else if (round != 0) {
        TileText::drawMessage(MESSAGE_DRAW_NEXT_GAME, 0, 0, true, 0);
        Sound::playMusic(Sound::BGM_VS_DICISION);
    } else {
        TileText::drawMessage(MESSAGE_DRAW_FIRST_GAME, 0, 0, true, 0);
    }
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
    loadBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
    loadMenuSprites();

    G2S_SetBG0Control(GX_BGCNT(1, 0, 7, 4, 0));
    G2S_SetBG1Control(GX_BGCNT(3, 0, 3, 6, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 1, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0, 4, 0));
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(1);
    FS::loadFileLZ77(FILE_GAME_ICONS_TILES, G2S_GetBG1CharPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    loadIconPalettes();
    FS::loadFileLZ77(FILE_GENRE_SCREEN, G2S_GetBG0ScrPtr());
    FS::loadFileLZ77(FILE_ICONS_SCREEN, G2S_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_ICONS_BOX_SCREEN, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    loadSubMenuSprites();

    step = SYNCHRONIZE;
    cursorTimer = 0;
    cursorFrame = 0;
    cursor = getShuffleCursor();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        plates[i].setup(i, TOP_SCREEN, round);
    round++;

    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    if (genre != GENRE_RANDOM)
        showGenre();
    setSubBG0Offset(0, 0);
    setSubBG3Offset(0, 0);
    if (genre == GENRE_RANDOM)
        visiblePlanesSub = GX_PLANE_ALL;
    else
        visiblePlanesSub = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    Game::setFrameLength(1);
    if (genre == GENRE_RANDOM)
        Sound::playMusic(Sound::BGM_VS_SHUFFLE);
    else
        Sound::playMusic(Sound::BGM_VS_DICISION_A);
    return 1;
}

ObjectProfile shuffleSceneProfile = { createShuffleScene, SCENE_SHUFFLE, SCENE_SHUFFLE };

Object* createShuffleScene()
{
    return new ShuffleScene;
}

}
