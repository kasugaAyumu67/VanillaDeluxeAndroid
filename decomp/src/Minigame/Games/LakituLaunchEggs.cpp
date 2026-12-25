// ov128
#include "Minigame/Games/LakituLaunch.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Program.hpp"

// The Spiny eggs, the time and the game itself.
namespace Minigame {

#define GAME_SECONDS 30
#define FIRST_EGG_TIME 16
#define END_FRAMES 64

#define EGG_GROUND_Y 168
#define EGG_GRAVITY FX32(0.00390625)    // added in every frame
#define EGG_FALL_GRAVITY FX32(0.0078125)
#define MAX_EGG_GRAVITY FX32(0.375)
#define MAX_FALL_SPEED FX32(8)
#define MIN_SHOT_SPEED FX32(1.5)
#define MAX_SHOT_SPEED FX32(9.25)
#define THROW_SPEED FX32(2)
#define SPINY_SPEED FX32(1)
#define SPINY_PICTURES 4                // for each direction

static GXOamAttr eggSprites[] = { LAST_SPRITE(-16, -16, SPRITE_32X32, 344, 7) };
static GXOamAttr* eggPicture = eggSprites;

static GXOamAttr spinyRight2[] = {
    SPRITE(-16, -16, SPRITE_32X16 | SPRITE_FLIP_H, 368, 7),
    SPRITE(-16, 0, SPRITE_32X8 | SPRITE_FLIP_H, 432, 7),
    LAST_SPRITE(-16, -2, SPRITE_32X16 | SPRITE_FLIP_H, 468, 6)
};
static GXOamAttr spinyLeft0[] = {
    SPRITE(-16, -16, SPRITE_32X16, 364, 7),
    SPRITE(-16, 0, SPRITE_32X8, 428, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 460, 6)
};
static GXOamAttr spinyRight1[] = {
    SPRITE(-16, -15, SPRITE_32X16 | SPRITE_FLIP_H, 372, 7),
    SPRITE(-16, 1, SPRITE_32X8 | SPRITE_FLIP_H, 436, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16 | SPRITE_FLIP_H, 464, 6)
};
static GXOamAttr spinyRight3[] = {
    SPRITE(-16, -14, SPRITE_32X16 | SPRITE_FLIP_H, 372, 7),
    SPRITE(-16, 2, SPRITE_32X8 | SPRITE_FLIP_H, 436, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16 | SPRITE_FLIP_H, 472, 6)
};
static GXOamAttr spinyLeft3[] = {
    SPRITE(-16, -14, SPRITE_32X16, 372, 7),
    SPRITE(-16, 2, SPRITE_32X8, 436, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 472, 6)
};
static GXOamAttr spinyLeft2[] = {
    SPRITE(-16, -16, SPRITE_32X16, 368, 7),
    SPRITE(-16, 0, SPRITE_32X8, 432, 7),
    LAST_SPRITE(-16, -2, SPRITE_32X16, 468, 6)
};
static GXOamAttr spinyLeft1[] = {
    SPRITE(-16, -15, SPRITE_32X16, 372, 7),
    SPRITE(-16, 1, SPRITE_32X8, 436, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 464, 6)
};
static GXOamAttr spinyRight0[] = {
    SPRITE(-16, -16, SPRITE_32X16 | SPRITE_FLIP_H, 364, 7),
    SPRITE(-16, 0, SPRITE_32X8 | SPRITE_FLIP_H, 428, 7),
    LAST_SPRITE(-16, 0, SPRITE_32X16 | SPRITE_FLIP_H, 460, 6)
};
static GXOamAttr* spinyPictures[SPINY_PICTURES * 2] = {
    spinyLeft0, spinyLeft1, spinyLeft2, spinyLeft3, spinyRight0, spinyRight1, spinyRight2, spinyRight3
};
static const u8 spinyWalkPictures[SPINY_PICTURES] = { 1, 2, 3, 4 };             // spinyPictures[] + 1, to the left

static const u32 lakituLaunchArchives[] = {
    FS::Archive::ARCHIVE_PACHINKO, FS::Archive::ARCHIVE_VS_TAMAIRE, FS::Archive::ARCHIVE_END
};

GameProfile lakituLaunchProfile = {
    LakituLaunch::create, SCENE_LAKITU_LAUNCH, SCENE_LAKITU_LAUNCH, GameScene::MUSIC_STARTS_OVER, Sound::BGM_MINIMERRY,
    lakituLaunchArchives
};

const LakituLaunch::Function LakituLaunch::eggFunctions[EGG_STATE_COUNT] = {
    &LakituLaunch::updateEggWaiting, &LakituLaunch::updateEggPulled, &LakituLaunch::updateEggFlying,
    &LakituLaunch::updateEggFalling, &LakituLaunch::updateEggLanding, &LakituLaunch::updateEggWalking,
    &LakituLaunch::removeEgg, &LakituLaunch::updateEggThrownOut
};

// ---------------------------------------------------------------- the time

void LakituLaunch::checkTime()
{
    if (timeLeft != 0)
        return;
    sendPipeToMiddle(0);
    sendPipeToMiddle(1);
    sendPipeToMiddle(2);
    state = COUNT_EGGS;
    endTimer = END_FRAMES;
    clearSlingBand();
    newRecord = false;
    clearEggs();
}

void LakituLaunch::drawTimeLeft()
{
    if (timeVisible)
        drawTime(timeLeft);
}

void LakituLaunch::updateTime()
{
    if (timeLeft == 0)
        return;
    frames++;
    if (frames < 60)
        return;
    frames = 0;
    timeLeft--;
    if (timeLeft > 10)
        Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_2);
    else if (timeLeft > 3)
        Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_1);
    else
        Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_0);
    if (timeLeft == 0)
        timeVisible = false;
}

