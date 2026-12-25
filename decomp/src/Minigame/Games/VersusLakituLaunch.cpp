// ov129
#include "Minigame/Games/VersusLakituLaunch.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Picture.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define COUNTDOWN_SECONDS 3
#define GAME_SECONDS 30
#define END_FRAMES 64
#define RELOAD_FRAMES 16
#define END_BANNER_Y 160

#define SCREEN_GAP 32                   // between the screens, in pixels
#define UPPER_SCREEN_Y (192 + SCREEN_GAP)       // from a y of this game to the upper screen's

#define SHOT_LEFT_X (-64)               // out here an egg is gone
#define SHOT_RIGHT_X 320
#define SHOT_TOP_Y (-320)
#define SHOT_BOTTOM_Y 208
#define LOWER_SCREEN_EDGE (-16)         // above it an egg can't be seen on the lower screen anymore

#define MIN_SHOT_SPEED FX32(1.5)
#define MAX_SHOT_SPEED FX32(9.25)
#define MAX_FALL_SPEED FX32(8)
#define SPINY_SPEED FX32(1)
#define COUNTED_SHOT_SPEED FX32(2)
#define COUNTED_SHOT_FRAMES 64
#define COUNT_FRAME 32                  // that many before the end of these it gives the point

static const u32 launchArchives[] = { 0x1D, 0x2B, 0x2F };
GameProfile versusLakituLaunchProfile = {
    VersusLakituLaunch::create, SCENE_VS_LAKITU_LAUNCH, SCENE_VS_LAKITU_LAUNCH, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIMERRY, launchArchives
};

#define SPINY_STEPS 4
static const u8 launchSpinySteps[SPINY_STEPS] = { 1, 2, 3, 4 };         // Shot::spiny, to the left

// The eggs, by the color of the player who has shot them.
#define EGG(name, palette) \
    static const GXOamAttr name[] = { \
        LAST_SPRITE(-16, -16, SPRITE_32X32, 344, palette) \
    }

EGG(launchEgg0, 7);
EGG(launchEgg1, 3);
EGG(launchEgg2, 2);
EGG(launchEgg3, 4);

static const GXOamAttr* const launchEggPictures[LAUNCH_PLAYERS] = { launchEgg0, launchEgg1, launchEgg2, launchEgg3 };

// The Spinies: a shell in the player's color and the feet.
#define SPINY(name, palette, flip, y, shell, feet, feetY) \
    static const GXOamAttr name[] = { \
        SPRITE(-16, y, SPRITE_32X16 | flip, shell, palette), \
        SPRITE(-16, y + 16, SPRITE_32X8 | flip, shell + 64, palette), \
        LAST_SPRITE(-16, feetY, SPRITE_32X16 | flip, feet, 6) \
    }
