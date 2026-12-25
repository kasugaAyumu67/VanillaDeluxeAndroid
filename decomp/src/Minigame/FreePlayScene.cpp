// ov130
#include "Minigame/FreePlayScene.hpp"
#include "Graphics/TileText.hpp"
#include "Math/Math.hpp"
#include "Math/Random.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameChoice.hpp"
#include "Minigame/GameGrid.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_TITLE_SCREEN 0xD801
#define FILE_MESSAGE_SCREEN 0xD808
#define FILE_GAMES_MAP 0xD80C
#define FILE_BOXES_MAP 0xD80F

#define EMPTY_ENTRY 0x3FF
#define ERROR_FRAMES 240

// Changes to the big maps, with all genres, once the first tab has come in.
class GenreMapHook : public FrameHook {
public:
    virtual bool onVBlank();
};

GenreMapHook genreMapHook;

FreePlayScene::~FreePlayScene()
{
}

// ---------------------------------------------------------------- GenreTab

GenreTab::~GenreTab()
{
}

void GenreTab::draw(bool selected)
{
    if (selected) {
        drawBottomPicture(menuSprites[genre * 2 + MENU_TAB_ACTION + 1], position.x / FX32(1), position.y / FX32(1),
                          OWN_PALETTE, 0);
        return;
    }
    if (!isChooser() || (genre == GENRE_ONE_ON_ONE && Net::connectedConsoleCount >= 3)) {
        drawBottomPicture(menuSprites[genre + MENU_TABS_DISABLED], position.x / FX32(1), position.y / FX32(1),
                          OWN_PALETTE, 0);
        return;
    }
    drawBottomPicture(menuSprites[genre * 2 + MENU_TAB_ACTION], position.x / FX32(1), position.y / FX32(1),
                      OWN_PALETTE, 0);
}

void GenreTab::update()
{
    if (delay > 0) {
        delay--;
        return;
    }
    Math::lerp(position, target, FX32(0.25), speed, FX32(0.5));
}

void GenreTab::setup(s32 genre, bool slideIn)
{
    this->genre = genre;
    speed = FX32(32);
    if (slideIn) {
        target.x = FX32(40);
        target.y = (genre * 48 + 24) << 12;
        position.x = -FX32(80);
        position.y = target.y;
        delay = genre * 3;
        return;
    }
    target.x = FX32(40);
    target.y = (genre * 48 + 24) << 12;
    position.x = target.x;
    position.y = target.y;
    delay = 0;
}

// ---------------------------------------------------------------- FreePlayMenu

void FreePlayMenu::onAnswer(s32 answer)
{
    if (answer == 0)
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
    else
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
}

void FreePlayMenu::hideBottomMessage()
{
    visiblePlanesSub &= ~(GX_PLANE_BG1 | GX_PLANE_BG2);
}

void FreePlayMenu::hideTopMessage()
{
    visiblePlanes &= ~(GX_PLANE_BG0 | GX_PLANE_BG2);
}

void FreePlayMenu::askToExit()
{
    showBottomMessage(MESSAGE_EXIT);
}

void FreePlayMenu::showBottomMessage(s16 messageID)
{
    u8* tiles = (u8*)G2S_GetBG1CharPtr();
    TileText::setup(tiles, 0, 0, (u16*)G2S_GetBG1ScrPtr(), SCREEN_ENTRY(4, 4), 24, 4);
    TileText::drawMessage(messageID, 0, 0, true, 0);
    visiblePlanesSub |= GX_PLANE_BG1 | GX_PLANE_BG2;
}