// ---------------------------------------------------------------- the sling

void LakituLaunch::checkSling()
{
    if (loadedEgg == 0)
        return;
    const Egg& egg = eggs[loadedEgg - 1];
    if (egg.isAtSling() && egg.state == EGG_FLIES) {
        loadedEgg = 0;
        clearSlingBand();
    }
}

void LakituLaunch::drawBandDot(s32 x, s32 y, s32 color)
{
    drawSlingBandDot(x, y, color);
}

void LakituLaunch::drawBand()
{
    if (loadedEgg != 0)
        drawSlingBand(this, eggs[loadedEgg - 1]);
}

// ---------------------------------------------------------------- the eggs

void LakituLaunch::throwOutEgg(s32 x, s32 y, s32 toRight)
{
    for (s32 i = 0; i < EGG_COUNT; i++) {
        Egg& egg = eggs[i];
        if (!egg.active) {
            egg.active = true;
            egg.state = EGG_THROWN_OUT;
            egg.timer = 64;
            egg.visible = true;
            egg.picture = 0;
            egg.angle = toRight ? 0xD000 : 0xB000;
            egg.x = x << 12;
            egg.y = (y - 18) << 12;
            egg.speedX = FX_Mul(FX_Cos(egg.angle), THROW_SPEED);
            egg.speedY = FX_Mul(FX_Sin(egg.angle), THROW_SPEED);
            egg.gravity = 0;
            Sound::playGameSFX(Sound::SFX_MGM_BALL_COUNT);
            return;
        }
    }
}

void LakituLaunch::landEgg(s32 index)
{
    Egg& egg = eggs[index];
    egg.state = EGG_LANDS;
    egg.speedY = -egg.speedY >> 2;
    egg.speedX = 0;
    egg.timer = 0;
    egg.frame = 0;
    egg.y = FX32(EGG_GROUND_Y);
    Sound::playSFXAt(Sound::SFX_MGM_BALL_GRND, egg.x);
}

void LakituLaunch::clearEggs()
{
    for (s32 i = 0; i < EGG_COUNT; i++) {
        eggs[i].visible = false;
        eggs[i].active = false;
    }
}

