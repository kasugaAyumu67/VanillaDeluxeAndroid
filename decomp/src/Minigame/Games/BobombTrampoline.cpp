// ov129
#include "Minigame/Games/BobombTrampoline.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_BASIN_TILES 0xCC06
#define FILE_BASIN_PALETTE 0xCC07
#define FILE_BASIN_LOWER 0xCC08         // screen data
#define FILE_BASIN_LOWER_FRONT 0xCC09
#define FILE_BASIN_UPPER 0xCC0A
#define FILE_BASIN_UPPER_FRONT 0xCC0B
#define FILE_BASIN_UPPER_RAIL 0xCC0C
#define FILE_BOMB_TILES 0xCC0D
#define FILE_BOMB_PALETTE 0xCC0E

#define SCREEN_GAP 32
#define SCREEN_WIDTH 256
#define MIDDLE_Y (-SCREEN_GAP / 2)      // between the halves

#define BOMB_RADIUS 12                  // pixels, like all that follow
#define BASIN_LEFT 24
#define BASIN_RIGHT 232
#define BASIN_TOP (-SCREEN_GAP - BASIN_BOTTOM)
#define BASIN_BOTTOM 176
#define TRAMPOLINE_RADIUS 24
#define TRAMPOLINE_LEFT 8               // how far a player can drag it
#define TRAMPOLINE_RIGHT 248
#define TRAMPOLINE_TOP 16
#define TRAMPOLINE_BOTTOM 176

#define GLOW_PALETTE_OFFSET 0xE0
#define GLOW_PALETTE_SIZE 0x20

enum Edge { EDGE_LEFT, EDGE_TOP, EDGE_RIGHT, EDGE_BOTTOM, EDGE_COUNT };        // where the Bob-ombs come from

static const u8 glowPaletteOrder[BobombTrampoline::GLOW_FRAME_COUNT] = { 3, 2, 1, 0, 1, 2 };
static const u16 startAngles[EDGE_COUNT] = { 0xF000, 0x3000, 0x7000, 0xB000 };

// The tiles that move: where they are in the background's tiles, those that come there one after the other and for how long.
static const u16 bubbleTiles[BobombTrampoline::BUBBLE_COUNT] = { 0x7800, 0x7820, 0x7C00, 0x7C20 };
static const u16 bubbleFrames0[] = { 0x60A0, 0x60C0, 0x60E0, 0x6100, 0x60A0 };
static const u16 bubbleFrames1[] = { 0x64A0, 0x64C0, 0x64E0, 0x6500, 0x60A0 };
static const u16 bubbleTimes0[] = { 4, 4, 4, 2, 4 };
static const u16 bubbleTimes1[] = { 10, 10, 8, 8, 4 };
static const u16 bubbleFrames2[] = { 0x68A0, 0x68C0, 0x68E0, 0x6900, 0x60A0 };
static const u16 bubbleTimes2[] = { 8, 6, 4, 3, 4 };
static const u16 bubbleTimes3[] = { 12, 10, 8, 4, 4 };
static const u16 bubbleFrames3[] = { 0x6CA0, 0x6CC0, 0x6CE0, 0x6D00, 0x60A0 };

static const u16 glowTimes[BobombTrampoline::GLOW_FRAME_COUNT] = { 120, 12, 8, 12, 8, 12 };
static const s32 bombEdgeX[EDGE_COUNT] = { -16, 128, 272, 128 };
static const s32 bombEdgeY[EDGE_COUNT] = { 96, -16, 96, 208 };

extern const u16 moltenMetalPalette0[16];
extern const u16 moltenMetalPalette1[16];
extern const u16 moltenMetalPalette2[16];
extern const u16 moltenMetalPalette3[16];

const BobombTrampoline::IndexFunction BobombTrampoline::bounceFunctions[2] = {
    &BobombTrampoline::startBounce, &BobombTrampoline::updateBounce
};
const BobombTrampoline::IndexFunction BobombTrampoline::trampolineFunctions[TRAMPOLINE_STATE_COUNT] = {
    &BobombTrampoline::waitForTouch, &BobombTrampoline::dragTrampoline
};
const BobombTrampoline::StepFunction BobombTrampoline::stepFunctions[STEP_COUNT] = {
    &BobombTrampoline::startPlay, &BobombTrampoline::updatePlay, &BobombTrampoline::updateEnd
};
const BobombTrampoline::IndexFunction BobombTrampoline::bombFunctions[BOMB_STATE_COUNT] = {
    &BobombTrampoline::updateAppearing, &BobombTrampoline::updateFlying, &BobombTrampoline::updateWaiting,
    &BobombTrampoline::updateGone, &BobombTrampoline::updateBounced
};

