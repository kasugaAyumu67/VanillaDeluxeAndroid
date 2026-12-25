// ov130
#include "Minigame/ResultScene.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Math/Math.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/App.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_RESULTS_SCREEN 0xD803              // of the archive mg_menu_common
#define FILE_FINAL_RESULTS_SCREEN 0xD804
#define FILE_VICTORY_SCREEN 0xD811
#define FILE_DEFEAT_SCREEN 0xD812
#define FILE_VICTORY_PATTERN 0xD813
#define FILE_VICTORY_TILES 0xD81A
#define FILE_DEFEAT_TILES 0xD81B

#define PARTICLES_VICTORY_A 11
#define PARTICLES_VICTORY_B 12

#define SCALE_START FX32(8)
#define SCALE_START_SPEED FX32(0.5)
#define SCALE_SPEED FX32(0.015625)
#define PICTURE_CENTER_X 128
#define PICTURE_CENTER_Y 152
#define PICTURE_FALL 160
#define PICTURE_GRAVITY FX32(0.5)

#define BANNER_HIDDEN_Y (-24)
#define BANNER_Y 16
#define BANNER_SPEED 3
#define BUTTON_SPEED FX32(32)

#define TOUCH_FRAMES 40                         // of the picture with the stylus, in frames of the display
#define TOUCH_SIGN_FRAMES 60
#define TOUCH_SIGN_DARK_FRAMES 36
#define SHORT_PAUSE 30

s32 unusedResults[4];
ResultPicture resultPicture;

const s32 placeSounds[] = {
    Sound::SFX_VS_RES_DISPLAYNAME_1, Sound::SFX_VS_RES_DISPLAYNAME_2, Sound::SFX_VS_RES_DISPLAYNAME_3,
    Sound::SFX_VS_RES_DISPLAYNAME_4
};
const s16 winnerPlateY[4][4] = {                // by sharedWins
    { 96 },
    { 56, 104 },
    { 48, 88, 128 },
    { 48, 88, 128, 168 }
};
const s16 loserPlateY[4][4] = {                 // by loserCount; from the last one on, from 1
    { 0 },
    { 0, 96 },
    { 0, 136, 56 },
    { 0, 144, 88, 32 }
};
fx32 pictureScaleLimits[] = { FX32(1.25), FX32(1) };

ResultScene::~ResultScene()
{
}

void ResultPicture::animate()
{
    if (!shrinking) {
        scale += scaleSpeed;
        if (scale >= pictureScaleLimits[shrinking]) {
            scale = pictureScaleLimits[shrinking];
            shrinking = true;
        }
    } else {
        scale -= scaleSpeed;
        if (scale <= pictureScaleLimits[shrinking]) {
            scale = pictureScaleLimits[shrinking];
            scaleSpeed = SCALE_SPEED;
            shrinking = false;
        }
    }
    matrix.m[0][0] = FX_Mul(FX_CosIdx(0), scale);
    matrix.m[0][1] = FX_Mul(FX_SinIdx(0), scale);
    matrix.m[1][0] = -matrix.m[0][1];
    matrix.m[1][1] = matrix.m[0][0];
}

bool ResultPicture::setup(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y, s32 subScreen)
{
    this->matrix = *matrix;
    this->centerX = centerX;
    this->centerY = centerY;
    this->x = x;
    this->y = y;
    this->subScreen = subScreen;
    scale = SCALE_START;
    scaleSpeed = SCALE_START_SPEED;
    shrinking = true;
    return true;
}

bool ResultPicture::commitFrame()
{
    if (subScreen)
        G2S_SetBG3Affine(&matrix, centerX, centerY, x, y);
    else
        G2_SetBG3Affine(&matrix, centerX, centerY, x, y);
    return true;
}