void LakituLaunch::drawEggs()
{
    for (s32 i = 0; i < EGG_COUNT; i++) {
        const Egg& egg = eggs[i];
        if (!egg.visible)
            continue;
        s32 x = egg.x >> 12;
        s32 y = egg.y >> 12;
        if (egg.picture != 0)
            drawPictureOnBoth(spinyPictures[egg.picture - 1], x, y, OWN_PALETTE, OWN_PRIORITY);
        else
            drawSpriteOnBoth(eggPicture, x, y, OWN_PALETTE, OWN_PRIORITY, FX32(1), egg.rotation);
    }
}

void LakituLaunch::updateEggs()
{
    for (s32 i = 0; i < EGG_COUNT; i++) {
        if (eggs[i].active)
            (this->*eggFunctions[eggs[i].state])(i);
    }
}

void LakituLaunch::startTime()
{
    if (timeStarted)
        return;
    timeLeft = GAME_SECONDS;
    frames = 0;
    timeVisible = true;
    timeStarted++;
}

void LakituLaunch::updateEggWaiting(s32 index)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (Touch::isPressed(touch)) {
        Egg& egg = eggs[index];
        egg.grab(touch);
        egg.state = EGG_PULLED;
        egg.unk3B = 0;
    }
    drawBand();
}

void LakituLaunch::updateEggPulled(s32 index)
{
    Egg& egg = eggs[index];
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (touch.down) {
        egg.follow(touch);
    } else {
        egg.state = EGG_FLIES;
        s32 distanceX = egg.getDistanceX();
        s32 distanceY = egg.getDistanceY();
        s32 squared = distanceX * distanceX + distanceY * distanceY;
        s32 pull = Math::sqrt64(squared);
        if (pull >= SLING_SHORT_PULL) {
            egg.angle = Math::atan2(distanceY, distanceX);
            egg.speed = Math::sqrt64(squared) << 8;
            egg.speed += egg.speed >> 3;
            egg.speed += MIN_SHOT_SPEED;
            if (egg.speed >= MAX_SHOT_SPEED)
                egg.speed = MAX_SHOT_SPEED;
            eggTimer = egg.speed >> 11;
            eggTimer += eggTimer >> 1;
            if (eggTimer == 0)
                eggTimer = 1;
            egg.speedX = FX_Mul(FX_Cos(egg.angle), egg.speed);
            egg.speedY = FX_Mul(FX_Sin(egg.angle), egg.speed);
            egg.timer = 0;
            egg.spin = egg.speedX >> 2;
            Sound::playGameSFX(pull >= SLING_LONG_PULL ? Sound::SFX_MGM_PCH_BALL2 : Sound::SFX_MGM_PCH_BALL1);
        } else {
            egg.x = FX32(SLING_X);
            egg.y = FX32(SLING_BALL_Y);
            egg.state = EGG_WAITS;
        }
    }
    drawBand();
}

void LakituLaunch::updateEggFlying(s32 index)
{
    Egg& egg = eggs[index];
    if (FX_Sin(egg.angle) <= 0) {
        egg.x += FX_Mul(FX_Cos(egg.angle), egg.speed);
        egg.y += FX_Mul(FX_Sin(egg.angle), egg.speed);
        egg.gravity += EGG_GRAVITY;
        egg.speed -= egg.gravity;
        if (egg.gravity >= MAX_EGG_GRAVITY)
            egg.gravity = MAX_EGG_GRAVITY;
        if (egg.speed < 0) {
            egg.state = EGG_FALLS;
            egg.speed = 0;
            egg.gravity = 0;
            egg.speedY = 0;
            egg.speedX = 0;
        }
    } else {                            // shot down
        egg.x += egg.speedX;
        egg.y += egg.speedY;
        egg.gravity += EGG_GRAVITY;
        egg.speedY += egg.gravity;
        if (egg.speedX > 0) {
            egg.speedX -= FX32(0.125);
            if (egg.speedX <= 0)
                egg.speedX = 0;
        } else if (egg.speedX < 0) {
            egg.speedX += FX32(0.125);
            if (egg.speedX >= 0)
                egg.speedX = 0;
        } else {
            egg.state = EGG_FALLS;
            egg.speed = 0;
            egg.gravity = 0;
            egg.speedX = 0;
            return;
        }
    }
    s32 x = egg.x >> 12;
    s32 y = egg.y >> 12;
    egg.rotation += egg.spin;
    if (y <= -320 || y >= 208)
        egg.state = EGG_GONE;
    if (x >= 320 || x <= -64)
        egg.state = EGG_GONE;
    checkSling();
    if (loadedEgg != 0)
        drawBand();
}

