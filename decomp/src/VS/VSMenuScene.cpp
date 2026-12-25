// ov052
#include "VS/VSMenuScene.hpp"
#include "Game/Game.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SubScroll.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"


#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA

#define FILE_BACK_SCREEN_MAIN 0xC90C
#define FILE_TILES 0xC90D
#define FILE_PALETTES 0xC90E
#define FILE_BACK_SCREEN 0xC90F
#define FILE_SPRITE_PALETTES 0xC910
#define FILE_SETTINGS_SCREEN 0xC911
#define FILE_OK_SCREEN 0xC912
#define FILE_BAR_SCREEN 0xC913
#define FILE_COURSES_SCREEN 0xC914
#define FILE_COURSE_FRAME_SCREEN 0xC915
#define FILE_TEXT_SCREEN 0xC916
#define FILE_SETTINGS_BOXES 0xC91C
#define FILE_SETTINGS_LAYOUT 0xC91D
#define FILE_COURSES_BOXES 0xC91E
#define FILE_COURSES_LAYOUT 0xC91F
#define FILE_SPRITE_TILES 0xC920

#define MARKER_MENU_SHOWN 1
#define WIFI_ICON_TILE 0x20
#define MUSIC_FADE_FRAMES 30

#define CHOICE_FRAMES 30                // before a page leaves
#define OK_FRAMES 3                     // and pixels
#define ENTER_DELAY 30

#define PAGE_AWAY FX32(256)
#define PAGE_RECOIL FX32(-10)
#define PAGE_SPEED_MAX FX32(40)

// What the lower screen shows, without the OK button or the frame around a course (BG1) and the bar behind a row (BG0).
#define PLANES_PAGE (GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ)

#define SCREEN_BLOCK 0x800              // bytes: a background's map has four of 32 x 32 tiles

// Of the lower screen's background palettes.
#define PALETTE_COLORS(palette, color) (void*)(GXS_PLTT + ((palette) * 16 + (color)) * sizeof(u16))
#define OK_COLORS PALETTE_COLORS(5, 10)             // the three that the OK button shows...
#define OK_COLORS_NORMAL PALETTE_COLORS(5, 13)      // ...and what they can be
#define OK_COLORS_SELECTED PALETTE_COLORS(2, 10)
#define OK_COLORS_PRESSED PALETTE_COLORS(3, 10)
#define OK_COLORS_SIZE (3 * sizeof(u16))

enum TextID {
    TEXT_CHOOSE_MODE = 10,              // and for the other player that it is being done
    TEXT_MODE_IS_CHOSEN,
    TEXT_CHOOSE_COURSE,
    TEXT_COURSE_IS_CHOSEN
};

enum Palette { PALETTE_NORMAL, PALETTE_PRESSED, PALETTE_DARK };

enum SettingsObject {
    OBJECT_OK = 1,
    OBJECT_WINS_LABEL,
    OBJECT_WINS,
    OBJECT_STARS_LABEL = 6,
    OBJECT_COURSE_LABEL = 15
};

enum CoursesObject {
    OBJECT_ROUND_LABEL,
    OBJECT_ROUND,
    OBJECT_COURSES = 6,
    OBJECT_BACK = 11
};

enum SettingsBox {
    BOX_OK = 1,
    BOX_ARROWS,
    BOX_WINS_LEFT = BOX_ARROWS,
    BOX_WINS_RIGHT,
    BOX_STARS_LEFT,
    BOX_STARS_RIGHT,
    BOX_LIVES_LEFT,
    BOX_LIVES_RIGHT,
    BOX_COURSE_LEFT,
    BOX_COURSE_RIGHT
};

enum { BOX_BACK = VSMenuScene::COURSE_COUNT };      // after those of the courses

// The signs for the wins, in the map of the courses' page.
enum {
    WIN_SIZE = 3,                       // tiles
    MAP_WIDTH = 32,
    FIRST_WIN = SCREEN_BLOCK / sizeof(u16) + MAP_WIDTH,
    LAST_WIN = FIRST_WIN + 29,
    TILE_NO_WIN = 0x60A0,               // with the palette's number
    TILE_MARIO_WIN = 0x60A6,
    TILE_LUIGI_WIN = 0x60A9,
    TILES_ROW = 32
};