#define SPINY_WALK(name, palette, flip) \
    SPINY(name##0, palette, flip, -16, 364, 460, 0); \
    SPINY(name##1, palette, flip, -15, 372, 464, 0); \
    SPINY(name##2, palette, flip, -16, 368, 468, -2); \
    SPINY(name##3, palette, flip, -14, 372, 472, 0)

SPINY_WALK(launchRedSpinyLeft, 7, 0);
SPINY_WALK(launchRedSpinyRight, 7, SPRITE_FLIP_H);
SPINY_WALK(launchGreenSpinyLeft, 3, 0);
SPINY_WALK(launchGreenSpinyRight, 3, SPRITE_FLIP_H);
SPINY_WALK(launchYellowSpinyLeft, 2, 0);
SPINY_WALK(launchYellowSpinyRight, 2, SPRITE_FLIP_H);
SPINY_WALK(launchBlueSpinyLeft, 4, 0);
SPINY_WALK(launchBlueSpinyRight, 4, SPRITE_FLIP_H);

#define SPINY_PICTURES(name) name##0, name##1, name##2, name##3
static const GXOamAttr* const launchSpinyPictures[LAUNCH_PLAYERS * 2 * SPINY_STEPS] = {
    SPINY_PICTURES(launchRedSpinyLeft), SPINY_PICTURES(launchRedSpinyRight),
    SPINY_PICTURES(launchGreenSpinyLeft), SPINY_PICTURES(launchGreenSpinyRight),
    SPINY_PICTURES(launchYellowSpinyLeft), SPINY_PICTURES(launchYellowSpinyRight),
    SPINY_PICTURES(launchBlueSpinyLeft), SPINY_PICTURES(launchBlueSpinyRight)
};

const VersusLakituLaunch::Function VersusLakituLaunch::shotFunctions[SHOT_STATE_COUNT] = {
    &VersusLakituLaunch::updateShotWaiting, &VersusLakituLaunch::updateShotPulled,
    &VersusLakituLaunch::updateShotFlying, &VersusLakituLaunch::updateShotFalling,
    &VersusLakituLaunch::updateShotBouncing, &VersusLakituLaunch::updateShotWalking,
    &VersusLakituLaunch::removeShot, &VersusLakituLaunch::updateShotCounted
};

// ---------------------------------------------------------------- the start

void VersusLakituLaunch::drawCountdown()
{
    if (countdownVisible)
        drawLargeNumber(128, 96, countdown, ON_UPPER, 0, FX32(0.5), 0, YELLOW_DIGITS);
}

void VersusLakituLaunch::updateCountdown()
{
    if (!countdownRunning)
        return;
    countdownTimer++;
    if (countdown == 0) {
        if (countdownTimer < 30)
            return;
        removeBanners(Banner::START);
        countdownRunning = false;
        countdownTimer = 0;
        return;
    }
    if (countdownTimer < 60)
        return;
    countdownTimer = 0;
    countdown--;
    if (countdown == 0) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
        showBanner(Banner::START, 128, 96, ON_UPPER, -1, Banner::USUAL_MOTION);
        countdownVisible = false;
        seconds = GAME_SECONDS;
        frames = 0;
        clockRunning = true;
    } else {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
}

void VersusLakituLaunch::startCountdown()
{
    countdownRunning = true;
    countdownVisible = true;
    countdown = COUNTDOWN_SECONDS;
    countdownTimer = 0;
    Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
}

void VersusLakituLaunch::hideCountdown()
{
    countdownRunning = false;
    countdownVisible = false;
}

// ---------------------------------------------------------------- the time

void VersusLakituLaunch::checkTimeUp()
{
    if (countdownRunning || seconds != 0 || frames != 0)
        return;
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++)
        gatherLakitu(i);
    Sound::lowerMusic();
    state = COUNT;
    timer = 64;
    if (Net::connectedConsoleCount >= 3)
        timer += (Net::connectedConsoleCount - 2) * 64;
    clearSlingBand();
    result = LOST;
    clearShots();
}

void VersusLakituLaunch::drawClock()
{
    if (clockRunning)
        drawTime(seconds);
}

// The second after "0" keeps a frame counted, so that checkTimeUp() waits for its end.
void VersusLakituLaunch::updateClock()
{
    if (!clockRunning)
        return;
    frames++;
    if (frames < 60)
        return;
    frames = 0;
    seconds--;
    s32 left = (s16)seconds;
    if (left < 10) {
        if (left >= 6)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A2);
        else if (left >= 3)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A1);
        else if (left >= 0)
            Sound::playGameSFX(Sound::SFX_VS_COUNT_A0);
        else
            Sound::playGameSFX(Sound::SFX_VS_TIMEUP_A);
    }
    if (seconds == 0)
        frames++;
    if ((s16)seconds < 0) {
        seconds = 0;
        clockRunning = false;
    }
}

// ---------------------------------------------------------------- the sling

void VersusLakituLaunch::checkSling()
{
    if (loadedShot == 0)
        return;
    const Shot& shot = shots[loadedShot - 1];
    if (shot.isAtSling() && shot.state == SHOT_FLIES) {
        loadedShot = 0;
        clearSlingBand();
    }
}

void VersusLakituLaunch::drawBandDot(s32 x, s32 y, s32 color)
{
    drawSlingBandDot(x, y, color);
}

void VersusLakituLaunch::drawBand()
{
    if (loadedShot != 0)
        drawSlingBand(this, shots[loadedShot - 1]);
}

// ---------------------------------------------------------------- the eggs

// Out of this player's basket: the last one that it has caught.
void VersusLakituLaunch::addCountedShot(s32 x, s32 y, s32 toRight, u8 player)
{
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        Shot& shot = shots[i];
        if (shot.used)
            continue;
        shot.used = true;
        shot.state = SHOT_COUNTED;
        shot.timer = COUNTED_SHOT_FRAMES;
        shot.visible = true;
        shot.spiny = 0;
        shot.angle = toRight ? 0xD000 : 0xB000;
        shot.x = x << 12;
        shot.y = (y - 18) << 12;
        shot.speedX = FX_Mul(FX_Cos(shot.angle), COUNTED_SHOT_SPEED);
        shot.speedY = FX_Mul(FX_Sin(shot.angle), COUNTED_SHOT_SPEED);
        shot.gravity = 0;
        Sound::playGameSFX(Sound::SFX_MGM_BALL_COUNT);
        shot.player = player;
        shot.color = caughtShots[player][lakitus[player].caughtCount & 0x7F];
        break;
    }
}

