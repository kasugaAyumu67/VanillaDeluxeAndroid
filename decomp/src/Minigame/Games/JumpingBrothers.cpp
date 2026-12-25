// ov129
#include "Minigame/Games/JumpingBrothers.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

#define FILE_SKY_TILES 0xD100           // of jump.narc
#define FILE_SKY_PALETTE 0xD101
#define FILE_SKY_MAP 0xD102
#define FILE_JUMP_PALETTE 0xD104
#define FILE_JUMP_TILES 0xD105
#define JUMP_PALETTE_SIZE 0x80
#define SKY_TILES_START 0x4000

#define PARTICLE_CLOUDS 3               // of the game's file
#define LOWER_CAMERA_Y -FX32(100)
#define UPPER_CAMERA_Y FX32(130)
#define HALF_FIELD_OF_VIEW 0x800

#define POINTS_FRAMES 64                // how long points are visible
#define POINTS_DISTANCE FX32(16)        // how far they rise or sink

#define FIRST_LEVEL_2 3                 // from so many stomped Fly Guys on there are four at once,
#define FIRST_LEVEL_3 6                 // five
#define FIRST_LEVEL_4 15                // and six

const u32 JumpingBrothers::archives[] = {
    FS::Archive::ARCHIVE_MG_MARIO_MODEL, FS::Archive::ARCHIVE_P_HEYHO, FS::Archive::ARCHIVE_JUMP,
    FS::Archive::ARCHIVE_END
};

GameProfile jumpingBrothersProfile = {
    JumpingBrothers::create, SCENE_VS_JUMPING_BROTHERS, SCENE_VS_JUMPING_BROTHERS, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIMUTEKI, JumpingBrothers::archives
};

JumpingBrothers::~JumpingBrothers()
{
}

// ---------------------------------------------------------------- the points

void JumpingBrothers::PointsPool::spawn(Vec2 position, s16 player, s16 points)
{
    Points::Arguments arguments;
    arguments.position.x = position.x;
    arguments.position.y = position.y;
    arguments.player = player;
    arguments.points = points;
    SpritePool::spawn(&arguments);
}

void JumpingBrothers::Points::spawn(const void* arguments_)
{
    const Arguments* arguments = (const Arguments*)arguments_;
    setup(arguments->position, arguments->player, arguments->points);
}

void JumpingBrothers::showMissPoints(const Vec2& position, s16 player)
{
    ((JumpingBrothers*)current)->missPointsPool.spawn(position, player);
}

void JumpingBrothers::subtractStompPoints(const Vec2& position, s16 player)
{
    ((JumpingBrothers*)current)->minusPointsPool.spawn(position, player, STOMP_POINTS);
}

void JumpingBrothers::addStompPoints(const Vec2& position, s16 player)
{
    ((JumpingBrothers*)current)->plusPointsPool.spawn(position, player, STOMP_POINTS);
}

void JumpingBrothers::addFlyGuyPoints(const Vec2& position, s16 player, s16 points)
{
    ((JumpingBrothers*)current)->flyGuyPointsPool.spawn(position, player, points);
}

// sign: Picture, the first player's.
static inline void drawPoints(s32 x, s32 y, s32 sign, s32 player, s32 points)
{
    drawSpriteOnBoth(VersusGame::pictures[sign + player], x, y, NULL);
    VersusGame::drawNumber(x + 16, y, points, ON_BOTH, OWN_PRIORITY, VersusGame::CENTERED, getPlayerDigits(player));
}

void JumpingBrothers::MissPoints::draw()
{
    if (player != Net::localAid)
        return;
    s32 y = position.y >> 12;
    s32 x = (position.x + FX_Mul(swing, FX_SinIdx((u16)angle))) >> 12;
    drawPoints(x, y, RED_MINUS, player, MISS_POINTS);
}

void JumpingBrothers::MissPoints::update()
{
    angle += 0x200;
    swing = FX_Mul(swing, swingFactor);
    velocity.y -= FX32(0.015625);
    Math::stepFx<fx32>(swingFactor, FX32(0.5), 16);
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
        return;
    }
    position.x += velocity.x;
    position.y += velocity.y;
}

void JumpingBrothers::MissPoints::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    position.x = Math::atMost(Math::atLeast(position.x, FX32(32)), FX32(224));
    velocity.x = 0;
    velocity.y = FX32(-0.25);
    angle = 0;
    swingFactor = FX32(1);
    swing = FX32(48);
    player = player_;
    used = true;
    timer = 90;
}