void ResultScene::updatePicture()
{
    if (playerPlaces[Net::localAid] == 0) {
        resultPicture.animate();
        return;
    }
    if (pictureMaxSpeed == 0)
        return;
    pictureSpeed += PICTURE_GRAVITY;
    if (pictureSpeed >= pictureMaxSpeed)
        pictureSpeed = pictureMaxSpeed;
    pictureY -= pictureSpeed;
    if (pictureY <= pictureEndY) {
        pictureY = pictureEndY;
        pictureMaxSpeed >>= 1;
        if (pictureMaxSpeed == FX32(1))
            pictureMaxSpeed = 0;
        else
            pictureSpeed = -(pictureSpeed >> 1);
    }
    resultPicture.setup(&pictureMatrix, PICTURE_CENTER_X, PICTURE_CENTER_Y, 0, pictureY >> 12, pictureOnSubScreen);
}

// It is on the upper screen, unless the plates of four winners need all of that.
void ResultScene::loadPicture()
{
    fx32 scale;
    s32 subScreen;
    if (playerPlaces[Net::localAid] == 0) {
        FS::loadFileLZ77(FILE_VICTORY_PATTERN, G2_GetBG2ScrPtr());
        FS::loadFileLZ77(FILE_VICTORY_PATTERN, G2S_GetBG2ScrPtr());
        scale = FX32(16);
        if (sharedWins == 3) {
            FS::loadFileLZ77(FILE_VICTORY_TILES, G2S_GetBG3CharPtr());
            FS::loadFileLZ77(FILE_VICTORY_SCREEN, G2S_GetBG3ScrPtr());
            pictureTop = 61;
            subScreen = true;
        } else {
            FS::loadFileLZ77(FILE_VICTORY_TILES, G2_GetBG3CharPtr());
            FS::loadFileLZ77(FILE_VICTORY_SCREEN, G2_GetBG3ScrPtr());
            subScreen = false;
            if (sharedWins == 2)
                pictureTop = -19;
            else
                pictureTop = -3;
        }
    } else {
        FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG2ScrPtr());
        FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG2ScrPtr());
        scale = FX32(1);
        if (sharedWins == 3) {
            FS::loadFileLZ77(FILE_DEFEAT_TILES, G2S_GetBG3CharPtr());
            FS::loadFileLZ77(FILE_DEFEAT_SCREEN, G2S_GetBG3ScrPtr());
            pictureTop = 61;
            subScreen = true;
        } else {
            FS::loadFileLZ77(FILE_DEFEAT_TILES, G2_GetBG3CharPtr());
            FS::loadFileLZ77(FILE_DEFEAT_SCREEN, G2_GetBG3ScrPtr());
            subScreen = false;
            if (sharedWins == 2)
                pictureTop = -19;
            else
                pictureTop = -3;
        }
        pictureOnSubScreen = subScreen;
        pictureEndX = 0;
        pictureEndY = pictureTop << 12;
        pictureX = pictureEndX;
        pictureY = (pictureTop + PICTURE_FALL) << 12;
        pictureSpeed = 0;
        pictureMaxSpeed = FX32(8);
        pictureTop += PICTURE_FALL;
    }
    pictureMatrix.m[0][0] = FX_Mul(FX_CosIdx(0), scale);
    pictureMatrix.m[0][1] = FX_Mul(FX_SinIdx(0), scale);
    pictureMatrix.m[1][0] = -pictureMatrix.m[0][1];
    pictureMatrix.m[1][1] = pictureMatrix.m[0][0];
    resultPicture.setup(&pictureMatrix, PICTURE_CENTER_X, PICTURE_CENTER_Y, 0, pictureTop, subScreen);
}

void ResultScene::chooseChooser()
{
    s8 candidates[4] = { -1, -1, -1, -1 };
    s8* next = candidates;
    s32 count = 0;
    s32 place = 3;
    do {
        for (s32 i = 0; i < playerCount; i++) {
            if (playerPlaces[(u8)i] == place) {
                *next++ = i;
                count++;
            }
        }
        place--;
    } while (count == 0);
    if (count <= 1)
        chooser = candidates[0];
    if (count > 1)
        chooser = candidates[(Net::getRandom() >> 16) % (u32)count];
    setChooser(chooser);
}