const u8 VSMenuScene::starCounts[CHOICE_COUNT] = { 3, 5, 10 };
const u8 VSMenuScene::winCounts[CHOICE_COUNT] = { 1, 2, 3 };
const u8 VSMenuScene::courseStages[COURSE_COUNT] = { 0, 1, 2, 3, 4 };
const u16 VSMenuScene::courseFrameX[COURSE_COUNT] = { 20, 96, 172, 56, 136 };
const u16 VSMenuScene::courseFrameY[COURSE_COUNT] = { 40, 40, 40, 112, 112 };
const s32 VSMenuScene::lifeCounts[CHOICE_COUNT] = { 3, 5, Game::PLAYER_LIVES_MAX };

s32 VSMenuScene::livesLabelObjects[2] = { 10, 11 };
GXOamAttr* VSMenuScene::livesLabelPictures[2] = { marioLivesLabel, luigiLivesLabel };
s32 VSMenuScene::courseModeObjects[2] = { 16, 17 };
GXOamAttr* VSMenuScene::courseModePictures[2] = { randomChoice, chooseChoice };
GXOamAttr* VSMenuScene::arrowPictures[2] = { leftArrow, rightArrow };
s32 VSMenuScene::livesObjects[CHOICE_COUNT] = { 12, 13, 14 };
GXOamAttr* VSMenuScene::livesPictures[CHOICE_COUNT] = { lives3, lives5, endlessChoice };
GXOamAttr* VSMenuScene::winsPictures[CHOICE_COUNT] = { wins1, wins2, wins3 };
s32 VSMenuScene::starsObjects[CHOICE_COUNT] = { 7, 8, 9 };
GXOamAttr* VSMenuScene::starsPictures[CHOICE_COUNT] = { stars3, stars5, stars10 };
GXOamAttr* VSMenuScene::roundPictures[MOST_WINS * 2 - 1] = { round1, round2, round3, round4, round5 };
GXOamAttr* VSMenuScene::coursePictures[COURSE_COUNT] = {
    fieldPicture, basementPicture, icePicture, pipePicture, fortPicture
};
s32 VSMenuScene::arrowObjects[ROW_OK * 2] = { 18, 19, 20, 21, 22, 23, 24, 25 };

u8 VSMenuScene::gamesPlayed;
u8 VSMenuScene::courseMode;
u8 VSMenuScene::starsOption;
u8 VSMenuScene::course;
u8 VSMenuScene::winsOption;
u8 VSMenuScene::playedCourses;
u8 VSMenuScene::livesOption;
u8 VSMenuScene::wins[2];

static Net::PacketByte packetByte;      // nothing uses it

void VSMenuScene::highlightCourse()
{
    MIi_CpuCopyFast(PALETTE_COLORS(3, 0), PALETTE_COLORS(2, 0), 16 * sizeof(u16));
}

static inline void setWinTiles(u16* map, u16 tile)
{
    for (s32 y = 0; y < WIN_SIZE; y++) {
        for (s32 x = 0; x < WIN_SIZE; x++)
            map[y * MAP_WIDTH + x] = tile + y * TILES_ROW + x;
    }
}

// Mario's from the left, Luigi's from the right. Where the match has fewer than three to win there is nothing.
void VSMenuScene::drawWins()
{
    s32 marioWins, luigiWins;
    if (vsCharacters[0] == MARIO) {
        marioWins = wins[0];
        luigiWins = wins[1];
    }
    else {
        marioWins = wins[1];
        luigiWins = wins[0];
    }

    u16* map = (u16*)G2S_GetBG2ScrPtr() + FIRST_WIN;
    for (s32 i = 0; i < marioWins; i++, map += WIN_SIZE)
        setWinTiles(map, TILE_MARIO_WIN);
    s32 needed = winCounts[winsOption];
    map = (u16*)G2S_GetBG2ScrPtr() + FIRST_WIN + needed * WIN_SIZE;
    for (s32 i = needed; i < MOST_WINS; i++, map += WIN_SIZE)
        setWinTiles(map, TILE_NO_WIN);

    map = (u16*)G2S_GetBG2ScrPtr() + LAST_WIN;
    for (s32 i = 0; i < luigiWins; i++, map -= WIN_SIZE)
        setWinTiles(map, TILE_LUIGI_WIN);
    needed = winCounts[winsOption];
    map = (u16*)G2S_GetBG2ScrPtr() + LAST_WIN - needed * WIN_SIZE;
    for (s32 i = needed; i < MOST_WINS; i++, map -= WIN_SIZE)
        setWinTiles(map, TILE_NO_WIN);
}

void VSMenuScene::placeCourseFrame()
{
    frame.x = page.x + -(courseFrameX[course] << 12);
    frame.y = page.y + -(courseFrameY[course] << 12);
}

