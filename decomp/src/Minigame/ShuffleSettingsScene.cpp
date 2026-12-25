// ov130
#include "Minigame/ShuffleSettingsScene.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_TITLE_SCREEN 0xD801
#define FILE_MESSAGE_SCREEN 0xD808
#define FILE_ROUNDS_SCREEN 0xD805

#define MAX_ROUNDS 6
#define ROUNDS_SCROLL 256                   // brings the box for the number of rounds onto the screen
#define ERROR_FRAMES 240

bool shuffledGames[SHUFFLE_SIZE];

ShuffleSettingsScene::~ShuffleSettingsScene()
{
}

// ---------------------------------------------------------------- ShuffleSettingsMenu

void ShuffleSettingsMenu::hideBottomMessage()
{
    visiblePlanesSub &= ~(GX_PLANE_BG0 | GX_PLANE_BG1);
}

void ShuffleSettingsMenu::hideTopMessage()
{
    visiblePlanes &= ~(GX_PLANE_BG1 | GX_PLANE_BG2);
}

void ShuffleSettingsMenu::showBottomMessage(s16 messageID)
{
    u8* tiles = (u8*)G2S_GetBG0CharPtr();
    TileText::setup(tiles, 0, 15, (u16*)G2S_GetBG0ScrPtr(), SCREEN_ENTRY(4, 4), 24, 6);
    TileText::drawMessage(messageID, 0, 0, true, 0);
    visiblePlanesSub |= GX_PLANE_BG0 | GX_PLANE_BG1;
}

void ShuffleSettingsMenu::showTopMessage(s16 messageID)
{
    u8* tiles = (u8*)G2_GetBG1CharPtr();
    TileText::setup(tiles, 0, 15, (u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    TileText::drawMessage(messageID, 0, 0, true, 0);
    visiblePlanes |= GX_PLANE_BG1 | GX_PLANE_BG2;
}

bool ShuffleSettingsMenu::onClose(s32 page)
{
    setBG3Offset(0, 0);
    setSubBG3Offset(0, 0);
    showTopMessage(savedMessageID);
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    return true;
}

void ShuffleSettingsMenu::onOpen(s32 page)
{
    visiblePlanes = GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    setBG3Offset(256, 0);                   // the other pattern
    setSubBG3Offset(256, 0);
    savedMessageID = TileText::messageID;
}

ShuffleSettingsMenu::~ShuffleSettingsMenu()
{
}

ShuffleSettingsMenu::ShuffleSettingsMenu()
{
}

// ---------------------------------------------------------------- RoundCountArrow

#define ARROW_Y 98

const u8 roundArrowPictures[2] = { MENU_LEFT, MENU_RIGHT };
const u8 roundArrowX[2] = { 162, 220 };

void RoundCountArrow::draw()
{
    drawBottomPicture(menuSprites[roundArrowPictures[direction] + pressed], x, y);
}

void RoundCountArrow::slideIn()
{
    place.x = roundArrowX[direction] << 12;
    place.y = FX32(ARROW_Y);
    slideLinearlyTo(place, FX32(16));
}

void RoundCountArrow::setup(s32 direction)
{
    SlidingSprite::setup(ON_TOUCH, roundArrowX[direction] + ROUNDS_SCROLL, ARROW_Y, 12, 16);
    this->direction = direction;
    pressFrames = 2;
}

RoundCountArrow::~RoundCountArrow()
{
}

RoundCountArrow::RoundCountArrow()
{
}

// ---------------------------------------------------------------- GenreButton

const u8 genreButtonY[5] = { 18, 56, 94, 132, 170 };
const u8 genreButtonPictures[2][5] = {
    { MENU_ACTION, MENU_PUZZLE, MENU_TABLE, MENU_ONE_ON_ONE, MENU_RANDOM },
    { MENU_ACTION_DISABLED, MENU_PUZZLE_DISABLED, MENU_TABLE_DISABLED, MENU_ONE_ON_ONE_DISABLED, MENU_RANDOM_DISABLED }
};

bool GenreButton::isPressed()
{
    bool touched = isTouched(0);
    if (touched) {
        if (Net::connectedConsoleCount != 2 && genre == GENRE_ONE_ON_ONE) {
            togglePressed();
        } else {
            press();
            enabled = false;
        }
    }
    return touched;
}

void GenreButton::draw()
{
    if (Net::connectedConsoleCount != 2 && genre == GENRE_ONE_ON_ONE) {
        drawBottomPicture(menuSprites[MENU_ONE_ON_ONE_GRAY], x, y);
        return;
    }
    drawBottomPicture(menuSprites[genreButtonPictures[Wifi::isParent() ? 0 : 1][genre] + pressed], x, y);
}

bool GenreButton::isInPlace()
{
    return place.x == x << 12 && place.y == y << 12;
}

void GenreButton::slideIn()
{
    place.x = FX32(72);
    place.y = genreButtonY[genre] << 12;
    slideLinearlyTo(place, FX32(16));
}

void GenreButton::setup(s32 genre)
{
    SlidingSprite::setup(ON_TOUCH, -72, genreButtonY[genre], 56, 16);
    this->genre = genre;
    if (genre == GENRE_ONE_ON_ONE && Net::connectedConsoleCount != 2)
        pressFrames = 2;
}

GenreButton::~GenreButton()
{
}

GenreButton::GenreButton()
{
}

// ---------------------------------------------------------------- ShuffleSettingsScene

s32 ShuffleSettingsScene::onDestroy()
{
    return 1;
}

s32 ShuffleSettingsScene::onRender()
{
    if (menu.draw() != OptionsMenu::CLOSED)
        return 1;
    for (s32 i = Net::connectedConsoleCount - 1; i >= 0; i--)
        plates[i].show();
    drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + roundCount], 192 + ROUNDS_SCROLL - subBG2X, 100);
    if (Wifi::isParent()) {
        if (roundCount < MAX_ROUNDS)
            moreArrow.show();
        if (roundCount > 1)
            lessArrow.show();
    }
    for (s32 i = 0; i < 5; i++)
        genreButtons[i].show();
    if (Wifi::isParent())
        startOptions.show();
    backButton.show();
    return 1;
}

