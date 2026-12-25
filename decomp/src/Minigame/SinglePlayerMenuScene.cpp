// ov126
#include "Minigame/SinglePlayerMenuScene.hpp"
#include "Graphics/TileText.hpp"
#include "Math/Math.hpp"
#include "Math/Random.hpp"
#include "Minigame/GameGrid.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Message.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/SoftReset.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_MESSAGE_SCREEN 0xD809
#define FILE_TITLE_SCREEN 0xD801
#define FILE_GAMES_MAP 0xD80D
#define FILE_BOXES_MAP 0xD810

#define EMPTY_ENTRY 0x3FF
#define SAVING_FRAMES 60
#define FLAG_MENU_VISITED 0x80000000    // MinigameSave::flags: the first time the scores are written anew

#define TWO_ROWS 5                      // games of a genre; the only other number is 3
#define TOP_OF_TWO_ROWS 48
#define TOP_OF_ONE_ROW 72

extern const s32 gamesPerSingleGenre[GENRE_COUNT] = { 5, 5, 3, 5 };
// The palettes of the icons, in the order of the games in singleGames; -1, -2: no game.
extern const s32 singleGameIcons[GENRE_COUNT][GAMES_PER_GENRE] = {
    { 0, 1, 2, 3, 4, -1, -2, -1, 0 },
    { 0, 1, 2, 3, 5, -1, -2, -1, 0 },
    { 1, 2, 6, -1, -1, -1, -2, -1, 0 },
    { 0, 1, 2, 3, 5, -1, -2, -1, 0 }
};

extern SinglePlayerMenuHook singlePlayerMenuHook;

SinglePlayerMenuScene::~SinglePlayerMenuScene()
{
}

// ---------------------------------------------------------------- SingleGenreTab

SingleGenreTab::~SingleGenreTab()
{
}

SinglePlayerMenu::~SinglePlayerMenu()
{
}

void SingleGenreTab::draw(bool selected)
{
    s32 picture = genre;
    if (picture == GENRE_ONE_ON_ONE)
        picture = (MENU_TAB_VARIETY - MENU_TAB_ACTION) / 2;
    if (selected) {
        drawBottomPicture(menuSprites[picture * 2 + MENU_TAB_ACTION + 1], position.x / FX32(1), position.y / FX32(1),
                          OWN_PALETTE, 0);
        return;
    }
    drawBottomPicture(menuSprites[picture * 2 + MENU_TAB_ACTION], position.x / FX32(1), position.y / FX32(1),
                      OWN_PALETTE, 0);
}

void SingleGenreTab::update()
{
    if (delay > 0) {
        delay--;
        return;
    }
    Math::lerp(position, target, FX32(0.25), speed, FX32(0.5));
}

void SingleGenreTab::setup(s32 genre, bool slideIn)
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

// ---------------------------------------------------------------- the options

bool SinglePlayerMenu::onClose(s32 page)
{
    SavedScreenMenu::onClose(page);
    singlePlayerMenuHook.setRequest(SinglePlayerMenuHook::CLOSE_WITH_PALETTES);
    singlePlayerMenuOpen = false;
    return true;
}

void SinglePlayerMenu::onOpen(s32 page)
{
    SavedScreenMenu::onOpen(page);
    singlePlayerMenuHook.setRequest(SinglePlayerMenuHook::OPEN_WITH_PALETTES);
    singlePlayerMenuOpen = true;
}

void SavedScreenMenu::hideBottomMessage()
{
    visiblePlanesSub &= ~(GX_PLANE_BG1 | GX_PLANE_BG2);
}

void SavedScreenMenu::hideTopMessage()
{
    visiblePlanes &= ~(GX_PLANE_BG0 | GX_PLANE_BG2);
}

void SavedScreenMenu::showBottomMessage(s16 messageID)
{
    u16 entry = messageID == MESSAGE_PICTOCHAT ? SCREEN_ENTRY(0, 3) : SCREEN_ENTRY(0, 4);
    u8* tiles = (u8*)G2S_GetBG1CharPtr();
    TileText::setup(tiles, 0, 0, (u16*)G2S_GetBG1ScrPtr(), 0, 32, 32);
    TileText::drawMessage(messageID, 0, entry, true, 0);
    visiblePlanesSub |= GX_PLANE_BG1 | GX_PLANE_BG2;
}

