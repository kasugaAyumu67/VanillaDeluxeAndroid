// ov128
#include "Minigame/Games/WhichWiggler.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_UPPER_TILES 0xD000                 // of hanasagase.narc
#define FILE_UPPER_PALETTE 0xD001
#define FILE_UPPER_MAP 0xD002
#define FILE_LOWER_TILES 0xD003
#define FILE_LOWER_PALETTE 0xD004
#define FILE_LOWER_MAP 0xD005
#define FILE_WIGGLER_TILES 0xD006
#define FILE_WIGGLER_PALETTE 0xD007
#define WIGGLER_PALETTE_SIZE 0xC0
#define WIGGLER_BODY_PICTURES 12

#define SHOW_SECONDS_FRAMES 60                  // each second
#define FOUND_FRAMES 180                        // the end when it was found: it laughs, alone at last
#define FOUND_LAUGH_TIME 90                     // of timer
#define LOST_FRAMES 228                         // the other end: it is alone and screams
#define LOST_SCREAM_TIME 138
#define SHOW_WANTED_FRAMES 180
#define SHOW_WANTED_TOUCH_TIME 120              // a touch counts from there on

#define NUMBER_FRAMES 24                        // how long "+5" and "-10" move
#define NUMBER_STAY_FRAMES 64
#define SLEEPERS_NUMBER_X FX32(40)              // how much further to the left a number is, not to cover them

s32 WhichWiggler::startCoins = 10;
s16 WhichWiggler::unused105D20;
WhichWiggler::TimeBonus WhichWiggler::timeBonuses[1];
WhichWiggler::TimeLoss WhichWiggler::timeLosses[LOSS_COUNT];

// By level.
static const u16 arrangements[WhichWiggler::UNLIMITED_LEVEL] = {
    PuzzleWiggler::ASLEEP_IN_ROWS, PuzzleWiggler::ASLEEP_IN_ROWS, PuzzleWiggler::ASLEEP_IN_ROWS,
    PuzzleWiggler::CROSSING, PuzzleWiggler::CROSSING,
    PuzzleWiggler::WANDERING, PuzzleWiggler::WANDERING, PuzzleWiggler::WANDERING,
    PuzzleWiggler::IN_ROWS, PuzzleWiggler::IN_ROWS
};
static const s32 counts[WhichWiggler::UNLIMITED_LEVEL] = { 3, 4, 5, 4, 6, 3, 4, 5, 15, 15 };

WhichWiggler::~WhichWiggler()
{
}

// ---------------------------------------------------------------- "+5"

void WhichWiggler::drawTimeBonus()
{
    if (timeBonuses[0].visible != 1)
        return;
    s32 x = timeBonuses[0].x >> 12;
    s32 y = timeBonuses[0].y >> 12;
    drawSpriteOnLower(pictures[RED_PLUS], x - 8, y, NULL);
    drawSpriteOnLower(digitPictures[RED_DIGITS + BONUS_SECONDS], x + 8, y, NULL);
}

void WhichWiggler::updateTimeBonus(s32* seconds)
{
    for (s32 i = 0; i < 1; i++) {
        TimeBonus& bonus = timeBonuses[i];
        if (bonus.active != 1)
            continue;
        if (bonus.y < FX32(8))
            bonus.y = FX32(8);
        switch (bonus.step) {
        case TimeBonus::RISES:
            bonus.y += bonus.speedY;
            bonus.speedY -= FX32(0.0625);
            if (bonus.timer != 0) {
                bonus.timer--;
                return;
            }
            bonus.timer = NUMBER_STAY_FRAMES;
            bonus.step++;
            break;
        case TimeBonus::STAYS:
            if (bonus.timer != 0) {
                bonus.timer--;
                return;
            }
            bonus.visible = false;
            bonus.step++;
            addStar();
            setPoints(getStars());
            break;
        default:
            if (bonus.secondsLeft == 0) {
                bonus.active = false;
                break;
            }
            bonus.timer++;
            if (bonus.timer >= 8) {
                bonus.timer = 0;
                bonus.secondsLeft--;
                if (seconds != NULL)
                    Math::stepFx<s32>(*seconds, MAX_SECONDS, 1);
            }
            break;
        }
    }
}

