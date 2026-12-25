// ov128
#include "Minigame/Games/HideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define SCORE_LEVELS 15
#define FIRST_RANDOM_LEVEL 10
#define RANDOM_LEVELS 4
#define SLOW_BOO 8                          // Boo::kind

#define SMALLEST_NUMBER_Y 8                 // so that they stay on the screen
#define LARGEST_NUMBER_Y 184
#define FADE_STEPS 16
#define FADE_STEP_FRAMES 4

// ---------------------------------------------------------------- the numbers of the found Boos

inline s32 keepOnScreen(s32 y)
{
    if (y <= SMALLEST_NUMBER_Y)
        y = SMALLEST_NUMBER_Y;
    if (y >= LARGEST_NUMBER_Y)
        y = LARGEST_NUMBER_Y;
    return y;
}

void HideAndBooSeek::drawNumbers()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (numbers[i].visible)
            drawSpriteOnLower(digitPictures[YELLOW_DIGITS + numbers[i].number + 1], numbers[i].x >> 12,
                              keepOnScreen(numbers[i].y >> 12), NULL);
    }
}

void HideAndBooSeek::clearNumbers()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        numbers[i].active = false;
        numbers[i].visible = false;
    }
}

BOOL HideAndBooSeek::areNumbersMoving()
{
    s32 count = 0;
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (numbers[i].active && numbers[i].state != NUMBER_STILL)
            count++;
    }
    return count != 0;
}

void HideAndBooSeek::updateNumbers()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        Number& number = numbers[i];
        if (!number.active)
            continue;
        if (number.state == NUMBER_WAIT) {
            if (number.timer != 0) {
                number.timer--;
                if ((s16)number.timer < 0)
                    number.timer = 0;
            } else {
                Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
                number.speed = -FX32(0.25);
                number.timer = 16;
                number.state++;
                number.visible = true;
            }
        } else if (number.state == NUMBER_RISE) {
            number.y += number.speed;
            number.speed -= 0x80;
            if (number.timer != 0) {
                number.timer--;
                if ((s16)number.timer < 0)
                    number.timer = 0;
            } else {
                number.timer = 24;
                number.state++;
            }
        }
    }
}

void HideAndBooSeek::addNumber(s32 boo)
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        Number& number = numbers[i];
        if (number.active)
            continue;
        number.active = true;
        number.visible = false;
        number.x = boos[boo].x;
        number.y = boos[boo].y - FX32(16);
        number.timer = boos[boo].number * 60 + 16;
        number.state = NUMBER_WAIT;
        number.number = boos[boo].number;
        return;
    }
}

void HideAndBooSeek::addNumbers()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (boos[i].active && boos[i].state == BOO_FOUND)
            addNumber(i);
    }
}

// ---------------------------------------------------------------- smoke, the time and the marks

void HideAndBooSeek::drawSmoke()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (smokes[i].visible)
            drawPictureOnLower(smokePictures[smokes[i].frame], smokes[i].x >> 12, smokes[i].y >> 12, OWN_PALETTE,
                               OWN_PRIORITY);
    }
}

void HideAndBooSeek::updateSmoke()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        Smoke& smoke = smokes[i];
        if (!smoke.active)
            continue;
        smoke.timer++;
        if (smoke.timer >= 4) {
            smoke.timer = 0;
            smoke.frame++;
            if (smoke.frame >= 5) {
                smoke.frame = 0;
                smoke.visible = false;
                smoke.active = false;
            }
        }
    }
}

void HideAndBooSeek::addSmoke(s32 boo)
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        Smoke& smoke = smokes[i];
        if (smoke.active)
            continue;
        smoke.x = boos[boo].x;
        smoke.y = boos[boo].y;
        smoke.timer = 0;
        smoke.frame = 0;
        smoke.active = true;
        smoke.visible = true;
        return;
    }
}

void HideAndBooSeek::drawTheTime()
{
    if (!timeVisible)
        return;
    drawLargeNumber(128, 96, seconds, ON_UPPER, 0, FX32(0.5), 0);
    drawSpriteOnUpper(pictures[TIME], 128, 72, NULL);
}

void HideAndBooSeek::updateTime()
{
    if (!timeRuns || seconds == 0)
        return;
    secondFrames++;
    if (secondFrames >= 60) {
        secondFrames = 0;
        seconds--;
        if ((s16)seconds < 0)
            seconds = 0;
        if (seconds != 0)
            Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_1);
        else
            Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_0);
    }
    if (seconds == 0) {
        seconds = 0;
        secondFrames = 0;
    }
}