void SavedScreenMenu::showTopMessage(s16 messageID)
{
    u8* tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setup(tiles, 0, 0, (u16*)G2_GetBG0ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    TileText::drawMessage(messageID, 0, 0, true, 0);
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2;
}

bool SavedScreenMenu::onClose(s32 page)
{
    singlePlayerMenuHook.setRequest(SinglePlayerMenuHook::CLOSE);
    setBG2Offset(savedBG2X, savedBG2Y);
    setBG3Offset(savedBG3X, savedBG3Y);
    setSubBG2Offset(savedSubBG2X, savedSubBG2Y);
    setSubBG3Offset(savedSubBG3X, savedSubBG3Y);
    showBottomMessage(savedMessageID);
    showTopMessage(savedMessageID);
    visiblePlanes = savedPlanes;
    visiblePlanesSub = savedSubPlanes;
    return true;
}

void SavedScreenMenu::onOpen(s32 page)
{
    savedPlanes = visiblePlanes;
    savedSubPlanes = visiblePlanesSub;
    visiblePlanes = GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    singlePlayerMenuHook.setRequest(SinglePlayerMenuHook::OPEN);
    savedBG2X = bg2X;
    savedBG2Y = bg2Y;
    savedBG3X = bg3X;
    savedBG3Y = bg3Y;
    savedSubBG2X = subBG2X;
    savedSubBG2Y = subBG2Y;
    savedSubBG3X = subBG3X;
    savedSubBG3Y = subBG3Y;
    setBG2Offset(256, 0);                       // the box without a message, and the other pattern
    setBG3Offset(256, 0);
    setSubBG2Offset(0, 0);
    setSubBG3Offset(256, 0);
    savedMessageID = TileText::messageID;
}

SavedScreenMenu::~SavedScreenMenu()
{
}

SavedScreenMenu::SavedScreenMenu()
{
}

// ---------------------------------------------------------------- SinglePlayerMenuScene

void SinglePlayerMenuScene::saveScores()
{
    if (scoresChanged == true && currentFader->isFadedIn()) {
        App::sleepControl = (App::SleepControl)(App::sleepControl | App::WRITING_SAVE);
        TileText::drawMessage(MESSAGE_SAVING, 0, 0, true, 0);
        bool saved = Save::writeMGSave(&Save::minigameSave);
        scoresChanged = false;
        if (saved)
            savingTimer = SAVING_FRAMES;
        if (!saved)
            stopWithMessage(MESSAGE_WRITE_ERROR, 4, false);
    }
}

}

void Minigame::SinglePlayerMenuScene::unusedLeave()
{
}