void WhichWiggler::startTimeBonus(fx32 x, fx32 y)
{
    TimeBonus& bonus = timeBonuses[0];
    if (bonus.active)
        return;
    bonus.active = true;
    if (x < FX32(16))
        x = FX32(16);
    else if (x > FX32(244))
        x = FX32(244);
    bonus.x = x;
    bonus.y = y;
    bonus.timer = NUMBER_FRAMES;
    bonus.step = TimeBonus::RISES;
    bonus.visible = true;
    bonus.secondsLeft = BONUS_SECONDS;
    bonus.speedY = FX32(-0.5);
}

void WhichWiggler::clearTimeBonus()
{
    timeBonuses[0].active = false;
    timeBonuses[0].visible = false;
}

// ---------------------------------------------------------------- "-10"

void WhichWiggler::drawTimeLosses()
{
    for (s32 i = 0; i < LOSS_COUNT; i++) {
        if (!timeLosses[i].visible)
            continue;
        s32 y = timeLosses[i].y >> 12;
        s32 x = timeLosses[i].x >> 12;
        drawSpriteOnLower(pictures[BLUE_MINUS], x - 16, y, NULL);
        drawSpriteOnLower(digitPictures[BLUE_DIGITS + 1], x, y, NULL);
        drawSpriteOnLower(digitPictures[BLUE_DIGITS + 0], x + 16, y, NULL);
    }
}

void WhichWiggler::updateTimeLosses()
{
    for (s32 i = 0; i < LOSS_COUNT; i++) {
        TimeLoss& loss = timeLosses[i];
        if (!loss.active)
            continue;
        if (loss.y > FX32(184))
            loss.y = FX32(184);
        if (loss.step == TimeLoss::SINKS) {
            if (loss.timer != 0) {
                loss.timer--;
                if ((s16)loss.timer < 0)
                    loss.timer = 0;
                loss.y += loss.speedY;
                loss.speedY += FX32(0.0625);
            } else {
                loss.timer = NUMBER_STAY_FRAMES;
                loss.step++;
            }
        } else {
            if (loss.timer != 0) {
                loss.timer--;
                if ((s16)loss.timer < 0)
                    loss.timer = 0;
            } else {
                loss.timer = 0;
                loss.active = false;
                loss.visible = false;
            }
        }
    }
}

void WhichWiggler::startTimeLoss(fx32 x, fx32 y)
{
    for (s32 i = 0; i < LOSS_COUNT; i++) {
        TimeLoss& loss = timeLosses[i];
        if (loss.active)
            continue;
        loss.active = true;
        loss.visible = true;
        loss.timer = NUMBER_FRAMES;
        if (x < FX32(20))
            x = FX32(20);
        else if (x > FX32(240))
            x = FX32(240);
        loss.x = x;
        loss.y = y;
        loss.speedY = FX32(0.5);
        loss.step = TimeLoss::SINKS;
        return;
    }
}

// Those that are still there stay.
void WhichWiggler::clearTimeLosses()
{
    for (s32 i = 0; i < LOSS_COUNT; i++) {
        if (!timeLosses[i].active) {
            timeLosses[i].active = false;
            timeLosses[i].visible = false;
        }
    }
}

// ---------------------------------------------------------------- the game

s32 WhichWiggler::onDestroy()
{
    saveResult();
    return 1;
}

inline void WhichWiggler::drawWigglersOnLower()
{
    for (s32 i = 0; i < PuzzleWiggler::count; i++)
        wigglers[i].drawOnLower();
}

s32 WhichWiggler::onRender()
{
    drawStars();
    drawTimeLosses();
    drawTimeBonus();
    if (isInState(&WhichWiggler::updatePlay)) {
        drawWigglersOnLower();
    } else if (isInState(&WhichWiggler::updateEnd)) {
        if (found ? timer < FOUND_LAUGH_TIME : timer < LOST_SCREAM_TIME)
            wanted->drawOnLower();
        else
            drawWigglersOnLower();
    } else if (isInState(&WhichWiggler::updateNextLevel) || isInState(&WhichWiggler::updateShowWanted)) {
        wanted->drawOnLower();
    }
    wanted->drawOnUpper();
    if (isInState(&WhichWiggler::updateLevelStart))
        return 1;
    drawSpriteOnUpper(pictures[TIME], 128, 16, NULL);
    drawLargeNumber(128, 40, secondsLeft, ON_UPPER, OWN_PRIORITY, FX32(0.5), 0);
    return 1;
}