// Unlike FlyGuyPoints these two aren't centered: the 8 pixels to the left are taken off before the shift.
void JumpingBrothers::MinusPoints::draw()
{
    if (player == Net::localAid)
        drawPoints((position.x - 8) >> 12, position.y >> 12, RED_MINUS, player, points);
}

void JumpingBrothers::MinusPoints::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void JumpingBrothers::MinusPoints::setup(Vec2 position_, s16 player_, s16 points_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y += POINTS_DISTANCE;
    player = player_;
    points = points_;
    VersusScoreboard::subtractPlayerScore(player, points_);
    used = true;
    timer = POINTS_FRAMES;
}

void JumpingBrothers::PlusPoints::draw()
{
    if (player == Net::localAid)
        drawPoints((position.x - 8) >> 12, position.y >> 12, RED_PLUS, player, points);
}

void JumpingBrothers::PlusPoints::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
    }
    Math::lerp(position, target, FX32(0.5), FX32(1));
}

void JumpingBrothers::PlusPoints::setup(Vec2 position_, s16 player_, s16 points_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y -= POINTS_DISTANCE;
    player = player_;
    points = points_;
    VersusScoreboard::addPlayerScore(player, points_);
    used = true;
    timer = POINTS_FRAMES;
}

void JumpingBrothers::FlyGuyPoints::draw()
{
    if (timer < POINTS_FRAMES && player == Net::localAid)
        drawPoints((position.x >> 12) - 8, position.y >> 12, RED_PLUS, player, points);
}

void JumpingBrothers::FlyGuyPoints::update()
{
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
    }
    if (timer < POINTS_FRAMES)
        Math::lerp(position, target, FX32(0.5), FX32(1));
}

void JumpingBrothers::FlyGuyPoints::setup(Vec2 position_, s16 player_, s16 points_)
{
    position.x = position_.x;
    position.y = position_.y;
    target.x = position.x;
    target.y = position.y;
    target.y -= POINTS_DISTANCE;
    player = player_;
    points = points_;
    VersusScoreboard::addPlayerScore(player, points_);
    used = true;
    timer = POINTS_FRAMES + 16;
}

// ---------------------------------------------------------------- the game

bool JumpingBrothers::commitFrame()
{
    if (!VersusGameDouble3D::commitFrame())
        return false;
    s32 y = backgroundY >> 12;
    if (screen3D != ON_LOWER)           // the background is already the lower screen's
        y += GX_LCD_HEIGHT + getScreenGap();
    setBG2Offset(0, y);
    G2_SetBG2Offset(0, y);
    return true;
}

s32 JumpingBrothers::onDestroy()
{
    return 1;
}

s32 JumpingBrothers::onRender()
{
    s32 x = (scoreboard.position.x >> 12) + 128;
    s32 y = (scoreboard.position.y >> 12) - 186 - getScreenGap();
    drawSpriteOnBoth(pictures[TIME], x, y, NULL);
    drawNumber(x, y + 16, secondsLeft, ON_BOTH, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
    flyGuyPointsPool.draw();
    plusPointsPool.draw();
    minusPointsPool.draw();
    missPointsPool.draw();
    scoreboard.draw();
    cursors.draw();
    setupLights();
    VersusJumpers::draw();
    FlyGuys::draw();
    return 1;
}

static inline void setupLight(s32 light)
{
    Vec3 direction(0, 0, FX32(-0.998046875));
    direction.applyRotYZ(0);
    direction.applyRotXZ(0x3000);
    NNS_G3dGlbLightColor(light, GX_COLOR_WHITE);
    NNS_G3dGlbLightVector(light, direction.x, direction.y, direction.z);
}

void JumpingBrothers::setupLights()
{
    setupLight(0);
    setupLight(1);
}

s32 JumpingBrothers::onUpdate()
{
    cloudsID = Particle::Handler::runEmitterManual(cloudsID, PARTICLE_CLOUDS, FX32(128), FX32(256), -FX32(144), NULL);
    SPLEmitter* clouds = Particle::Handler::getSPLEmitter(cloudsID);
    if (clouds != NULL) {
        clouds->baseScale = FX32(4);
        clouds->emissionInterval = 44;
    }
    flyGuyPointsPool.update();
    plusPointsPool.update();
    minusPointsPool.update();
    missPointsPool.update();
    scoreboard.update();
    cursors.update();
    (this->*updateFunction)();
    return 1;
}

void JumpingBrothers::updateNothing()
{
}

void JumpingBrothers::updateLeaving()
{
    if (VersusJumpers::areAllHidden() && FlyGuys::areAllHidden()) {
        if (scoreboard.isDraw())
            startEndSequence(VersusEndSequence::DRAW);
        else if (scoreboard.isFirst(Net::localAid))
            startEndSequence(VersusEndSequence::WIN);
        else
            startEndSequence(VersusEndSequence::LOSE);
        setState(&JumpingBrothers::updateNothing);
    }
    FlyGuys::update();
    VersusJumpers::update();
}

void JumpingBrothers::updateEnd()
{
    backgroundY += backgroundSpeed;
    FlyGuys::update();
    VersusJumpers::update();
    if (!Math::step<s16>(timer, 0, 1))
        return;
    u8 winners[NET_CONSOLE_COUNT] = { false, false, false, false };
    if (!scoreboard.isDraw()) {
        for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
            if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && scoreboard.isFirst(i))
                winners[i] = true;
        }
    }
    VersusJumpers::leaveAll(winners);
    FlyGuys::leaveAll();
    scoreboard.startFall(FX32(GX_LCD_HEIGHT));
    setState(&JumpingBrothers::updateLeaving);
}

