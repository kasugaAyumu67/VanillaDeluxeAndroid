// ov128
#include "Minigame/Games/BounceAndTrounce.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/MissMark.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

#define FILE_SKY_TILES 0xD100                   // of jump.narc
#define FILE_SKY_PALETTE 0xD101
#define FILE_SKY_MAP 0xD102
#define FILE_JUMP_PALETTE 0xD103
#define FILE_JUMP_TILES 0xD105
#define JUMP_PALETTE_SIZE 0x80
#define SKY_TILES_START 0x4000

#define PARTICLE_CLOUDS 3                       // of the game's file
#define LOWER_CAMERA_Y -FX32(100)
#define UPPER_CAMERA_Y FX32(130)
#define HALF_FIELD_OF_VIEW 0x800

#define FIRST_LEVEL_2 3                         // from so many points on there are four Fly Guys at once,
#define FIRST_LEVEL_3 17                        // five
#define FIRST_LEVEL_4 27                        // and six
#define DIFFICULT_POINTS 9                      // after that they don't come with the simple motions anymore

// ---------------------------------------------------------------- StompNumber

StompNumber* StompNumber::first;
StompNumber* StompNumber::numbers;
s32 StompNumber::digits;
s32 StompNumber::count;

void StompNumber::draw()
{
    if (active) {
        OnePlayerGame::drawNumber(position.x >> 12, position.y >> 12, number, ON_BOTH, OWN_PRIORITY,
                                  OnePlayerGame::CENTERED, digits);
    }
}

void StompNumber::update()
{
    if (!active)
        return;
    if (Math::step<s16>(timer, 0, 1)) {
        unlink();
        active = false;
    }
    Math::stepFx<fx32>(position.x, target.x, speed.x);
    Math::stepFx<fx32>(position.y, target.y, speed.y);
    speed *= FX32(0.9375);
}

void StompNumber::start(fx32 x, fx32 y, s16 number_)
{
    position.x = x;
    position.y = y;
    speed.x = 0;
    speed.y = FX32(4);
    target.x = x;
    target.y = y - FX32(64);
    if (target.y < FX32(8) && target.y > -(getScreenGap() << 12))
        target.y = FX32(8);
    else if (target.y < -FX32(184) - (getScreenGap() << 12))
        target.y = -FX32(184) - (getScreenGap() << 12);
    timer = 128;
    active = true;
    number = number_;
    link();
}

void StompNumber::unlink()
{
    if (first == this) {
        first = next;
        return;
    }
    StompNumber* previous = first;
    for (StompNumber* other = previous->next; other != NULL; other = other->next) {
        if (other == this) {
            previous->next = next;
            return;
        }
        previous = other;
    }
}

void StompNumber::link()
{
    next = first;
    first = this;
}

void StompNumber::drawAll()
{
    for (StompNumber* number = first; number != NULL; number = number->next)
        number->draw();
}

void StompNumber::updateAll()
{
    for (s32 i = 0; i < count; i++)
        numbers[i].update();
}

void StompNumber::clearAll()
{
    for (s32 i = 0; i < count; i++)
        numbers[i].active = false;
    first = NULL;
}

void StompNumber::add(fx32 x, fx32 y, s16 number)
{
    for (s32 i = count - 1; i >= 0; i--) {
        if (!numbers[i].active) {
            numbers[i].start(x, y, number);
            return;
        }
    }
}

void StompNumber::setup(StompNumber* numbers_, s32 count_)
{
    numbers = numbers_;
    count = count_;
    digits = OnePlayerGame::YELLOW_DIGITS;
}

// ---------------------------------------------------------------- BounceAndTrounce

static GXOamAttr marioHead[] = {
    SPRITE(-15, -12, SPRITE_16X16, 21, 1),
    SPRITE(1, -12, SPRITE_8X16, 23, 1),
    SPRITE(-15, 4, SPRITE_16X8, 18, 1),
    LAST_SPRITE(1, 4, SPRITE_8X8, 20, 1)
};
GXOamAttr* BounceAndTrounce::leftPicture = marioHead;

BounceAndTrounce::~BounceAndTrounce()
{
}