void VSMenuScene::playCourse()
{
    playedCourses |= 1 << course;
    state = FADING_OUT;
    Game::fader.prepareFadeIn();
}

s32 VSMenuScene::getWinsNeeded()
{
    return winCounts[winsOption];
}

s32 VSMenuScene::getCourse()
{
    return courseStages[course];
}

s32 VSMenuScene::getStarsNeeded()
{
    return starCounts[starsOption];
}

void VSMenuScene::renderCoursesLeaving()
{
    renderCourses();
}

void VSMenuScene::renderCoursesRecoiling()
{
    renderCourses();
}

void VSMenuScene::renderStartingStage()
{
    if (courseMode == COURSE_RANDOM)
        renderSettings();
    else
        renderCourses();
}

void VSMenuScene::renderFadingOut()
{
    if (courseMode == COURSE_RANDOM)
        renderSettings();
    else
        renderCourses();
}

void VSMenuScene::renderCourseChosen()
{
    renderCourses();
}

void VSMenuScene::renderCourses()
{
    s32 y = -(page.y >> 12);
    text.draw();
    UI::drawSub(OBJECT_ROUND, roundPictures[gamesPlayed], 0, 0, y);
    UI::drawSub(OBJECT_ROUND_LABEL, roundLabel, 0, 0, y);
    for (s32 i = 0; i < COURSE_COUNT; i++) {
        bool chosen = i == course && state >= COURSE_CHOSEN && state <= UNUSED_STATE && !goesBack;
        UI::drawSub(OBJECT_COURSES + i, coursePictures[i], chosen ? PALETTE_PRESSED : PALETTE_NORMAL, 0, y);
    }
    if (Wifi::isParent() == true && gamesPlayed == 0)
        UI::drawSub(OBJECT_BACK, backButton, goesBack == true ? PALETTE_PRESSED : PALETTE_NORMAL, 0, -y);
    SubScroll::set(1, frame.x >> 12, frame.y >> 12);
    SubScroll::set(2, page.x >> 12, -y);
}

void VSMenuScene::renderCoursesEntering()
{
    renderCourses();
}

void VSMenuScene::renderCoursesSetup()
{
    renderCourses();
}

void VSMenuScene::renderSettingsChosen()
{
    renderSettings();
}

void VSMenuScene::renderSettingsLeaving()
{
    renderSettings();
}

void VSMenuScene::renderSettingsRecoiling()
{
    renderSettings();
}

void VSMenuScene::renderCoursesArrived()
{
    renderCourses();
}

void VSMenuScene::renderOKComesUp()
{
    renderSettings();
}

void VSMenuScene::renderOKGoesDown()
{
    renderSettings();
}

void VSMenuScene::renderSettings()
{
    s32 okX = -(frame.x >> 12);
    s32 okY = -(frame.y >> 12);
    s32 y = -(page.y >> 12);
    text.draw();

    u8 palette = row == ROW_WINS ? PALETTE_NORMAL : PALETTE_DARK;
    UI::drawSub(OBJECT_WINS_LABEL, winsLabel, palette, 0, y);
    UI::drawSub(OBJECT_WINS, winsPictures[winsOption], palette, 0, y);

    palette = row == ROW_STARS ? PALETTE_NORMAL : PALETTE_DARK;
    UI::drawSub(OBJECT_STARS_LABEL, starsLabel, palette, 0, y);
    UI::drawSub(starsObjects[starsOption], starsPictures[starsOption], palette, 0, y);

    palette = row == ROW_LIVES ? PALETTE_NORMAL : PALETTE_DARK;
    u8 character = vsCharacters[Net::localAid];
    UI::drawSub(livesLabelObjects[character], livesLabelPictures[character], palette, 0, y);
    UI::drawSub(livesObjects[livesOption], livesPictures[livesOption], palette, 0, y);

    palette = row == ROW_COURSE ? PALETTE_NORMAL : PALETTE_DARK;
    UI::drawSub(OBJECT_COURSE_LABEL, courseLabel, palette, 0, y);
    UI::drawSub(courseModeObjects[courseMode], courseModePictures[courseMode], palette, 0, y);

    if (Wifi::isParent() == true) {
        s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
        for (s32 i = 0; i < ROW_OK * 2; i++) {
            s32 side = i & 1;
            if (i == box - BOX_ARROWS
                || (row == i >> 1 && ((side == 0 && (Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_LEFT))
                                      || (side == 1 && (Input::getHeldKeys(Input::localConsoleID) & PAD_KEY_RIGHT)))))
                palette = PALETTE_PRESSED;
            else
                palette = row == i >> 1 ? PALETTE_NORMAL : PALETTE_DARK;
            UI::drawSub(arrowObjects[i], arrowPictures[side], palette, 0, y);
        }

        if (row != ROW_OK)
            palette = PALETTE_DARK;
        else if (state == SETTINGS_CHOSEN || state == OK_COMES_UP || state == OK_GOES_DOWN
                 || state == SETTINGS_RECOILING || state == SETTINGS_LEAVING)
            palette = PALETTE_PRESSED;
        else
            palette = PALETTE_NORMAL;
        UI::drawSub(OBJECT_OK, okLabel, palette, okX, okY);
    }
    SubScroll::set(1, -okX, -okY);
    SubScroll::set(2, page.x >> 12, -y);
}