void JumpingBrothers::startEnd()
{
    timer = 32;
    Sound::lowerMusic();
    cursors.disable(ALL_PLAYERS);
    setState(&JumpingBrothers::updateEnd);
}

void JumpingBrothers::updatePlay()
{
    s32 lastScore = FlyGuys::score;
    backgroundY += backgroundSpeed;

    // The next one comes after a while: in half the time when only one is left, at once when none is.
    bool enter = false;
    switch (FlyGuys::flyingCount) {
    case 0:
        enter = true;
        break;
    case 1:
        if (Math::step<s16>(timer, 0, 2))
            enter = true;
        break;
    default:
        if (Math::step<s16>(timer, 0, 1))
            enter = true;
        break;
    }
    if (enter && FlyGuys::flyingCount < FlyGuys::count) {
        FlyGuys::enterFast();
        timer = 240 - FlyGuys::score * 6;
        if (timer < 60)
            timer = 60;
    }
    FlyGuys::update();
    VersusJumpers::setSpeed(Math::atMost((GAME_SECONDS - secondsLeft) * FX32(0.015625) + FX32(1.375), FX32(3)));
    VersusJumpers::update();

    if (lastScore != FlyGuys::score) {
        switch (FlyGuys::score) {
        case FIRST_LEVEL_2:
            FlyGuys::count = 4;
            break;
        case FIRST_LEVEL_3:
            FlyGuys::count = 5;
            break;
        case FIRST_LEVEL_4:
            FlyGuys::count = MAX_FLY_GUYS;
            break;
        }
    }

    if (Math::step<s16>(frames, 60, 1)) {
        frames = 0;
        if (Math::step<s16>(secondsLeft, 0, 1)) {
            Sound::playGameSFX(Sound::SFX_VS_TIMEUP_A);
            startEnd();
        } else if (secondsLeft <= 3) {
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A0);
        } else if (secondsLeft <= 6) {
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A1);
        } else if (secondsLeft <= 10) {
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A2);
        }
    }
}

void JumpingBrothers::startPlay()
{
    timer = 240;
    cursors.enable(ALL_PLAYERS);
    setState(&JumpingBrothers::updatePlay);
}

void JumpingBrothers::updateIntro()
{
    timer--;
    if (timer == 0) {
        VersusJumpers::startJumps();
        startPlay();
    }
    FlyGuys::update();
}

void JumpingBrothers::startIntro()
{
    timer = 120;
    secondsLeft = GAME_SECONDS;
    frames = 0;
    backgroundY = 0;
    backgroundSpeed = -FX32(0.5);
    setState(&JumpingBrothers::updateIntro);
}

