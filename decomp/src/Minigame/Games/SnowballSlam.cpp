// ov129
#include "Minigame/Games/SnowballSlam.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define FILE_SNOWBALL_SLAM_BG_TILES 0xE900
#define FILE_SNOWBALL_SLAM_EDGE 0xE902          // screen data
#define FILE_SNOWBALL_SLAM_FIELD 0xE903
#define FILE_SNOWBALL_SLAM_TILES 0xE904         // sprites
#define FILE_SNOWBALL_SLAM_PALETTE 0xE905
#define FILE_SNOWBALL_BG_PALETTE 0xDF02         // shared with Snowball Slalom

#define ROUND_SECONDS 60
#define SECOND_FRAMES 60
#define SCREEN_GAP 40
#define EDGE_FIELD_OF_VIEW 0x400

static s32 gap = SCREEN_GAP;

const s32 SnowballSlam::placesOf2[PLAYER_COUNT] = { 0, 1, 2, 3 };

const s32 SnowballSlam::placesOf3[ARRANGEMENT_COUNT][PLAYER_COUNT] = {
    { 0, 1, 2, 3 },
    { 0, 2, 1, 3 },
    { 1, 0, 2, 3 }
};

const s32 SnowballSlam::placesOf4[ARRANGEMENT_COUNT][PLAYER_COUNT] = {
    { 0, 1, 2, 3 },
    { 0, 2, 1, 3 },
    { 0, 1, 3, 2 }
};

static const u32 snowballSlamArchives[] = {
    FS::Archive::ARCHIVE_SNOWBALL, FS::Archive::ARCHIVE_VS_SNOWBALL, FS::Archive::ARCHIVE_SNOWWAR, FS::Archive::ARCHIVE_END
};

GameProfile snowballSlamProfile = {
    SnowballSlam::create, SCENE_VS_SNOWBALL_SLAM, SCENE_VS_SNOWBALL_SLAM, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINISNOW2, snowballSlamArchives
};

SnowballSlam::~SnowballSlam()
{
}

void SnowballSlam::burst(const Vec3& position)
{
    u32 powderID = Particle::Handler::runEmitter(0, 4, Vec3(position.x, position.y, position.z), NULL, NULL, NULL, NULL);
    u32 lumpsID = Particle::Handler::runEmitter(0, 5, Vec3(position.x, position.y, position.z), NULL, NULL, NULL, NULL);
    SPLEmitter* powder = Particle::Handler::getSPLEmitter(powderID);
    SPLEmitter* lumps = Particle::Handler::getSPLEmitter(lumpsID);
    if (powder != NULL) {
        powder->baseScale = FX32(1);
        powder->initVelocityPosition = FX32(0.75);
    }
    if (lumps != NULL) {
        lumps->baseScale = FX32(1);
        lumps->initVelocityPosition = FX32(0.75);
    }
}

void SnowballSlam::addScore(s32 player, s32 number)
{
    getSnowballSlam()->teamScores[getTeam(player)].score += number;
}

void SnowballSlam::showPoints(const Vec2s* place, s16 player, s16 points)
{
    PointsBase::spawnIn(&getSnowballSlam()->pointsPool, Vec2(place->x << 12, place->y << 12), player, points);
}

// ---------------------------------------------------------------- places

void SnowballSlam::worldToScreen(s32 player, const Vec3* position, Vec2s* out)
{
    worldToScreen(position, out);
    turnToPlayer(player, out);
}

void SnowballSlam::screenToWorld(s32 player, const Vec2s* place, Vec3* out)
{
    Vec2s turned = { place->x, place->y };
    turnFromPlayer(player, &turned);
    screenToWorld(&turned, out);
}

void SnowballSlam::worldToScreen(const Vec3* position, Vec2s* out)
{
    s32 y = -position->y >> 12;
    out->x = (position->x + FX32(128)) >> 12;
    out->y = y - (gap >> 1);
}

void SnowballSlam::screenToWorld(const Vec2s* place, Vec3* out)
{
    s16 y = place->y + (s16)(gap >> 1);
    out->x = (place->x - 128) << 12;
    out->y = -y << 12;
    out->z = 0;
}