// The frames of a Bob-omb's animations, by Animation: numbers of bombPictures[], and how long each one stays.
static const u8 pinkStandingFrames[] = { 0, 1 };
static const u8 blackStandingFrames[] = { 2, 3 };
static const u8 standingFrameTimes[] = { 8, 8 };
static const u8 walkingFrameTimes[] = { 5, 5, 5, 5 };
static const u8 blackWalkingFrames[] = { 6, 7, 6, 7 };
static const u8 pinkFlashingFrames[] = { 10, 11, 14, 15 };
static const u8 blackFlashingFrames[] = { 12, 13, 14, 15 };
static const u8 pinkWalkingFrames[] = { 4, 5, 4, 5 };
static const u8 flashingFrameTimes[] = { 3, 3, 3, 3 };
static const u8 bombFrameCounts[BobombTrampoline::ANIMATION_COUNT] = { 2, 4, 4, 6, 29 };
static const u8 explodingFrameTimes[] = { 12, 6, 6, 6, 6, 6 };
static const u8 pinkExplodingFrames[] = { 16, 19, 20, 21, 22, 23 };
static const u8 blackExplodingFrames[] = { 17, 19, 20, 21, 22, 23 };

static const u32 bobombTrampolineArchives[] = { 0xC, 0x2F };

static const u16* const glowPalettes[] = { moltenMetalPalette0, moltenMetalPalette1, moltenMetalPalette2, moltenMetalPalette3 };
static const u16* const bubbleFrames[] = { bubbleFrames0, bubbleFrames1, bubbleFrames2, bubbleFrames3 };
static const u16* const bubbleTimes[] = { bubbleTimes0, bubbleTimes1, bubbleTimes2, bubbleTimes3 };

// Too few for the animation, but there are no pink ones.
static const u8 pinkSinkingFrames[] = { 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 34 };

GameProfile bobombTrampolineProfile = {
    createBobombTrampoline, SCENE_VS_BOB_OMB_TRAMPOLINE, SCENE_VS_BOB_OMB_TRAMPOLINE, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_BOMB, bobombTrampolineArchives
};

static const u8 blackSinkingFrames[] = {
    24, 25, 26, 27, 28, 27, 28, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 37, 39, 40, 41, 42, 43, 44, 45, 46, 47, 40
};
static const u8 sinkingFrameTimes[] = {
    4, 4, 8, 11, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 4, 4, 4, 3, 3, 10, 12, 7, 6, 7, 5, 6, 4, 5, 80
};

static const u8* const pinkBombFrames[] = {
    pinkStandingFrames, pinkWalkingFrames, pinkFlashingFrames, pinkExplodingFrames, pinkSinkingFrames
};
static const u8* const blackBombFrames[] = {
    blackStandingFrames, blackWalkingFrames, blackFlashingFrames, blackExplodingFrames, blackSinkingFrames
};
static const u8* const bombFrameTimes[] = {
    standingFrameTimes, walkingFrameTimes, flashingFrameTimes, explodingFrameTimes, sinkingFrameTimes
};

BobombTrampoline::~BobombTrampoline()
{
}

inline bool BobombTrampoline::isTurned() const
{
    return sides[Net::localAid] != 0;
}

inline void BobombTrampoline::playSoundAt(s32 sfxID, fx32 x) const
{
    if (isTurned())
        Sound::playSFXAt(sfxID, FX32(SCREEN_WIDTH) - x);
    else
        Sound::playSFXAt(sfxID, x);
}

// ---------------------------------------------------------------- the basin

void BobombTrampoline::drawBubble(s32 index, s32 frame)
{
    u32 to = bubbleTiles[index] / 2;
    u16* tiles = (u16*)G2_GetBG2CharPtr() + to;
    MIi_CpuCopy16((u16*)G2_GetBG2CharPtr() + bubbleFrames[index][frame] / 2, tiles, 0x20);
    tiles = (u16*)G2S_GetBG2CharPtr() + to;
    MIi_CpuCopy16((u16*)G2S_GetBG2CharPtr() + bubbleFrames[index][frame] / 2, tiles, 0x20);
}