s32 JumpingBrothers::onCreate()
{
    void* tiles = FS::loadExtFile(FILE_JUMP_TILES);
    void* palette = FS::loadExtFile(FILE_JUMP_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, JUMP_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    loadBackground();
    G3X_AlphaBlend(true);
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_BACKDROP, 16, 16);
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);

    // So far away that a pixel of the world is one on the screen.
    fx32 distance = FX_Div(FX32(GX_LCD_HEIGHT), FX_SinIdx(HALF_FIELD_OF_VIEW * 2));
    lowerCamera->target.x = 0;
    lowerCamera->target.y = LOWER_CAMERA_Y;
    lowerCamera->target.z = 0;
    lowerCamera->position.x = 0;
    lowerCamera->position.y = 0;
    lowerCamera->position.z = distance;
    lowerCamera->halfFieldOfView = HALF_FIELD_OF_VIEW;
    lowerCamera->apply();
    upperCamera->target.x = 0;
    upperCamera->target.y = UPPER_CAMERA_Y;
    upperCamera->target.z = 0;
    upperCamera->position.x = 0;
    upperCamera->position.y = 0;
    upperCamera->position.z = distance;
    upperCamera->halfFieldOfView = HALF_FIELD_OF_VIEW;
    upperCamera->apply();

    if (!FlyGuys::create(flyGuys, MAX_FLY_GUYS))
        return 0;
    flyGuyPointsPool.setup(flyGuyPoints, sizeof(FlyGuyPoints), FLY_GUY_POINTS_COUNT);
    plusPointsPool.setup(plusPoints, sizeof(PlusPoints), PLUS_POINTS_COUNT);
    minusPointsPool.setup(minusPoints, sizeof(MinusPoints), MINUS_POINTS_COUNT);
    missPointsPool.setup(missPoints, sizeof(MissPoints), MISS_POINTS_COUNT);
    scoreboard.setup();
    FlyGuys::showScore = true;
    if (!VersusJumpers::create(jumpers, Net::connectedConsoleCount))
        return 0;
    VersusJumpers::onStomp = onStomp;
    VersusJumpers::onMiss = onMiss;
    setScreenGap(16);
    cursors.init();
    cursors.followTouch(ALL_PLAYERS);
    restart(VersusEndSequence::NONE);
    return 1;
}

void JumpingBrothers::loadBackground()
{
    void* tiles = FS::loadExtFile(FILE_SKY_TILES);
    void* map = FS::loadExtFile(FILE_SKY_MAP);
    void* palette = FS::loadExtFile(FILE_SKY_PALETTE);
    G2_SetBG0Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0, 2, 0));
    G2_BG2Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), SKY_TILES_START);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG2CharPtr() + SKY_TILES_START);
    MI_UncompressLZ16(map, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(map);
    FS::unloadFile(palette);
}

bool JumpingBrothers::isEndingDone(s32)
{
    return true;
}

void JumpingBrothers::restart(s32)
{
    VersusJumpers::showArrows();
    VersusJumpers::reset();
    FlyGuys::count = FIRST_FLY_GUYS;
    FlyGuys::start(0, 0);
    flyGuyPointsPool.clear();
    plusPointsPool.clear();
    minusPointsPool.clear();
    missPointsPool.clear();
    scoreboard.resetScores();
    scoreboard.setAlignment(RIGHT_ALIGNED, ALL_PLAYERS);
    scoreboard.setLimit(3);

    // The names in the upper screen's corners, the scores next to them.
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        fx32 x = i & 1 ? FX32(184) : FX32(32);
        fx32 y = i & 2 ? FX32(-168) - (getScreenGap() << 12) : FX32(-184) - (getScreenGap() << 12);
        scoreboard.setNameX(x, ON_BOTH, i);
        scoreboard.setNameY(y, ON_BOTH, i);
        scoreboard.setScoreX(x + FX32(48), ON_BOTH, i);
        scoreboard.setScoreY(y, ON_BOTH, i);
    }
    scoreboard.scoreOnly = true;
    cursors.reset();
    startIntro();
}

void JumpingBrothers::onMiss(VersusJumper* jumper)
{
    VersusScoreboard::subtractPlayerScore((s16)jumper->getPlayer(), MISS_POINTS);
    Vec2 position = jumper->getScreenPosition();
    Vec2 place(position.x, FX32(GX_LCD_HEIGHT));
    showMissPoints(place, jumper->getPlayer());
}

void JumpingBrothers::onStomp(VersusJumper* jumper, VersusJumper* stomped)
{
    addStompPoints(jumper->getScreenPosition(), jumper->getPlayer());
    subtractStompPoints(stomped->getScreenPosition(), stomped->getPlayer());
}

Object* JumpingBrothers::create()
{
    return new JumpingBrothers;
}

}