void VersusLakituLaunch::landShot(s32 index)
{
    Shot& shot = shots[index];
    shot.state = SHOT_BOUNCES;
    shot.speedY = -shot.speedY >> 2;
    shot.speedX = 0;
    shot.timer = 0;
    shot.step = 0;
    shot.y = FX32(LAUNCH_GROUND_Y);
    Sound::playSFXAt(Sound::SFX_MGM_BALL_GRND, shot.x);
}

void VersusLakituLaunch::clearShots()
{
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        shots[i].visible = false;
        shots[i].used = false;
    }
}

void VersusLakituLaunch::drawShots()
{
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        const Shot& shot = shots[i];
        if (!shot.visible)
            continue;
        s32 x = shot.x >> 12;
        s32 y = shot.y >> 12;
        if (shot.spiny != 0) {
            s32 picture = shot.spiny - 1;
            if (shot.color != 0)
                picture += (shot.color & 3) * 2 * SPINY_STEPS;
            drawPictureOnBoth(launchSpinyPictures[picture], x, y, -1, -1);
        } else {
            const GXOamAttr* picture = launchEggPictures[shot.color & 3];
            drawPicture(TOP_SCREEN, picture, x, y + UPPER_SCREEN_Y, OWN_PALETTE, OWN_PRIORITY, FX32(1), FX32(1),
                        shot.rotation, OWN_MODE);
            drawPicture(BOTTOM_SCREEN, picture, x, y, OWN_PALETTE, OWN_PRIORITY, FX32(1), FX32(1), shot.rotation,
                        OWN_MODE);
        }
    }
}

void VersusLakituLaunch::updateShots()
{
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        if (shots[i].used)
            (this->*shotFunctions[shots[i].state])(i);
    }
}

void VersusLakituLaunch::updateShotWaiting(s32 index)
{
    Shot& shot = shots[index];
    s32 player = shot.player;
    const Touch::State& touch = Touch::consoles[player];
    if (Touch::isPressed(touch)) {
        shot.grab(touch);
        shot.state = SHOT_PULLED;
        shot.unk3B = 0;
    }
    if (player == Net::localAid)
        drawBand();
}