void BobombTrampoline::updateBubbles()
{
    for (s32 i = 0; i < BUBBLE_COUNT; i++) {
        Bubble& bubble = bubbles[i];
        if (bubble.pause != 0) {
            bubble.pause--;
            continue;
        }
        bubble.timer++;
        if (bubble.timer >= bubbleTimes[i][bubble.frame]) {
            drawBubble(i, bubble.frame);
            bubble.timer = 0;
            bubble.frame++;
            if (bubble.frame >= BUBBLE_FRAME_COUNT) {
                bubble.frame = 0;
                bubble.pause = getSharedRandomBelow(16) + getSharedRandomBelow(8) * 8 + 16;
            }
        }
    }
}

void BobombTrampoline::resetBubbles()
{
    for (s32 i = 0; i < BUBBLE_COUNT; i++) {
        bubbles[i].pause = getSharedRandomBelow(16) + getSharedRandomBelow(8) * 8 + 16;
        bubbles[i].timer = bubbles[i].frame = 0;
        drawBubble(i, BUBBLE_FRAME_COUNT - 1);
    }
}

void BobombTrampoline::updateGlow()
{
    if (glowTimer == 0) {
        GX_LoadBGPltt(glowPalettes[glowPaletteOrder[glowFrame]], GLOW_PALETTE_OFFSET, GLOW_PALETTE_SIZE);
        GXS_LoadBGPltt(glowPalettes[glowPaletteOrder[glowFrame]], GLOW_PALETTE_OFFSET, GLOW_PALETTE_SIZE);
        glowFrame++;
        if (glowFrame >= GLOW_FRAME_COUNT)
            glowFrame = 0;
        glowTimer = glowTimes[glowFrame];
    } else {
        glowTimer--;
    }
}

// ---------------------------------------------------------------- the lives

void BobombTrampoline::loseLife(s32 half)
{
    if (step != END)
        lives[half]--;
}

void BobombTrampoline::drawLives()
{
    for (s32 half = 0; half < HALF_COUNT; half++) {
        for (s32 i = 0; i < MAX_LIVES; i++) {
            s32 y = half == 0 ? BASIN_BOTTOM : BASIN_TOP;
            if (isTurned())
                y = -SCREEN_GAP - y;
            if (i < lives[half])
                drawSpriteOnBoth(bombPictures[2], i * 18 + 92, y, NULL);
            else
                drawSpriteOnBoth(pictures[CROSS], i * 18 + 92, y, NULL);
        }
    }
}

void BobombTrampoline::setupLives()
{
    for (s32 i = 0; i < HALF_COUNT; i++)
        lives[i] = MAX_LIVES;
}

void BobombTrampoline::resetLives()
{
    for (s32 i = 0; i < HALF_COUNT; i++)
        lives[i] = 0;
}

// ---------------------------------------------------------------- the shadows

void BobombTrampoline::drawShadows()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        const Shadow& shadow = shadows[i];
        if (!shadow.visible)
            continue;
        s32 x = shadow.x >> 12;
        s32 y = shadow.y >> 12;
        if (isTurned())
            y = -SCREEN_GAP - y;
        if (isTurned())
            x = SCREEN_WIDTH - x;
        MtxFx22 matrix;
        setRotation(&matrix, 0, shadow.scale);
        drawSpriteOnBoth(bombShadowPicture, x, y, OWN_PALETTE, 1, &matrix);
    }
}

void BobombTrampoline::updateShadows()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Shadow& shadow = shadows[i];
        if (shadow.active) {
            shadow.x = bombs[i].x;
            shadow.y = bombs[i].y;
            shadow.scale = FX32(0.75) - ((bombs[i].height >> 6) + (bombs[i].height >> 7));
        }
    }
}

void BobombTrampoline::showShadow(s32 index)
{
    shadows[index].active = true;
    shadows[index].visible = true;
    shadows[index].scale = FX32(0.5);
}

void BobombTrampoline::resetShadows()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        shadows[i].active = false;
        shadows[i].visible = false;
    }
}

// ---------------------------------------------------------------- the trampolines

void BobombTrampoline::swingTrampoline(s32 index)
{
    Trampoline& trampoline = trampolines[index];
    if (trampoline.swing == NO_SWING)
        return;
    if (trampoline.swing == SWING_DOWN) {
        trampoline.scale += FX32(0.0625);
        if (trampoline.scale >= FX32(1.5)) {
            trampoline.scale = FX32(1.5);
            trampoline.swing++;
        }
    } else {
        trampoline.scale -= FX32(0.015625);
        if (trampoline.scale <= FX32(1)) {
            trampoline.scale = FX32(1);
            trampoline.swing = NO_SWING;
        }
    }
}

// Where a console's stylus is in the basin.
static inline s32 getTouchX(s32 console)
{
    return console == 0 ? Touch::consoles[console].x : SCREEN_WIDTH - Touch::consoles[console].x;
}

