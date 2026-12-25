// ov130
#include "Minigame/GameIntroScene.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_RULES_SCREEN 0xD802
#define FILE_RECORDS_SCREEN 0xD806
#define FILE_COINS_SCREEN 0xD807
#define FILE_TOUCH_SCREEN 0xD809
#define FILE_STAR_POINTS_SCREEN 0xD80A

#define MIN_STAKE 2
#define MAX_STAKE 9
#define LEVEL_COUNT 3

#define BLINK_FRAMES 60
#define BLINK_ON_FRAMES 36
#define BLINK_PALETTE 5
#define PLAYER_PALETTE 6

#define HINT_FRAMES 40
#define LOAD_TIMEOUT 40                         // seconds
#define DIGIT_COUNT 6

GameIntroScene::~GameIntroScene()
{
}

// ---------------------------------------------------------------- StarPointsArrow

extern const u8 levelArrowPictures[2] = { MENU_LEFT, MENU_RIGHT };
extern const u8 starPointsArrowX[2] = { 72, 182 };
extern const u8 starPointsArrowPictures[2] = { MENU_LEFT, MENU_RIGHT };
extern const u8 startButtonPictures[2] = { MENU_START, MENU_START_DISABLED };
extern const u8 playerPointsX[4] = { 40, 96, 152, 208 };
extern const s16 levelArrowX[2] = { 34, 222 };

void StarPointsArrow::draw()
{
    if (isChooser())
        drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void StarPointsArrow::setup(s32 direction)
{
    SlidingSprite::setup(ON_TOUCH, starPointsArrowX[direction], 65, 12, 16);
    picture = starPointsArrowPictures[direction];
    this->direction = direction;
}

StarPointsArrow::~StarPointsArrow()
{
}

StarPointsArrow::StarPointsArrow()
{
}

// ---------------------------------------------------------------- StartButton

void StartButton::draw()
{
    s32 gray;
    if (getMatchMode() == MATCH_SHUFFLE)
        gray = !Wifi::isParent();
    else
        gray = !isChooser();
    drawBottomPicture(menuSprites[startButtonPictures[gray] + pressed], x, y);
}

bool StartButton::isPressed(s32 console)
{
    bool touched = isTouched(console);
    if (touched) {
        press();
        enabled = false;
    }
    return touched;
}

void StartButton::slideIn()
{
    slideLinearlyTo(Vec2(place.x, place.y), FX32(8));
}

void StartButton::setup()
{
    s32 x = getMatchMode() == MATCH_SHUFFLE ? 128 : 104;
    place.x = x << 12;
    place.y = FX32(168);
    SlidingSprite::setup(ON_TOUCH, x, 216, 96, 24);
}

StartButton::~StartButton()
{
}

StartButton::StartButton()
{
}

// ---------------------------------------------------------------- LevelButton

void LevelButton::drawLevel(s32 level)
{
    s32 picture;
    if (getMatchMode() == MATCH_SHUFFLE) {
        if (Wifi::isParent())
            picture = (kind * 3 + level) * 2 + MENU_EASY;
        else
            picture = (kind * 3 + level) * 2 + MENU_EASY_DISABLED;
    } else {
        if (isChooser())
            picture = (kind * 3 + level) * 2 + MENU_EASY;
        else
            picture = (kind * 3 + level) * 2 + MENU_EASY_DISABLED;
    }
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void LevelButton::slideIn()
{
    slideLinearlyTo(Vec2(place.x, place.y), FX32(32));
}

void LevelButton::setup(s32 kind)
{
    place.x = FX32(128);
    place.y = FX32(104);
    SlidingSprite::setup(ON_TOUCH, -128, 104, 80, 12);
    this->kind = kind;
}

LevelButton::~LevelButton()
{
}

LevelButton::LevelButton()
{
}

// ---------------------------------------------------------------- LevelArrow

void LevelArrow::draw()
{
    if (getMatchMode() == MATCH_FREE_PLAY && isChooser())
        drawBottomPicture(menuSprites[levelArrowPictures[direction] + pressed], x, y);
    else if (getMatchMode() == MATCH_SHUFFLE && Wifi::isParent())
        drawBottomPicture(menuSprites[levelArrowPictures[direction] + pressed], x, y);
}

void LevelArrow::slideIn()
{
    slideLinearlyTo(Vec2(place.x, place.y), FX32(32));
}

void LevelArrow::setup(s32 direction)
{
    s16 x = levelArrowX[direction];
    place.x = x << 12;
    place.y = FX32(108);
    SlidingSprite::setup(ON_TOUCH, x - 256, 108, 12, 16);
    this->direction = direction;
}

LevelArrow::~LevelArrow()
{
}

LevelArrow::LevelArrow()
{
}

// ---------------------------------------------------------------- StarPointsNumber, StarPointsStar

void StarPointsNumber::draw()
{
    s32 offset = 0;
    if (stake == 9) {
        drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + 1], x, y);
        offset = 16;
    }
    drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS + (stake + 1) % 10], x + offset, y);
    drawBottomPicture(menuSprites[MENU_LARGE_YELLOW_DIGITS], x + offset + 16, y);
}

