// ov128
#include "Minigame/Games/SnowballSlalom.hpp"
#include "Minigame/Program.hpp"

// The snow that falls in front of everything in Snowball Slalom. Each flake follows one of two patterns, the storm nearly
// always, and goes to one side and then stops, again and again.
namespace Minigame {

#define FLAKE_AREA_HEIGHT 200           // pixels; below that a flake begins again at the top
#define STORM_SPEED FX32(0.25)
#define DRIFT_SPEED FX32(0.1875)
#define SLOW_FALL_SPEED FX32(0.0625)

const SnowballSlalom::FlakeFunction SnowballSlalom::patternFunctions[FLAKE_PATTERN_COUNT] = {
    &SnowballSlalom::chooseFlakePattern, &SnowballSlalom::updateStorm, &SnowballSlalom::updateDrift
};

const SnowballSlalom::FlakeFunction SnowballSlalom::stormFunctions[FLAKE_STEP_COUNT] = {
    &SnowballSlalom::startStorm, &SnowballSlalom::stormRight, &SnowballSlalom::stormLeft, &SnowballSlalom::stopStorm
};

const SnowballSlalom::FlakeFunction SnowballSlalom::driftFunctions[FLAKE_STEP_COUNT] = {
    &SnowballSlalom::startDrift, &SnowballSlalom::driftRight, &SnowballSlalom::driftLeft, &SnowballSlalom::stopDrift
};

const SnowballSlalom::FlakeFunction SnowballSlalom::fallFunctions[FALL_STEP_COUNT] = {
    &SnowballSlalom::startFall, &SnowballSlalom::fallFaster, &SnowballSlalom::fallSlower
};

static const u8 stormSides[] = { SnowballSlalom::TO_RIGHT, SnowballSlalom::TO_LEFT };
static const u8 driftSides[] = { SnowballSlalom::TO_RIGHT, SnowballSlalom::TO_LEFT };
static const s32 flakePatterns[] = { SnowballSlalom::STORM, SnowballSlalom::DRIFT };

// True as long as the timer wasn't at 0.
static inline bool isWaiting(u16& timer)
{
    if (timer == 0)
        return false;
    timer--;
    if ((s16)timer < 0)
        timer = 0;
    return true;
}

static inline void move(SnowballSlalom::Flake& flake)
{
    flake.x += flake.speedX;
    flake.y += flake.speedY;
}

void SnowballSlalom::drawFlakes()
{
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        if (flakes[i].visible) {
            s32 x = flakes[i].x >> 12;
            s32 y = (flakes[i].y - scroll.y) >> 12;
            drawSpriteOnLower(snowPictures[flakes[i].lowerSize], x, y, NULL);
            drawSpriteOnUpper(snowPictures[flakes[i].upperSize], x, y, NULL);
        }
    }
}

void SnowballSlalom::fallSlower(s32 index)
{
    Flake& flake = flakes[index];
    if (isWaiting(flake.fallTimer))
        return;
    if (flake.speedY > SLOW_FALL_SPEED) {
        flake.speedY -= 0x10;
        if ((s16)flake.speedY < SLOW_FALL_SPEED)
            flake.speedY = SLOW_FALL_SPEED;
        return;
    }
    flake.fallStep = START_FALL;
}

void SnowballSlalom::fallFaster(s32 index)
{
    Flake& flake = flakes[index];
    if (flake.fastestSpeedY > flake.speedY) {
        flake.speedY += 0x10;
        if (flake.fastestSpeedY > flake.speedY)         // the wrong way round: it has its full speed at once
            flake.speedY = flake.fastestSpeedY;
    }
    if (isWaiting(flake.fallTimer))
        return;
    flake.fallStep = FALL_SLOWER;
    flake.fallTimer = 32 + getRandomBelow(32);
}

void SnowballSlalom::startFall(s32 index)
{
    Flake& flake = flakes[index];
    flake.speedY = 0;
    flake.fastestSpeedY = 0x300 + getRandomBelow(16) * 0x10;
    flake.fallStep = FALL_FASTER;
    flake.fallTimer = 32 + getRandomBelow(32);
}

void SnowballSlalom::stopDrift(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (flake.timer != 0) {                             // never, as the steps before have waited for it
        isWaiting(flake.sideTimer);
        return;
    }
    if (flake.speedX > 0) {
        flake.speedX -= 8;
        if ((s16)flake.speedX < 0)
            flake.speedX = 0;
        return;
    }
    if (flake.speedX < 0) {
        flake.speedX += 8;
        if (flake.speedX > 0)
            flake.speedX = 0;
        return;
    }
    flake.step = START;
}

void SnowballSlalom::driftLeft(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (isWaiting(flake.timer))
        return;
    if (flake.speedX > -DRIFT_SPEED) {
        flake.speedX -= 8;
        if (flake.speedX <= -DRIFT_SPEED)               // without the minus it turns around then
            flake.speedX = DRIFT_SPEED;
    }
    if (isWaiting(flake.sideTimer))
        return;
    flake.step = STOP;
    flake.sideTimer = 32 + getRandomBelow(32);
}