static inline s32 getTouchY(s32 console)
{
    return console == 0 ? Touch::consoles[console].y : -SCREEN_GAP - Touch::consoles[console].y;
}

void BobombTrampoline::dragTrampoline(s32 index)
{
    Trampoline& trampoline = trampolines[index];
    if (!Touch::consoles[index].down) {
        trampoline.state = STILL;
        return;
    }

    s32 x = getTouchX(index) - (trampoline.grabX >> 12);
    s32 y = getTouchY(index) - (trampoline.grabY >> 12);
    if (index == 0) {
        if (y + TRAMPOLINE_RADIUS >= TRAMPOLINE_BOTTOM)
            y = TRAMPOLINE_BOTTOM - TRAMPOLINE_RADIUS;
        if (y - TRAMPOLINE_RADIUS < TRAMPOLINE_TOP)
            y = TRAMPOLINE_TOP + TRAMPOLINE_RADIUS;
    } else {
        if (y - TRAMPOLINE_RADIUS < -SCREEN_GAP - TRAMPOLINE_BOTTOM)
            y = -SCREEN_GAP - TRAMPOLINE_BOTTOM + TRAMPOLINE_RADIUS;
        if (y + TRAMPOLINE_RADIUS > -SCREEN_GAP - TRAMPOLINE_TOP)
            y = -SCREEN_GAP - TRAMPOLINE_TOP - TRAMPOLINE_RADIUS;
    }
    if (x + TRAMPOLINE_RADIUS >= TRAMPOLINE_RIGHT)
        x = TRAMPOLINE_RIGHT - TRAMPOLINE_RADIUS;
    if (x - TRAMPOLINE_RADIUS <= TRAMPOLINE_LEFT)
        x = TRAMPOLINE_LEFT + TRAMPOLINE_RADIUS;
    trampoline.x = FX32(x);
    trampoline.y = FX32(y);
    trampoline.grabX = FX32(getTouchX(index) - x);
    trampoline.grabY = FX32(getTouchY(index) - y);

    // A sound each time it is dragged the other way.
    fx32 moveX = trampoline.lastX - trampoline.x;
    fx32 moveY = trampoline.lastY - trampoline.y;
    if (Math::sqrt64((fx64)moveY * moveY + (fx64)moveX * moveX) >> 12 < 8)
        return;
    trampoline.lastX = trampoline.x;
    trampoline.lastY = trampoline.y;
    if ((fx64)moveX * trampoline.moveX < 0 || (fx64)moveY * trampoline.moveY < 0) {
        if (index == Net::localAid)
            Sound::playGameSFX(Sound::SFX_VS_THROW_TOUCH);
        trampoline.soundPause = 10;
    }
    trampoline.moveX = moveX;
    trampoline.moveY = moveY;
}

void BobombTrampoline::waitForTouch(s32 index)
{
    if (!Touch::consoles[index].down)
        return;
    Trampoline& trampoline = trampolines[index];
    trampoline.state = DRAGGED;
    trampoline.grabX = FX32(getTouchX(index) - (trampoline.x >> 12));
    trampoline.grabY = FX32(getTouchY(index) - (trampoline.y >> 12));
    if (trampoline.soundPause == 0) {
        Sound::playGameSFX(Sound::SFX_MGS_TUKAMU);
        trampoline.soundPause = 10;
    }
    trampoline.lastX = trampoline.x;
    trampoline.lastY = trampoline.y;
    trampoline.moveX = 0;
    trampoline.moveY = 0;
}

void BobombTrampoline::drawTrampolines()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        const Trampoline& trampoline = trampolines[i];
        if (!trampoline.visible)
            continue;
        s32 x = trampoline.x >> 12;
        s32 y = trampoline.y >> 12;
        if (isTurned())
            y = -SCREEN_GAP - y;
        if (isTurned())
            x = SCREEN_WIDTH - x;
        MtxFx22 matrix;
        setRotation(&matrix, 0, trampoline.scale);
        drawSpriteOnBoth(trampolinePictures[i], x, y, OWN_PALETTE, 1, &matrix);
        drawSpriteOnBoth(trampolineShadowPicture, x + 3, y + 3, OWN_PALETTE, 1, &matrix);
    }
}

void BobombTrampoline::updateTrampolines()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        Trampoline& trampoline = trampolines[i];
        if (trampoline.active) {
            if (trampoline.soundPause != 0)
                trampoline.soundPause--;
            (this->*trampolineFunctions[trampoline.state])(i);
            swingTrampoline(i);
        }
    }
}