bool ResultScene::updateRanking()
{
    bool moving = false;
    for (s32 i = 0; i < playerCount; i++)
        plates[i].update();

    switch (rankingStep) {
    case PLATES_LEAVING:
        for (s32 i = 0; i < playerCount; i++) {
            if (!plates[i].isThere())
                moving = true;
        }
        if (moving)
            break;
        for (s32 i = 0; i < playerCount; i++) {
            plates[i].slideOut();
            plates[i].showRank = true;
            plates[i].updateRank(order);
        }
        rankingTimer = SHORT_PAUSE;
        rankingStep = WAIT_BANNER;
        break;
    case WAIT_BANNER:
        rankingTimer--;
        if (rankingTimer == 0)
            rankingStep = CHANGE_BANNER;
        break;
    case CHANGE_BANNER:
        if (banner == RESULTS) {
            bannerY -= BANNER_SPEED;
            if (bannerY <= BANNER_HIDDEN_Y)
                banner = TOTAL_POINTS;
        } else if (bannerY < BANNER_Y) {
            bannerY += BANNER_SPEED;
            if (bannerY >= BANNER_Y) {
                bannerY = BANNER_Y;
                rankingTimer = SHORT_PAUSE;
                rankingStep = WAIT_PLATES;
            }
        }
        break;
    case WAIT_PLATES:
        rankingTimer--;
        if (rankingTimer == 0) {
            current = playerCount - 1;
            plates[playersByPlace[current]].slideIn(order);
            rankingStep = PLATES_RETURNING;
        }
        break;
    case PLATES_RETURNING:
        for (s32 i = 0; i < playerCount; i++) {
            if (!plates[i].isThere())
                moving = true;
        }
        if (moving)
            break;
        current--;
        if (current == 0xFF) {
            for (s32 i = 0; i < playerCount; i++)
                plates[i].showRank = true;
            rankingStep = RANKING_DONE;
        } else {
            plates[playersByPlace[current]].slideIn(order);
        }
        break;
    case RANKING_DONE:
        return true;
    }
    return false;
}

void ResultScene::sortByPoints()
{
    u16 points[4] = { 0, 0, 0, 0 };
    points[0] = matchPoints[0];
    order[0] = 0;
    for (s32 i = 1; i < 4; i++) {
        u16 own = matchPoints[(u8)i];
        s32 j;
        for (j = 0; j < i; j++) {
            if (points[j] < own) {
                for (s32 k = i; k > j; k--) {
                    order[k] = order[k - 1];
                    points[k] = points[k - 1];
                }
                order[j] = i;
                points[j] = own;
                break;
            }
        }
        if (j == i) {
            order[j] = i;
            points[j] = own;
        }
    }

    for (s32 i = 0; i < playerCount;) {
        setPlace(order[i], i);
        u16 shared = 0;
        for (s32 j = i + 1; j < playerCount; j++) {
            if (points[i] != points[j])
                break;
            setPlace(order[j], i);
            shared++;
        }
        if (i == 0)
            sharedWins = shared;
        i += shared + 1;
    }
    for (s32 i = 0; i < playerCount; i++)
        playersByPlace[(u8)i] = order[i];
    chooseChooser();
}

// Those who share a place: first who has more points in the match.
void ResultScene::sortByPlaces()
{
    u16 points[4] = { 0, 0, 0, 0 };
    u8 players[4] = { 0, 0, 0, 0 };
    u8 sorted = 0;
    for (s32 place = 0; place < 4; place++) {
        u8 count = 0;
        for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
            if (playerPlaces[(u8)i] == place) {
                players[count] = i;
                points[count] = matchPoints[(u8)i];
                count++;
            }
        }
        if (count > 1) {
            for (s32 i = 0; i < count - 1; i++) {
                for (s32 j = i + 1; j < count; j++) {
                    if (points[i] < points[j]) {
                        u8 player = players[i];
                        players[i] = players[j];
                        players[j] = player;
                        u16 own = points[i];
                        points[i] = points[j];
                        points[j] = own;
                    }
                }
            }
            for (s32 i = 0; i < count; i++)
                order[sorted++] = players[i];
        } else if (count == 1) {
            order[sorted++] = players[0];
        }
    }
}