namespace Minigame {

void SinglePlayerMenuScene::updateBackButton()
{
    if (backButton.isPressed(-1)) {
        setDefaultFader();
        switchScene(SCENE_FIRST, 0, 0);
        Sound::stopMusic(30);
        leaving = true;
    }
}

void SinglePlayerMenuScene::updateGames()
{
    if (!currentFader->isFadedIn() || leaving)
        return;
    s32 game = -1;
    if (Touch::isPressed(Touch::consoles[0])) {
        for (s32 row = 0; row < 3; row++) {
            for (s32 column = 0; column < 3; column++) {
                s32 left = GRID_LEFT + column * GRID_CELL;
                s32 top = (gamesPerSingleGenre[singlePlayerTab] == TWO_ROWS ? TOP_OF_TWO_ROWS : TOP_OF_ONE_ROW)
                        + row * GRID_CELL;
                if (Touch::consoles[0].x >= left && Touch::consoles[0].x < left + GRID_ICON
                    && Touch::consoles[0].y >= top && Touch::consoles[0].y < top + GRID_ICON) {
                    if (row * 3 + column >= gamesPerSingleGenre[singlePlayerTab])
                        return;
                    game = singlePlayerTab * GAMES_PER_GENRE + row * 3 + column;
                }
            }
        }
    }
    if (game < 0)
        return;
    singleGameIndex = game;
    singleGame = singleGames[game];
    gameTitle = singleGame.title;
    gameRecordKind = singleGame.recordKind;
    gameRecordID = singleGame.recordID;
    gameHelp = singleGame.help;
    switchScene(SCENE_GAME_INTRO, 0, 0);
    markIcon(game);
    Sound::playSFX(Sound::SFX_SYS_DECIDE);
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    Sound::stopMusic(30);
    leaving = true;
    shapeFadeStarted = true;
}

static inline bool isTabTouched(s32 genre)
{
    return Touch::consoles[0].x >= 0 && Touch::consoles[0].x <= TAB_RIGHT
        && Touch::consoles[0].y >= TAB_TOP(genre) && Touch::consoles[0].y <= TAB_BOTTOM(genre);
}

void SinglePlayerMenuScene::updateTabs()
{
    if (!currentFader->isFadedIn() || leaving)
        return;
    if (tabTimer > 0) {
        tabTimer--;
        if (tabTimer == 0 && tabCursor != singlePlayerTab) {
            singlePlayerTab = tabCursor;
            showTab();
            drawTabMessage(singlePlayerTab);
            tabTimer = TAB_FRAMES;
        }
    }
    if (Touch::isPressed(Touch::consoles[0]) || (tabTimer <= 0 && Touch::consoles[0].down)) {
        for (s32 genre = 0; genre < GENRE_COUNT; genre++) {
            if (singlePlayerTab != genre && isTabTouched(genre)) {
                singlePlayerTab = genre;
                tabCursor = genre;
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
                showTab();
                drawTabMessage(singlePlayerTab);
                tabTimer = TAB_FRAMES;
            }
        }
    } else if (tabTimer > 0 && Touch::consoles[0].down) {
        for (s32 genre = 0; genre < GENRE_COUNT; genre++) {
            if (tabCursor != genre && isTabTouched(genre)) {
                tabCursor = genre;
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
                tabTimer = TAB_FRAMES;
            }
        }
    }
}

void SinglePlayerMenuScene::updateMenu()
{
    if (menu.update() == OptionsMenu::CLOSED)
        menuOpen = false;
}

// loadIconColors with other pictures on the last tab.
static inline u8* loadSingleIconColors(s32 tab)
{
    void* file;
    switch (tab) {
    case GENRE_ACTION:
        file = FS::loadExtFile(FILE_GAME_ICONS_ACTION_PALETTE);
        break;
    case GENRE_PUZZLE:
        file = FS::loadExtFile(FILE_GAME_ICONS_PUZZLE_PALETTE);
        break;
    case GENRE_TABLE:
        file = FS::loadExtFile(FILE_GAME_ICONS_TABLE_PALETTE);
        break;
    default:
        file = FS::loadExtFile(FILE_GAME_ICONS_VARIETY_PALETTE);
        break;
    }
    Game::flushDataCache(file, PALETTE_SIZE);
    return (u8*)file;
}

void SinglePlayerMenuScene::loadTabPalettes()
{
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    Game::flushDataCache(palette, PALETTE_SIZE);
    GXS_LoadBGPltt(palette, 0, ICON_PALETTE * 32);
    FS::unloadFile(palette);
    u8* colors = loadSingleIconColors(singlePlayerTab);
    for (s32 i = 0; i < 8; i++)
        GXS_LoadBGPltt(colors + i * 2 * 32, (i + ICON_PALETTE) * 32, 32);
    FS::unloadFile(colors);
}

}

void Minigame::SinglePlayerMenuScene::unusedUpdate()
{
}

namespace Minigame {

void SinglePlayerMenuScene::drawTabMessage(s32 genre)
{
    messageTimer = 0;
    s32 messageID = -1;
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
        messageID = MESSAGE_ABOUT_VARIETY;
        break;
    }
    if (messageID >= 0)
        TileText::drawMessage(messageID, 0, 0, true, 0);
}

void SinglePlayerMenuScene::onCleanupResources()
{
}

void SinglePlayerMenuScene::drawMenu()
{
    menu.draw();
}

void SinglePlayerMenuScene::drawTabs()
{
    for (s32 i = 0; i < GENRE_COUNT; i++)
        tabs[i].draw(i == tabCursor);
    backButton.show();
    startOptions.show();
}

// ---------------------------------------------------------------- SinglePlayerMenuHook

bool SinglePlayerMenuHook::onVBlank()
{
    if (bigMaps) {
        G2S_SetBG0Control(GX_BGCNT(3, 0, 8, 6, 0));
        G2S_SetBG2Control(GX_BGCNT(1, 0, 4, 2, 0));
        bigMaps = false;
    }
    return true;
}

bool SinglePlayerMenuHook::commitFrame()
{
    switch (request) {
    case OPEN_WITH_PALETTES:
        savePalettes();
        showMenuPalette();
        // fall through
    case OPEN:
        savedBG2Control = REG_DB_BG2CNT;
        // The box for the message.
        G2S_SetBG2Control(GX_BGCNT(0, savedBG2Control & GX_BGCNT_256_COLORS, 6, savedBG2Control >> 2 & 0xF, 0));
        break;
    case CLOSE_WITH_PALETTES:
        restorePalettes();
        // fall through
    case CLOSE:
        G2S_SetBG2Control(GX_BGCNT(savedBG2Control >> 14, savedBG2Control & GX_BGCNT_256_COLORS,
                                   savedBG2Control >> 8 & 0x1F, savedBG2Control >> 2 & 0xF, 0));
        break;
    }
    request = NONE;
    return true;
}