s32 ShuffleSettingsScene::onUpdate()
{
    Net::getRandom();
    if (menu.update() != OptionsMenu::CLOSED)
        return 1;
    for (s32 i = 0; i < 5; i++)
        genreButtons[i].advance();
    moreArrow.advance();
    lessArrow.advance();
    backButton.advance();
    startOptions.advance();

    switch (step) {
    case FADE_IN:
        if (currentFader->isFadedIn()) {
            timer = 30;
            step = SHOW_GENRES;
        }
        break;
    case SHOW_GENRES:
        if (timer == 0) {
            if (shownCount == 5) {
                if (genreButtons[shownCount - 1].isInPlace()) {
                    moreArrow.slideIn();
                    lessArrow.slideIn();
                    step = SHOW_ROUNDS;
                    timer = 10;
                }
            } else {
                genreButtons[shownCount].slideIn();
                shownCount++;
                timer = 4;
            }
        } else {
            timer--;
        }
        break;
    case SHOW_ROUNDS:
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                backButton.shown = true;
                startOptions.shown = true;
            }
        }
        setSubBG2Offset(subBG2X + 16, 0);
        if (subBG2X >= ROUNDS_SCROLL) {
            setSubBG2Offset(ROUNDS_SCROLL, 0);
            timer = 30;
            step = SHOW_BUTTONS;
        }
        break;
    case SHOW_BUTTONS:
        if (!backButton.isSliding())
            step = CHOOSE;
        break;
    case CHOOSE: {
        if (Wifi::isParent()) {
            if (messageTimer != 0) {
                messageTimer -= Game::vblanksPerFrame;
                if (messageTimer == 0)
                    TileText::drawMessage(MESSAGE_CHOOSE_GENRE, 0, 0, true, 0);
            } else {
                updateHelpMessages();
            }
        }
        s32 genre;
        for (genre = 0; genre < 5; genre++) {
            if (genreButtons[genre].isPressed())
                break;
        }
        if (genre < 5) {
            if (Net::connectedConsoleCount != 2 && genre == GENRE_ONE_ON_ONE) {
                setHelpMessages(MESSAGE_CHOOSE_GENRE, 5);
                if (Wifi::isParent()) {
                    TileText::drawMessage(MESSAGE_ONE_ON_ONE_NEEDS_TWO, 0, 0, true, 0);
                    messageTimer = ERROR_FRAMES;
                    Sound::playSFX(Sound::SFX_SYS_BUZZER);
                }
            } else {
                setShuffleCursor(genre == GENRE_ONE_ON_ONE ? 7 : 5);
                setMatchGenre(genre);
                setRoundCount(roundCount);
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::STAR);
                lobbyScene = SCENE_SHUFFLE;
                switchScene(SCENE_SHUFFLE, 0, GX_COLOR_WHITE);
                Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
                step = DONE;
            }
            break;
        }
        if (backButton.isPressed(0)) {
            switchScene(SCENE_MULTIPLAYER_MENU, 0, 0);
            Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
            break;
        }
        if (roundCount < MAX_ROUNDS && moreArrow.isTouched(0)) {
            roundCount++;
            moreArrow.togglePressed();
            Sound::playSFX(Sound::SFX_SYS_CURSOR);
        } else if (roundCount > 1 && lessArrow.isTouched(0)) {
            lessArrow.togglePressed();
            roundCount--;
            Sound::playSFX(Sound::SFX_SYS_CURSOR);
        }
        if (isStartPressed(0))
            menu.open(OptionsMenu::MAIN);
        break;
    }
    }
    return 1;
}