void SnowballSlam::turnToPlayer(s32 player, Vec2s* place)
{
    if (getTeam(player) != LOWER_TEAM) {
        place->x = 255 - place->x;
        place->y = -1 - place->y - getScreenGap();
    }
}

void SnowballSlam::turnFromPlayer(s32 player, Vec2s* place)
{
    if (getTeam(player) != LOWER_TEAM) {
        place->x = 255 - place->x;
        place->y = -1 - place->y - getScreenGap();
    }
}

void SnowballSlam::turnFromOpponent(s32 player, Vec2s* place)
{
    if (isOpponent(player)) {
        place->x = 255 - place->x;
        place->y = -1 - place->y - getScreenGap();
    }
}

// ---------------------------------------------------------------- the game

bool SnowballSlam::isEndingDone(s32 step)
{
    return true;
}

void SnowballSlam::restart(s32 step)
{
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_BACKDROP, 16, 16);
    Snowman::placeAll();
    Snowball::removeAll();
    Yoshi::resetAll();
    VersusEndSequence::winX = 128;
    VersusEndSequence::winY = 96;
    VersusEndSequence::loseX = 128;
    VersusEndSequence::loseY = 96;
    VersusEndSequence::drawX = 128;
    VersusEndSequence::drawY = 96;
    pointsPool.clear();
    startGame();
}

// The field is on one background that is as high as both screens.
bool SnowballSlam::commitFrame()
{
    if (!VersusGameDouble3D::commitFrame())
        return false;
    if (screen3D == 0) {
        setBG2Offset(0, 0);
        G2_SetBG2Offset(0, 0);
        setBG3Offset(0, 0);
        G2_SetBG3Offset(0, 0);
    } else {
        setBG2Offset(0, 192);
        G2_SetBG2Offset(0, 192);
        setBG3Offset(0, 192);
        G2_SetBG3Offset(0, 192);
    }
    return true;
}

s32 SnowballSlam::onDestroy()
{
    return true;
}

s32 SnowballSlam::onRender()
{
    if (!roulette.draw()) {
        teamScores[LOWER_TEAM].draw();
        teamScores[UPPER_TEAM].draw();
        Yoshi* yoshi = &yoshis[Net::localAid];
        if (yoshi->ballsLeft != 0 || yoshi->areBallsVisible()) {
            drawNumber(228, 8, yoshis[Net::localAid].ballsLeft, ON_LOWER, 0, LEFT_ALIGNED, YELLOW_DIGITS);
            drawSpriteOnLower(pictures[CROSS], 213, 8, NULL);
            MtxFx22 doubleSize = { { { FX32(0.5), 0 }, { 0, FX32(0.5) } } };
            drawSpriteOnLower(snowballPicture, 197, 8, &doubleSize);
        }
    }
    drawNumber(20, 18, seconds, ON_UPPER, 0, CENTERED, YELLOW_DIGITS);
    drawSpriteOnUpper(pictures[TIME], 20, 6, NULL);
    if (countdown > 0 && countdown < 4)
        drawLargeNumber(128, 96, countdown, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0, YELLOW_DIGITS);

    Vec3 light(0, 0, -(FX32(1) - 8));
    if (getTeam(Net::localAid) != LOWER_TEAM) {
        light.applyRotYZ(0x2000);
        light.applyRotXZ(0x1000);
    } else {
        light.applyRotYZ(-0x2000);
        light.applyRotXZ(-0x1000);
    }
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    pointsPool.draw();
    Snowman::drawAll();
    Snowball::drawAll();
    Yoshi::drawAll();
    return true;
}

s32 SnowballSlam::onUpdate()
{
    pointsPool.update();
    (this->*state)();
    Snowman::updateAll();
    Snowball::updateAll();
    Yoshi::updateAll();
    return true;
}

void SnowballSlam::updateEnd()
{
}

void SnowballSlam::startEnd()
{
    state = &SnowballSlam::updateEnd;
}