void BobombTrampoline::setupTrampolines()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        trampolines[i].active = true;
        trampolines[i].visible = true;
        trampolines[i].state = STILL;
        trampolines[i].x = FX32(SCREEN_WIDTH / 2);
        trampolines[i].scale = FX32(1);
        trampolines[i].soundPause = 0;
    }
    trampolines[0].y = FX32(128);
    trampolines[1].y = FX32(-SCREEN_GAP - 128);
}

void BobombTrampoline::resetTrampolines()
{
    for (s32 i = 0; i < HALF_COUNT; i++) {
        trampolines[i].active = false;
        trampolines[i].visible = false;
        trampolines[i].state = STILL;
        trampolines[i].soundPause = 0;
    }
}

// ---------------------------------------------------------------- the Bob-ombs

#define ORDER_OPEN (-1)                 // it still has to get its number
#define ORDER_NONE (-2)

void BobombTrampoline::sortBombs()
{
    for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++)
        order[i] = bombs[i].active ? ORDER_OPEN : ORDER_NONE;

    s32 count = 0;
    while (true) {
        fx32 highest = 0;
        bool found = false;
        for (s32 i = 0; i < MAX_ACTIVE_BOMBS && !found; i++) {
            if (order[i] == ORDER_OPEN) {
                highest = bombs[i].height;
                found = true;
            }
        }
        if (!found)
            break;
        for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++) {
            if (bombs[i].height < highest && order[i] == ORDER_OPEN)
                highest = bombs[i].height;
        }
        for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++) {
            if (bombs[i].height == highest && order[i] == ORDER_OPEN)
                order[i] = count++;
        }
    }
    orderCount = count;
}

void BobombTrampoline::resetOrder()
{
    for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++)
        order[i] = ORDER_NONE;
}

static inline void setAnimation(BobombTrampoline::Bomb& bomb, s32 animation)
{
    bomb.animation = animation;
    bomb.frame = 0;
    bomb.animationTimer = 0;
}

bool BobombTrampoline::landBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.half = bomb.y >> 12 < MIDDLE_Y ? 1 : 0;

    Trampoline* trampoline = NULL;
    s32 x = 0;
    s32 y = 0;
    for (s32 i = 0; i < HALF_COUNT && trampoline == NULL; i++) {
        x = (bomb.x - trampolines[i].x) >> 12;
        y = (bomb.y - trampolines[i].y) >> 12;
        if (x <= 32 && x >= -32 && y <= 32 && y >= -32)
            trampoline = &trampolines[i];
    }

    if (trampoline == NULL) {
        slowBomb(index);
        bomb.state = BOMB_GONE;
        setAnimation(bomb, SINKING);
        shadows[index].active = false;
        shadows[index].visible = false;
        bomb.unk3D = 0;
        bomb.sunk = true;
        playSoundAt(Sound::SFX_VS_THROW_POCHA, bomb.x);
        return true;
    }

    // Away from the side of the trampoline that it has hit, and always to the other half.
    fx32 speedX = FX_Mul(FX_Cos(bomb.angle), bomb.speed);
    fx32 speedY = FX_Mul(FX_Sin(bomb.angle), bomb.speed);
    trampoline->swing = SWING_DOWN;
    if (x < -8)
        speedX -= bomb.speed * 3;
    else if (x > 8)
        speedX += bomb.speed * 3;
    speedY <<= 2;
    if (speedY >= 0 && speedY < FX32(0.25))
        speedY = FX32(0.25);
    else if (speedY < 0 && speedY > -FX32(0.25))
        speedY = -FX32(0.25);
    if (bomb.half == 0) {
        if (speedY > 0)
            speedY = -speedY;
    } else {
        if (speedY < 0)
            speedY = -speedY;
    }
    bomb.angle = Math::atan2(speedY, speedX);

    // Higher from its middle.
    fx32 speed;
    if (y >= -8 && y <= 8)
        speed = bomb.fallSpeed * 15 >> 3;
    else
        speed = bomb.fallSpeed * 19 >> 4;
    if (speed <= FX32(1))
        speed = FX32(1);
    if (speed >= FX32(1.75))
        speed = FX32(1.75);
    bomb.fallSpeed = -speed;
    bomb.state = BOMB_BOUNCED;
    bomb.animation = STANDING;
    bomb.bounceStep = 0;
    playSoundAt(Sound::SFX_VS_THROW_TRP, bomb.x);
    return false;
}