s32 BounceAndTrounce::onDestroy()
{
    saveResult();
    return 1;
}

bool BounceAndTrounce::commitFrame()
{
    if (!OnePlayerGameDouble3D::commitFrame())
        return false;
    s32 y = backgroundY >> 12;
    if (screen3D != 0)
        y += GX_LCD_HEIGHT + getScreenGap();
    setBG2Offset(0, y);
    G2_SetBG2Offset(0, y);
    return true;
}

s32 BounceAndTrounce::onRender()
{
    drawPoints(FlyGuys::score, 4);
    StompNumber::drawAll();
    setupLights();
    JumpingMarios::draw();
    FlyGuys::draw();
    if (screen3D == 1) {
        s32 leftCount = JumpingMarios::leftCount;
        for (s32 i = 0; i < MARIO_COUNT; i++) {
            if (i >= leftCount)
                drawSpriteOnUpper(pictures[TIMES], 110 + i * 18, 12, NULL);
            else
                drawPictureOnUpper(leftPicture, 110 + i * 18, 12, OWN_PALETTE, OWN_PRIORITY);
        }
    }
    return 1;
}

static inline void setLightDirection(s32 light)
{
    Vec3 direction(0, 0, FX32(-0.998046875));
    direction.applyRotYZ(0x2000);
    direction.applyRotXZ(0);
    NNS_G3dGlbLightVector(light, direction.x, direction.y, direction.z);
}

void BounceAndTrounce::setupLights()
{
    NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    NNS_G3dGlbLightColor(1, GX_COLOR_WHITE);
    setLightDirection(0);
    setLightDirection(1);
}

s32 BounceAndTrounce::onUpdate()
{
    cloudsID = Particle::Handler::runEmitterManual(cloudsID, PARTICLE_CLOUDS, FX32(128), FX32(256), -FX32(144), NULL);
    SPLEmitter* clouds = Particle::Handler::getSPLEmitter(cloudsID);
    if (clouds != NULL) {
        clouds->baseScale = FX32(4);
        clouds->emissionInterval = 44;
    }
    StompNumber::updateAll();
    (this->*updateFunction)();
    return 1;
}

void BounceAndTrounce::updateNothing()
{
}

void BounceAndTrounce::updateLeaving()
{
    if (JumpingMarios::areAllHidden() && FlyGuys::areAllHidden()) {
        setPoints(FlyGuys::score);
        startEndSequence(EndSequence::GAME_OVER);
        hidePauseHint();
        setState(&BounceAndTrounce::updateNothing);
    }
    FlyGuys::update();
    JumpingMarios::update();
}

void BounceAndTrounce::updateEnd()
{
    backgroundY += backgroundSpeed;
    FlyGuys::update();
    JumpingMarios::update();
    if (Math::step<s16>(timer, 0, 1)) {
        JumpingMarios::leaveAll();
        FlyGuys::leaveAll();
        setState(&BounceAndTrounce::updateLeaving);
    }
}

void BounceAndTrounce::startEnd()
{
    timer = 32;
    setState(&BounceAndTrounce::updateEnd);
}

void BounceAndTrounce::updatePlay()
{
    s32 lastScore = FlyGuys::score;
    backgroundY += backgroundSpeed;

    // The next one comes after a while: in half the time when only one is left, at once when none is.
    bool enter = false;
    if (FlyGuys::flyingCount == 0)
        enter = true;
    else if (Math::step<s16>(timer, 0, FlyGuys::flyingCount == 1 ? 2 : 1))
        enter = true;
    if (enter && FlyGuys::flyingCount < FlyGuys::count) {
        if (FlyGuys::score > DIFFICULT_POINTS)
            FlyGuys::enterFast();
        else
            FlyGuys::enterSlow();
        timer = 240 - FlyGuys::score * 6;
        if (timer < 60)
            timer = 60;
        fx32 speed = FlyGuys::score * 16 + FX32(1.375);
        if (speed > FX32(2.125))
            speed = FX32(2.125);
        JumpingMarios::setSpeed(speed);
    }
    FlyGuys::update();
    JumpingMarios::update();

    if (lastScore != FlyGuys::score) {
        switch (FlyGuys::score) {
        case FIRST_LEVEL_2:
            FlyGuys::count = 4;
            hidePauseHint();
            break;
        case FIRST_LEVEL_3:
            FlyGuys::count = 5;
            break;
        case FIRST_LEVEL_4:
            FlyGuys::count = MAX_FLY_GUYS;
            break;
        }
        setPoints(FlyGuys::score);
    }
    if (JumpingMarios::leftCount == 0)
        startEnd();
}