void VSMenuScene::renderSettingsArrived()
{
    renderSettings();
}

void VSMenuScene::renderSettingsEntering()
{
    renderSettings();
}

void VSMenuScene::renderAwaitingOther()
{
    renderSettings();
}

void VSMenuScene::renderFadingIn()
{
    renderSettings();
}

s32 VSMenuScene::onRender()
{
    static Function functions[STATE_COUNT] = {
        &VSMenuScene::renderFadingIn,
        &VSMenuScene::renderAwaitingOther,
        &VSMenuScene::renderSettingsArrived,
        &VSMenuScene::renderSettings,
        &VSMenuScene::renderSettingsChosen,
        &VSMenuScene::renderCoursesSetup,
        &VSMenuScene::renderCourses,
        &VSMenuScene::renderCourseChosen,
        &VSMenuScene::renderFadingOut,
        &VSMenuScene::renderStartingStage,
        &VSMenuScene::renderFadingOut,
        &VSMenuScene::renderSettingsEntering,
        &VSMenuScene::renderSettingsRecoiling,
        &VSMenuScene::renderSettingsLeaving,
        &VSMenuScene::renderCoursesEntering,
        &VSMenuScene::renderCoursesRecoiling,
        &VSMenuScene::renderCoursesLeaving,
        &VSMenuScene::renderOKGoesDown,
        &VSMenuScene::renderOKComesUp,
        &VSMenuScene::renderCoursesArrived
    };
    (this->*functions[state])();
    return 1;
}

inline void VSMenuScene::moveFrameWithPage()
{
    frame.x = page.x;
    frame.y = page.y;
}

void VSMenuScene::updateCoursesLeaving()
{
    if (Math::lerpFx32(page.y, PAGE_AWAY, FX32(0.1875), PAGE_SPEED_MAX, FX32(3)) == 0) {
        loadLayout();
        page.x = 0;
        MI_CpuCopy8(frameScreen, G2S_GetBG1ScrPtr(), frameScreenSize);
        GXS_SetVisiblePlane(Wifi::isParent() ? PLANES_PAGE | GX_PLANE_BG1 : PLANES_PAGE);
        state = SETTINGS_ENTERING;
    }
    moveFrameWithPage();
}

void VSMenuScene::updateCoursesRecoiling()
{
    if (Math::lerpFx32(page.y, PAGE_RECOIL, FX32(0.25), PAGE_SPEED_MAX, FX32(1)) == 0)
        state = COURSES_LEAVING;
    moveFrameWithPage();
}

void VSMenuScene::updateStartingStage()
{
    Game::setPlayerLives(0, lifeCounts[livesOption]);
    Game::setPlayerLives(1, lifeCounts[livesOption]);
    u8 mode = Game::vsMode;
    Game::loadLevel(SCENE_VS_INTRO, mode, Stage::GROUP_VS, getCourse(), 0, Net::localAid, 3, vsCharacters[0],
                    vsCharacters[1], 0, 0xFF, Game::LOAD_WITH_OBJECTS, 1, 0xFF, 0, 0, 0xFFFFFFFF);
    Game::fader.enableMainScreenFading();
    Game::fader.enableSubScreenFading();
    Game::clearedByVSMenu = 0;
    SND::stopBGM(MUSIC_FADE_FRAMES);
}

void VSMenuScene::updateFadingOut()
{
    if (!Game::fader.fadedOut())
        return;
    if (state == FADING_OUT)
        state = STARTING_STAGE;
    else
        state = FADING_IN;
}

void VSMenuScene::updateCourseChosen()
{
    if (timer != 0) {
        timer--;
        return;
    }
    if (goesBack) {
        GXS_SetVisiblePlane(PLANES_PAGE);
        row = ROW_WINS;
        course = 0;
        state = COURSES_RECOILING;
        text.setConnectText(Wifi::isParent() ? TEXT_CHOOSE_MODE : TEXT_MODE_IS_CHOSEN);
    }
    else {
        playCourse();
    }
}