void BobombTrampoline::drawBomb(s32 index)
{
    const Bomb& bomb = bombs[index];
    if (!bomb.visible)
        return;
    s32 picture = bomb.black ? blackBombFrames[bomb.animation][bomb.frame] : pinkBombFrames[bomb.animation][bomb.frame];
    if (bomb.animation == STANDING && bomb.swapped)
        picture -= 2;

    s32 x;
    s32 y;
    if (!isTurned()) {
        x = bomb.x >> 12;
        y = (bomb.y + bomb.height) >> 12;
    } else {
        x = SCREEN_WIDTH - (bomb.x >> 12);
        y = -SCREEN_GAP - ((bomb.y - bomb.height) >> 12);
    }
    s32 priority = 0;
    if (bomb.animation == SINKING)
        priority = 2;
    if (bomb.animation != EXPLODING && bomb.animation != SINKING) {
        fx32 scale = (bomb.height >> 7) + FX32(1);
        if (bomb.sunk) {
            scale = FX32(1);
            priority = 0;
        }
        if (scale <= FX32(0.5))
            scale = FX32(0.5);
        MtxFx22 matrix;
        setRotation(&matrix, 0, scale);
        drawSpriteOnBoth(bombPictures[picture], x, y, OWN_PALETTE, priority, &matrix);
    } else {
        drawPictureOnBoth(bombPictures[picture], x, y, OWN_PALETTE, priority);
    }
}

void BobombTrampoline::animateBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.animationTimer++;
    s32 frame = bomb.frame;
    if (bomb.animation != EXPLODING && bomb.animation != SINKING && bomb.animation != STANDING) {
        bomb.soundID = Sound::runSound(bomb.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_BSMOKE, Sound::SET_PAN, 0, 0,
                                       Sound::getPan(bomb.x), 0);
    }

    // Twice as fast just before it lands.
    s32 time = bombFrameTimes[bomb.animation][frame];
    if (bomb.height < 0 && bomb.height > -FX32(40) && bomb.fallSpeed >= FX32(0.25))
        time >>= 1;
    if (bomb.animationTimer >= time) {
        bomb.animationTimer = 0;
        frame++;
        if (bomb.animation == SINKING && frame == 23)
            playSoundAt(Sound::SFX_MGS_BOMBOM, bomb.x);
    }
    if (frame >= bombFrameCounts[bomb.animation]) {
        if (bomb.animation == SINKING) {
            if (spawnTimer >= 32)
                spawnTimer = 32;
            bomb.active = false;
            bomb.visible = false;
            loseLife(bomb.half);
        }
        if (bomb.animation == STANDING && bomb.unk3B == 0)
            bomb.swapped ^= 1;
        frame = 0;
    }
    bomb.frame = frame;
}

void BobombTrampoline::slowBomb(s32 index)
{
    fx32 speed = bombs[index].fallSpeed * 63 >> 6;
    if (speed <= FX32(0.5))
        speed = FX32(0.5);
    bombs[index].fallSpeed = -speed;
}

void BobombTrampoline::moveBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.fallSpeed += bomb.gravity;
    bomb.x += FX_Mul(FX_CosIdx(bomb.angle), bomb.speed);
    bomb.y += FX_Mul(FX_SinIdx(bomb.angle), bomb.speed);

    // It doesn't come down between the two screens.
    s32 y = bomb.y >> 12;
    if (y <= 8 && y >= -SCREEN_GAP - 8 && !bomb.thrownIn && bomb.fallSpeed >= 0) {
        if (bomb.fallSpeed >= FX32(0.25))
            bomb.fallSpeed = FX32(0.25);
    } else {
        bomb.height += bomb.fallSpeed;
    }

    if (bomb.thrownIn || bomb.state != BOMB_FLYING)
        return;
    fx32 speed = bomb.fallSpeed;
    fx16 direction = FX_CosIdx(bomb.angle);
    if (speed < 0)
        speed = -speed;
    if (direction >= 0)
        bomb.spin += speed >> 3;
    else
        bomb.spin -= speed >> 3;
}

inline void BobombTrampoline::removeBomb(s32 index)
{
    bombs[index].active = false;
    bombs[index].visible = false;
    shadows[index].active = false;
    shadows[index].visible = false;
}