void SnowballSlam::updateTimeUp()
{
    if (!Math::step<s16>(frames, 0, 1))
        return;
    s32 own;
    s32 other;
    if (getTeam(Net::localAid) != LOWER_TEAM) {
        own = UPPER_TEAM;
        other = LOWER_TEAM;
    } else {
        own = LOWER_TEAM;
        other = UPPER_TEAM;
    }
    s32 scores[TEAM_COUNT] = { teamScores[LOWER_TEAM].score, teamScores[UPPER_TEAM].score };
    s32 winner = 0;
    if (scores[own] == scores[other]) {
        startEndSequence(VersusEndSequence::DRAW);
    } else if (scores[own] > scores[other]) {
        startEndSequence(VersusEndSequence::WIN);
        winner = own;
    } else {
        startEndSequence(VersusEndSequence::LOSE_2);
        winner = other;
    }

    if (scores[own] != scores[other]) {
        const s16 poses[2][3] = { { 0, 1, 2 }, { 2, 1, 0 } };           // how the losers show it
        s32 order = (s32)(Net::getRandom12() * 2) >> 12;
        s32 pose = (s32)(Net::getRandom12() * 3) >> 12;
        Yoshi* yoshi = yoshis;
        for (s32 i = 0; i < PLAYER_COUNT; i++, yoshi++) {
            if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
                continue;
            if (winner == getTeam(i)) {
                yoshi->startWin();
            } else {
                yoshi->startLose(poses[order][pose]);
                if (++pose > 2)
                    pose = 0;
            }
        }
    }
    startEnd();
}

void SnowballSlam::startTimeUp()
{
    Yoshi::waitAll();
    Snowman::waitAll();
    frames = 120;
    Sound::lowerMusic();
    state = &SnowballSlam::updateTimeUp;
}

void SnowballSlam::updatePlay()
{
    if (!Math::step<s16>(frames, 0, 1))
        return;
    frames = SECOND_FRAMES;
    if (startShown) {
        removeBanners(Banner::ALL_KINDS);
        startShown = false;
    }
    if (Math::step<s16>(seconds, 0, 1)) {
        Sound::playGameSFX(Sound::SFX_VS_TIMEUP_A);
        startTimeUp();
    } else if (seconds <= 3) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A0);
    } else if (seconds <= 6) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A1);
    } else if (seconds <= 10) {
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A2);
    }
}

void SnowballSlam::startPlay()
{
    state = &SnowballSlam::updatePlay;
}