// The courses are in two rows, three above two.
void VSMenuScene::updateCourses()
{
    u8 oldCourse = course;
    u8 oldState = state;
    if (Touch::isPlayerPressed(0)) {
        s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
        switch (box) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            course = box;
            state = COURSE_CHOSEN;
            highlightCourse();
            break;
        case BOX_BACK:
            if (gamesPlayed == 0) {
                goesBack = true;
                state = COURSE_CHOSEN;
            }
            break;
        }
    }
    else {
        u16 keys = Input::getPressedKeys(0);
        if (keys & PAD_BUTTON_B) {
            if (gamesPlayed == 0) {
                goesBack = true;
                state = COURSE_CHOSEN;
            }
        }
        else if (keys & PAD_BUTTON_A) {
            state = COURSE_CHOSEN;
            highlightCourse();
        }
        else {
            switch (oldCourse) {
            case 0:
                if (keys & PAD_KEY_RIGHT)
                    course = 1;
                else if (keys & PAD_KEY_DOWN)
                    course = 3;
                break;
            case 1:
                if (keys & PAD_KEY_LEFT)
                    course = 0;
                else if (keys & PAD_KEY_RIGHT)
                    course = 2;
                else if (keys & PAD_KEY_DOWN)
                    course = 4;
                break;
            case 2:
                if (keys & PAD_KEY_LEFT)
                    course = 1;
                else if (keys & PAD_KEY_DOWN)
                    course = 4;
                break;
            case 3:
                if (keys & PAD_KEY_RIGHT)
                    course = 4;
                else if (keys & PAD_KEY_UP)
                    course = 0;
                break;
            case 4:
                if (keys & PAD_KEY_LEFT)
                    course = 3;
                else if (keys & PAD_KEY_UP)
                    course = 1;
                break;
            }
        }
    }
    placeCourseFrame();
    if (oldState != state) {
        timer = CHOICE_FRAMES;
        if (goesBack)
            SND::playSFX(SFX_BACK);
        else
            SND::playSFX(SFX_ACCEPT);
    }
    else if (oldCourse != course) {
        SND::playSFX(SFX_CURSOR);
    }
}

void VSMenuScene::updateCoursesArrived()
{
    GXS_SetVisiblePlane(PLANES_PAGE | GX_PLANE_BG1);
    state = COURSES;
    placeCourseFrame();
}

void VSMenuScene::updateCoursesEntering()
{
    slidePageIn();
    if (page.y == 0) {
        placeCourseFrame();
        state = COURSES_ARRIVED;
    }
    else {
        moveFrameWithPage();
    }
}

void VSMenuScene::updateCoursesSetup()
{
    loadScreens();
    GXS_SetVisiblePlane(PLANES_PAGE);
    MI_CpuClear8(G2S_GetBG1ScrPtr(), frameScreenSize);
    page.x = FX32(256);                          // the courses are to the right of the settings
    drawWins();
    state = COURSES_ENTERING;
    goesBack = false;
    text.setConnectText(Wifi::isParent() ? TEXT_CHOOSE_COURSE : TEXT_COURSE_IS_CHOSEN);
    moveFrameWithPage();
}

void VSMenuScene::updateSettingsLeaving()
{
    if (Math::lerpFx32(page.y, PAGE_AWAY, FX32(0.1875), PAGE_SPEED_MAX, FX32(3)) == 0) {
        MI_CpuCopy8(OK_COLORS_NORMAL, OK_COLORS, OK_COLORS_SIZE);
        state = COURSES_SETUP;
        loadLayout();
    }
    moveFrameWithPage();
}

void VSMenuScene::updateSettingsRecoiling()
{
    if (Math::lerpFx32(page.y, PAGE_RECOIL, FX32(0.1875), PAGE_SPEED_MAX, FX32(3)) == 0)
        state = SETTINGS_LEAVING;
    moveFrameWithPage();
}

void VSMenuScene::updateSettingsChosen()
{
    if (timer == 0) {
        if (courseMode != COURSE_RANDOM) {
            state = SETTINGS_RECOILING;
        }
        else {
            course = Net::getRandomBelow(COURSE_COUNT);
            playCourse();
        }
    }
    else {
        timer--;
    }
    moveFrameWithPage();
}