void FreePlayMenu::showTopMessage(s16 messageID)
{
    u8* tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setup(tiles, 0, 0, (u16*)G2_GetBG0ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    TileText::drawMessage(messageID, 0, 0, true, 0);
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2;
}

bool FreePlayMenu::onClose(s32 page)
{
    if (page == QUESTION && answer == 0)
        return false;                   // the scene ends
    G2S_SetBG2Control(GX_BGCNT(savedBG2Control >> 14, savedBG2Control & GX_BGCNT_256_COLORS,
                               savedBG2Control >> 8 & 0x1F, savedBG2Control >> 2 & 0xF, 0));
    setBG3Offset(0, 0);
    setSubBG3Offset(0, 0);
    setSubBG2Offset(savedBG2X, savedBG2Y);
    showTopMessage(savedMessageID);
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    return true;
}

void FreePlayMenu::onOpen(s32 page)
{
    visiblePlanes = GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    savedBG2Control = REG_DB_BG2CNT;
    // The box for the message is two maps further on.
    G2S_SetBG2Control(GX_BGCNT(0, savedBG2Control & GX_BGCNT_256_COLORS, (savedBG2Control >> 8 & 0x1F) + 2,
                               savedBG2Control >> 2 & 0xF, 0));
    setBG3Offset(256, 0);                       // the other pattern
    setSubBG3Offset(256, 0);
    savedBG2X = subBG2X;
    savedBG2Y = subBG2Y;
    setSubBG2Offset(0, 0);
    savedMessageID = TileText::messageID;
}

FreePlayMenu::~FreePlayMenu()
{
}

FreePlayMenu::FreePlayMenu()
{
}

// ---------------------------------------------------------------- FreePlayScene

void FreePlayScene::updateBackButton()
{
    if (backButton.isPressed(getChooser())) {
        menu.open(OptionsMenu::QUESTION);
        menu.askToExit();
        exiting = true;
    }
}

void FreePlayScene::updateGames()
{
    if (!currentFader->isFadedIn() || leaving)
        return;
    if (multiplayerTab == GENRE_ONE_ON_ONE && Net::connectedConsoleCount >= 3) {
        if (Touch::isPressed(Touch::consoles[getChooser()]))
            wrongTouch = true;
        return;
    }
    s32 game = -1;
    if (Touch::isPressed(Touch::consoles[getChooser()])) {
        for (s32 row = 0; row < 3; row++) {
            s32 top = GRID_TOP + row * GRID_CELL;
            for (s32 column = 0; column < 3; column++) {
                s32 left = GRID_LEFT + column * GRID_CELL;
                if (Touch::consoles[getChooser()].x >= left && Touch::consoles[getChooser()].x < left + GRID_ICON
                    && Touch::consoles[getChooser()].y >= top && Touch::consoles[getChooser()].y < top + GRID_ICON) {
                    if (row * 3 + column >= gamesPerGenre[multiplayerTab])
                        return;
                    game = multiplayerTab * GAMES_PER_GENRE + row * 3 + column;
                    break;
                }
            }
            if (game >= 0)
                break;
        }
    }
    if (game < 0)
        return;
    chooseMultiplayerGame(game);
    markIcon(game);
    Sound::playSFX(Sound::SFX_SYS_DECIDE);
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    switchScene(SCENE_GAME_INTRO, 0, 0);
    Sound::stopMusic(30);
    leaving = true;
    shapeFadeStarted = true;
}

static inline bool isTabTouched(s32 genre)
{
    return Touch::consoles[getChooser()].x >= 0 && Touch::consoles[getChooser()].x <= TAB_RIGHT
        && Touch::consoles[getChooser()].y >= TAB_TOP(genre) && Touch::consoles[getChooser()].y <= TAB_BOTTOM(genre);
}

void FreePlayScene::updateTabs()
{
    if (!currentFader->isFadedIn() || leaving)
        return;
    if (tabTimer > 0) {
        tabTimer--;
        if (tabTimer == 0 && tabCursor != multiplayerTab) {
            multiplayerTab = tabCursor;
            showTab();
            drawTabMessage(multiplayerTab);
            tabTouched = true;
            tabTimer = TAB_FRAMES;
        }
    }
    if (Touch::isPressed(Touch::consoles[getChooser()])
        || (tabTimer <= 0 && Touch::consoles[getChooser()].down)) {
        for (s32 genre = 0; genre < GENRE_COUNT; genre++) {
            if (!isTabTouched(genre))
                continue;
            if (genre == GENRE_ONE_ON_ONE && Net::connectedConsoleCount >= 3) {
                if (Touch::isPressed(Touch::consoles[getChooser()])) {
                    drawTabMessage(genre);
                    messageTimer = ERROR_FRAMES;
                    Sound::playSFX(Sound::SFX_SYS_BUZZER);
                }
            } else if (multiplayerTab == genre) {
                tabTouched = true;
                drawTabMessage(multiplayerTab);
            } else {
                multiplayerTab = genre;
                tabCursor = genre;
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
                showTab();
                drawTabMessage(multiplayerTab);
                tabTouched = true;
                tabTimer = TAB_FRAMES;
            }
        }
    } else if (tabTimer > 0 && Touch::consoles[getChooser()].down) {
        for (s32 genre = 0; genre < GENRE_COUNT; genre++) {
            if (genre == GENRE_ONE_ON_ONE && Net::connectedConsoleCount >= 3)
                continue;
            if (isTabTouched(genre) && tabCursor != genre) {
                tabCursor = genre;
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
                tabTimer = TAB_FRAMES;
            }
        }
    }
}

void FreePlayScene::updateExit()
{
    if (leaving == true || menu.update() != OptionsMenu::CLOSED)
        return;
    if (menu.answer == 0) {
        setDefaultFader();
        switchScene(SCENE_MULTIPLAYER_MENU, 0, 0);
        Sound::stopMusic(30);
        leaving = true;
        return;
    }
    backButton.pressed = false;
    if (backButton.trigger > TouchSprite::NEVER)
        backButton.enabled = true;
    exiting = false;
}

void FreePlayScene::updateMenu()
{
    if (menu.update() == OptionsMenu::CLOSED) {
        menuOpen = false;
        restorePalettes();
    }
}

void FreePlayScene::restorePalettes()
{
    GX_LoadBGPltt(savedPalette, 0, PALETTE_SIZE);
    GXS_LoadBGPltt(savedSubPalette, 0, PALETTE_SIZE);
}

void FreePlayScene::savePalettes()
{
    MIi_CpuCopy32((void*)GX_PLTT, savedPalette, PALETTE_SIZE);
    MIi_CpuCopy32((void*)GXS_PLTT, savedSubPalette, PALETTE_SIZE);
    Game::flushDataCache(savedPalette, 2 * PALETTE_SIZE);
}

void FreePlayScene::loadMenuPalette()
{
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
}

void FreePlayScene::loadTabPalettes()
{
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GXS_LoadBGPltt(palette, 0, ICON_PALETTE * 32);
    FS::unloadFile(palette);
    u8* colors = loadIconColors(multiplayerTab);
    for (s32 i = 0; i < 8; i++)
        GXS_LoadBGPltt(colors + i * 2 * 32, (i + ICON_PALETTE) * 32, 32);
    FS::unloadFile(colors);
}

}