void SinglePlayerMenuHook::setRequest(s32 request)
{
    this->request = request;
    if (request == OPEN_WITH_PALETTES) {
        if (menuPalette != NULL)
            FS::unloadFile(menuPalette);
        menuPalette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    }
}

void SinglePlayerMenuHook::restorePalettes()
{
    GX_LoadBGPltt(savedPalette, 0, PALETTE_SIZE);
    GXS_LoadBGPltt(savedSubPalette, 0, PALETTE_SIZE);
}

void SinglePlayerMenuHook::savePalettes()
{
    MIi_CpuCopy32((void*)GX_PLTT, savedPalette, PALETTE_SIZE);
    MIi_CpuCopy32((void*)GXS_PLTT, savedSubPalette, PALETTE_SIZE);
    Game::flushDataCache(savedPalette, 2 * PALETTE_SIZE);
}

void SinglePlayerMenuHook::unloadMenuPalette()
{
    if (menuPalette != NULL) {
        FS::unloadFile(menuPalette);
        menuPalette = NULL;
    }
}

void SinglePlayerMenuHook::showMenuPalette()
{
    if (menuPalette != NULL)
        GXS_LoadBGPltt(menuPalette, 0, PALETTE_SIZE);
}

SinglePlayerMenuHook::~SinglePlayerMenuHook()
{
    unloadMenuPalette();
}

SinglePlayerMenuHook::SinglePlayerMenuHook()
{
    menuPalette = NULL;
    request = NONE;
    bigMaps = false;
}

SinglePlayerMenuHook singlePlayerMenuHook;

// ---------------------------------------------------------------- SinglePlayerMenuScene again

s32 SinglePlayerMenuScene::onRender()
{
    if (menuOpen == true)
        drawMenu();
    else
        drawTabs();
    return 1;
}

// The boxes for three games are next to those for five.
static inline void showBoxes()
{
    if (gamesPerSingleGenre[singlePlayerTab] == TWO_ROWS)
        setSubBG2Offset(0, 0);
    else
        setSubBG2Offset(256, 0);
}

s32 SinglePlayerMenuScene::onUpdate()
{
    if (!currentFader->isFadedIn())
        return 1;
    if (scoresChanged == true) {
        saveScores();
        return 1;
    }
    if (savingTimer > 0) {
        savingTimer--;
        if (savingTimer == 0) {
            TileText::drawMessage(MESSAGE_CHOOSE_GENRE_AND_GAME, 0, 0, true, 0);
            SoftReset::disabled = false;
            App::sleepControl = (App::SleepControl)(App::sleepControl & ~App::WRITING_SAVE);
        }
    }
    if (menuOpen == true) {
        updateMenu();
        return 1;
    }

    switch (step) {
    case TABS_COMING:
        for (s32 i = 0; i < GENRE_COUNT; i++)
            tabs[i].update();
        if (tabs[3].position.sub(tabs[3].target).magnitudeSquared() == 0) {
            step = GAMES_COMING;
            backButton.shown = true;
            startOptions.shown = true;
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
            singlePlayerMenuHook.bigMaps = true;
        } else {
            setSubBG0Offset(scroll.x / FX32(1), 0);
            setSubBG2Offset(scroll.x / FX32(1), 0);
        }
        return 1;
    case MAPS_CHANGED:
        step = READY;
        return 1;
    case READY:
    default:
        backButton.advance();
        startOptions.advance();
        if (!leaving && isStartPressed(0)) {
            menuOpen = true;
            menu.open(OptionsMenu::MAIN);
            return 1;
        }
        break;
    }

    if (messageTimer > 0) {
        messageTimer--;
        if (messageTimer == 0)
            drawTabMessage(singlePlayerTab);
    }
    if (Input::getPressedKeys(Input::localConsoleID))
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
    random.update();
    Net::getRandom();
    unusedUpdate();
    updateTabs();
    updateGames();
    updateBackButton();
    return 1;
}

void SinglePlayerMenuScene::markIcon(s32 game)
{
    s32 tab = game / GAMES_PER_GENRE;
    u8* colors = loadSingleIconColors(tab);
    s32 icon = singleGameIcons[tab][game % GAMES_PER_GENRE];
    GXS_LoadBGPltt(colors + icon * 2 * 32 + 32, (icon + ICON_PALETTE) * 32, 32);
    FS::unloadFile(colors);
}