void SnowballSlalom::driftRight(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (isWaiting(flake.timer))
        return;
    if (flake.speedX < DRIFT_SPEED) {
        flake.speedX += 8;
        if (flake.speedX >= DRIFT_SPEED)
            flake.speedX = DRIFT_SPEED;
    }
    if (isWaiting(flake.sideTimer))
        return;
    flake.step = STOP;
    flake.sideTimer = 32 + getRandomBelow(32);
}

void SnowballSlalom::startDrift(s32 index)
{
    Flake& flake = flakes[index];
    if (isWaiting(flake.timer))
        return;
    flake.speedX = 0;
    flake.step = driftSides[getRandomBelow(2)];
    flake.timer = getRandomBelow(16);
    flake.sideTimer = 96 + getRandomBelow(64);
}

void SnowballSlalom::updateDrift(s32 index)
{
    (this->*driftFunctions[flakes[index].step])(index);
    (this->*fallFunctions[flakes[index].fallStep])(index);
}

void SnowballSlalom::stopStorm(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (flake.speedX > 0) {
        flake.speedX -= 0x20;
        if ((s16)flake.speedX < 0)
            flake.speedX = 0;
        return;
    }
    if (flake.speedX < 0) {
        flake.speedX += 0x20;
        if (flake.speedX > 0)
            flake.speedX = 0;
        return;
    }
    flake.step = START;
}

void SnowballSlalom::stormLeft(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (isWaiting(flake.timer))
        return;
    if (flake.speedX > -STORM_SPEED) {
        flake.speedX -= 0x20;
        if (flake.speedX <= -STORM_SPEED)               // see driftLeft()
            flake.speedX = STORM_SPEED;
    }
    if (isWaiting(flake.sideTimer))
        return;
    flake.step = STOP;
}

void SnowballSlalom::stormRight(s32 index)
{
    Flake& flake = flakes[index];
    move(flake);
    if (isWaiting(flake.timer))
        return;
    if (flake.speedX < STORM_SPEED) {
        flake.speedX += 0x20;
        if (flake.speedX >= STORM_SPEED)
            flake.speedX = STORM_SPEED;
    }
    if (isWaiting(flake.sideTimer))
        return;
    flake.step = STOP;
}

void SnowballSlalom::startStorm(s32 index)
{
    Flake& flake = flakes[index];
    if (isWaiting(flake.timer))
        return;
    flake.speedX = 0;
    flake.speedY = 0x600 + getRandomBelow(32) * 0x10;
    flake.step = stormSides[getRandomBelow(2)];
    flake.timer = getRandomBelow(16);
    flake.sideTimer = 48 + getRandomBelow(48);
}

void SnowballSlalom::updateStorm(s32 index)
{
    (this->*stormFunctions[flakes[index].step])(index);
}

void SnowballSlalom::chooseFlakePattern(s32 index)
{
    s32 choice = getRandomBelow(8) == 5 ? 1 : 0;
    flakes[index].pattern = flakePatterns[choice];
    flakes[index].step = START;
}

void SnowballSlalom::updateFlakes()
{
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        Flake& flake = flakes[i];
        if (!flake.active)
            continue;
        (this->*patternFunctions[flake.pattern])(i);
        if ((flake.y - scroll.y) >> 12 >= FLAKE_AREA_HEIGHT) {
            flake.x = getRandomBelow(32) * FX32(8);
            flake.y = scroll.y - FX32(8);
            flake.step = START;
            flake.pattern = CHOOSE_PATTERN;
            flake.fallStep = START_FALL;
        }
    }
}

void SnowballSlalom::startFlakes()
{
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        Flake& flake = flakes[i];
        flake.x = 0;
        flake.y = 0;
        flake.speedX = 0;
        flake.speedY = 0;
        flake.timer = 0;
        flake.sideTimer = 0;
        flake.fallTimer = 0;
        flake.active = false;
        flake.pattern = CHOOSE_PATTERN;
        flake.step = START;
        flake.fallStep = START_FALL;
        flake.visible = false;
        flake.lowerSize = 0;
        flake.upperSize = 1;
    }
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        Flake& flake = flakes[i];
        flake.x = getRandomBelow(32) * FX32(8);
        flake.y = scroll.y - FX32(8) + getRandomBelow(24) * FX32(8);
        flake.active = true;
        flake.visible = true;
        flake.pattern = CHOOSE_PATTERN;
        flake.step = START;
        flake.lowerSize = getRandomBelow(5);
        u8 size = flake.lowerSize + 1 + getRandomBelow(4);         // another one
        if (size >= 5)
            size -= 5;
        flake.upperSize = size;
        flake.timer = 0;
    }
}

}