void Minigame::FreePlayScene::unusedUpdate()
{
}

namespace Minigame {

void FreePlayScene::drawTabMessage(s32 genre)
{
    messageTimer = 0;
    s32 messageID = -1;
    if (!isChooser())
        return;
    if (genre == GENRE_ONE_ON_ONE && Net::connectedConsoleCount >= 3) {
        messageID = MESSAGE_ONE_ON_ONE_NEEDS_TWO;
    } else {
        switch (genre) {
        case GENRE_ACTION:
            messageID = MESSAGE_ABOUT_ACTION;
            break;
        case GENRE_PUZZLE:
            messageID = MESSAGE_ABOUT_PUZZLE;
            break;
        case GENRE_TABLE:
            messageID = MESSAGE_ABOUT_TABLE;
            break;
        case GENRE_ONE_ON_ONE:
            messageID = MESSAGE_ABOUT_ONE_ON_ONE;
            break;
        }
    }
    if (messageID >= 0)
        TileText::drawMessage(messageID, 0, 0, true, 0);
}

void FreePlayScene::onCleanupResources()
{
}

void FreePlayScene::drawMenu()
{
    menu.draw();
}

void FreePlayScene::drawTabs()
{
    for (s32 i = Net::connectedConsoleCount - 1; i >= 0; i--)
        plates[playersByPlace[(u8)i]].show();
    for (s32 i = 0; i < GENRE_COUNT; i++)
        tabs[i].draw(i == tabCursor);
    backButton.show();
    startOptions.show();
}

void FreePlayScene::drawExit()
{
    menu.draw();
}

bool GenreMapHook::onVBlank()
{
    G2S_SetBG0Control(GX_BGCNT(3, 0, 8, 6, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 4, 2, 0));
    return true;
}

s32 FreePlayScene::onRender()
{
    if (exiting == true)
        drawExit();
    else if (menuOpen == true)
        drawMenu();
    else
        drawTabs();
    return 1;
}

// The boxes for eight games are next to those for six.
static inline void showBoxes()
{
    if (gamesPerGenre[multiplayerTab] == 6)
        setSubBG2Offset(0, 0);
    else
        setSubBG2Offset(256, 0);
}

s32 FreePlayScene::onUpdate()
{
    if (!currentFader->isFadedIn())
        return 1;

    switch (step) {
    case TABS_COMING:
        for (s32 i = 0; i < GENRE_COUNT; i++)
            tabs[i].update();
        if (tabs[3].position.sub(tabs[3].target).magnitudeSquared() == 0) {
            backButton.shown = true;
            startOptions.shown = true;
            step = GAMES_COMING;
        }
        return 1;
    case GAMES_COMING:
        backButton.advance();
        startOptions.advance();
        Math::lerp(scroll, scrollTarget, FX32(0.25), FX32(32), FX32(0.5));
        if (!backButton.isSliding() && !startOptions.isSliding() && scroll.x == scrollTarget.x) {
            step = MAPS_CHANGED;
            setSubBG0Offset(mapX, mapY);
            showBoxes();
            frameHook = &genreMapHook;
        } else {
            setSubBG0Offset(scroll.x / FX32(1), 0);
            setSubBG2Offset(scroll.x / FX32(1), 0);
        }
        return 1;
    case MAPS_CHANGED:
        frameHook = NULL;
        step = READY;
        return 1;
    case READY:
    default:
        backButton.advance();
        startOptions.advance();
        if (exiting == true) {
            updateExit();
            return 1;
        }
        break;
    }

    if (menuOpen == true) {
        updateMenu();
    } else if (!leaving && isStartPressed(getChooser())) {
        menuOpen = true;
        savePalettes();
        loadMenuPalette();
        menu.open(OptionsMenu::MAIN);
    } else {
        tabTouched = false;
        wrongTouch = false;
        if (messageTimer > 0) {
            messageTimer--;
            if (messageTimer == 0)
                drawTabMessage(multiplayerTab);
        }
        if (Input::getFirstConsoleKeysPressed(NULL, 0xFFFF)) {
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
        } else {
            for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
                if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED) && i != getChooser()
                    && Touch::isPressed(Touch::consoles[i])) {
                    Sound::playSFX(Sound::SFX_SYS_BUZZER);
                    break;
                }
            }
        }
        random.update();
        Net::getRandom();
        unusedUpdate();
        updateTabs();
        updateGames();
        updateBackButton();
        if (!tabTouched && wrongTouch == true)
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
    }
    return 1;
}