void VersusLakituLaunch::updateShotPulled(s32 index)
{
    Shot& shot = shots[index];
    s32 player = shot.player;
    const Touch::State& touch = Touch::consoles[player];
    if (touch.down) {
        shot.follow(touch, player == Net::localAid);
    } else {
        shot.state = SHOT_FLIES;
        s32 distanceX = shot.getDistanceX();
        s32 distanceY = shot.getDistanceY();
        s32 squared = distanceX * distanceX + distanceY * distanceY;
        s32 pull = Math::sqrt64(squared);
        if (pull >= SLING_SHORT_PULL) {
            shot.angle = Math::atan2(distanceY, distanceX);
            shot.speed = Math::sqrt64(squared) << 8;
            shot.speed += shot.speed >> 3;
            shot.speed += MIN_SHOT_SPEED;
            if (shot.speed >= MAX_SHOT_SPEED)
                shot.speed = MAX_SHOT_SPEED;
            reloadTimers[player] = shot.speed >> 11;
            reloadTimers[player] += reloadTimers[player] >> 1;
            if (reloadTimers[player] == 0)
                reloadTimers[player] = 1;
            shot.speedX = FX_Mul(FX_Cos(shot.angle), shot.speed);
            shot.speedY = FX_Mul(FX_Sin(shot.angle), shot.speed);
            shot.timer = 0;
            shot.spin = shot.speedX >> 2;
            Sound::playGameSFX(pull >= SLING_LONG_PULL ? Sound::SFX_MGM_PCH_BALL2 : Sound::SFX_MGM_PCH_BALL1);
        } else {
            shot.x = FX32(SLING_X);
            shot.y = FX32(SLING_BALL_Y);
            shot.state = SHOT_WAITS;
        }
    }
    if (player == Net::localAid)
        drawBand();
}

// Where it was shot until it stands still, and then straight down. Shot downward, it falls at once and only slows down to
// the side first.
void VersusLakituLaunch::updateShotFlying(s32 index)
{
    Shot& shot = shots[index];
    if (FX_Sin(shot.angle) <= 0) {
        shot.x += FX_Mul(FX_Cos(shot.angle), shot.speed);
        shot.y += FX_Mul(FX_Sin(shot.angle), shot.speed);
        shot.gravity += 0x10;
        shot.speed -= shot.gravity;
        if (shot.gravity >= FX32(0.375))
            shot.gravity = FX32(0.375);
        if (shot.speed < 0) {
            shot.state = SHOT_FALLS;
            shot.speed = 0;
            shot.gravity = 0;
            shot.speedY = 0;
            shot.speedX = 0;
        }
    } else {
        shot.x += shot.speedX;
        shot.y += shot.speedY;
        shot.gravity += 0x10;
        shot.speedY += shot.gravity;
        if (shot.speedX > 0) {
            shot.speedX -= 0x200;
            if (shot.speedX <= 0)
                shot.speedX = 0;
        } else if (shot.speedX < 0) {
            shot.speedX += 0x200;
            if (shot.speedX >= 0)
                shot.speedX = 0;
        } else {
            shot.state = SHOT_FALLS;
            shot.speed = 0;
            shot.gravity = 0;
            shot.speedX = 0;
            return;
        }
    }

    s32 x = shot.x >> 12;
    s32 y = shot.y >> 12;
    if (!shot.visible && y <= LOWER_SCREEN_EDGE)
        shot.visible = true;            // somebody else's
    shot.rotation += shot.spin;
    if (y <= SHOT_TOP_Y || y >= SHOT_BOTTOM_Y)
        shot.state = SHOT_GONE;
    if (x >= SHOT_RIGHT_X || x <= SHOT_LEFT_X)
        shot.state = SHOT_GONE;
    if (shot.player == Net::localAid) {
        checkSling();
        if (loadedShot != 0)
            drawBand();
    }
}

void VersusLakituLaunch::updateShotFalling(s32 index)
{
    Shot& shot = shots[index];
    shot.x += shot.speedX;
    shot.y += shot.speedY;
    shot.gravity += 0x20;
    shot.speedY += shot.gravity;
    shot.rotation += shot.spin;
    if (shot.speedY >= MAX_FALL_SPEED)
        shot.speedY = MAX_FALL_SPEED;

    s32 x = shot.x >> 12;
    s32 y = shot.y >> 12;
    if (shot.player != Net::localAid && y >= LOWER_SCREEN_EDGE)
        shot.visible = false;
    if (y <= SHOT_TOP_Y)
        shot.state = SHOT_GONE;
    if (x >= SHOT_RIGHT_X || x <= SHOT_LEFT_X)
        shot.state = SHOT_GONE;
    if (y >= LAUNCH_GROUND_Y)
        landShot(index);
}