void HideAndBooSeek::startTime()
{
    if (!searching || timeRuns)
        return;
    if (score >= SCORE_LEVELS)
        seconds = 2;
    else
        seconds = 3;
    secondFrames = 0;
    timeVisible = true;
    timeRuns = true;
    Sound::playGameSFX(Sound::SFX_MGT_COUNT_TIMER_1);
}

void HideAndBooSeek::drawMarks()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (marks[i].visible)
            drawPictureOnLower(exclamationPicture, marks[i].x >> 12, keepOnScreen(marks[i].y >> 12), OWN_PALETTE,
                               OWN_PRIORITY);
    }
}

void HideAndBooSeek::updateMarks()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (!marks[i].active)
            continue;
        if (marks[i].timer != 0) {
            marks[i].timer--;
        } else {
            marks[i].active = false;
            marks[i].visible = false;
        }
    }
}

void HideAndBooSeek::addMark(s32 boo)
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (marks[i].active)
            continue;
        marks[i].active = true;
        marks[i].visible = true;
        marks[i].x = boos[boo].x;
        marks[i].y = boos[boo].y - FX32(24);
        marks[i].timer = 96;
        return;
    }
}

// ---------------------------------------------------------------- the Boos

void HideAndBooSeek::checkAllHidden()
{
    if (searching)
        return;
    s32 count = 0;
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (boos[i].active && boos[i].state <= BOO_FADE_OUT) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    removeBanners(Banner::START);
    searching++;
}

void HideAndBooSeek::checkEnd()
{
    if (seconds == 0 && searching) {
        won = false;
        phase = COUNT;
        waitTimer = 96;
        sendLuigiAway();
        timeUp = true;
        return;
    }
    s32 count = 0;
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (boos[i].active && !boos[i].found) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    phase = COUNT;
    waitTimer = 96;
    sendLuigiAway();
    won = true;
}

void HideAndBooSeek::drawBoos()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        const Boo& boo = boos[i];
        if (!boo.visible)
            continue;
        drawPicture(BOTTOM_SCREEN, booPictures[boo.facesRight * BOO_FRAMES + boo.frame], boo.x >> 12, boo.y >> 12,
                    OWN_PALETTE, boo.priority, FX32(1), FX32(1), 0, boo.fade != 0 ? GX_OAM_MODE_XLU : OWN_MODE);
    }
}

void HideAndBooSeek::showHiddenBoos()
{
    s32 count = 0;
    for (s32 i = 0; i < MAX_BOOS; i++) {
        Boo& boo = boos[i];
        if (!boo.active)
            continue;
        if (boo.state == BOO_HIDDEN || boo.state == BOO_HIDDEN_AND_STILL) {
            boo.state = BOO_COME_OUT;
            boo.timer = 0;
            boo.fade = 0;
            boo.unk19 = 1;
            boo.frame = BOO_TONGUE_FRAME;
            boo.loud = false;
            loudBoo = i;
            boo.laughTimer = 1;
            count++;
        }
    }
    if (count != 0)
        boos[loudBoo].loud = true;
    else
        boos[loudBoo].loud = false;
}

struct Point {
    s32 x;
    s32 y;
};

// Of a Boo: its middle, then the corners.
static const Point booPoints[5] = { { 0, 0 }, { -6, -6 }, { -6, 6 }, { 6, -6 }, { 6, 6 } };

inline bool isLit(s32 x, s32 y)
{
    const u32* rows = (const u32*)((u32)G2S_GetBG0CharPtr() + (((x >> 3) + (y >> 3 << 5)) << 5) + ((y & 7) << 2));
    return (*rows >> ((x & 7) << 2) & 0xF) == 0;
}

void HideAndBooSeek::checkFound(s32 index)
{
    Boo& boo = boos[index];
    if (boo.found)
        return;
    s32 lit = 0;
    s32 middleLit = 0;
    for (s32 i = 0; i < 5; i++) {
        s32 x = (boo.x >> 12) - booPoints[i].x;
        s32 y = (boo.y >> 12) - booPoints[i].y;
        if (isLit(x, y)) {
            lit++;
            if (i == 0)
                middleLit++;
        }
    }
    if (lit < 2 || middleLit == 0)
        return;
    boo.found = true;
    boo.priority = 0;
    boo.state = BOO_FOUND;
    boo.number = foundCount;
    boo.timer = 64;
    foundCount++;
    addMark(index);
    Sound::playSFXAt(Sound::SFX_MGS_TFOUND, boo.x);
    if (firstFound == NO_BOO)
        firstFound = index;
}