void VSMenuScene::updateOKComesUp()
{
    fx32 depth = -frameTimer << 12;
    frame.x = depth;
    frame.y = depth;
    if (frameTimer == 0) {
        state = SETTINGS_CHOSEN;
        timer = CHOICE_FRAMES;
    }
}

void VSMenuScene::updateOKGoesDown()
{
    fx32 depth = (frameTimer - OK_FRAMES) << 12;
    frame.x = depth;
    frame.y = depth;
    if (frameTimer == 0) {
        state = OK_COMES_UP;
        frameTimer = OK_FRAMES;
    }
}

// The options go around.
static inline void selectPrevious(u8& option)
{
    if (option == 0)
        option = VSMenuScene::CHOICE_COUNT - 1;
    else
        option--;
}

static inline void selectNext(u8& option)
{
    if (option == VSMenuScene::CHOICE_COUNT - 1)
        option = 0;
    else
        option++;
}

void VSMenuScene::updateSettings()
{
    u8 oldWins = winsOption;
    u8 oldStars = starsOption;
    u8 oldLives = livesOption;
    u8 oldCourseMode = courseMode;
    u8 oldState = state;
    u8 oldRow = row;
    if (Touch::isPlayerPressed(0)) {
        switch (UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0])) {
        case BOX_WINS_LEFT:
            row = ROW_WINS;
            selectPrevious(winsOption);
            break;
        case BOX_WINS_RIGHT:
            row = ROW_WINS;
            selectNext(winsOption);
            break;
        case BOX_STARS_LEFT:
            row = ROW_STARS;
            selectPrevious(starsOption);
            break;
        case BOX_STARS_RIGHT:
            row = ROW_STARS;
            selectNext(starsOption);
            break;
        case BOX_LIVES_LEFT:
            row = ROW_LIVES;
            selectPrevious(livesOption);
            break;
        case BOX_LIVES_RIGHT:
            row = ROW_LIVES;
            selectNext(livesOption);
            break;
        case BOX_COURSE_LEFT:
        case BOX_COURSE_RIGHT:
            row = ROW_COURSE;
            courseMode ^= 1;
            break;
        case BOX_OK:
            state = OK_GOES_DOWN;
            row = ROW_OK;
            break;
        }
    }
    else {
        u16 keys = Input::getPressedKeys(0);
        if (keys & PAD_BUTTON_A) {
            if (oldRow == ROW_OK)
                state = OK_GOES_DOWN;
            else
                row++;
        }
        else if (keys & PAD_KEY_DOWN) {
            if (oldRow != ROW_OK)
                row++;
        }
        else if (keys & PAD_KEY_UP) {
            if (oldRow != ROW_WINS)
                row--;
        }
        else if (keys & PAD_KEY_LEFT) {
            switch (oldRow) {
            case ROW_WINS:
                selectPrevious(winsOption);
                break;
            case ROW_STARS:
                selectPrevious(starsOption);
                break;
            case ROW_LIVES:
                selectPrevious(livesOption);
                break;
            case ROW_COURSE:
                courseMode ^= 1;
                break;
            }
        }
        else if (keys & PAD_KEY_RIGHT) {
            switch (oldRow) {
            case ROW_WINS:
                selectNext(winsOption);
                break;
            case ROW_STARS:
                selectNext(starsOption);
                break;
            case ROW_LIVES:
                selectNext(livesOption);
                break;
            case ROW_COURSE:
                courseMode ^= 1;
                break;
            }
        }
    }

    if (oldState != state) {
        frameTimer = OK_FRAMES;
        MI_CpuCopy8(OK_COLORS_PRESSED, OK_COLORS, OK_COLORS_SIZE);
        SND::playSFX(SFX_ACCEPT);
    }
    else if (oldWins != winsOption || oldStars != starsOption || oldLives != livesOption || oldCourseMode != courseMode
             || oldRow != row) {
        SND::playSFX(SFX_CURSOR);
    }

    // The bar behind the row.
    if (row >= ROW_OK)
        SubScroll::set(0, 0, 64);
    else
        SubScroll::set(0, 0, row * -36);

    if (oldRow != row) {
        if (row == ROW_OK)
            MI_CpuCopy8(OK_COLORS_SELECTED, OK_COLORS, OK_COLORS_SIZE);
        else if (oldRow == ROW_OK)
            MI_CpuCopy8(OK_COLORS_NORMAL, OK_COLORS, OK_COLORS_SIZE);
    }
    moveFrameWithPage();
}

void VSMenuScene::updateSettingsArrived()
{
    state = SETTINGS;
    moveFrameWithPage();
}