void BounceAndTrounce::startPlay()
{
    timer = 240;
    setState(&BounceAndTrounce::updatePlay);
}

void BounceAndTrounce::updateIntro()
{
    timer--;
    if (timer == 0) {
        showPauseHint();
        JumpingMarios::startJumps();
        startPlay();
    }
    FlyGuys::update();
}

void BounceAndTrounce::startIntro()
{
    timer = 120;
    backgroundY = 0;
    backgroundSpeed = -FX32(0.5);
    JumpingMarios::showArrows();
    setState(&BounceAndTrounce::updateIntro);
}

s32 BounceAndTrounce::onCreate()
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
    G2_SetBG0Priority(1);

    // So far away that a pixel of the world is one on the screen.
    fx32 distance = FX_Div(FX32(GX_LCD_HEIGHT), FX_SinIdx(HALF_FIELD_OF_VIEW * 2));
    cameras[0].target.x = 0;
    cameras[0].target.y = LOWER_CAMERA_Y;
    cameras[0].target.z = 0;
    cameras[0].position.x = 0;
    cameras[0].position.y = 0;
    cameras[0].position.z = distance;
    cameras[0].halfFieldOfView = HALF_FIELD_OF_VIEW;
    cameras[0].apply();
    cameras[1].target.x = 0;
    cameras[1].target.y = UPPER_CAMERA_Y;
    cameras[1].target.z = 0;
    cameras[1].position.x = 0;
    cameras[1].position.y = 0;
    cameras[1].position.z = distance;
    cameras[1].halfFieldOfView = HALF_FIELD_OF_VIEW;
    cameras[1].apply();

    if (!FlyGuys::create(flyGuys, MAX_FLY_GUYS))
        return 0;
    StompNumber::setup(numbers, MAX_STOMP_NUMBERS);
    FlyGuys::showScore = true;
    if (!JumpingMarios::create(marios, MARIO_COUNT))
        return 0;
    setScreenGap(16);
    restart(EndSequence::NONE);
    return 1;
}

void BounceAndTrounce::loadBackground()
{
    void* tiles = FS::loadExtFile(FILE_SKY_TILES);
    void* map = FS::loadExtFile(FILE_SKY_MAP);
    void* palette = FS::loadExtFile(FILE_SKY_PALETTE);
    G2_SetBG0Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 17, 4, 0));
    G2_BG2Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), SKY_TILES_START);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG2CharPtr() + SKY_TILES_START);
    MI_UncompressLZ16(map, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(map);
    FS::unloadFile(palette);
}

bool BounceAndTrounce::isEndingDone(s32)
{
    MissMarks::start(0, NULL);
    return true;
}

void BounceAndTrounce::restart(s32)
{
    JumpingMarios::hideArrows();
    JumpingMarios::start(0, 0);
    FlyGuys::count = FIRST_FLY_GUYS;
    FlyGuys::start(0, 0);
    StompNumber::clearAll();
    startIntro();
}

static const u32 bounceAndTrounceArchives[] = {
    FS::Archive::ARCHIVE_JUMP, FS::Archive::ARCHIVE_MG_MARIO_MODEL, FS::Archive::ARCHIVE_P_HEYHO,
    FS::Archive::ARCHIVE_END
};

GameProfile bounceAndTrounceProfile = {
    BounceAndTrounce::create, SCENE_BOUNCE_AND_TROUNCE, SCENE_BOUNCE_AND_TROUNCE, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIMUTEKI, bounceAndTrounceArchives
};

Object* BounceAndTrounce::create()
{
    return new BounceAndTrounce;
}

}