s32 WhichWiggler::onUpdate()
{
    unused105D20 += 0x800;
    (this->*updateFunction)();
    for (s32 i = 0; i < PuzzleWiggler::count; i++)
        wigglers[i].update();
    for (s32 i = 0; i < PuzzleWiggler::count; i++)
        wigglers[i].updateSway();
    updateTimeLosses();
    updateTimeBonus(&secondsLeft);
    return 1;
}

void WhichWiggler::updateNothing()
{
}

void WhichWiggler::updateShowWanted()
{
    Math::stepFx<s32>(timer, 0, 1);
    if (timer >= SHOW_WANTED_TOUCH_TIME)
        return;
    if (timer == 0 || Touch::isPressed(Touch::consoles[Touch::localConsoleID]))
        setState(&WhichWiggler::updateNothing);
}

void WhichWiggler::startShowWanted()
{
    timer = SHOW_WANTED_FRAMES;
    setState(&WhichWiggler::updateShowWanted);
}

void WhichWiggler::updateNextLevel()
{
}

void WhichWiggler::waitForNextLevel()
{
    setState(&WhichWiggler::updateNextLevel);
}

void WhichWiggler::updateEnd()
{
    timer--;
    if (timer == 0) {
        if (found) {
            startEndSequence(EndSequence::NEXT_LEVEL);
            waitForNextLevel();
        } else {
            wanted->silent = true;
            startEndSequence(EndSequence::GAME_OVER);
            startShowWanted();
        }
        hidePauseHint();
        return;
    }
    if (found) {
        if (timer == FOUND_LAUGH_TIME)
            wanted->laugh();
    } else if (timer == LOST_SCREAM_TIME) {
        wanted->scream();
    }
}

void WhichWiggler::startEnd()
{
    for (s32 i = 0; i < PuzzleWiggler::count; i++)
        wigglers[i].moving = false;
    if (found)
        timer = FOUND_FRAMES;
    else
        timer = LOST_FRAMES;
    setState(&WhichWiggler::updateEnd);
}

void WhichWiggler::updatePlay()
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (Touch::isPressed(touch)) {
        Vec2 point(FX32(touch.x), FX32(touch.y));
        Vec2 place = wanted->segments[0];
        if (wanted->canBeTouched() && wanted->isTouched(point)) {
            found = true;
            Sound::playSFX(Sound::SFX_SYS_CORRECT_CHIME);
            if (wanted->updateFunction == &PuzzleWiggler::updateAsleep)
                Sound::playGameSFX(Sound::SFX_MGS_HNIKO);
            else
                Sound::playGameSFX(Sound::SFX_MGS_HNIKORI);
            if (PuzzleWiggler::arrangement == PuzzleWiggler::ASLEEP_IN_ROWS)
                place.x -= SLEEPERS_NUMBER_X;
            startTimeBonus(place.x, place.y);
            startEnd();
            return;
        }

        s32 touched = -1;
        for (s32 i = 0; i < PuzzleWiggler::count; i++) {
            if (wigglers[i].canBeTouched() && wigglers[i].isTouched(point)) {
                touched = i;
                break;
            }
        }
        if (touched != -1) {
            PuzzleWiggler& wiggler = wigglers[touched];
            if (wiggler.updateFunction == &PuzzleWiggler::updateAsleep)
                Sound::playGameSFX(Sound::SFX_MGS_HMEZAME);
            else
                Sound::playGameSFX(Sound::SFX_MGS_HDAMAGE);
            for (s32 i = 0; i < PuzzleWiggler::count; i++) {
                place = wigglers[i].segments[0];
                wigglers[i].disturb(place.distance(point));
            }
            Sound::playSFX(Sound::SFX_SYS_BUZZER);
            Vec2 lossPlace = wiggler.segments[0];
            if (PuzzleWiggler::arrangement == PuzzleWiggler::ASLEEP_IN_ROWS)
                lossPlace.x -= SLEEPERS_NUMBER_X;
            startTimeLoss(lossPlace.x, lossPlace.y);
            s32 seconds = secondsLeft - LOST_SECONDS;
            secondsLeft = seconds < 0 ? 0 : seconds;
        }
    }

    if (!Math::stepFx<s32>(secondTimer, 0, 1))
        return;
    secondTimer = SHOW_SECONDS_FRAMES;
    if (Math::stepFx<s32>(secondsLeft, 0, 1)) {
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
        startEnd();
    }
    if (secondsLeft > 2)
        Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_1);
    else
        Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_0);
}

void WhichWiggler::startPlay()
{
    timer = 1200;
    setState(&WhichWiggler::updatePlay);
}