void VSMenuScene::updateSettingsEntering()
{
    slidePageIn();
    moveFrameWithPage();
    if (page.y != 0)
        return;
    state = SETTINGS_ARRIVED;
    if (!Wifi::isParent())
        GXS_SetVisiblePlane(PLANES_PAGE | GX_PLANE_BG0);
    else
        GXS_SetVisiblePlane(PLANES_PAGE | GX_PLANE_BG0 | GX_PLANE_BG1);
}

void VSMenuScene::updateAwaitingOther()
{
    if (!Net::checkMarker(MARKER_MENU_SHOWN))
        return;
    Net::clearMarker(MARKER_MENU_SHOWN);
    state = SETTINGS_ENTERING;
}

void VSMenuScene::updateFadingIn()
{
    slidePageIn();
    moveFrameWithPage();
    if (!Game::fader.fadedIn())
        return;
    if (!Game::isVS()) {
        state = SETTINGS_ENTERING;
        return;
    }
    Net::setMarker(MARKER_MENU_SHOWN);
    state = AWAITING_OTHER;
}

s32 VSMenuScene::onUpdate()
{
    static Function functions[STATE_COUNT] = {
        &VSMenuScene::updateFadingIn,
        &VSMenuScene::updateAwaitingOther,
        &VSMenuScene::updateSettingsArrived,
        &VSMenuScene::updateSettings,
        &VSMenuScene::updateSettingsChosen,
        &VSMenuScene::updateCoursesSetup,
        &VSMenuScene::updateCourses,
        &VSMenuScene::updateCourseChosen,
        &VSMenuScene::updateFadingOut,
        &VSMenuScene::updateStartingStage,
        &VSMenuScene::updateFadingOut,
        &VSMenuScene::updateSettingsEntering,
        &VSMenuScene::updateSettingsRecoiling,
        &VSMenuScene::updateSettingsLeaving,
        &VSMenuScene::updateCoursesEntering,
        &VSMenuScene::updateCoursesRecoiling,
        &VSMenuScene::updateCoursesLeaving,
        &VSMenuScene::updateOKGoesDown,
        &VSMenuScene::updateOKComesUp,
        &VSMenuScene::updateCoursesArrived
    };
    Touch::updatePlayers();
    if (frameTimer > 0)
        frameTimer--;
    (this->*functions[state])();
    return 1;
}

void VSMenuScene::slidePageIn()
{
    if (frameTimer != 0)
        return;
    Math::lerpFx32(page.y, 0, FX32(0.25), PAGE_SPEED_MAX, FX32(5));
}

void VSMenuScene::onCleanupResources()
{
}

s32 VSMenuScene::onDestroy()
{
    text.unloadFile();
    SubScroll::stop();
    return 1;
}

s32 VSMenuScene::onCreate()
{
    Game::reset();
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);

    Game::visiblePlaneMain = GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    GX_SetVisiblePlane(GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ);
    GXS_SetVisiblePlane(Wifi::isParent() ? PLANES_PAGE | GX_PLANE_BG1 : PLANES_PAGE);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    G2_SetBG2Priority(0);
    G2_SetBG3Priority(1);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    G2_SetBG2Control(GX_BGCNT(0, 0, 0, 1, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 1, 1, 0));
    G2S_SetBG0Control(GX_BGCNT(0, 0, 6, 0, 0));
    G2S_SetBG1Control(GX_BGCNT(3, 0, 7, 0, 0));
    G2S_SetBG2Control(GX_BGCNT(3, 0, 11, 0, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 15, 0, 0));
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    G2S_BG0Mosaic(false);
    G2S_BG1Mosaic(false);
    G2S_BG2Mosaic(false);
    G2S_BG3Mosaic(false);
    loadTiles();
    loadScreens();
    loadLayout();

    frameTimer = ENTER_DELAY;
    page.x = 0;
    page.y = PAGE_AWAY;
    moveFrameWithPage();
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(page.x >> 12, page.y >> 12);
    G2S_SetBG2Offset(page.x >> 12, page.y >> 12);
    G2S_SetBG3Offset(0, 0);

    Game::resetPlayerState();
    Stage::resetEvents();
    loadPalettes();
    text.loadFile(Font::SCRIPT_VS);
    text.setConnectText(Wifi::isParent() ? TEXT_CHOOSE_MODE : TEXT_MODE_IS_CHOSEN);

    if (previousSceneID == SCENE_VS_CONNECT || previousSceneID == SCENE_MULTIBOOT_CHILD
        || previousSceneID == SCENE_VS_RESULT) {
        // A new match. The settings are those of the one before.
        row = ROW_WINS;
        course = 0;
        if (previousSceneID != SCENE_VS_RESULT) {
            winsOption = 1;
            starsOption = 1;
            livesOption = LIVES_ENDLESS;
            courseMode = COURSE_CHOSEN_EACH_TIME;
        }
        gamesPlayed = 0;
        wins[0] = 0;
        wins[1] = 0;
        playedCourses = 0;
        state = FADING_IN;
    }
    else if (previousSceneID == SCENE_STAGE) {
        if (courseMode == COURSE_RANDOM) {
            // One of those that weren't played yet; as many as the match can still have games.
            u8 gamesLeft = winCounts[winsOption] * 2 - 1 - gamesPlayed;
            u8 pick = Net::getRandomBelow(gamesLeft);
            s32 found = 0;
            s32 i;
            for (i = 0; i < COURSE_COUNT; i++) {
                if (!(playedCourses & 1 << i)) {
                    if (found == pick)
                        break;
                    found++;
                }
            }
            course = i;
            playCourse();
            return 1;
        }
        state = COURSES_SETUP;
        loadLayout();
    }
    SubScroll::start();
    SND::playBGM(BGM_VS_SELECT, false);
    wifiIconOBJIndex = WIFI_ICON_TILE;
    return 1;
}

