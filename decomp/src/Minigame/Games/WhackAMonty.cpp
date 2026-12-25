// ov128
#include "Minigame/Games/WhackAMonty.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The files of vs_mogura.
#define FILE_UPPER_BACK 0xE600          // screen data
#define FILE_UPPER_FRONT 0xE601
#define FILE_UPPER_TILES 0xE602
#define FILE_UPPER_PALETTE 0xE603
#define FILE_LOWER_TILES 0xE604
#define FILE_LOWER_PALETTE 0xE605
#define FILE_LOWER_MAP 0xE606
#define FILE_SPRITE_TILES 0xE607
#define FILE_SPRITE_PALETTE 0xE608

#define SECOND_FRAMES 60
#define GAME_FRAMES (30 * SECOND_FRAMES)
#define FAST_FRAMES (10 * SECOND_FRAMES)            // the end of the game, where all are faster

#define HOLE_DEPTH FX32(32)
#define HIT_DEPTH FX32(8)               // a hit one goes down only this far
#define MONTY_HEIGHT 9                  // on the pile

static const u32 whackAMontyArchives[] = {
    FS::Archive::ARCHIVE_VS_MOGURA, FS::Archive::ARCHIVE_WRECKING_CREW, FS::Archive::ARCHIVE_END
};
GameProfile whackAMontyProfile = {
    WhackAMonty::create, SCENE_WHACK_A_MONTY, SCENE_WHACK_A_MONTY, GameScene::MUSIC_STARTS_OVER, Sound::BGM_MINICOIN,
    whackAMontyArchives
};

s32 WhackAMonty::Hole::waitingMontys;
s32 WhackAMonty::Hole::luigiHits;

// 0 to count - 1. The network's random numbers, though nobody else needs the same ones.
static inline u32 getSharedRandomBelow(u32 count) { return (Net::getRandom() >> 16 & 0x7FFF) * count >> 15; }

WhackAMonty::~WhackAMonty()
{
}

WhackAMonty::Hole::~Hole()
{
}

// ---------------------------------------------------------------- after the game

inline void WhackAMonty::updateHoles()
{
    for (s32 i = 0; i < HOLE_COUNT; i++)
        holes[i].update();
}

void WhackAMonty::updateEnd()
{
    updateHoles();
}

void WhackAMonty::end()
{
    updateFunction = &WhackAMonty::updateEnd;
    setPoints(score);
    if (score >= bestScore)
        bestScore = score;
    startEndSequence(EndSequence::SCORES);
}

void WhackAMonty::updateWaiting()
{
    if (waitTimer > 0)
        waitTimer--;
    else
        updateFunction = &WhackAMonty::end;
    updateHoles();
}

void WhackAMonty::startWaiting()
{
    waitTimer = 44;
    updateFunction = &WhackAMonty::updateWaiting;
}

void WhackAMonty::updateStopping()
{
    stopTimer--;
    if (stopTimer <= 0) {
        updateFunction = &WhackAMonty::startWaiting;
        timeLeft = -1;
    }
    updateHoles();
}

void WhackAMonty::stopPlaying()
{
    hidePauseHint();
    updateFunction = &WhackAMonty::updateStopping;
    stopTimer = 60;
}

// ---------------------------------------------------------------- the game

inline void WhackAMonty::showRandom()
{
    // A hole that isn't empty takes a try.
    for (s32 i = 0; i < 10; i++) {
        if (Hole::waitingMontys <= 0)
            break;
        if (timeLeft < FAST_FRAMES) {
            if (holes[getSharedRandomBelow(HOLE_COUNT)].show(Hole::FAST_MONTY))
                Hole::waitingMontys--;
        } else {
            if (holes[getSharedRandomBelow(HOLE_COUNT)].show(Hole::MONTY))
                Hole::waitingMontys--;
        }
    }
    if (timeLeft == 60 || timeLeft == 120 || timeLeft == 180 || timeLeft == 240 || timeLeft == 300 || timeLeft == 420
        || timeLeft == 660 || timeLeft == 900 || timeLeft == 1200 || timeLeft == 1560)
        Hole::waitingMontys++;

    if (getSharedRandomBelow(timeLeft / 96 * 3 + 10) == 3) {            // more and more often
        if (timeLeft < FAST_FRAMES)
            holes[getSharedRandomBelow(HOLE_COUNT)].show(Hole::FAST_LUIGI);
        else
            holes[getSharedRandomBelow(HOLE_COUNT)].show(Hole::LUIGI);
    }
}