void StarPointsNumber::setup(s32 stake)
{
    SlidingSprite::setup(NEVER, stake == 9 ? 124 : 128, 68, 0, 0);
    this->stake = stake;
}

StarPointsNumber::~StarPointsNumber()
{
}

StarPointsNumber::StarPointsNumber()
{
}

void StarPointsStar::draw()
{
    drawBottomPicture(menuSprites[MENU_SMALL_STAR], x, y);
}

void StarPointsStar::setup(s32 stake)
{
    SlidingSprite::setup(NEVER, stake == 9 ? 104 : 112, 68, 0, 0);
}

StarPointsStar::~StarPointsStar()
{
}

StarPointsStar::StarPointsStar()
{
}

// ---------------------------------------------------------------- PlayerRank

void PlayerRank::draw()
{
    drawBottomPicture(menuSprites[place + MENU_RANKS], x - 88, y + 8);
    drawBottomPicture(menuSprites[player + MENU_PLAYER_PLATES], x, y);
}

void PlayerRank::setup(s32 player, s32 place)
{
    SlidingSprite::setup(NEVER, 128, 32, 0, 0);
    this->player = player;
    s32 last = Net::connectedConsoleCount - 1;
    if (place > last)
        this->place = last;
    else
        this->place = place;
}

PlayerRank::~PlayerRank()
{
}

PlayerRank::PlayerRank()
{
}

// ---------------------------------------------------------------- PlayerPoints

void PlayerPoints::draw()
{
    s32 number = points;
    bool started = false;
    s32 palette;
    if (isLocal) {
        blinkTimer++;
        if (blinkTimer >= BLINK_FRAMES)
            blinkTimer = 0;
        palette = blinkTimer >= BLINK_ON_FRAMES ? BLINK_PALETTE : PLAYER_PALETTE;
    } else {
        palette = OWN_PALETTE;
    }
    if (number >= 100) {
        drawTopPicture(menuSprites[MENU_SMALL_DIGITS + number / 100], x - 16, y);
        number %= 100;
        started = true;
    }
    if (started || number >= 10) {
        drawTopPicture(menuSprites[MENU_SMALL_DIGITS + number / 10], x - 8, y);
        number %= 10;
    }
    drawTopPicture(menuSprites[MENU_SMALL_DIGITS + number % 10], x, y);
    drawPicture(TOP_SCREEN, menuSprites[player + MENU_PLAYER_TAGS], x, y, palette, OWN_PRIORITY, FX32(1), FX32(1), 0,
                OWN_MODE);
}

void PlayerPoints::setup(s32 player, s32 place, s32 points)
{
    SlidingSprite::setup(NEVER, playerPointsX[place], 184, 0, 0);
    this->player = player;
    this->place = place;
    this->points = points;
    isLocal = player == Net::localAid;
    blinkTimer = 0;
}

PlayerPoints::~PlayerPoints()
{
}

PlayerPoints::PlayerPoints()
{
}

// ---------------------------------------------------------------- GameIntroScene

// For the places, by the stake.
extern const u8 starPointsTable[10][4] = {
    { 10, 5, 2, 0 }, { 20, 10, 5, 0 }, { 30, 15, 7, 0 }, { 40, 20, 10, 0 }, { 50, 25, 12, 0 },
    { 60, 30, 15, 0 }, { 70, 35, 17, 0 }, { 80, 40, 20, 0 }, { 90, 45, 22, 0 }, { 100, 50, 25, 0 }
};

s32 getStarPoints(s32 place)
{
    if (place >= Net::connectedConsoleCount - 1)
        return starPointsTable[getStarStake()][3];
    return starPointsTable[getStarStake()][place];
}

// Without the zeros on the left.
static inline void drawRecord(const u8* digits, s32 x, s32 y)
{
    bool started = false;
    for (s32 i = 0; i < DIGIT_COUNT; i++, x += 8) {
        if (started || digits[i] != 0 || i == DIGIT_COUNT - 1) {
            started = true;
            drawBottomPicture(menuSprites[digits[i] + MENU_SMALL_DIGITS], x, y);
        }
    }
}