s32 FreePlayScene::onDestroy()
{
    return 1;
}

void FreePlayScene::markIcon(s32 game)
{
    u8* colors = loadIconColors(multiplayerTab);
    s32 icon = game % GAMES_PER_GENRE;
    GXS_LoadBGPltt(colors + icon * 2 * 32 + 32, (icon + ICON_PALETTE) * 32, 32);
    FS::unloadFile(colors);
}

void FreePlayScene::showTab()
{
    updateMapPosition();
    setSubBG0Offset(mapX, mapY);
    showBoxes();
    loadTabPalettes();
}

void FreePlayScene::updateMapPosition()
{
    switch (multiplayerTab) {
    case GENRE_ACTION:
        mapX = 0;
        mapY = 0;
        break;
    case GENRE_PUZZLE:
        mapX = 256;
        mapY = 0;
        break;
    case GENRE_TABLE:
        mapX = 0;
        mapY = 256;
        break;
    case GENRE_ONE_ON_ONE:
        mapX = 256;
        mapY = 256;
        break;
    }
}

s32 FreePlayScene::onCreate()
{
    noSubScreenWindows = false;
    disable3D();
    visiblePlanes = 0;
    visiblePlanesSub = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    disableVRAMBanks();
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetDispSelect(true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_DispOn();
    GXS_DispOn();
    updateMapPosition();

    G2_SetBG0Priority(0);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0, 4, 0));
    G2_BG0Mosaic(false);
    G2_SetBG0Offset(0, 0);
    setBG0Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2Control(GX_BGCNT(0, 0, 2, 2, 0));
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    setBG2Offset(0, 0);
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(1, 0, 4, 2, 0));
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    setBG3Offset(0, 0);
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GX_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2_GetBG3ScrPtr() + 0x800);
    FS::loadFileLZ77(FILE_MENU_SPRITE_TILES, (void*)GX_VRAM_OBJ);
    palette = FS::loadExtFile(FILE_MENU_SPRITE_PALETTE);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);

    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(GX_BGCNT(3, 0, 8, 6, 0));
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(mapX, 0);
    setSubBG0Offset(mapX, 0);
    G2S_SetBG1Priority(0);
    G2S_SetBG1Control(GX_BGCNT(0, 0, 2, 4, 0));
    G2S_BG1Mosaic(false);
    setSubBG1Offset(0, 0);
    G2S_SetBG2Priority(0);
    G2S_SetBG2Control(GX_BGCNT(1, 0, 4, 2, 0));
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(mapX, mapY);
    setSubBG2Offset(mapX, mapY);
    G2S_SetBG3Priority(3);
    G2S_SetBG3Control(GX_BGCNT(1, 0, 14, 2, 0));
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    setSubBG3Offset(0, 0);
    FS::loadFileLZ77(FILE_GAME_ICONS_TILES, G2S_GetBG0CharPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_GAMES_MAP, G2S_GetBG0ScrPtr());
    FS::loadFileLZ77(FILE_BOXES_MAP, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2S_GetBG3ScrPtr() + 0x800);
    FS::loadFileLZ77(FILE_MESSAGE_SCREEN, (u8*)G2S_GetBG2ScrPtr() + 0x1000);
    FS::loadFileLZ77(FILE_MENU_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    palette = FS::loadExtFile(FILE_MENU_SPRITE_PALETTE);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);

    u8* tiles = (u8*)G2S_GetBG1CharPtr();
    TileText::setupScreen(tiles, 0, 0, (u16*)G2S_GetBG1ScrPtr(), 0, 32, 32);
    tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 0, (u16*)G2_GetBG0ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    if (isChooser()) {
        TileText::drawMessage(MESSAGE_CHOOSE_GAME, 0, 0, true, 0);
    } else {
        TileText::nicknameAid = getChooser();
        TileText::drawMessage(MESSAGE_CHOOSING_GAME, 0, 0, true, 0);
    }
    messageTimer = ROTATING_MESSAGE_FRAMES;
    showTab();
    for (s32 i = 0; i < GENRE_COUNT; i++)
        tabs[i].setup(i, true);

    // While they come in, the games and boxes of the first tab are in smaller maps, on the right of an empty screen.
    u8* games = (u8*)G2S_GetBG0ScrPtr();
    u8* boxes = (u8*)G2S_GetBG2ScrPtr();
    G2S_SetBG0Control(GX_BGCNT(1, 0, 0, 6, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 12, 2, 0));
    MIi_CpuCopy16(games + multiplayerTab * 0x800, (u8*)G2S_GetBG0ScrPtr() + 0x800, 0x800);
    if (gamesPerGenre[multiplayerTab] == 6)
        MIi_CpuCopy16(boxes, (u8*)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    else
        MIi_CpuCopy16(boxes + 0x800, (u8*)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG0ScrPtr(), 0x800);
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG2ScrPtr(), 0x800);

    menu.setup(getChooser());
    u8 round = getRound();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        plates[i].setup(i, TOP_SCREEN, round);
    round++;
    setRound(round);
    step = TABS_COMING;
    scroll.x = 0;
    scroll.y = 0;
    scrollTarget.x = FX32(256);
    scrollTarget.y = 0;
    setSubBG0Offset(scroll.x / FX32(1), 0);
    setSubBG2Offset(scroll.x / FX32(1), 0);
    tabTimer = 0;
    tabCursor = multiplayerTab;
    leaving = false;
    Game::setFrameLength(1);
    shapeFadeStarted = false;
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    if (Sound::currentMusic != Sound::BGM_VS_SELECT)
        Sound::playMusic(Sound::BGM_VS_SELECT);
    menuOpen = false;
    tabTouched = false;
    wrongTouch = false;
    exiting = false;
    backButton.setup(232, 170, isChooser(), false);
    startOptions.setup(200, 8, isChooser(), false);
    return 1;
}

ObjectProfile freePlaySceneProfile = { createFreePlayScene, SCENE_FREE_PLAY, SCENE_FREE_PLAY };

Object* createFreePlayScene()
{
    return new FreePlayScene;
}

GenreTab::GenreTab()
{
}

}