void SinglePlayerMenuScene::showTab()
{
    updateMapPosition();
    setSubBG0Offset(mapX, mapY);
    showBoxes();
    loadTabPalettes();
}

void SinglePlayerMenuScene::updateMapPosition()
{
    switch (singlePlayerTab) {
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

s32 SinglePlayerMenuScene::onCreate()
{
    FS::Archive::loadMinigameArchives();
    FS::Archive::mountBack(FS::Archive::ARCHIVE_MG_COMMON, NULL);
    noSubScreenWindows = false;
    Sound::loadGroup(Sound::GROUP_MINIGAME, false);
    disable3D();
    if (!(Save::minigameSave.flags & FLAG_MENU_VISITED)) {
        writeDefaultScores();
        scoresChanged = true;
        Save::minigameSave.flags |= FLAG_MENU_VISITED;
    }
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
    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BGCNT(0, 0, 1, 2, 0));
    G2_BG1Mosaic(false);
    G2_SetBG1Priority(0);
    setBG1Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2Control(GX_BGCNT(1, 0, 2, 2, 0));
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
    FS::loadFileLZ77(FILE_MENU_TITLE_MESSAGE, G2_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_MENU_TITLE_BOX, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_TITLE_SCREEN, (u8*)G2_GetBG2ScrPtr() + 0x800);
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
    TileText::drawMessage(MESSAGE_CHOOSE_GENRE_AND_GAME, 0, 0, true, 0);
    messageTimer = ROTATING_MESSAGE_FRAMES;
    for (s32 i = 0; i < GENRE_COUNT; i++)
        tabs[i].setup(i, true);

    // While they come in, the games and boxes of the first tab are in smaller maps, on the right of an empty screen.
    u8* games = (u8*)G2S_GetBG0ScrPtr();
    u8* boxes = (u8*)G2S_GetBG2ScrPtr();
    G2S_SetBG0Control(GX_BGCNT(1, 0, 0, 6, 0));
    G2S_SetBG2Control(GX_BGCNT(1, 0, 12, 2, 0));
    MIi_CpuCopy16(games + singlePlayerTab * 0x800, (u8*)G2S_GetBG0ScrPtr() + 0x800, 0x800);
    if (gamesPerSingleGenre[singlePlayerTab] == TWO_ROWS)
        MIi_CpuCopy16(boxes, (u8*)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    else
        MIi_CpuCopy16(boxes + 0x800, (u8*)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG0ScrPtr(), 0x800);
    MIi_CpuClear16(EMPTY_ENTRY, G2S_GetBG2ScrPtr(), 0x800);
    showTab();

    menu.setup(Net::localAid);
    step = TABS_COMING;
    scroll.x = 0;
    scroll.y = 0;
    scrollTarget.x = FX32(256);
    scrollTarget.y = 0;
    setSubBG0Offset(scroll.x / FX32(1), 0);
    setSubBG2Offset(scroll.x / FX32(1), 0);
    tabTimer = 0;
    tabCursor = singlePlayerTab;
    leaving = false;
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3;
    visiblePlanesSub = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    Game::setFrameLength(1);
    if (shapeFadeStarted)
        setFader(&shapeFader);
    shapeFadeStarted = false;
    Sound::restartOutputEffect();
    Sound::playMusic(Sound::BGM_VS_DICISION);
    backButton.setup(232, 170, true, false);
    startOptions.setup(200, 8, true, false);
    menuOpen = false;
    savingTimer = 0;
    frameHook = &singlePlayerMenuHook;
    return 1;
}

SinglePlayerMenuScene::SinglePlayerMenuScene()
{
}

SingleGenreTab::SingleGenreTab()
{
}

s32 SinglePlayerMenuScene::onDestroy()
{
    singlePlayerMenuHook.unloadMenuPalette();
    frameHook = NULL;
    if (singleGameIndex >= 0)
        unusedLeave();
    Sound::clearUnused();
    if (!isActionObject(nextSceneID)) {
        FS::Archive::unmount(FS::Archive::ARCHIVE_MG_COMMON);
        FS::Archive::unloadMinigameArchives();
    }
    singlePlayerMenuOpen = false;
    return 1;
}

ObjectProfile singlePlayerMenuSceneProfile = {
    createSinglePlayerMenuScene, SCENE_SINGLE_PLAYER_MENU, SCENE_SINGLE_PLAYER_MENU
};

Object* createSinglePlayerMenuScene()
{
    return new SinglePlayerMenuScene;
}

}