static inline void hatch(VersusLakituLaunch::Shot& shot, bool toRight)
{
    shot.toRight = toRight;
    shot.spiny = toRight ? 1 + SPINY_STEPS : 1;
    shot.speedX = toRight ? SPINY_SPEED : -SPINY_SPEED;
}

// One low hop; at the top of it the Spiny comes out, and it goes to the nearer side.
void VersusLakituLaunch::updateShotBouncing(s32 index)
{
    Shot& shot = shots[index];
    shot.y += shot.speedY;
    fx32 lastSpeed = shot.speedY;
    shot.speedY += 0x200;
    if (lastSpeed < 0 && shot.speedY >= 0) {
        shot.rotation = 0;
        s32 x = shot.x >> 12;
        if (x > 128)
            hatch(shot, true);
        else if (x < 128)
            hatch(shot, false);
        else
            hatch(shot, getSharedRandomBelow(2) != 0);
    }
    if (shot.y >> 12 >= LAUNCH_GROUND_Y) {
        shot.y = FX32(LAUNCH_GROUND_Y);
        shot.state = SHOT_WALKS;
    }
}

void VersusLakituLaunch::updateShotWalking(s32 index)
{
    Shot& shot = shots[index];
    shot.timer++;
    if (shot.timer >= 4) {
        shot.timer = 0;
        shot.step++;
        if (shot.step >= SPINY_STEPS)
            shot.step = 0;
    }
    shot.spiny = launchSpinySteps[shot.step];
    if (shot.toRight)
        shot.spiny += SPINY_STEPS;
    shot.x += shot.speedX;
    s32 x = shot.x >> 12;
    if (x >= 256 + 16 || x <= -16)
        shot.state = SHOT_GONE;
}

void VersusLakituLaunch::removeShot(s32 index)
{
    shots[index].used = false;
    shots[index].visible = false;
}

void VersusLakituLaunch::updateShotCounted(s32 index)
{
    Shot& shot = shots[index];
    shot.x += shot.speedX;
    shot.y += shot.speedY;
    shot.gravity += 0x10;
    shot.speedY += shot.gravity;
    if (shot.speedY >= MAX_FALL_SPEED)
        shot.speedY = MAX_FALL_SPEED;
    if (shot.timer != 0) {
        shot.timer--;
        if (shot.timer == COUNT_FRAME) {
            VersusScoreboard::addPlayerScore(shot.player & 3, 1);
            addPopup(shot.x, shot.y, VersusScoreboard::getPlayerScore(shot.player), shot.player);
        }
    }
    if (shot.y >> 12 >= LAUNCH_GROUND_Y)
        landShot(index);
}

void VersusLakituLaunch::loadSlings()
{
    if (!clockRunning)
        return;
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED) || reloadTimers[i] == 0)
            continue;
        reloadTimers[i]--;
        if ((s16)reloadTimers[i] > 0)
            continue;
        reloadTimers[i] = 0;
        for (s32 j = 0; j < LAUNCH_SHOTS; j++) {
            Shot& shot = shots[j];
            if (shot.used)
                continue;
            shot.used = true;
            shot.state = SHOT_WAITS;
            shot.gravity = 0;
            shot.x = FX32(SLING_X);
            shot.y = FX32(SLING_BALL_Y);
            shot.grabX = 0;
            shot.grabY = 0;
            shot.unk3B = 0;
            shot.speedX = 0;
            shot.speedY = 0;
            shot.timer = 0;
            shot.rotation = 0;
            shot.spin = 0;
            shot.spiny = 0;
            shot.step = 0;
            shot.toRight = false;
            shot.soundID = 0;
            shot.pull = 4;
            shot.player = i;
            shot.color = i;
            if (i == Net::localAid) {
                loadedShot = j + 1;
                shot.visible = true;
            } else {
                shot.visible = false;
            }
            if (firstShotLoaded == 0)
                firstShotLoaded++;
            else if (i == Net::localAid)
                Sound::playGameSFX(Sound::SFX_MGM_TAMAIRE_LOAD_BALL);
            break;
        }
    }
}