void LakituLaunch::updateEggFalling(s32 index)
{
    Egg& egg = eggs[index];
    egg.x += egg.speedX;
    egg.y += egg.speedY;
    egg.gravity += EGG_FALL_GRAVITY;
    egg.speedY += egg.gravity;
    egg.rotation += egg.spin;
    if (egg.speedY >= MAX_FALL_SPEED)
        egg.speedY = MAX_FALL_SPEED;
    s32 x = egg.x >> 12;
    s32 y = egg.y >> 12;
    if (y <= -320)
        egg.state = EGG_GONE;
    if (x >= 320 || x <= -64)
        egg.state = EGG_GONE;
    if (y >= EGG_GROUND_Y)
        landEgg(index);
}

static inline void startWalking(LakituLaunch::Egg& egg, bool toRight)
{
    if (toRight) {
        egg.toRight = true;
        egg.picture = 1 + SPINY_PICTURES;
        egg.speedX = SPINY_SPEED;
    } else {
        egg.toRight = false;
        egg.picture = 1;
        egg.speedX = -SPINY_SPEED;
    }
}

void LakituLaunch::updateEggLanding(s32 index)
{
    Egg& egg = eggs[index];
    egg.y += egg.speedY;
    fx32 lastSpeed = egg.speedY;
    egg.speedY += FX32(0.125);
    if (lastSpeed < 0 && egg.speedY >= 0) {
        egg.rotation = 0;
        s32 x = egg.x >> 12;
        if (x > 128)
            startWalking(egg, true);
        else if (x < 128)
            startWalking(egg, false);
        else
            startWalking(egg, getRandomBelow(2) != 0);
    }
    if (egg.y >> 12 >= EGG_GROUND_Y) {
        egg.y = FX32(EGG_GROUND_Y);
        egg.state = EGG_WALKS;
    }
}

void LakituLaunch::updateEggWalking(s32 index)
{
    Egg& egg = eggs[index];
    egg.timer++;
    if (egg.timer >= 4) {
        egg.timer = 0;
        egg.frame++;
        if (egg.frame >= SPINY_PICTURES)
            egg.frame = 0;
    }
    egg.picture = spinyWalkPictures[egg.frame];
    if (egg.toRight)
        egg.picture += SPINY_PICTURES;
    egg.x += egg.speedX;
    s32 x = egg.x >> 12;
    if (x >= 272 || x <= -16)
        egg.state = EGG_GONE;
}

void LakituLaunch::removeEgg(s32 index)
{
    eggs[index].active = false;
    eggs[index].visible = false;
}

void LakituLaunch::updateEggThrownOut(s32 index)
{
    Egg& egg = eggs[index];
    egg.x += egg.speedX;
    egg.y += egg.speedY;
    egg.gravity += EGG_GRAVITY;
    egg.speedY += egg.gravity;
    if (egg.speedY >= MAX_FALL_SPEED)
        egg.speedY = MAX_FALL_SPEED;
    if (egg.timer != 0) {
        egg.timer--;
        if (egg.timer == 32) {
            addSign(egg.x, egg.y, getPoints() + 1);
            setPoints(getPoints() + 1);
        }
    }
    if (egg.y >> 12 >= EGG_GROUND_Y)
        landEgg(index);
}