void SnowballSlam::updateCountdown()
{
    if (!Math::step<s16>(frames, 0, 1))
        return;
    frames = SECOND_FRAMES;
    if (Math::step<s16>(countdown, 0, 1)) {
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Yoshi::standAll();
        Snowman::standAll();
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
        startPlay();
    } else {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
}

void SnowballSlam::startCountdown()
{
    seconds = ROUND_SECONDS;
    frames = 0;
    countdown = 4;
    startShown = true;
    state = &SnowballSlam::updateCountdown;
}

void SnowballSlam::updateRoulette()
{
    if (roulette.update())
        startCountdown();
}

void SnowballSlam::startGame()
{
    if (Net::connectedConsoleCount == 2) {
        roulette.state = NULL;
        startCountdown();
        return;
    }
    seconds = ROUND_SECONDS;
    frames = 0;
    countdown = 4;
    roulette.start(arrangement);
    state = &SnowballSlam::updateRoulette;
}

s32 SnowballSlam::onCreate()
{
    s32 consoleCount = Net::connectedConsoleCount;
    if (consoleCount == 2) {
        arrangement = 0;
        places = placesOf2;
    } else {
        arrangement = (s32)(Net::getRandom12() * ARRANGEMENT_COUNT) >> 12;
        places = consoleCount == 3 ? placesOf3[arrangement] : placesOf4[arrangement];
    }
    u32 lowerPlayers = 0;
    u32 upperPlayers = 0;
    for (s32 i = 0; i < consoleCount; i++) {
        if (getTeam(i) == LOWER_TEAM)
            lowerPlayers |= 1 << i;
        else
            upperPlayers |= 1 << i;
    }

    loadFiles();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    G3X_AlphaBlend(true);
    G2_SetBG0Priority(1);

    // Both cameras stand in front of the middle between the screens.
    fx32 distance = FX_Div(FX32(192), FX_Sin(2 * EDGE_FIELD_OF_VIEW));
    for (s32 i = 0; i < PLAYER_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        Camera* lower = getLowerCamera(i);
        Camera* upper = getUpperCamera(i);
        if (getTeam(i) == LOWER_TEAM) {
            lower->target.x = 0;
            lower->target.y = -(((gap >> 1) + 97) << 12);
            lower->target.z = 0;
            lower->position.x = 0;
            lower->position.y = 0;
            lower->position.z = distance;
            lower->halfFieldOfView = EDGE_FIELD_OF_VIEW;
            lower->apply();
            upper->target.x = 0;
            upper->target.y = ((gap >> 1) + 97) << 12;
            upper->target.z = 0;
            upper->position.x = 0;
            upper->position.y = 0;
            upper->position.z = distance;
            upper->halfFieldOfView = EDGE_FIELD_OF_VIEW;
            upper->apply();
        } else {
            lower->target.x = 0;
            lower->target.y = ((gap >> 1) + 97) << 12;
            lower->target.z = 0;
            lower->position.x = 0;
            lower->position.y = 0;
            lower->position.z = distance;
            lower->halfFieldOfView = EDGE_FIELD_OF_VIEW;
            lower->up.x = 0;
            lower->up.y = FX32(-1);
            lower->up.z = 0;
            lower->apply();
            upper->target.x = 0;
            upper->target.y = -(((gap >> 1) + 97) << 12);
            upper->target.z = 0;
            upper->position.x = 0;
            upper->position.y = 0;
            upper->position.z = distance;
            upper->halfFieldOfView = EDGE_FIELD_OF_VIEW;
            upper->up.x = 0;
            upper->up.y = FX32(-1);
            upper->up.z = 0;
            upper->apply();
        }
    }

    setScreenGap(SCREEN_GAP);
    Snowman::init(snowmen, SNOWMAN_COUNT);
    Snowball::init(snowballs, SNOWBALL_COUNT);
    Yoshi::init(yoshis, Net::connectedConsoleCount);
    Vec2 above(162, -182 - getScreenGap());
    Vec2 below(24, 180);
    consoleCount = Net::connectedConsoleCount;
    if (getTeam(Net::localAid) != LOWER_TEAM) {
        if (consoleCount < 3)
            above.x += 42;
        teamScores[LOWER_TEAM].setup(above, lowerPlayers);
        teamScores[UPPER_TEAM].setup(below, upperPlayers);
    } else {
        if (consoleCount < 4)
            above.x += 42;
        teamScores[LOWER_TEAM].setup(below, lowerPlayers);
        teamScores[UPPER_TEAM].setup(above, upperPlayers);
    }
    pointsPool.setup(points, sizeof(Points), POINTS_COUNT);
    restart(VersusEndSequence::NONE);
    return true;
}

bool SnowballSlam::isOpponent(s32 player)
{
    if (places[Net::localAid] & 1)
        return (places[player] & 1) == 0;
    return (places[player] & 1) != 0;
}

s32 SnowballSlam::getTeam(s32 player)
{
    return places[player] & 1;
}

void SnowballSlam::loadFiles()
{
    void* spriteTiles = FS::loadExtFile(FILE_SNOWBALL_SLAM_TILES);
    void* spritePalette = FS::loadExtFile(FILE_SNOWBALL_SLAM_PALETTE);
    void* tiles = FS::loadExtFile(FILE_SNOWBALL_SLAM_BG_TILES);
    void* field = FS::loadExtFile(FILE_SNOWBALL_SLAM_FIELD);
    void* edge = FS::loadExtFile(FILE_SNOWBALL_SLAM_EDGE);
    void* palette = FS::loadExtFile(FILE_SNOWBALL_BG_PALETTE);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0, 2, 0));
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(2, 0, 4, 2, 0));
    G2_BG2Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x4000);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG2CharPtr() + 0x4000);
    MI_UncompressLZ16(edge, G2_GetBG2ScrPtr());
    MI_UncompressLZ16(field, G2_GetBG3ScrPtr());
    GX_LoadBGPltt(palette, 0x100, 0x100);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, 0x100);
    FS::unloadFile(tiles);
    FS::unloadFile(field);
    FS::unloadFile(edge);
    FS::unloadFile(palette);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);
}

Object* SnowballSlam::create()
{
    return new SnowballSlam();
}

const s32* SnowballSlam::places;

}