void GameIntroScene::drawRecords()
{
    switch (gameRecordKind) {
    case RECORD_POINTS:
        for (s32 i = 0; i < SCORE_COUNT; i++) {
            s32 y = 56 + i * 24;
            drawBottomPicture(menuSprites[MENU_SMALL_STAR], 103, y);
            drawBottomPicture(menuSprites[MENU_TIMES], 119, y);
            drawRecord(digits[i], 136, y);
        }
        break;
    case RECORD_COINS:
        drawBottomPicture(menuSprites[MENU_COIN], 96, 64);
        drawBottomPicture(menuSprites[MENU_TIMES], 120, 64, 0, OWN_PRIORITY);
        drawRecord(digits[0], 120, 64);
        break;
    case RECORD_COUNT:
        for (s32 i = 0; i < SCORE_COUNT; i++)
            drawRecord(digits[i], 136, 56 + i * 24);
        break;
    case RECORD_TIME:
        for (s32 i = 0; i < SCORE_COUNT; i++) {
            s32 y = 56 + i * 24;
            s32 x = 128;
            bool started = false;
            for (s32 k = 0; k < DIGIT_COUNT; k++) {
                if (started || digits[i][k] != 0 || k == DIGIT_COUNT - 1) {
                    started = true;
                    drawBottomPicture(menuSprites[digits[i][k] + MENU_SMALL_DIGITS], x, y);
                }
                x += 8;
                if (k == 1 && started) {
                    drawBottomPicture(menuSprites[MENU_MINUTES], x, y);
                    x += 8;
                } else if (k == 3 && started) {
                    drawBottomPicture(menuSprites[MENU_SECONDS], x, y);
                    x += 8;
                }
            }
        }
        break;
    }
}

static inline void splitRecord(u8* digits, u32 number)
{
    u32 divisor = 100000;
    for (s32 i = 0; i < DIGIT_COUNT; i++) {
        digits[i] = number / divisor;
        number %= divisor;
        divisor /= 10;
    }
}

void GameIntroScene::readRecords()
{
    switch (gameRecordKind) {
    case RECORD_POINTS:
        for (s32 i = 0; i < SCORE_COUNT; i++)
            splitRecord(digits[i], Save::readMGScore(gameRecordID, i));
        break;
    case RECORD_COINS:
        splitRecord(digits[0], Save::readMGScore(gameRecordID, 0));
        break;
    case RECORD_COUNT:
        for (s32 i = 0; i < SCORE_COUNT; i++)
            splitRecord(digits[i], Save::readMGScore(gameRecordID, i));
        break;
    case RECORD_TIME:
        for (s32 i = 0; i < SCORE_COUNT; i++) {
            u32 frames = Save::readMGScore(gameRecordID, i);
            u32 seconds = frames / 60;
            u32 divisor = 1000;
            s32 k;
            for (k = 0; k < 4; k++) {
                digits[i][k] = seconds / divisor;
                seconds %= divisor;
                divisor /= 10;
            }
            u32 hundredths = frames % 60 * 100 / 60;
            digits[i][k] = hundredths / 10;
            digits[i][k + 1] = hundredths % 10;
        }
        break;
    }
}

void GameIntroScene::drawTouchHint()
{
    drawBottomPicture(menuSprites[blinkTimer < HINT_FRAMES / 2 ? MENU_TOUCH : MENU_TOUCH + 1], 24, 160);
}

s32 GameIntroScene::onRender()
{
    if (getPlayMode() == PLAY_MULTIPLAYER) {
        for (s32 i = 0; i < Net::connectedConsoleCount; i++)
            playerPoints[i].show();
        star.show();
        starPoints.show();
        if (ready == true) {
            if (multiplayerLevels != LEVELS_NONE) {
                if (level < LEVEL_COUNT - 1)
                    moreArrow.show();
                if (level != 0)
                    lessArrow.show();
                levelButton.drawLevel(level);
            }
            if (getMatchMode() == MATCH_FREE_PLAY) {
                if (stake < MAX_STAKE)
                    morePointsArrow.show();
                if (stake > MIN_STAKE)
                    lessPointsArrow.show();
            }
            startButton.show();
        }
    } else {
        drawRecords();
        if (ready && !backButton.isSliding())
            drawTouchHint();
    }
    backButton.show();
    return 1;
}