void clearUnusedResults()
{
    for (s32 i = 0; i < 4; i++)
        unusedResults[i] = 0;
}

void ResultScene::drawChooser()
{
    if (isChooser()) {
        drawBottomPicture(menuSprites[MENU_YOU_CHOOSE], 128, 168);
        return;
    }
    drawBottomPicture(menuSprites[MENU_OTHER_CHOOSES], 128, 168);
    s32 x = App::region == 'J' ? 128 : 80;
    drawBottomPicture(menuSprites[MENU_PLAYER_NUMBERS + getChooser()], x, 162);
}

void ResultScene::drawRank()
{
    s32 rank = plates[Net::localAid].rank;
    if (getMatchMode() == MATCH_FREE_PLAY && step >= PLATES_TO_RANKS && step <= WAIT_TOUCH_AFTER_RANKING)
        drawBottomPicture(menuSprites[MENU_LARGE_RANKS + rank], 128, 64);
    else
        drawBottomPicture(menuSprites[MENU_LARGE_RANKS + rank], 128, 96);
}

void ResultScene::drawBanner()
{
    drawTopPicture(menuSprites[MENU_RESULTS + banner], 128, bannerY, OWN_PALETTE, 1);
}

void ResultScene::drawTouch()
{
    if (ready)
        return;
    touchTimer += Game::vblanksPerFrame;
    if (touchTimer >= TOUCH_FRAMES)
        touchTimer = 0;
    if (touchTimer < TOUCH_FRAMES / 2)
        drawBottomPicture(menuSprites[MENU_TOUCH], 232, 168);
    else
        drawBottomPicture(menuSprites[MENU_TOUCH + 1], 232, 168);
}

void ResultScene::drawTouchSign()
{
    touchSignTimer++;
    if (touchSignTimer >= TOUCH_SIGN_FRAMES)
        touchSignTimer = 0;
    if (touchSignTimer >= TOUCH_SIGN_DARK_FRAMES)
        drawBottomPicture(menuSprites[MENU_OK], 128, touchSignY);
    else
        drawBottomPicture(menuSprites[MENU_OK + 1], 128, touchSignY);
}

void ResultScene::drawMissingPoints()
{
    u8 x = App::region == 'J' ? 112 : 152;
    u16 points = matchPoints[Net::localAid];
    bool started = false;
    if (points >= POINTS_TO_WIN)
        return;
    drawBottomPicture(menuSprites[MENU_POINTS_TO_VICTORY], 128, 136);
    s32 missing = POINTS_TO_WIN - points;
    if (missing >= 100) {
        drawBottomPicture(menuSprites[MENU_LARGE_DIGITS + missing / 100], x, 144);
        missing %= 100;
        started = true;
    }
    if (started || missing >= 10) {
        drawBottomPicture(menuSprites[MENU_LARGE_DIGITS + missing / 10], (u8)(x + 16), 144);
        missing %= 10;
    }
    drawBottomPicture(menuSprites[MENU_LARGE_DIGITS + missing], (u8)(x + 32), 144);
}

s32 ResultScene::onDestroy()
{
    frameHook = NULL;
    Net::clearUnused2A();
    return 1;
}