void LakituLaunch::loadEgg()
{
    if (eggTimer == 0)
        return;
    eggTimer--;
    if ((s16)eggTimer > 0)
        return;
    eggTimer = 0;
    for (s32 i = 0; i < EGG_COUNT; i++) {
        Egg& egg = eggs[i];
        if (egg.active)
            continue;
        egg.active = true;
        egg.visible = true;
        egg.state = EGG_WAITS;
        egg.gravity = 0;
        egg.x = FX32(SLING_X);
        egg.y = FX32(SLING_BALL_Y);
        egg.grabX = 0;
        egg.grabY = 0;
        egg.unk3B = 0;
        egg.speedX = 0;
        egg.speedY = 0;
        egg.timer = 0;
        egg.rotation = 0;
        egg.spin = 0;
        egg.picture = 0;
        egg.frame = 0;
        egg.toRight = false;
        egg.soundID = 0;
        egg.pull = 4;
        loadedEgg = i + 1;
        if (firstEggLoaded == 0)
            firstEggLoaded++;
        else
            Sound::playGameSFX(Sound::SFX_MGM_TAMAIRE_LOAD_BALL);
        return;
    }
}

// ---------------------------------------------------------------- the game

void LakituLaunch::reset()
{
    state = PREPARE;
    for (s32 i = 0; i < EGG_COUNT; i++) {
        eggs[i].x = 0;
        eggs[i].y = 0;
        eggs[i].bandX = 0;
        eggs[i].bandY = 0;
        eggs[i].speed = 0;
        eggs[i].gravity = 0;
        eggs[i].angle = 0;
        eggs[i].timer = 0;
        eggs[i].active = false;
        eggs[i].state = EGG_WAITS;
        eggs[i].visible = false;
    }
    for (s32 i = 0; i < CLOUD_COUNT; i++) {
        clouds[i].active = false;
        clouds[i].visible = false;
    }
    endTimer = 0;
    unk3532 = 0;
    newRecord = false;
    timeStarted = false;
    frames = 0;
    timeVisible = false;
    firstEggLoaded = 0;
    setPoints(0);
    clearPipes();
    clearToads();
}

void LakituLaunch::restart(s32 step)
{
    state = PREPARE;
    if (step == EndSequence::SCORES)
        setScore(score + 1);
    else
        setScore(0);
    removeBanners(Banner::ALL_KINDS);
    reset();
}

s32 LakituLaunch::onRender()
{
    drawRecordCount();
    drawPointCount();
    drawTimeLeft();
    drawClouds();
    drawSigns();
    drawEggs();
    drawPipes();
    drawToads();
    return 1;
}

s32 LakituLaunch::onUpdate()
{
    switch (state) {
    case PREPARE:
        choosePattern();
        addPipes();
        addToads();
        eggTimer = FIRST_EGG_TIME;
        state = PLAY;
        break;
    case PLAY:
        showPauseHint();
        updateTime();
        startTime();
        loadEgg();
        updateEggs();
        updatePipes();
        updateToads();
        updateClouds();
        checkTime();
        break;
    case COUNT_EGGS:
        updateEggs();
        updatePipes();
        updateToads();
        updateClouds();
        checkCounted();
        updateSigns();
        break;
    case OVER:
        updateEggs();
        updatePipes();
        updateToads();
        updateSigns();
        if (endTimer != 0) {
            endTimer--;
            if ((s16)endTimer <= 0) {
                startEndSequence(EndSequence::SCORES);
                hidePauseHint();
            }
        }
        break;
    }
    return 1;
}

s32 LakituLaunch::onCreate()
{
    loadSlingUpperBackground();
    void* tiles = FS::loadExtFile(FILE_SLING_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SLING_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    setupSlingBandBackground();
    fillSlingBandScreen();
    setupDrawing(false, 2, 0);
    loadSlingLowerBackgrounds();
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    choosePattern();
    addPipes();
    addToads();
    setScreenGap(32);
    unk68 = 1;
    eggTimer = FIRST_EGG_TIME;
    state = PLAY;
    return 1;
}

Object* LakituLaunch::create()
{
    return new LakituLaunch;
}

}
