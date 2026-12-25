// ov129
#include "Minigame/Games/VersusSnowballSlalom.hpp"
#include "Minigame/Program.hpp"

// The snow that falls in front of everything, as in the game for one player. Each console has its own.
namespace Minigame {

#define FLAKE_AREA_HEIGHT 200           // pixels; below that a flake begins again at the top
#define STORM_SPEED FX32(0.25)
#define DRIFT_SPEED FX32(0.1875)
#define SLOW_FALL_SPEED FX32(0.0625)

const VersusSnowballSlalom::FlakeFunction VersusSnowballSlalom::patternFunctions[FLAKE_PATTERN_COUNT] = {
    &VersusSnowballSlalom::chooseFlakePattern, &VersusSnowballSlalom::updateStorm, &VersusSnowballSlalom::updateDrift
};

const VersusSnowballSlalom::FlakeFunction VersusSnowballSlalom::stormFunctions[FLAKE_STEP_COUNT] = {
    &VersusSnowballSlalom::startStorm, &VersusSnowballSlalom::stormRight, &VersusSnowballSlalom::stormLeft,
    &VersusSnowballSlalom::stopStorm
};

const VersusSnowballSlalom::FlakeFunction VersusSnowballSlalom::driftFunctions[FLAKE_STEP_COUNT] = {
    &VersusSnowballSlalom::startDrift, &VersusSnowballSlalom::driftRight, &VersusSnowballSlalom::driftLeft,
    &VersusSnowballSlalom::stopDrift
};

const VersusSnowballSlalom::FlakeFunction VersusSnowballSlalom::fallFunctions[FALL_STEP_COUNT] = {
    &VersusSnowballSlalom::startFall, &VersusSnowballSlalom::fallFaster, &VersusSnowballSlalom::fallSlower
};

static const u8 versusStormSides[] = { VersusSnowballSlalom::TO_RIGHT, VersusSnowballSlalom::TO_LEFT };
static const u8 versusDriftSides[] = { VersusSnowballSlalom::TO_RIGHT, VersusSnowballSlalom::TO_LEFT };
static const s32 versusFlakePatterns[] = { VersusSnowballSlalom::STORM, VersusSnowballSlalom::DRIFT };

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

static inline void move(VersusSnowballSlalom::Flake& flake)
{
    flake.x += flake.speedX;
    flake.y += flake.speedY;
}

void VersusSnowballSlalom::drawFlakes()
{
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        if (flakes[i].visible) {
            s32 x = flakes[i].x >> 12;
            s32 y = (flakes[i].y - getScroll().y) >> 12;
            drawSpriteOnLower(snowPictures[flakes[i].lowerSize], x, y, NULL);
            drawSpriteOnUpper(snowPictures[flakes[i].upperSize], x, y, NULL);
        }
    }
}

void VersusSnowballSlalom::fallSlower(s32 index)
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

void VersusSnowballSlalom::fallFaster(s32 index)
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

void VersusSnowballSlalom::startFall(s32 index)
{
    Flake& flake = flakes[index];
    flake.speedY = 0;
    flake.fastestSpeedY = 0x300 + getRandomBelow(16) * 0x10;
    flake.fallStep = FALL_FASTER;
    flake.fallTimer = 32 + getRandomBelow(32);
}

void VersusSnowballSlalom::stopDrift(s32 index)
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

void VersusSnowballSlalom::driftLeft(s32 index)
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

void VersusSnowballSlalom::driftRight(s32 index)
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

void VersusSnowballSlalom::startDrift(s32 index)
{
    Flake& flake = flakes[index];
    if (isWaiting(flake.timer))
        return;
    flake.speedX = 0;
    flake.step = versusDriftSides[getRandomBelow(2)];
    flake.timer = getRandomBelow(16);
    flake.sideTimer = 96 + getRandomBelow(64);
}

void VersusSnowballSlalom::updateDrift(s32 index)
{
    (this->*driftFunctions[flakes[index].step])(index);
    (this->*fallFunctions[flakes[index].fallStep])(index);
}

void VersusSnowballSlalom::stopStorm(s32 index)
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

void VersusSnowballSlalom::stormLeft(s32 index)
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

void VersusSnowballSlalom::stormRight(s32 index)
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

void VersusSnowballSlalom::startStorm(s32 index)
{
    Flake& flake = flakes[index];
    if (isWaiting(flake.timer))
        return;
    flake.speedX = 0;
    flake.speedY = 0x600 + getRandomBelow(32) * 0x10;
    flake.step = versusStormSides[getRandomBelow(2)];
    flake.timer = getRandomBelow(16);
    flake.sideTimer = 48 + getRandomBelow(48);
}

void VersusSnowballSlalom::updateStorm(s32 index)
{
    (this->*stormFunctions[flakes[index].step])(index);
}

void VersusSnowballSlalom::chooseFlakePattern(s32 index)
{
    s32 choice = getRandomBelow(8) == 5 ? 1 : 0;
    flakes[index].pattern = versusFlakePatterns[choice];
    flakes[index].step = START;
}

void VersusSnowballSlalom::updateFlakes()
{
    for (s32 i = 0; i < MAX_FLAKES; i++) {
        Flake& flake = flakes[i];
        if (!flake.active)
            continue;
        (this->*patternFunctions[flake.pattern])(i);
        if ((flake.y - getScroll().y) >> 12 >= FLAKE_AREA_HEIGHT) {
            flake.x = getRandomBelow(32) * FX32(8);
            flake.y = getScroll().y - FX32(8);
            flake.step = START;
            flake.pattern = CHOOSE_PATTERN;
            flake.fallStep = START_FALL;
        }
    }
}

void VersusSnowballSlalom::startFlakes()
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
        flake.y = getScroll().y - FX32(8) + getRandomBelow(24) * FX32(8);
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