s32 ResultScene::onRender()
{
    Particle::Handler::renderParticles();
    unusedTimer++;
    if (unusedTimer >= 60)
        unusedTimer = 0;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        plates[i].draw();
    drawBanner();

    if (getMatchMode() == MATCH_FREE_PLAY) {
        tryAgainButton.show();
        changeGameButton.show();
        if ((step >= WAIT_ROUND_POINTS && step < RANKING) ||
            (step >= PLATES_TO_RANKS && step <= WAIT_TOUCH_AFTER_RANKING)) {
            drawRank();
            if (step == WAIT_TOUCH_AFTER_RANKING)
                drawMissingPoints();
        }
        if (step == END) {
            if (touchSignY != 0) {
                if (!ready)
                    drawTouchSign();
            } else {
                drawChooser();
            }
        } else if (step == WAIT_TOUCH || step == WAIT_TOUCH_AFTER_RANKING) {
            drawTouch();
        }
        return 1;
    }

    if ((step >= WAIT_ROUND_POINTS && step < RANKING) || step == PLATES_TO_RANKS)
        drawRank();
    if (step == END) {
        if (banner != FINAL_RESULTS)
            drawRank();
        if (touchSignY != 0) {
            if (!ready)
                drawTouchSign();
        } else {
            drawTouch();
        }
    } else if (step == WAIT_TOUCH) {
        drawTouch();
    }
    return 1;
}

inline bool ResultScene::isAnyTouched() const
{
    for (s32 i = 0; i < playerCount; i++) {
        if (Touch::isPressed(Touch::consoles[i]))
            return true;
    }
    return false;
}

// True once, at the end. It must have been set.
inline bool ResultScene::updateTimer()
{
    timer -= Game::vblanksPerFrame;
    return timer == 0;
}

inline void ResultScene::runEmitters()
{
    if (playerPlaces[Net::localAid] != 0)
        return;
    emitterIDs[0] = Particle::Handler::runEmitter(emitterIDs[0], PARTICLES_VICTORY_A, Vec3(0, 0, 0), NULL, NULL, NULL, NULL);
    emitterIDs[1] = Particle::Handler::runEmitter(emitterIDs[1], PARTICLES_VICTORY_B, Vec3(0, 0, 0), NULL, NULL, NULL, NULL);
}

// All have to touch the sign: then back to the menu.
inline void ResultScene::updateMatchEnd()
{
    if (!ready) {
        if (!Touch::isPressed(Touch::consoles[Touch::localConsoleID]))
            return;
        const Touch::State& touch = Touch::consoles[Net::localAid];
        if ((u8)(touch.x - 88) < 128 && (u8)(touch.y - touchSignY + 32) < 48) {
            Net::setMarker(0);
            ready = true;
            Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
        }
    } else if (!leaving && Net::checkMarker(0)) {
        for (u8 i = 0; i < playerCount; i++)
            setPlace(i, order[i]);
        setDefaultFader();
        switchScene(SCENE_MULTIPLAYER_MENU, 0, GX_COLOR_WHITE);
        Sound::playSFX(Sound::SFX_SYS_DECIDE);
        Net::clearMarker(0);
        leaving = true;
    }
}