inline void WhackAMonty::countHit(Hole& hole, s32 console)
{
    if (hole.isMontyTouched(console)) {
        hole.hit();
        hole.showPoints(console, 1);
        score++;
        pile.add();
        if (score >= bestScore)
            bestScore = score;
    } else if (hole.isLuigiTouched(console)) {
        hole.hit();
        hole.showPoints(console, -3);
        score -= 3;
        if (score < 0)
            score = 0;
        if (score < bestScore)          // back to the record, or to the points if they are still better
            bestScore = score;
        if ((s32)getRecord() > bestScore)
            bestScore = getRecord();
    }
}

void WhackAMonty::updatePlaying()
{
    showRandom();
    for (s32 i = 0; i < HOLE_COUNT; i++) {
        holes[i].update();
        for (s32 j = 0; j < Net::connectedConsoleCount; j++)
            countHit(holes[i], j);
    }
    if (timeLeft > 0)
        timeLeft--;
    else
        updateFunction = &WhackAMonty::stopPlaying;
    if (timeLeft % SECOND_FRAMES != 0 || timeLeft < 0)
        return;
    if (timeLeft == 0)
        Sound::playSFX(Sound::SFX_VS_TIMEUP_A);
    else if (timeLeft <= 3 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A0);
    else if (timeLeft <= 6 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A1);
    else if (timeLeft <= 10 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A2);
}

void WhackAMonty::startPlaying()
{
    timeLeft = GAME_FRAMES;
    updateFunction = &WhackAMonty::updatePlaying;
}

void WhackAMonty::updateCountdown()
{
    countdown--;
    if (countdown == SECOND_FRAMES) {
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else if (countdown == 2 * SECOND_FRAMES || countdown == 3 * SECOND_FRAMES || countdown == 4 * SECOND_FRAMES) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    } else if (countdown <= 0) {
        removeBanners(Banner::START);
        updateFunction = &WhackAMonty::startPlaying;
    }
}

void WhackAMonty::startCountdown()
{
    showPauseHint();
    updateFunction = &WhackAMonty::updateCountdown;
    countdown = 4 * SECOND_FRAMES + 1;
}

void WhackAMonty::restart(s32)
{
    Hole::waitingMontys = 1;
    Hole::luigiHits = 0;
    score = 0;
    bestScore = getRecord();
    setPoints(0);
    for (s32 i = 0; i < HOLE_COUNT; i++) {
        Vec2 position;
        position.x = (i % HOLES_PER_ROW * 42 + 44) << 12;
        position.y = (i / HOLES_PER_ROW + 1) * FX32(40);
        holes[i].init(position);
    }
    pile.reset();
    pile.setX(FX32(128));
    countdown = 0;
    timeLeft = -1;
    stopTimer = 0;
    updateFunction = &WhackAMonty::startCountdown;
    waitTimer = 0;
}

void WhackAMonty::drawTimeLeft()
{
    if (timeLeft < 0)
        return;
    drawSpriteOnUpper(pictures[TIME], 128, 16, NULL);
    if (timeLeft == 0)
        drawLargeNumber(128, 40, 0, ON_UPPER, 0, FX32(0.5), 0);
    else
        drawLargeNumber(128, 40, (timeLeft - 1) / SECOND_FRAMES + 1, ON_UPPER, 0, FX32(0.5), 0);
}

void WhackAMonty::drawCountdown()
{
    if (countdown > 4 * SECOND_FRAMES || countdown <= SECOND_FRAMES)
        return;
    s32 number = countdown / SECOND_FRAMES;
    if (number >= 4)
        number = 3;
    drawLargeNumber(128, 96, number, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0);
}

s32 WhackAMonty::onRender()
{
    drawPoints(score, 6);
    drawRecord(bestScore);
    drawCountdown();
    drawTimeLeft();
    for (s32 i = 0; i < HOLE_COUNT; i++)
        holes[i].draw();
    pile.draw();
    return 1;
}

s32 WhackAMonty::onUpdate()
{
    if (isSet(updateFunction))
        (this->*updateFunction)();
    pile.update();
    return 1;
}

s32 WhackAMonty::onCreate()
{
    G2_SetBG3Priority(0);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_LOWER_TILES, G2_GetBG3CharPtr);
    loadGraphics(FILE_LOWER_MAP, G2_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_LOWER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanes |= GX_PLANE_BG3;

    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(3);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0x10, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x18, 4, 0));
    void* tiles = FS::loadExtFile(FILE_UPPER_TILES);
    MI_UncompressLZ16(tiles, G2S_GetBG2CharPtr());
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    FS::unloadFile(tiles);
    loadGraphics(FILE_UPPER_FRONT, G2S_GetBG2ScrPtr);
    loadGraphics(FILE_UPPER_BACK, G2S_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_UPPER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanesSub |= GX_PLANE_BG2 | GX_PLANE_BG3;

    loadGameSprites(FILE_SPRITE_TILES, FILE_SPRITE_PALETTE);
    restart(EndSequence::NONE);
    return 1;
}