s32 GameIntroScene::onUpdate()
{
    if (startDelay > 0) {
        startDelay--;
        if (startDelay > 0)
            return 1;
        Sound::playMusic(Sound::BGM_VS_EXPLAIN);
        if (Net::isConnected())
            Net::setTaskFastTransfer();
    }
    if (timer != 0)
        timer--;
    if (!loaded) {
        if (Net::isConnected()) {
            if (!archivesMounted)
                archivesMounted = Net::isTaskDone(NET_TASK_ALL);
            if (!archivesMounted || !Net::isTransferStable()) {
                timeout--;
                if (timeout <= 0)
                    Net::signalTimeout();
                return 1;
            }
        }
        loaded = true;
    }
    if (shapeFader.isFading() || !shapeFader.isFadedIn())
        return 1;

    backButton.advance();
    if (getPlayMode() == PLAY_MULTIPLAYER) {
        if (timer != 0)
            return 1;
        if (!ready) {
            if (!Net::checkMarker(0)) {
                Net::setMarker(0);
                return 1;
            }
            Net::clearMarker(0);
            ready = true;
            if (multiplayerLevels != LEVELS_NONE) {
                moreArrow.slideIn();
                lessArrow.slideIn();
                levelButton.slideIn();
            }
            startButton.slideIn();
            if (getMatchMode() == MATCH_FREE_PLAY)
                backButton.shown = true;
        }

        s32 console = getMatchMode() == MATCH_SHUFFLE ? 0 : getChooser();
        startButton.advance();
        if (multiplayerLevels != LEVELS_NONE) {
            moreArrow.advance();
            lessArrow.advance();
            levelButton.advance();
            if (levelButton.isTouched(console)) {
                level++;
                if (level >= LEVEL_COUNT)
                    level = 0;
                unk4C9 = 8;
                unk4CA = 1;
                levelButton.togglePressed();
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
            } else if (level < LEVEL_COUNT - 1 && moreArrow.isTouched(console)) {
                level++;
                unk4C9 = 8;
                unk4CA = 1;
                moreArrow.togglePressed();
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
            } else if (level != 0 && lessArrow.isTouched(console)) {
                level--;
                unk4C9 = 8;
                unk4CA = 2;
                lessArrow.togglePressed();
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
            }
        }
        if (getMatchMode() == MATCH_FREE_PLAY) {
            morePointsArrow.advance();
            lessPointsArrow.advance();
            if (stake < MAX_STAKE && morePointsArrow.isTouched(console)) {
                stake++;
                star.setup(stake);
                starPoints.setup(stake);
                morePointsArrow.togglePressed();
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
            } else if (stake > MIN_STAKE && lessPointsArrow.isTouched(console)) {
                stake--;
                star.setup(stake);
                starPoints.setup(stake);
                lessPointsArrow.togglePressed();
                Sound::playSFX(Sound::SFX_SYS_CURSOR);
            }
        }
        if (!moreArrow.isSliding() && !lessArrow.isSliding() && !levelButton.isSliding() && !startButton.isSliding()
            && !backButton.isSliding()) {
            if (startButton.isPressed(console)) {
                if (getMatchMode() == MATCH_FREE_PLAY)
                    starStake = stake;
                gameLevel = level;
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::STAR);
                switchScene(archiveScene, 0, 0);
                Sound::playSFX(Sound::SFX_SYS_DECIDE);
            } else if (backButton.isPressed(console)) {
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::PLAIN);
                switchScene(SCENE_FREE_PLAY, 0, 0);
                Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
            }
        }
    } else {
        if (timer != 0)
            return 1;
        if (!backButtonShown) {
            backButton.shown = true;
            backButtonShown = true;
            return 1;
        }
        if (!backButton.isSliding()) {
            ready = true;
            blinkTimer++;
            if (blinkTimer >= HINT_FRAMES)
                blinkTimer = 0;
            if (backButton.isPressed(-1)) {
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::PLAIN);
                switchScene(SCENE_SINGLE_PLAYER_MENU, 0, 0);
                Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
            } else if (Touch::isPressed(Touch::consoles[Touch::localConsoleID])) {
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::STAR);
                switchScene(singleGame.sceneID, singleGame.unk2 | singleGame.recordID << 8, 0);
                Sound::playSFX(Sound::SFX_SYS_DECIDE);
            }
        }
    }
    return 1;
}

s32 GameIntroScene::onDestroy()
{
    return 1;
}

void GameIntroScene::onCleanupResources()
{
    Net::clearMarker(0);
}