// Turns back when there is light anywhere near its middle.
void HideAndBooSeek::avoidLight(s32 index)
{
    Boo& boo = boos[index];
    s32 lit = 0;
    for (s32 y = 0; y < 8; y++) {
        for (s32 x = 0; x < 8; x++) {
            if (isLit((boo.x >> 12) - 4 + x, (boo.y >> 12) - 4 + y))
                lit++;
        }
    }
    if (lit != 0 && boo.kind != 0)
        boo.angle += 0x8000;
}

void HideAndBooSeek::moveHidden(s32 index)
{
    if (boos[index].kind == 0)
        return;
    move(index);
    bounce(index);
}

inline void HideAndBooSeek::turnTowardsAngle(Boo& boo)
{
    if (FX_Cos(boo.angle) >= 0)
        boo.facesRight = true;
    else
        boo.facesRight = false;
}

void HideAndBooSeek::updateBooEscape(s32 index)
{
    Boo& boo = boos[index];
    if (boo.laughTimer != 0) {
        boo.laughTimer--;
        if (boo.laughTimer == 0)
            Sound::playGameSFX(Sound::SFX_MGS_TFLYING);
    }
    if (boo.frame != BOO_BACK_FRAME) {
        boo.frameTimer++;
        if (boo.frameTimer >= 15) {
            boo.frameTimer = 0;
            boo.frame++;
            if (boo.frame >= BOO_BACK_FRAME)
                boo.frame = BOO_TONGUE_FRAME;
        }
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    if (boo.turnTimer != 0) {
        boo.turnTimer--;
        if (boo.turnTimer != 0)
            return;
        boo.angle += 0x8000;
        boo.frame = BOO_BACK_FRAME;
        if (boo.loud)
            Sound::playGameSFX(Sound::SFX_MGS_TDISAP);
        return;
    }
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.timer = 0;
    if (index == loudBoo)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG2, FADE_STEPS - boo.fade, 16);
    if (boo.fade >= FADE_STEPS) {
        boo.active = false;
        boo.visible = false;
    }
}

void HideAndBooSeek::updateBooComeOut(s32 index)
{
    Boo& boo = boos[index];
    if (boo.laughTimer != 0) {
        boo.laughTimer--;
        if (boo.laughTimer == 0 && boo.loud)
            Sound::playGameSFX(Sound::SFX_MGS_TFLYING);
    }
    boo.frameTimer++;
    if (boo.frameTimer >= 15) {
        boo.frameTimer = 0;
        boo.frame++;
        if (boo.frame >= BOO_BACK_FRAME)
            boo.frame = BOO_TONGUE_FRAME;
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    if (boo.fade >= FADE_STEPS)
        return;
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.priority = 0;
    boo.timer = 0;
    if (index == loudBoo)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, boo.fade, 16);
    if (boo.fade < FADE_STEPS)
        return;
    boo.turnTimer = 128;
    boo.timer = 0;
    boo.fade = 0;
    boo.state = BOO_ESCAPE;
}

void HideAndBooSeek::updateBooFound(s32 index)
{
    if (phase != FINISH)
        return;
    if (boos[index].timer != 0) {
        boos[index].timer--;
        return;
    }
    addSmoke(index);
    boos[index].visible = false;
    boos[index].active = false;
    if (firstFound == index)
        Sound::playGameSFX(Sound::SFX_MGS_KIERU);
}

void HideAndBooSeek::updateBooHiddenAndStill(s32 index)
{
    Boo& boo = boos[index];
    if (boo.timer != 0) {
        boo.timer--;
        if ((s16)boo.timer <= 0) {
            boo.timer = 0;
            boo.state = BOO_HIDDEN;
            return;
        }
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    checkFound(index);
}

void HideAndBooSeek::updateBooHidden(s32 index)
{
    moveHidden(index);
    avoidLight(index);
    checkFound(index);
    turnTowardsAngle(boos[index]);
}

void HideAndBooSeek::updateBooFadeOut(s32 index)
{
    Boo& boo = boos[index];
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.timer = 0;
    if (index == 0)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, FADE_STEPS - boo.fade, 16);
    if (boo.fade < FADE_STEPS)
        return;
    boo.fade = 0;
    boo.state = BOO_HIDDEN;
    boo.priority = 1;
}