// To three quarters of the speed.
static inline void slowDown(Vec2& speed)
{
    fx32 length = speed.length() * 6;
    if (speed.normalizeSafe())
        speed *= length / 8;
}

// ---------------------------------------------------------------- Dirt

void WhackAMonty::Dirt::draw()
{
    for (s32 i = 0; i < COUNT; i++) {
        if (active[i])
            drawSpriteOnUpper(dirtPictures[kinds[i]], positions[i].x >> 12, positions[i].y >> 12, OWN_PALETTE, 0, FX32(1),
                               angles[i]);
    }
}

void WhackAMonty::Dirt::update()
{
    for (s32 i = 0; i < COUNT; i++) {
        if (!active[i])
            continue;
        positions[i].x += speeds[i].x;
        positions[i].y += speeds[i].y;
        slowDown(speeds[i]);
        timers[i]++;
        if (timers[i] >= 15) {
            active[i] = false;
            timers[i] = 0;
        }
    }
}

void WhackAMonty::Dirt::burst(const Vec2& position)
{
    for (s32 i = 0; i < CLODS_PER_BURST; i++) {
        for (s32 j = 0; j < COUNT; j++) {
            if (active[j] == true)
                continue;
            positions[j].x = position.x;
            positions[j].y = position.y;
            u16 direction = getSharedRandomBelow(0x10000);
            fx16 scale = FX_Cos((u16)getSharedRandomBelow(0x10000));
            speeds[j].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(4)));
            speeds[j].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(2)));
            active[j] = true;
            timers[j] = 0;
            angles[j] = getSharedRandomBelow(0x10000);
            kinds[j] = getSharedRandomBelow(4);
            break;
        }
    }
}

void WhackAMonty::Dirt::reset()
{
    for (s32 i = 0; i < COUNT; i++) {
        active[i] = false;
        timers[i] = 0;
    }
}

// ---------------------------------------------------------------- Pile

void WhackAMonty::Pile::setX(fx32 x)
{
    this->x = x;
}

void WhackAMonty::Pile::add()
{
    count++;
    fx32 y;
    if (count <= 5)
        y = (176 - count * MONTY_HEIGHT) << 12;
    else if (count <= 15)
        y = (176 - ((count - 5) / 2 + 5) * MONTY_HEIGHT) << 12;
    else if (count <= FULL)
        y = (176 - ((count - 15) / 3 + 10) * MONTY_HEIGHT) << 12;
    else
        y = 176 - FX32(15) * MONTY_HEIGHT;          // meant to be the top of the pile, but it is above the screen
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        if (active[i] == true || (i <= FULL && i != count - 1))
            continue;
        positions[i].x = x;
        positions[i].y = -FX32(32);
        targets[i].x = x;
        targets[i].y = y;
        speeds[i].x = 0;
        speeds[i].y = 0;
        active[i] = true;
        vanishing[i] = false;
        numbers[i] = count;
        if (count <= 5)
            return;
        if (count <= 15) {
            if ((count - 5) % 2 != 0)
                vanishing[i] = true;
        } else if (count <= FULL) {
            if ((count - 15) % 3 != 0)
                vanishing[i] = true;
        } else {
            vanishing[i] = true;
        }
        return;
    }
}

void WhackAMonty::Pile::draw()
{
    dirt.draw();
    for (s32 i = MAX_MONTYS - 1; i >= 0; i--) {
        if (active[i])
            drawPictureOnUpper(montyHitPictures[i % 4], positions[i].x >> 12, positions[i].y >> 12, OWN_PALETTE,
                               OWN_PRIORITY);
    }
    if (count > 0)
        drawPictureOnUpper(holePicture, targets[0].x >> 12, targets[0].y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void WhackAMonty::Pile::update()
{
    dirt.update();
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        if (!active[i] || landed[i] == true)
            continue;
        speeds[i].y += FX32(0.125);
        positions[i].x += speeds[i].x;
        positions[i].y += speeds[i].y;
        if (positions[i].y < targets[i].y)
            continue;
        speeds[i].x = 0;
        speeds[i].y = 0;
        positions[i].y = targets[i].y;
        landed[i] = true;
        dirt.burst(positions[i]);
        if (vanishing[i] == true) {
            active[i] = false;
            landed[i] = false;
            vanishing[i] = false;
        }
    }
}

void WhackAMonty::Pile::reset()
{
    dirt.reset();
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        positions[i].x = 0;
        positions[i].y = 0;
        targets[i].x = 0;
        targets[i].y = 0;
        speeds[i].x = 0;
        speeds[i].y = 0;
        active[i] = false;
        landed[i] = false;
        vanishing[i] = false;
        numbers[i] = 0;
    }
    count = 0;
}