s32 ResultScene::onUpdate()
{
    bool moving = false;
    if (Math::frameCounter & 1)
        particles.updateParticles();

    switch (step) {
    case FADE_IN:
        if (currentFader->isFadedIn()) {
            getMatchMode();
            timer = SHORT_PAUSE;
            current = playerCount - 1;
            plates[order[current]].slideToMiddle();
            step = PLATES_COMING;
        }
        break;
    case PLATES_COMING:
        if (timer != 0) {
            timer -= Game::vblanksPerFrame;
            break;
        }
        for (s32 i = 0; i < playerCount; i++)
            plates[i].update();
        for (s32 i = current; i < playerCount; i++) {
            if (!plates[order[i]].isThere())
                moving = true;
        }
        if (moving)
            break;
        current--;
        if (current == 0xFF) {
            timer = SHORT_PAUSE;
            step = WAIT_ROUND_POINTS;
        } else {
            plates[order[current]].slideToMiddle();
        }
        break;
    case WAIT_ROUND_POINTS:
        if (updateTimer()) {
            for (u8 i = 0; i < playerCount; i++)
                plates[i].showRoundPoints = true;
            timer = 120;
            Sound::playSFX(Sound::SFX_VS_RES_DISPLAYPOINT);
            step = SHOW_ROUND_POINTS;
        }
        break;
    case SHOW_ROUND_POINTS:
        if (updateTimer())
            step = COUNT_POINTS;
        break;
    case COUNT_POINTS: {
        bool counting = false;
        for (u8 i = 0; i < playerCount; i++) {
            plates[i].countPoint();
            if (plates[i].roundPoints != 0)
                counting = true;
        }
        if (counting)
            break;
        for (u8 i = 0; i < playerCount; i++)
            plates[i].showRoundPoints = false;
        timer = SHORT_PAUSE;
        step = POINTS_COUNTED;
        break;
    }
    case POINTS_COUNTED:
        if (updateTimer()) {
            u8 roundsLeft = getRoundCount() - getRound();
            if (getMatchMode() == MATCH_SHUFFLE && roundsLeft == 0) {
                timer = 60;
            } else {
                rankingStep = PLATES_LEAVING;
                for (s32 i = 0; i < playerCount; i++)
                    plates[i].slideOut();
            }
            step = WAIT_TOUCH;
        }
        break;
    case WAIT_TOUCH:
        if (isAnyTouched()) {
            Sound::playSFX(Sound::SFX_SYS_DECIDE);
            sortByPoints();
            u8 roundsLeft = getRoundCount() - getRound();
            matchOver = false;
            if (getMatchMode() == MATCH_FREE_PLAY) {
                for (u8 i = 0; i < playerCount; i++) {
                    if (matchPoints[i] >= POINTS_TO_WIN)
                        matchOver = true;
                }
            }
            if ((getMatchMode() == MATCH_SHUFFLE && roundsLeft == 0) ||
                (getMatchMode() == MATCH_FREE_PLAY && matchOver)) {
                timer = 1;
                Sound::fadeMusic(0, 0x8777);
                step = MUSIC_FADING;
            } else {
                timer = 0;
                current = playerCount - 1;
                step = RANKING;
            }
        }
        break;
    case RANKING:
        if (timer != 0) {
            timer -= Game::vblanksPerFrame;
            break;
        }
        if (updateRanking()) {
            for (s32 i = 0; i < playerCount; i++)
                plates[i].slideToRank();
            Sound::playSFX(Sound::SFX_SYS_VSTOTAL);
            step = PLATES_TO_RANKS;
        }
        break;
    case PLATES_TO_RANKS:
        for (s32 i = 0; i < playerCount; i++) {
            plates[i].update();
            if (!plates[i].isThere())
                moving = true;
        }
        if (moving)
            break;
        if (getMatchMode() == MATCH_FREE_PLAY) {
            step = WAIT_TOUCH_AFTER_RANKING;
        } else {
            touchSignY = 0;
            step = END;
        }
        break;
    case WAIT_TOUCH_AFTER_RANKING:
        if (isAnyTouched()) {
            Sound::playSFX(Sound::SFX_SYS_DECIDE);
            tryAgainButton.setup();
            changeGameButton.setup();
            tryAgainButton.slideTo(Vec2(FX32(88), FX32(40)), BUTTON_SPEED);
            changeGameButton.slideTo(Vec2(FX32(168), FX32(112)), BUTTON_SPEED);
            step = END;
        }
        break;
    case MUSIC_FADING:
        if (updateTimer()) {
            setFader(&shapeFader);
            shapeFader.setShape(ShapeFader::STAR);
            shapeFader.fadeOut(1, 0);
            step = CLOSING;
        }
        break;
    case CLOSING:
        if (shapeFader.isFadedOut()) {
            for (s32 i = 0; i < playerCount; i++)
                plates[i].screen = ResultPlate::NOWHERE;
            FS::loadFileLZ77(FILE_FINAL_RESULTS_SCREEN, G2_GetBG1ScrPtr());
            loadPicture();
            for (s32 i = 0; i < playerCount; i++)
                plates[i].updateRank(order);
            loserCount = playerCount - 1 - sharedWins;
            setFader(&shapeFader);
            shapeFader.setShape(ShapeFader::STAR);
            shapeFader.fadeIn(1, 0);
            banner = FINAL_RESULTS;
            step = OPENING;
        }
        break;
    case OPENING:
        if (shapeFader.isFadedIn()) {
            current = playerCount - 1;
            timer = 50;
            step = SHOW_PLAYERS;
        }
        break;
    case SHOW_PLAYERS:
        if (timer != 0) {
            timer -= Game::vblanksPerFrame;
            break;
        }
        if (current == sharedWins) {
            u8 above = sharedWins == 0;
            for (s32 i = 0; i <= sharedWins; i++)
                plates[order[i]].show(winnerPlateY[sharedWins][i], ResultPlate::ON_TOP, above);
            timer = 80;
            Sound::playSFX(placeSounds[playerPlaces[order[current]]]);
            step = SHOW_PICTURE;
        } else {
            plates[order[current]].show(loserPlateY[loserCount][playerCount - current], ResultPlate::ON_BOTTOM,
                                        ResultPlate::RANK_ABOVE);
            Sound::playSFX(placeSounds[playerPlaces[order[current]]]);
            current--;
            timer = current == sharedWins ? 60 : 50;
        }
        break;
    case SHOW_PICTURE:
        timer -= Game::vblanksPerFrame;
        runEmitters();
        if (timer == 0) {
            if (sharedWins != 3) {
                visiblePlanes = GX_PLANE_ALL;
            } else {
                visiblePlanesSub = GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
                visiblePlanes |= GX_PLANE_BG0;
            }
            s32 music;
            if (sharedWins == playerCount - 1)
                music = Sound::BGM_VS_DRAW;
            else if (playerPlaces[Net::localAid] == 0)
                music = Sound::BGM_VS_VICTORY;
            else
                music = Sound::BGM_VS_DEFEAT;
            Sound::mixMusic(music, 0, FULL_VOLUME, FX32(FULL_VOLUME), true);
            mainMusicStarted = false;
            step = END;
            touchSignY = sharedWins == 0 ? 181 : 176;
        }
        break;
    case END:
        runEmitters();
        if (mainMusicStarted == false && Sound::countSecondMusic() == 0) {
            Sound::fadeMusic(FULL_VOLUME, 0x21DD);
            mainMusicStarted = true;
        }
        if (getMatchMode() == MATCH_SHUFFLE) {
            updatePicture();
            if (getRoundCount() == getRound()) {
                updateMatchEnd();
            } else if (isAnyTouched()) {
                ready = true;
                Sound::playSFX(Sound::SFX_SYS_DECIDE);
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::STAR);
                switchScene(SCENE_SHUFFLE, 0, 0);
                Net::clearMarker(0);
                leaving = true;
            }
        } else if (matchOver) {
            updatePicture();
            updateMatchEnd();
        } else {
            tryAgainButton.advance();
            changeGameButton.advance();
            if (tryAgainButton.isPressed(chooser)) {
                setFader(&shapeFader);
                shapeFader.setShape(ShapeFader::STAR);
                switchScene(archiveScene, 0, 0);
                Sound::playSFX(Sound::SFX_SYS_DECIDE);
                tryAgainButton.enabled = false;
                changeGameButton.enabled = false;
            } else if (changeGameButton.isPressed(chooser)) {
                setDefaultFader();
                switchScene(SCENE_FREE_PLAY, 0, GX_COLOR_WHITE);
                Sound::playSFX(Sound::SFX_SYS_DECIDE);
                tryAgainButton.enabled = false;
                changeGameButton.enabled = false;
            }
        }
        break;
    }
    return 1;
}