s32 GameIntroScene::onCreate()
{
    if (!created) {
        noSubScreenWindows = false;
        disableVRAMBanks();
        initMenuDisplay();
        G2_SetBG1Control(GX_BGCNT(0, 0, 3, 6, 0));
        G2_SetBG2Control(GX_BGCNT(0, 0, 2, 4, 0));
        G2_SetBG3Control(GX_BGCNT(1, 0, 0, 4, 0));
        u8 localPlayer = Net::localAid;
        FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
        loadBGPalette(FILE_MINIGAME_MENU_PALETTE);
        FS::loadFileLZ77(FILE_RULES_SCREEN, G2_GetBG2ScrPtr());
        FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
        FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2_GetBG3ScrPtr() + 0x800);
        loadMenuSprites();

        G2S_SetBG0Control(GX_BGCNT(3, 0, 8, 6, 0));
        G2S_SetBG1Control(GX_BGCNT(0, 0, 4, 4, 0));
        G2S_SetBG2Control(GX_BGCNT(0, 0, 2, 4, 0));
        G2S_SetBG3Control(GX_BGCNT(1, 0, 0, 4, 0));
        if (getPlayMode() == PLAY_MULTIPLAYER) {
            FS::loadFileLZ77(FILE_STAR_POINTS_SCREEN, G2S_GetBG2ScrPtr());
        } else {
            if (gameRecordKind != RECORD_COINS)
                FS::loadFileLZ77(FILE_RECORDS_SCREEN, G2S_GetBG2ScrPtr());
            else
                FS::loadFileLZ77(FILE_COINS_SCREEN, G2S_GetBG2ScrPtr());
            FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, (u8*)G2S_GetBG3ScrPtr() + 0x800);
            FS::loadFileLZ77(FILE_TOUCH_SCREEN, G2S_GetBG1ScrPtr());
        }
        FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
        FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
        loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
        loadSubMenuSprites();

        setBG1Offset(0, 0);
        setBG2Offset(0, 0);
        setBG3Offset(0, 0);
        visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
        setSubBG0Offset(0, 0);
        setSubBG1Offset(0, 0);
        setSubBG2Offset(0, 0);
        setSubBG3Offset(0, 0);
        visiblePlanesSub = GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
        Game::setFrameLength(1);
        u8* tiles = (u8*)G2_GetBG1CharPtr();
        TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(2, 1), 28, 2);
        TileText::drawMessage(gameTitle, 0, 0, true, 0);
        TileText::setArea((u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(2, 6), 28, 12);
        TileText::drawMessage(gameHelp, TileText::usedTiles, 0, false, 0);
        tiles = (u8*)G2S_GetBG0CharPtr();
        TileText::setupScreen(tiles, 0, 0, (u16*)G2S_GetBG0ScrPtr(), 0, 32, 32);

        if (getPlayMode() == PLAY_MULTIPLAYER) {
            for (u8 i = 0; i < Net::connectedConsoleCount; i++) {
                u8 place = 0;
                while (i != playersByPlace[place])
                    place++;
                playerPoints[i].setup(i, place, matchPoints[i]);
            }
            if (getMatchMode() == MATCH_SHUFFLE) {
                rank.setup(localPlayer, playerPlaces[localPlayer]);
            } else {
                stake = 4;
                starStake = stake;
                morePointsArrow.setup(StarPointsArrow::MORE);
                lessPointsArrow.setup(StarPointsArrow::LESS);
            }
            star.setup(getStarStake());
            starPoints.setup(getStarStake());
            startButton.setup();
            if (multiplayerLevels != LEVELS_NONE) {
                moreArrow.setup(LevelArrow::MORE);
                lessArrow.setup(LevelArrow::LESS);
                levelButton.setup(multiplayerLevels - 1);
            }
            backButton.setup(232, 170, isChooser(), false);
        } else {
            readRecords();
            backButton.setup(232, 170, true, false);
            backButtonShown = false;
        }
        level = 1;
        timer = getPlayMode() == PLAY_MULTIPLAYER ? 120 : 1;
        blinkTimer = 0;
        loaded = false;
        ready = false;
        timeout = 60 / Game::vblanksPerFrame * LOAD_TIMEOUT;
        created = true;
        if (Net::isConnected()) {
            archivesMounted = false;
            startDelay = 2;
        } else {
            mountArchives(NULL);
            archivesMounted = true;
            startDelay = 2;
        }
    }
    setFader(&shapeFader);
    return 1;
}

GameIntroScene::GameIntroScene()
{
    created = false;
}

ObjectProfile gameIntroSceneProfile = { createGameIntroScene, SCENE_GAME_INTRO, SCENE_GAME_INTRO };

Object* createGameIntroScene()
{
    return new GameIntroScene;
}

}