// ---------------------------------------------------------------- Hole

void WhackAMonty::Hole::hit()
{
    if (state == MONTY) {
        state = MONTY_HIT;
        waitingMontys++;
        Sound::playSFXAt(Sound::SFX_VS_MOG_CHOROHIT, position.x);
        hitTimer = 20;
    } else if (state == LUIGI) {
        state = LUIGI_HIT;
        luigiHits++;
        if (luigiHits < 10) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_0, position.x);
        } else if (luigiHits < 20) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_1, position.x);
        } else if (luigiHits < 30) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_2, position.x);
        } else {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_3, position.x);
            luigiHits = 0;
        }
        hitTimer = 20;
    }
}

bool WhackAMonty::Hole::isLuigiTouched(s32 player) const
{
    return state == LUIGI ? isTouched(player) : false;
}

bool WhackAMonty::Hole::isMontyTouched(s32 player) const
{
    return state == MONTY ? isTouched(player) : false;
}

bool WhackAMonty::Hole::isTouched(s32 player) const
{
    const Touch::State& touch = Touch::consoles[player];
    if (!Touch::isPressed(touch))
        return false;
    if (offset.y >= FX32(24))
        return false;
    s32 distanceY = touch.y - (position.y >> 12);
    s32 distanceX = touch.x - (position.x >> 12);
    return distanceX * distanceX + distanceY * distanceY <= 16 * 16;
}

inline void WhackAMonty::Hole::drawPart(const GXOamAttr* picture, s32 priority) const
{
    drawPictureOnLower(picture, (position.x >> 12) + (offset.x >> 12), (position.y >> 12) + (offset.y >> 12), OWN_PALETTE,
                       priority);
}

// The hole's edge belongs to the background: the parts that come out of it later have a lower priority.
void WhackAMonty::Hole::draw()
{
    if (starTimer > 0) {
        for (s32 i = 0; i < 3; i++)
            drawPictureOnLower(montyStarPicture, starPositions[i].x >> 12, starPositions[i].y >> 12, OWN_PALETTE, 0);
    }
    if (pointsTimer > 0) {
        if (points > 0) {
            drawSpriteOnLower(pictures[RED_PLUS], (pointsPosition.x >> 12) - 8, (pointsPosition.y >> 12) + 8,
                              OWN_PALETTE, 1, NULL);
            drawNumber((pointsPosition.x >> 12) + 8, (pointsPosition.y >> 12) + 8, points, ON_LOWER, 1, CENTERED,
                       RED_DIGITS);
        } else if (points < 0) {
            drawSpriteOnLower(pictures[BLUE_MINUS], (pointsPosition.x >> 12) - 8, (pointsPosition.y >> 12) + 8,
                              OWN_PALETTE, 1, NULL);
            drawNumber((pointsPosition.x >> 12) + 8, (pointsPosition.y >> 12) + 8, -points, ON_LOWER, 1, CENTERED,
                       BLUE_DIGITS);
        }
    }
    switch (state) {
    case MONTY:
        if (offset.y >= FX32(24))
            break;
        if (offset.y >= FX32(16)) {
            drawPart(montyPictures[0], 3);
        } else if (offset.y >= FX32(8)) {
            drawPart(montyPictures[0], 2);
        } else {
            drawPart(montyPictures[0], 2);
            drawPart(montyPictures[1], 3);
        }
        break;
    case MONTY_HIT:
        drawPart(montyPictures[2], 2);
        if (offset.y < FX32(8))
            drawPart(montyPictures[3], 3);
        break;
    case LUIGI:
        if (offset.y >= FX32(24)) {
            drawPart(montyLuigiPictures[0], 3);
        } else if (offset.y >= FX32(16)) {
            drawPart(montyLuigiPictures[0], 3);
            drawPart(montyLuigiPictures[1], 3);
        } else if (offset.y >= FX32(8)) {
            drawPart(montyLuigiPictures[0], 1);
            drawPart(montyLuigiPictures[1], 3);
            drawPart(montyLuigiPictures[2], 3);
        } else {
            drawPart(montyLuigiPictures[0], 1);
            drawPart(montyLuigiPictures[1], 2);
            drawPart(montyLuigiPictures[2], 3);
            drawPart(montyLuigiPictures[3], 3);
        }
        break;
    case LUIGI_HIT:
        drawPart(montyLuigiPictures[4], 1);
        drawPart(montyLuigiPictures[5], 3);
        if (offset.y < FX32(8)) {
            drawPart(montyLuigiPictures[6], 3);
            drawPart(montyLuigiPictures[7], 3);
        }
        break;
    }
}