inline void BobombTrampoline::bounceOffWalls(Bomb& bomb, bool thrownIn)
{
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    s32 count = 0;
    if (!thrownIn) {
        if (x + BOMB_RADIUS > BASIN_RIGHT) {
            count++;
            bomb.angle = 0x8000 - bomb.angle;
            bomb.x = FX32(BASIN_RIGHT - BOMB_RADIUS);
        } else if (x - BOMB_RADIUS < BASIN_LEFT) {
            count++;
            bomb.angle = 0x8000 - bomb.angle;
            bomb.x = FX32(BASIN_LEFT + BOMB_RADIUS);
        }
        if (y - BOMB_RADIUS < BASIN_TOP) {
            count++;
            bomb.angle = -bomb.angle;
            bomb.y = FX32(BASIN_TOP + BOMB_RADIUS);
        } else if (y + BOMB_RADIUS > BASIN_BOTTOM) {
            count++;
            bomb.angle = -bomb.angle;
            bomb.y = FX32(BASIN_BOTTOM - BOMB_RADIUS);
        }
    }
    if (count != 0)
        Sound::playGameSFX(Sound::SFX_VS_THROW_BOUND);
}

void BobombTrampoline::updateBounce(s32 index)
{
    Bomb& bomb = bombs[index];
    moveBomb(index);
    bounceOffWalls(bomb, false);
    if (bomb.height >> 12 < 0)
        return;
    if (stopped) {
        removeBomb(index);
        return;
    }
    if (!landBomb(index)) {
        bomb.height = 0;
        bomb.state = BOMB_FLYING;
        bomb.bounceStep = 0;
        bomb.unk39 = 1;
        bomb.unk3A = 0;
    }
}

void BobombTrampoline::startBounce(s32 index)
{
    moveBomb(index);
    bombs[index].height = 0;
    bombs[index].bounceStep = 1;
    bombs[index].timer = 0;
}

void BobombTrampoline::updateBounced(s32 index)
{
    (this->*bounceFunctions[bombs[index].bounceStep])(index);
}

void BobombTrampoline::updateGone(s32 index)
{
}

void BobombTrampoline::updateWaiting(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        if (bomb.timer < 0)
            bomb.timer = 0;
        return;
    }
    bomb.state = BOMB_GONE;
    setAnimation(bomb, EXPLODING);
    shadows[index].active = false;
    shadows[index].visible = false;
    bomb.unk3D = 0;
}

void BobombTrampoline::updateFlying(s32 index)
{
    Bomb& bomb = bombs[index];
    moveBomb(index);
    bounceOffWalls(bomb, bomb.thrownIn);
    if (bomb.height >> 12 < 0)
        return;
    if (stopped) {
        removeBomb(index);
        return;
    }
    if (!landBomb(index)) {
        bomb.thrownIn = false;
        bomb.height = 0;
    }
}

void BobombTrampoline::updateAppearing(s32 index)
{
    bombs[index].visible = true;
    bombs[index].frame = 0;
    bombs[index].state = BOMB_FLYING;
}

void BobombTrampoline::checkLives()
{
    s32 count = 0;
    s32 last = 0;
    for (s32 i = 0; i < HALF_COUNT; i++) {
        if (lives[i] == 0) {
            last = i;
            count++;
        }
    }
    if (count == 0)
        return;
    if (count == HALF_COUNT)
        draw = true;
    else
        loser = last;
    step = END;
    endTimer = 128;
    Sound::lowerMusic();
}

void BobombTrampoline::drawBombs()
{
    s32 number = 0;
    do {
        for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++) {
            if (order[i] == number) {
                drawBomb(i);
                number++;
                break;
            }
        }
    } while (number < orderCount);
}

void BobombTrampoline::updateBombs()
{
    s32 number = 0;
    do {
        for (s32 i = 0; i < MAX_ACTIVE_BOMBS; i++) {
            if (order[i] == number) {
                (this->*bombFunctions[bombs[i].state])(i);
                animateBomb(i);
                number++;
                break;
            }
        }
    } while (number < orderCount);
}