// ---------------------------------------------------------------- the game

void VersusLakituLaunch::reset()
{
    state = PREPARE;
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        shots[i].x = 0;
        shots[i].y = 0;
        shots[i].bandX = 0;
        shots[i].bandY = 0;
        shots[i].speed = 0;
        shots[i].gravity = 0;
        shots[i].angle = 0;
        shots[i].timer = 0;
        shots[i].used = false;
        shots[i].state = SHOT_WAITS;
        shots[i].visible = false;
    }
    for (s32 i = 0; i < LAUNCH_CLOUDS; i++) {
        clouds[i].used = false;
        clouds[i].visible = false;
    }
    timer = 0;
    unk14DC = 0;
    result = LOST;
    unk14E2 = 0;
    frames = 0;
    clockRunning = false;
    firstShotLoaded = 0;
    clearLakitus();
    clearToads();
    hideCountdown();
    for (s32 i = 0; i < LAUNCH_MAX_CAUGHT; i++) {
        for (s32 j = 0; j < LAUNCH_PLAYERS; j++)
            caughtShots[j][i] = 0xFF;
    }
}

void VersusLakituLaunch::restart(s32 step)
{
    state = PREPARE;
    setScore(0);
    removeBanners(Banner::ALL_KINDS);
    reset();
}

s32 VersusLakituLaunch::onRender()
{
    drawCountdown();
    drawClock();
    if (state == COUNT || state == FINISHED)
        scoreboard.draw();
    drawClouds();
    drawPopups();
    drawShots();
    drawLakitus();
    drawToads();
    return 1;
}

s32 VersusLakituLaunch::onUpdate()
{
    switch (state) {
    case PREPARE:
        choosePattern();
        setupLakitus();
        setupToads();
        startCountdown();
        for (s32 i = LAUNCH_PLAYERS - 1; i >= 0; i--)
            reloadTimers[i] = RELOAD_FRAMES;
        state = PLAY;
        break;
    case PLAY:
        updateCountdown();
        updateClock();
        loadSlings();
        updateShots();
        updateLakitus();
        updateToads();
        updateClouds();
        checkTimeUp();
        break;
    case COUNT:
        updateShots();
        updateLakitus();
        updateToads();
        updateClouds();
        if (timer != 0)
            timer--;
        else
            checkCounted();
        updatePopups();
        break;
    case FINISHED:
        updateShots();
        updateLakitus();
        updateToads();
        updatePopups();
        if (timer != 0) {
            timer--;
            if ((s16)timer <= 0) {
                VersusEndSequence::setSide(ON_UPPER);
                VersusEndSequence::winX = 128;
                VersusEndSequence::winY = END_BANNER_Y;
                VersusEndSequence::loseX = 128;
                VersusEndSequence::loseY = END_BANNER_Y;
                VersusEndSequence::drawX = 128;
                VersusEndSequence::drawY = END_BANNER_Y;
                if (result == DRAWN)
                    startEndSequence(VersusEndSequence::DRAW);
                else
                    startEndSequence(VersusEndSequence::FIRST_AT_ONCE + VersusScoreboard::getPlayerPlace(Net::localAid));
            }
        }
        break;
    }
    scoreboard.update();
    return 1;
}

s32 VersusLakituLaunch::onCreate()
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
    scoreboard.setup();
    choosePattern();
    setupLakitus();
    setupToads();
    startCountdown();
    setScreenGap(SCREEN_GAP);
    unk68 = 1;
    for (s32 i = LAUNCH_PLAYERS - 1; i >= 0; i--)
        reloadTimers[i] = RELOAD_FRAMES;
    state = PLAY;
    return 1;
}

Object* VersusLakituLaunch::create()
{
    return new VersusLakituLaunch;
}

}