// Up in 64 frames, or 43 for a fast one, then it stays for 32.
inline void WhackAMonty::Hole::updateComing()
{
    timer++;
    if (fast == true) {
        if (timer <= 64) {
            offset.y -= FX32(0.75);
            if (offset.y <= 0) {
                offset.y = 0;
                timer = 65;
            }
        } else if (timer > 96) {
            offset.y += FX32(0.75);
        }
    } else {
        if (timer <= 64)
            offset.y -= FX32(0.5);
        else if (timer > 96)
            offset.y += FX32(0.5);
    }
    if (offset.y >= HOLE_DEPTH) {
        offset.y = HOLE_DEPTH;
        if (state == MONTY)
            waitingMontys++;
        state = EMPTY;
        timer = 0;
    }
}

inline void WhackAMonty::Hole::updateStars()
{
    if (starTimer <= 0)
        return;
    starTimer--;
    for (s32 i = 0; i < 3; i++) {
        starPositions[i].x += starSpeeds[i].x;
        starPositions[i].y += starSpeeds[i].y;
        slowDown(starSpeeds[i]);
    }
}

inline void WhackAMonty::Hole::updatePoints()
{
    if (pointsTimer <= 0)
        return;
    pointsTimer--;
    if (pointsTimer < 32)
        return;
    if (points >= 0) {
        pointsPosition.y -= FX32(2);
    } else {
        pointsPosition.y += FX32(2);
        if (pointsPosition.y >= FX32(176))
            pointsPosition.y = FX32(176);
    }
}

void WhackAMonty::Hole::update()
{
    if (state == MONTY || state == LUIGI) {
        updateComing();
    } else if (state == MONTY_HIT || state == LUIGI_HIT) {
        if (hitTimer > 0) {
            hitTimer--;
        } else {
            offset.y += FX32(1);
            if (offset.y >= HIT_DEPTH) {
                offset.y = HIT_DEPTH;
                state = EMPTY;
                timer = 0;
            }
        }
    }
    updateStars();
    updatePoints();
}

bool WhackAMonty::Hole::show(s32 state)
{
    if (state != EMPTY && this->state != EMPTY)
        return false;
    fast = false;
    if (state == FAST_MONTY) {
        this->state = MONTY;
        fast = true;
    } else if (state == FAST_LUIGI) {
        this->state = LUIGI;
        fast = true;
    } else {
        this->state = state;
    }
    if (this->state == MONTY || this->state == LUIGI)
        offset.y = HOLE_DEPTH;
    timer = 0;
    return true;
}

void WhackAMonty::Hole::showPoints(s32 player, s32 points)
{
    for (s32 i = 0; i < 3; i++) {
        u16 direction = getSharedRandomBelow(0x10000);
        fx16 scale = FX_Cos((u16)getSharedRandomBelow(0x4000));
        starPositions[i].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(8)));
        starPositions[i].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(8)));
        starPositions[i].x += position.x;
        starPositions[i].y += position.y;
        starSpeeds[i].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(4)));
        starSpeeds[i].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(4)));
    }
    starTimer = 16;
    pointsPosition.x = position.x;
    pointsPosition.y = position.y;
    pointsTimer = 48;
    this->player = player;
    this->points = points;
}

void WhackAMonty::Hole::init(const Vec2& position)
{
    this->position.x = position.x;
    this->position.y = position.y;
    offset.x = 0;
    offset.y = HOLE_DEPTH;
    state = EMPTY;
    timer = 0;
    for (s32 i = 0; i < 3; i++) {
        starPositions[i].x = 0;
        starPositions[i].y = 0;
        starSpeeds[i].x = 0;
        starSpeeds[i].y = 0;
    }
    starTimer = 0;
    pointsPosition.x = 0;
    pointsPosition.y = 0;
    pointsTimer = 0;
    player = 0;
    points = 0;
    hitTimer = 0;
    fast = false;
}

Object* WhackAMonty::create()
{
    return new WhackAMonty;
}

WhackAMonty::Hole::Hole()
{
}

}