s32 ShuffleSettingsScene::onCreate()
{
    initMenuDisplay();
    G2_SetBG1Control(GX_BGCNT(0, 0, 0, 6, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 4, 0));
    G2_SetBG3Control(GX_BGCNT(1, 0, 2, 4, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
    loadBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2_GetBG3ScrPtr() + 0x800);
    loadMenuSprites();

    G2S_SetBG0Control(GX_BGCNT(0, 0, 8, 6, 0));
    G2S_SetBG1Control(GX_BGCNT(0, 0, 9, 4, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 0, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(1, 0, 2, 4, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG2CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_MESSAGE_SCREEN, G2S_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_ROUNDS_SCREEN, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2S_GetBG3ScrPtr() + 0x800);
    loadSubMenuSprites();

    u8* tiles = (u8*)G2S_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2S_GetBG0ScrPtr(), 0, 32, 32);
    tiles = (u8*)G2_GetBG1CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    if (Wifi::isParent()) {
        TileText::drawMessage(MESSAGE_CHOOSE_GENRE, 0, 0, true, 0);
        setHelpMessages(MESSAGE_CHOOSE_GENRE, 6);
    } else {
        TileText::nicknameAid = getChooser();
        TileText::drawMessage(MESSAGE_CHOOSING_GENRE, 0, 0, true, 0);
    }

    step = FADE_IN;
    shownCount = 0;
    roundCount = 4;
    resetMatch();
    setRound(0);
    messageTimer = 0;
    for (s32 i = 0; i < SHUFFLE_SIZE; i++)
        shuffledGames[i] = false;
    for (s32 i = 0; i < 5; i++)
        genreButtons[i].setup(i);
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        plates[i].setup(i, TOP_SCREEN, false);
    moreArrow.setup(RoundCountArrow::MORE);
    lessArrow.setup(RoundCountArrow::LESS);
    backButton.setup(229, 167, Wifi::isParent(), false);
    startOptions.setup(200, 8, Wifi::isParent(), false);

    G2S_SetBG0Priority(1);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    setSubBG0Offset(0, 0);
    setSubBG1Offset(0, 0);
    setSubBG2Offset(0, 0);
    setSubBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    Game::setFrameLength(1);
    menu.setup(0);
    if (Sound::currentMusic != Sound::BGM_VS_SELECT)
        Sound::playMusic(Sound::BGM_VS_SELECT);
    return 1;
}

ObjectProfile shuffleSettingsSceneProfile = {
    createShuffleSettingsScene, SCENE_SHUFFLE_SETTINGS, SCENE_SHUFFLE_SETTINGS
};

Object* createShuffleSettingsScene()
{
    return new ShuffleSettingsScene;
}

}