void HideAndBooSeek::bounce(s32 index)
{
    Boo& boo = boos[index];
    s32 x = boo.x >> 12;
    s32 y = boo.y >> 12;
    if (x + 8 > 254) {
        boo.angle = 0x8000 - boo.angle;
        boo.x = FX32(246);
    } else if (x - 8 < 2) {
        boo.angle = 0x8000 - boo.angle;
        boo.x = FX32(10);
    }
    if (y + 8 > 190) {
        boo.angle = -boo.angle;
        boo.y = FX32(182);
    } else if (y - 8 < 2) {
        boo.angle = -boo.angle;
        boo.y = FX32(10);
    }
}

void HideAndBooSeek::move(s32 index)
{
    Boo& boo = boos[index];
    boo.x += FX_Mul(FX_Cos(boo.angle), boo.speed);
    boo.y += FX_Mul(FX_Sin(boo.angle), boo.speed);
}

void HideAndBooSeek::hideBoos()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (boos[i].active && boos[i].state == BOO_IN_LIGHT)
            boos[i].state = BOO_FADE_OUT;
    }
}

void HideAndBooSeek::updateBooInLight(s32 index)
{
    boos[index].timer = 0;
    move(index);
    bounce(index);
    turnTowardsAngle(boos[index]);
}

void HideAndBooSeek::updateBooStart(s32 index)
{
    Boo& boo = boos[index];
    boo.visible = true;
    boo.timer = 96;
    boo.unk19 = 0;
    boo.state = BOO_IN_LIGHT;
    boo.speed = FX32(0.75);
    if (boo.kind == 0)
        return;
    if (boo.kind == SLOW_BOO)
        boo.speed -= FX32(0.125);
    else
        boo.speed += FX32(0.125) * (boo.kind - 1);
}

void HideAndBooSeek::animate(s32 index)
{
    Boo& boo = boos[index];
    if (boo.state >= BOO_COME_OUT)
        return;
    boo.frameTimer++;
    if (boo.frameTimer < 15)
        return;
    boo.frameTimer = 0;
    boo.frame++;
    if (boo.frame >= BOO_TONGUE_FRAME)
        boo.frame = 0;
}

void HideAndBooSeek::updateBoos()
{
    for (s32 i = 0; i < MAX_BOOS; i++) {
        if (boos[i].active) {
            (this->*booFunctions[boos[i].state])(i);
            animate(i);
        }
    }
}

static const s32 levelBooCounts[SCORE_LEVELS] = { 1, 2, 3, 2, 3, 4, 3, 5, 4, 2, 5, 4, 6, 4, 8 };
static const s32 levelBooKinds[SCORE_LEVELS] = { 1, 1, 1, 3, 3, 1, 5, 1, 2, 6, 3, 4, 1, 5, 8 };
// 0: anywhere, otherwise they start in the same place, each in another direction.
static const s32 levelsFromOnePlace[SCORE_LEVELS] = { 0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 2, 0, 2, 0, 0 };

void HideAndBooSeek::setupLevel()
{
    s32 number = score;
    if (number >= SCORE_LEVELS) {
        s32 choice = getRandomBelow(RANDOM_LEVELS);
        if (choice + FIRST_RANDOM_LEVEL == level) {
            choice += getRandomBelow(RANDOM_LEVELS - 1) + 1;
            if (choice >= RANDOM_LEVELS)
                choice -= RANDOM_LEVELS;
        }
        number = choice + FIRST_RANDOM_LEVEL;
    }
    level = number;
    s32 count = levelBooCounts[number];
    booCount = count;
    u16 angle = getRandomBelow(16) << 12;
    fx32 x = FX32(getRandomBelow(8) * 8 + 96);
    fx32 y = FX32(getRandomBelow(8) * 8 + 96);
    for (s32 i = 0; i < count; i++) {
        Boo& boo = boos[i];
        if (levelsFromOnePlace[number] == 0) {
            boo.x = FX32(getRandomBelow(15) * 16 + 16);
            boo.y = FX32(getRandomBelow(11) * 16 + 16);
            boo.angle = getRandomBelow(32) << 11;
        } else {
            boo.x = x;
            boo.y = y;
            boo.angle = 0x10000 / count * i + angle;
        }
        boo.kind = levelBooKinds[number];
        boo.timer = 0;
        boo.frameTimer = 0;
        boo.turnTimer = 0;
        boo.laughTimer = 0;
        boo.active = true;
        boo.state = BOO_START;
        boo.unk19 = 0;
        boo.priority = 0;
        boo.found = false;
        boo.frame = 0;
        turnTowardsAngle(boo);
    }
}

}