VSMenuScene::~VSMenuScene()
{
}

VSMenuScene::VSMenuScene()
    : unk6C(0)
{
}

void VSMenuScene::loadLayout()
{
    if (state == FADING_IN || state == COURSES_LEAVING) {
        BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_SETTINGS_BOXES, false);
        UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_SETTINGS_LAYOUT, false), boxes);
    }
    else {
        BNBL* boxes = (BNBL*)FS::Cache::loadFile(FILE_COURSES_BOXES, false);
        UI::initSub(NULL, (BNCL*)FS::Cache::loadFile(FILE_COURSES_LAYOUT, false), boxes);
    }
    layout = UI::bnclSub->getObjects();
}

void VSMenuScene::loadScreens()
{
    FS::loadFileLZ77(FILE_TEXT_SCREEN, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_BACK_SCREEN_MAIN, G2_GetBG3ScrPtr());
    FS::loadFileLZ77(FILE_BAR_SCREEN, G2S_GetBG0ScrPtr());

    // The settings on the left, the courses on the right, nothing below.
    frameScreen = FS::Cache::loadFile(FILE_OK_SCREEN, true);
    frameScreenSize = FS::getDecompressedFileSize(FILE_OK_SCREEN);
    MI_CpuCopy8(frameScreen, G2S_GetBG1ScrPtr(), frameScreenSize);
    FS::loadFileLZ77(FILE_COURSE_FRAME_SCREEN, (u8*)G2S_GetBG1ScrPtr() + SCREEN_BLOCK);
    MI_CpuClear8((u8*)G2S_GetBG1ScrPtr() + 2 * SCREEN_BLOCK, 2 * SCREEN_BLOCK);
    FS::loadFileLZ77(FILE_SETTINGS_SCREEN, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_COURSES_SCREEN, (u8*)G2S_GetBG2ScrPtr() + SCREEN_BLOCK);
    MI_CpuClear8((u8*)G2S_GetBG2ScrPtr() + 2 * SCREEN_BLOCK, 2 * SCREEN_BLOCK);
    FS::loadFileLZ77(FILE_BACK_SCREEN, G2S_GetBG3ScrPtr());
}

void VSMenuScene::loadPalettes()
{
    FS::loadFileLZ77(FILE_PALETTES, (void*)GX_PLTT);
    FS::loadFileLZ77(FILE_SPRITE_PALETTES, (void*)(GX_PLTT + 0x200));
    MIi_CpuCopyFast((void*)GX_PLTT, (void*)GXS_PLTT, 7 * 16 * sizeof(u16));
    MIi_CpuCopyFast((void*)(GX_PLTT + 0x200), (void*)GXS_OBJ_PLTT, 13 * 16 * sizeof(u16));
}

void VSMenuScene::loadTiles()
{
    FS::loadFileLZ77(FILE_TILES, G2_GetBG2CharPtr());
    FS::loadFileLZ77(FILE_TILES, G2S_GetBG1CharPtr());
    FS::loadFileLZ77(FILE_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
}

Object* VSMenuScene::construct()
{
    return new VSMenuScene;
}

ObjectProfile VSMenuScene::profile = { construct, SCENE_VS_MENU, 13 };