void WhichWiggler::updateLevelStart()
{
    if (!Math::stepFx<s32>(startTimer, 0, 1))
        return;
    removeBanners(Banner::ALL_KINDS);
    showPauseHint();
    startPlay();
}

void WhichWiggler::startLevel()
{
    if ((s32)score < UNLIMITED_LEVEL) {
        PuzzleWiggler::arrangement = arrangements[score];
        PuzzleWiggler::count = counts[score];
    } else {
        PuzzleWiggler::arrangement = PuzzleWiggler::getRandomArrangement();
        if (PuzzleWiggler::arrangement == PuzzleWiggler::IN_ROWS)
            PuzzleWiggler::count = MAX_PUZZLE_WIGGLERS;
        else
            PuzzleWiggler::count = ((s32)(Net::getRandom12() * 3) >> 12) + 3;
    }
    if (score < UNLIMITED_LEVEL)
        PuzzleWiggler::chooseTwins(2);
    else
        PuzzleWiggler::chooseTwins(3);
    for (s32 i = 0; i < PuzzleWiggler::count; i++)
        wigglers[i].setup(i, score);

    wanted = &wigglers[(s32)(Net::getRandom12() * PuzzleWiggler::count) >> 12];
    wanted->silent = false;
    startTimer = 60;
    showBanner(Banner::LEVEL, 128, 80, ON_UPPER, OWN_PRIORITY, Banner::USUAL_MOTION);
    secondTimer = SHOW_SECONDS_FRAMES;
    found = false;
    setState(&WhichWiggler::updateLevelStart);
}

void WhichWiggler::restart(s32 step)
{
    if (step == EndSequence::NEXT_LEVEL) {
        setScore(score + 1);
    } else if (step == EndSequence::GAME_OVER) {
        setScore(0);
        setStars(0);
        setPoints(stars);
        secondsLeft = START_SECONDS;
    } else {
        setStars(score);
        secondsLeft = START_SECONDS;
    }
    clearTimeLosses();
    clearTimeBonus();
    startLevel();
}

s32 WhichWiggler::onCreate()
{
    loadBackgrounds();
    void* tiles = FS::loadExtFile(FILE_WIGGLER_TILES);
    void* palette = FS::loadExtFile(FILE_WIGGLER_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, WIGGLER_PALETTE_SIZE);
    GX_LoadOBJPltt(palette, 0, WIGGLER_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    coins = startCoins;
    shownCoins = coins;
    setScreenGap(32);
    restart(EndSequence::NONE);

    // All of them turned.
    for (s32 i = 0; i < WIGGLER_BODY_PICTURES; i++) {
        wigglerBodyPictures[i]->effect = GX_OAM_EFFECT_AFFINE;
        wigglerBodyPictures[i]->matrix = 0;
    }
    return 1;
}

void WhichWiggler::loadBackgrounds()
{
    void* tiles = FS::loadExtFile(FILE_UPPER_TILES);
    void* map = FS::loadExtFile(FILE_UPPER_MAP);
    void* palette = FS::loadExtFile(FILE_UPPER_PALETTE);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(0, 0, 18, 5, 0));
    MI_UncompressLZ16(tiles, G2_GetBG3CharPtr());
    GX_LoadBG3Scr(map, 0, 0x800);
    GX_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanes |= GX_PLANE_BG3;
    FS::unloadFile(tiles);
    FS::unloadFile(map);
    FS::unloadFile(palette);

    tiles = FS::loadExtFile(FILE_LOWER_TILES);
    map = FS::loadExtFile(FILE_LOWER_MAP);
    palette = FS::loadExtFile(FILE_LOWER_PALETTE);
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 6, 5, 0));
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(map, 0, 0x800);
    GXS_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanesSub |= GX_PLANE_BG3;
    FS::unloadFile(tiles);
    FS::unloadFile(map);
    FS::unloadFile(palette);
}

static const u32 whichWigglerArchives[] = { FS::Archive::ARCHIVE_HANASAGASE, FS::Archive::ARCHIVE_END };

GameProfile whichWigglerProfile = {
    WhichWiggler::create, SCENE_WHICH_WIGGLER, SCENE_WHICH_WIGGLER, GameScene::MUSIC_GOES_ON, Sound::BGM_MINIPUKKUN,
    whichWigglerArchives
};

Object* WhichWiggler::create()
{
    return new WhichWiggler;
}

}