void BobombTrampoline::spawnBomb()
{
    if (stopped)
        return;
    s32 count = 0;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active)
            count++;
    }
    if (count >= MAX_ACTIVE_BOMBS)
        return;
    if (spawnTimer != 0) {
        spawnTimer--;
        if ((s16)spawnTimer < 0)
            spawnTimer = 0;
        return;
    }

    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        if (bomb.active)
            continue;
        bomb.active = true;
        bomb.visible = true;
        bomb.height = 0;
        bomb.unk36 = 0xFF;
        bomb.state = BOMB_FLYING;
        bomb.animation = STANDING;
        bomb.thrownIn = true;
        bomb.unk39 = 0;
        bomb.unk3A = 0;
        bomb.bounceStep = 0;
        bomb.fallSpeed = -FX32(1);
        bomb.speed = FX32(1.25);
        bomb.unk3B = 5;
        bomb.gravity = FX32(0.013671875);
        bomb.unk3C = 0;
        bomb.unk3D = 0;
        bomb.swapped = false;
        bomb.sunk = false;
        bomb.spin = 0;

        s32 half = (getSharedRandomBelow(8) & 1) ? 1 : 0;
        Net::getRandom();
        bomb.half = half;
        if (half == 0) {
            bomb.x = FX32(bombEdgeX[EDGE_TOP]);
            bomb.y = FX32(bombEdgeY[EDGE_TOP]);
            bomb.angle = startAngles[EDGE_TOP] + (getSharedRandomBelow(5) << 11);
        } else {
            bomb.x = FX32(bombEdgeX[EDGE_BOTTOM]);
            bomb.y = FX32(bombEdgeY[EDGE_BOTTOM] - (192 + SCREEN_GAP));
            bomb.angle = startAngles[EDGE_BOTTOM] + (getSharedRandomBelow(5) << 11);
        }
        bomb.black = true;
        showShadow(i);
        Sound::playGameSFX(Sound::SFX_VS_THROW_BOMB_IN);
        break;
    }
    spawnTimer = 768;
}

void BobombTrampoline::resetBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        bombs[i].active = false;
        bombs[i].visible = false;
        bombs[i].unk36 = 0;
        bombs[i].half = 0;
    }
}

// ---------------------------------------------------------------- the game

void BobombTrampoline::updateEnd()
{
    sortBombs();
    updateBombs();
    sortBombs();
    updateShadows();
    if (endTimer == 0)
        return;
    endTimer--;
    if (endTimer != 0)
        return;
    if (draw)
        startEndSequence(VersusEndSequence::DRAW);
    else if (loser == Net::localAid)
        startEndSequence(VersusEndSequence::LOSE_2);
    else
        startEndSequence(VersusEndSequence::WIN);
}

void BobombTrampoline::updatePlay()
{
    spawnBomb();
    sortBombs();
    updateBombs();
    updateTrampolines();
    updateShadows();
    checkLives();
    sortBombs();
}

void BobombTrampoline::startPlay()
{
    step = PLAY;
}

void BobombTrampoline::setupSides()
{
    sides[0] = 0;
    sides[1] = 1;
    sides[2] = 0;
    sides[3] = 1;
}

void BobombTrampoline::reset()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        sides[i] = 0;
    stopped = false;
    loser = 0;
    endTimer = 0;
    draw = false;
    glowTimer = 0;
    glowFrame = 0;
    resetBombs();
    resetOrder();
    resetTrampolines();
    resetShadows();
    resetLives();
    resetBubbles();
}

void BobombTrampoline::restart(s32 step)
{
    reset();
    this->step = SETUP;
}

s32 BobombTrampoline::onRender()
{
    drawLives();
    drawBombs();
    drawShadows();
    drawTrampolines();
    return 1;
}

s32 BobombTrampoline::onUpdate()
{
    (this->*stepFunctions[step])();
    updateBubbles();
    updateGlow();
    return 1;
}

s32 BobombTrampoline::onCreate()
{
    // The files for BG2 are never freed.
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_BASIN_TILES, G2_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_BASIN_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_BASIN_UPPER, G2_GetBG3ScrPtr);
    visiblePlanes |= GX_PLANE_BG2;
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(0, 0, 0x16, 4, 0));
    void* screen = FS::loadExtFile(FILE_BASIN_UPPER_FRONT);
    MI_UncompressLZ16(screen, G2_GetBG2ScrPtr());
    visiblePlanes |= GX_PLANE_BG0;
    G2_SetBG0Priority(0);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0x18, 4, 0));
    loadGraphics(FILE_BASIN_UPPER_RAIL, G2_GetBG0ScrPtr);
    void* tiles = FS::loadExtFile(FILE_BOMB_TILES);
    void* palette = FS::loadExtFile(FILE_BOMB_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 4, 0));
    loadGraphics(FILE_BASIN_TILES, G2S_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_BASIN_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_BASIN_LOWER, G2S_GetBG3ScrPtr);
    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_SetBG2Priority(2);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0x16, 4, 0));
    screen = FS::loadExtFile(FILE_BASIN_LOWER_FRONT);
    MI_UncompressLZ16(screen, G2S_GetBG2ScrPtr());
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    updateGlow();
    setupLives();
    setupTrampolines();
    setupSides();
    setScreenGap(SCREEN_GAP);
    return 1;
}

Object* createBobombTrampoline()
{
    return new BobombTrampoline;
}

}