s32 ResultScene::onCreate()
{
    disableVRAMBanks();
    GX_SetBankForTex(GX_VRAM_A);
    GX_SetBankForTexPltt(GX_VRAM_G);
    GX_SetBankForBG(GX_VRAM_E | GX_VRAM_F);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    GX_SetDispSelect(true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 1, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(1);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    G2_SetBG1Control(GX_BGCNT(0, 0, 2, 0, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 0, 0));
    G2_SetBG3Control(GX_BGCNT(1, 0, 0, 2, 0));
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(0);

    // The last place becomes 3, however many players there are.
    playerCount = Net::connectedConsoleCount;
    bool found = false;
    u8 place;
    for (place = 3; place != 0; place--) {
        for (u8 i = 0; i < playerCount; i++) {
            if (playerPlaces[i] == place)
                found = true;
        }
        if (found)
            break;
    }
    if (found && place != 0 && place < 3) {
        lastPlace = place;
        for (u8 i = 0; i < playerCount; i++) {
            if (playerPlaces[i] == place)
                setPlace(i, 3);
        }
    } else {
        lastPlace = 3;
    }
    sortByPlaces();
    for (u8 i = 0; i < playerCount; i++)
        roundPoints[i] = getStarPoints(playerPlaces[i]);

    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
    loadBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_RESULTS_SCREEN, G2_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG2ScrPtr());
    loadMenuSprites();
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    initTextureMemory();
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_LightColor(1, GX_COLOR_WHITE);
    camera.target.x = 0;
    camera.target.y = 0;
    camera.target.z = 0;
    camera.position.x = 0;
    camera.position.y = 0;
    camera.position.z = FX32(4);
    camera.halfFieldOfView = 0x800;
    camera.apply();

    G2S_SetBG2Control(GX_BGCNT(0, 0, 1, 0, 0));
    G2S_SetBG3Control(GX_BGCNT(1, 0, 0, 2, 0));
    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(0);
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG2CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_PATTERN, G2S_GetBG2ScrPtr());
    loadSubMenuSprites();
    setSubBG2Offset(0, 0);
    visiblePlanesSub = GX_PLANE_BG2 | GX_PLANE_OBJ;

    // The ranks to show: without the gaps that the 3 has made.
    u8 lastCount = 0;
    for (u8 i = 0; i < playerCount; i++) {
        if (playerPlaces[i] == 3)
            lastCount++;
    }
    bool nobodyWon = lastCount == playerCount;
    u8 ranks[4];
    if (!nobodyWon) {
        u8 rank = 0;
        for (u8 place = 0; place < 4; place++) {
            u8 count = 0;
            for (u8 i = 0; i < playerCount; i++) {
                if (playerPlaces[i] == place) {
                    ranks[i] = rank;
                    count++;
                }
            }
            rank += count;
        }
    }
    for (u8 i = 0; i < playerCount; i++) {
        s32 rank = nobodyWon ? 0 : ranks[i];
        plates[i].setup(i, rank, matchPoints[i], roundPoints[i], order, nobodyWon);
        unkC28[i] = 0;
        unkC8D[i] = 0;
        s32 missing = 4 - playerCount;
        unkC95[order[i]] = (i * (missing * 32 + 160) + missing * 64 + 168) / 4 + 8;
        unkC91[order[i]] = 128;
    }
    if (getMatchMode() == MATCH_FREE_PLAY) {
        tryAgainButton.setup();
        changeGameButton.setup();
    }

    frameHook = &resultPicture;
    banner = RESULTS;
    ready = false;
    leaving = false;
    touchTimer = 0;
    unusedTimer = 0;
    bannerY = BANNER_Y;
    mainMusicStarted = -1;
    chooser = getMatchMode() == MATCH_FREE_PLAY ? getChooser() : 0;
    setFader(&shapeFader);
    shapeFader.setShape(ShapeFader::STAR);
    Game::setFrameLength(1);
    Sound::playMusic(Sound::BGM_VS_RESULT_W);
    enable3D();
    particles.init(0);
    return 1;
}

Object* createResultScene()
{
    return new ResultScene;
}

ObjectProfile resultSceneProfile = { createResultScene, SCENE_RESULTS, SCENE_RESULTS };

}
