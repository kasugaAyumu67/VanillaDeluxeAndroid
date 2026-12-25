// ov128
#include "Minigame/Games/BalloonRacing.hpp"
#include "Math/Math.hpp"
#include "Minigame/BlowDetector.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/App.hpp"

// Balloon Racing's Yoshi and its balloons.
namespace Minigame {

#define GOAL_Y FX32(64)
#define GOAL_STAND_Y 69                         // where it comes down again, in pixels
#define GROUND_Y FX32(992)
#define SCREENS_DISTANCE 224                    // see BalloonRacing.cpp
#define RACE_FRAMES 1200

#define MAX_LIFT_SPEED FX32(1.875)
#define LIFT 0x2C                               // for each step of the strength that the microphone tells
#define SINK_SPEED FX32(0.125)

#define HIT_FRAMES 128                          // invincible,
#define HIT_DISTANCE 40                         // or until it is so far away
#define ANIMATION_STAYS 0xFF                    // instead of a time; there is none

const BalloonRacing::BalloonFunction BalloonRacing::balloonFunctions[] = {
    &BalloonRacing::updateNew,
    &BalloonRacing::updateHanging,
    &BalloonRacing::updateBlown
};

const BalloonRacing::PlayerFunction BalloonRacing::yoshiFunctions[] = {
    &BalloonRacing::updateStanding,
    &BalloonRacing::updateRising,
    &BalloonRacing::updateInGoal,
    &BalloonRacing::updateHit,
    &BalloonRacing::updateFalling,
    &BalloonRacing::updateCrashed
};

// By Yoshi::Animation: for each picture its number in greenYoshiPictures, and how long it is shown.
static const u8 yoshiStandFrames[] = { 0, 1, 2, 1 };
static const u8 yoshiHangFrames[] = { 3, 4, 5 };
static const u8 yoshiHitFrames[] = { 6, 7, 8, 7, 8, 7, 8, 7, 6 };
static const u8 yoshiFallFrames[] = { 6, 7, 9, 10 };
static const u8 yoshiGoalFrames[] = { 26, 27, 28, 15 };
static const u8 yoshiGoalFirstFrames[] = { 18, 19, 20, 21, 22, 23, 24, 25 };
static const u8 yoshiSitFrames[] = { 17, 15, 17, 15 };
static const u8 yoshiCrashFrames[] = { 11, 12, 13, 14, 15, 16, 15 };

static const u8 yoshiStandTimes[] = { 12, 12, 12, 12 };
static const u8 yoshiHangTimes[] = { 120, 4, 4 };
static const u8 yoshiHitTimes[] = { 4, 3, 3, 3, 3, 3, 3, 3, 4 };
static const u8 yoshiFallTimes[] = { 4, 4, 5, 5 };
static const u8 yoshiGoalTimes[] = { 9, 6, 4, 120 };
static const u8 yoshiGoalFirstTimes[] = { 6, 1, 2, 5, 13, 2, 4, 8 };
static const u8 yoshiSitTimes[] = { 200, 8, 10, 8 };
static const u8 yoshiCrashTimes[] = { 2, 4, 6, 6, 4, 4, 120 };

static const u8 yoshiAnimationLengths[BalloonRacing::Yoshi::ANIMATION_COUNT] = { 4, 3, 9, 4, 4, 8, 4, 7 };
static const u8* const yoshiAnimationFrames[BalloonRacing::Yoshi::ANIMATION_COUNT] = {
    yoshiStandFrames, yoshiHangFrames, yoshiHitFrames, yoshiFallFrames, yoshiGoalFrames, yoshiGoalFirstFrames,
    yoshiSitFrames, yoshiCrashFrames
};
static const u8* const yoshiAnimationTimes[BalloonRacing::Yoshi::ANIMATION_COUNT] = {
    yoshiStandTimes, yoshiHangTimes, yoshiHitTimes, yoshiFallTimes, yoshiGoalTimes, yoshiGoalFirstTimes,
    yoshiSitTimes, yoshiCrashTimes
};

// Where the balloons hang, in pixels from the Yoshi, for one, two and three of them.
static const s32 oneBalloonX[] = { 0 };
static const s32 twoBalloonsX[] = { -8, 8 };
static const s32 threeBalloonsX[] = { -12, 0, 12 };
static const s32* const balloonPlacesX[] = { oneBalloonX, oneBalloonX, twoBalloonsX, threeBalloonsX };

static const s32 oneBalloonY[] = { -28 };
static const s32 twoBalloonsY[] = { -28, -28 };
static const s32 threeBalloonsY[] = { -28, -30, -28 };
static const s32* const balloonPlacesY[] = { oneBalloonY, oneBalloonY, twoBalloonsY, threeBalloonsY };

// ---------------------------------------------------------------- the balloons

// Where a balloon is on the course.
inline void BalloonRacing::placeBalloon(Yoshi& yoshi, s32 balloon)
{
    yoshi.balloonX[balloon] = yoshi.x + yoshi.offsetX[balloon];
    yoshi.balloonY[balloon] = yoshi.y + yoshi.offsetY[balloon];
}

// After a blow a balloon is pulled down, stays there for a moment, and then goes up, down and up again.
void BalloonRacing::updateBlown(s32 player, s32 balloon)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.bounceSteps[balloon] == 0) {
        yoshi.offsetY[balloon] += yoshi.liftSpeed[balloon];
        if (yoshi.targetY[balloon] < yoshi.offsetY[balloon]) {
            yoshi.bounceSteps[balloon]++;
            yoshi.offsetY[balloon] = yoshi.targetY[balloon];
            yoshi.waits[balloon] = 16;
            yoshi.liftSpeed[balloon] = yoshi.liftSpeed[balloon] * 3 >> 2;
            yoshi.swaySpeed[balloon] = yoshi.swaySpeed[balloon] * 3 >> 2;
            s32 strength = yoshi.blows[balloon];
            yoshi.targetY[balloon] = (getBalloonY(player, balloon) - (strength >> 2)) << 12;
            yoshi.targetX[balloon] = getBalloonX(player, balloon) << 12;
            yoshi.targetX[balloon] = yoshi.targetX[balloon] * 3 >> 1;
        }
    } else if (yoshi.bounceSteps[balloon] == 1) {
        if (yoshi.waits[balloon] != 0) {
            yoshi.waits[balloon]--;
            placeBalloon(yoshi, balloon);
        } else {
            yoshi.offsetY[balloon] -= yoshi.liftSpeed[balloon];
            if (yoshi.targetY[balloon] > yoshi.offsetY[balloon]) {
                s32 strength = yoshi.blows[balloon];
                yoshi.bounceSteps[balloon]++;
                yoshi.offsetY[balloon] = yoshi.targetY[balloon];
                yoshi.targetY[balloon] = (getBalloonY(player, balloon) + strength) << 12;
                if (yoshi.targetY[balloon] >= -FX32(8))
                    yoshi.targetY[balloon] = -FX32(8);
                yoshi.targetX[balloon] = getBalloonX(player, balloon) << 12;
                yoshi.targetX[balloon] = yoshi.targetX[balloon] >> 8;
            }
        }
    } else if (yoshi.bounceSteps[balloon] == 2) {
        yoshi.offsetY[balloon] += yoshi.liftSpeed[balloon];
        if (yoshi.targetY[balloon] < yoshi.offsetY[balloon]) {
            yoshi.bounceSteps[balloon]++;
            yoshi.offsetY[balloon] = yoshi.targetY[balloon];
            yoshi.targetY[balloon] = getBalloonY(player, balloon) << 12;
            yoshi.targetX[balloon] = getBalloonX(player, balloon) << 12;
        }
    } else {
        yoshi.offsetY[balloon] -= yoshi.liftSpeed[balloon];
        if (yoshi.targetY[balloon] > yoshi.offsetY[balloon]) {
            yoshi.offsetY[balloon] = getBalloonY(player, balloon) << 12;
            yoshi.balloonStates[balloon] = HANGING;
            yoshi.swaySpeed[balloon] = 0x300;
            yoshi.liftSpeed[balloon] = 0x400;
            s32 strength = yoshi.blows[balloon];
            s32 x = getBalloonX(player, balloon);
            if (x != 0) {
                yoshi.swayX[balloon] = strength * FX32(0.75);
                if (yoshi.swayX[balloon] >= FX32(12))
                    yoshi.swayX[balloon] = FX32(12);
                if (x > 0)
                    yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) - yoshi.swayX[balloon];
                else
                    yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) + yoshi.swayX[balloon];
            } else {                            // the only one swings up and down
                yoshi.swayY[balloon] = strength * FX32(0.75);
                if (yoshi.swayY[balloon] >= FX32(16))
                    yoshi.swayY[balloon] = FX32(16);
                yoshi.targetY[balloon] = (getBalloonY(player, balloon) << 12) + yoshi.swayY[balloon];
            }
            yoshi.swingsLeft[balloon] = false;
            yoshi.swingsHigh[balloon] = false;
        }
    }

    if (yoshi.offsetX[balloon] >> 12 > yoshi.targetX[balloon] >> 12)
        yoshi.offsetX[balloon] -= yoshi.swaySpeed[balloon];
    else if (yoshi.offsetX[balloon] >> 12 < yoshi.targetX[balloon] >> 12)
        yoshi.offsetX[balloon] += yoshi.swaySpeed[balloon];
    placeBalloon(yoshi, balloon);
}

void BalloonRacing::updateHanging(s32 player, s32 balloon)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.blowStep == BLOW_BEGINS) {
        s32 strength = blow;
        yoshi.balloonStates[balloon] = BLOWN;
        yoshi.waits[balloon] = 0;
        yoshi.bounceSteps[balloon] = 0;
        yoshi.liftSpeed[balloon] = strength << 8;
        yoshi.swaySpeed[balloon] = 0x700;
        yoshi.targetY[balloon] = yoshi.offsetY[balloon] + (strength << 12);
        if (yoshi.targetY[balloon] >= 0)
            yoshi.targetY[balloon] = 0;
        if (yoshi.liftSpeed[balloon] < 0x400)
            yoshi.liftSpeed[balloon] = 0x400;
        yoshi.targetX[balloon] = getBalloonX(player, balloon) << 12;
        yoshi.targetX[balloon] = yoshi.targetX[balloon] >> 8;
        yoshi.blows[balloon] = strength;
        return;
    }

    s32 target = yoshi.swayX[balloon] != 0 ? yoshi.targetX[balloon] >> 12 : getBalloonX(player, balloon);
    if (yoshi.offsetX[balloon] >> 12 > target) {
        yoshi.offsetX[balloon] -= yoshi.swaySpeed[balloon];
    } else if (yoshi.offsetX[balloon] >> 12 < target) {
        yoshi.offsetX[balloon] += yoshi.swaySpeed[balloon];
    } else {
        yoshi.swayX[balloon] = ((yoshi.swayX[balloon] >> 12) * 3 >> 2) << 12;
        yoshi.swingsLeft[balloon] = !yoshi.swingsLeft[balloon];
        if (yoshi.swingsLeft[balloon])
            yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) - yoshi.swayX[balloon];
        else
            yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) + yoshi.swayX[balloon];
    }

    target = yoshi.swayY[balloon] != 0 ? yoshi.targetY[balloon] >> 12 : getBalloonY(player, balloon);
    if (yoshi.offsetY[balloon] >> 12 > target) {
        yoshi.offsetY[balloon] -= yoshi.swaySpeed[balloon];
    } else if (yoshi.offsetY[balloon] >> 12 < target) {
        yoshi.offsetY[balloon] += yoshi.swaySpeed[balloon];
    } else {
        yoshi.swayY[balloon] = ((yoshi.swayY[balloon] >> 12) * 3 >> 2) << 12;
        yoshi.swingsHigh[balloon] = !yoshi.swingsHigh[balloon];
        if (yoshi.swingsHigh[balloon])
            yoshi.targetY[balloon] = getBalloonY(player, balloon) << 12;
        else
            yoshi.targetY[balloon] = (getBalloonY(player, balloon) << 12) + yoshi.swayY[balloon];
    }
    placeBalloon(yoshi, balloon);
}

void BalloonRacing::updateNew(s32 player, s32 balloon)
{
    yoshis[player].balloonStates[balloon] = HANGING;
    placeBalloon(yoshis[player], balloon);
}

inline void BalloonRacing::setAnimation(Yoshi& yoshi, s32 animation)
{
    yoshi.animation = animation;
    yoshi.animationFrame = 0;
    yoshi.animationTimer = 0;
}

void BalloonRacing::updateBurst(s32 player, s32 balloon)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.burstFrames[balloon] == 0)
        return;
    yoshi.burstTimers[balloon]++;
    if (yoshi.burstTimers[balloon] < 3)
        return;
    yoshi.burstTimers[balloon] = 0;
    yoshi.burstFrames[balloon]++;
    if (yoshi.burstFrames[balloon] >= 4) {
        yoshi.balloons[balloon] = false;
        yoshi.showsBalloon[balloon] = false;
        yoshi.burstFrames[balloon] = 0;
    }
}

void BalloonRacing::updateBalloons(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    s32 movingCount = 0;
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        if (yoshi.balloons[i] && yoshi.balloonStates[i] != HANGING)
            movingCount++;
    }
    if (blow != 0 && yoshi.blowStep == BLOW_BEGINS)
        yoshi.blowStep++;
    if (movingCount == 0 && blow != 0 && yoshi.blowStep == NOT_BLOWN)
        yoshi.blowStep++;

    movingCount = 0;
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        if (yoshi.balloons[i]) {
            (this->*balloonFunctions[yoshi.balloonStates[i]])(player, i);
            updateBurst(player, i);
            if (yoshi.balloonStates[i] != HANGING)
                movingCount++;
        }
    }
    if (movingCount == 0 && yoshi.blowStep != NOT_BLOWN && yoshi.lift == 0)
        yoshi.blowStep = NOT_BLOWN;
}

void BalloonRacing::startBalloons()
{
    Yoshi& yoshi = yoshis[0];
    yoshi.blowStep = NOT_BLOWN;
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        yoshi.balloonStates[i] = NEW;
        yoshi.balloons[i] = true;
        yoshi.showsBalloon[i] = true;
    }
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        yoshi.offsetX[i] = 0;
        yoshi.offsetY[i] = -FX32(16);
        yoshi.swayX[i] = 0;
        yoshi.swayY[i] = 0;
        placeBalloon(yoshi, i);
        yoshi.swaySpeed[i] = FX32(0.75);
    }
    setAnimation(yoshi, Yoshi::ANIMATION_HANG);
}

inline s32 BalloonRacing::countBalloons(s32 player)
{
    s32 count = 0;
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        if (yoshis[player].balloons[i])
            count++;
    }
    return count;
}

inline s32 BalloonRacing::getBalloonNumber(s32 player, s32 balloon, s32 count)
{
    s32 number = 0;
    for (s32 i = 0; i < count && i != balloon; i++) {
        if (yoshis[player].balloons[i])
            number++;
    }
    return number;
}

s32 BalloonRacing::getBalloonY(s32 player, s32 balloon)
{
    s32 count = countBalloons(player);
    return balloonPlacesY[count][getBalloonNumber(player, balloon, count)];
}

s32 BalloonRacing::getBalloonX(s32 player, s32 balloon)
{
    s32 count = countBalloons(player);
    return balloonPlacesX[count][getBalloonNumber(player, balloon, count)];
}

void BalloonRacing::loseBalloon(s32 player)
{
    if (countBalloons(player) != 1) {
        Sound::playGameSFX(Sound::SFX_VS_BAL_BURST);
        return;
    }
    Sound::playGameSFX(Sound::SFX_VS_BAL_BURST_LAST);
    Yoshi& yoshi = yoshis[player];
    yoshi.state = Yoshi::FALLING;
    yoshi.animation = Yoshi::ANIMATION_FALL;
    yoshi.velocity = -FX32(1);
    stopsScrolling = true;
    fallTimer = 96;
}

// ---------------------------------------------------------------- the Yoshi

void BalloonRacing::updatePropellerSound(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    s32 count = 0;
    fx32 nearest;
    for (s32 i = 0; i < FLY_GUY_COUNT; i++) {
        if (flyGuys[i].active) {
            fx32 distance = MATH_ABS(yoshi.y - flyGuys[i].y);
            if (count == 0) {
                count++;
                nearest = distance;
            } else if (distance < nearest) {
                nearest = distance;
            }
        }
    }
    s32 volume = FULL_VOLUME - (nearest >> 13);
    if (volume < 0)
        volume = 0;
    yoshi.propellerSound = Sound::runSound(yoshi.propellerSound, Sound::SFX_ARCHIVE, Sound::SFX_VS_BAL_PROPELLER_LV,
                                           Sound::SET_VOLUME, volume, 0, 0, 0);
}

void BalloonRacing::checkFlyGuys(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.state != Yoshi::RISING)
        return;
    if (yoshi.invincibleTimer != 0) {
        yoshi.invincibleTimer--;
        if (MATH_ABS(yoshi.y - yoshi.hitY) >> 12 >= HIT_DISTANCE)
            yoshi.invincibleTimer = 0;
        return;
    }
    for (s32 i = 0; i < FLY_GUY_COUNT; i++) {
        if (!flyGuys[i].active)
            continue;
        s32 x = (yoshi.x - flyGuys[i].x) >> 12;
        s32 y = (yoshi.y - flyGuys[i].y) >> 12;
        if (x > 15 || x < -15 || y > 32 || y < -24)
            continue;

        yoshi.state = Yoshi::HIT;
        setAnimation(yoshi, Yoshi::ANIMATION_HIT);
        yoshi.invincibleTimer = HIT_FRAMES;
        yoshi.hitY = yoshi.y;
        if (player == Net::localAid)
            blow = 0;
        yoshi.velocity = 0;
        yoshi.lift = 0;

        // The balloon on the Fly Guy's side bursts.
        s32 balloon = 0;
        if (x >= 4) {
            for (s32 k = 0; k < BALLOON_COUNT; k++) {
                if (yoshi.balloons[k]) {
                    balloon = k;
                    break;
                }
            }
        } else if (x <= -4) {
            for (s32 k = BALLOON_COUNT - 1; k >= 0; k--) {
                if (yoshi.balloons[k]) {
                    balloon = k;
                    break;
                }
            }
        } else if (yoshi.balloons[2]) {
            balloon = 1;
        } else {
            for (s32 k = 0; k < BALLOON_COUNT; k++) {
                if (yoshi.balloons[k]) {
                    balloon = k;
                    break;
                }
            }
        }
        yoshi.burstFrames[balloon] = 1;
        loseBalloon(player);
        return;
    }
}

void BalloonRacing::animateYoshi(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshiAnimationTimes[yoshi.animation][yoshi.animationFrame] == ANIMATION_STAYS)
        return;
    yoshi.animationTimer++;
    if (yoshi.animationTimer < yoshiAnimationTimes[yoshi.animation][yoshi.animationFrame])
        return;
    yoshi.animationTimer = 0;
    yoshi.animationFrame++;
    if (yoshi.animationFrame < yoshiAnimationLengths[yoshi.animation])
        return;
    yoshi.animationFrame = 0;
    if (yoshi.animation == Yoshi::ANIMATION_FALL)
        yoshi.animationFrame = 2;
}

void BalloonRacing::moveYoshi(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    yoshi.y += yoshi.velocity;
    s32 y = yoshi.y >> 12;
    if (y >= GROUND_Y >> 12) {
        yoshi.y = GROUND_Y;
        y = GROUND_Y >> 12;
    }
    if (blow > 0) {
        if (yoshi.lift > blow)
            yoshi.lift--;
        else
            yoshi.lift++;
    } else if (yoshi.lift != 0) {
        yoshi.lift--;
    }
    if (s8(yoshi.lift) > 0) {
        yoshi.velocity -= yoshi.lift * LIFT;
        if (yoshi.velocity < -MAX_LIFT_SPEED)
            yoshi.velocity = -MAX_LIFT_SPEED;
        return;
    }
    fx32 acceleration = 4;
    if (yoshi.velocity < 0)
        acceleration += 120;
    yoshi.velocity += acceleration;
    if (yoshi.velocity >= SINK_SPEED) {
        yoshi.velocity = SINK_SPEED;
        if (y == GROUND_Y >> 12)
            yoshi.velocity >>= 1;
    }
}

void BalloonRacing::updateCrashed(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.crashTimer == 0)
        return;
    yoshi.crashTimer--;
    if (yoshi.crashTimer == 0)
        setAnimation(yoshi, Yoshi::ANIMATION_SIT);
}

void BalloonRacing::updateFalling(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    yoshi.y += yoshi.velocity;
    if (yoshi.velocity < FX32(3))
        yoshi.velocity += 0xC0;
    if (yoshi.y >> 12 < GROUND_Y >> 12)
        return;
    yoshi.y = GROUND_Y;
    yoshi.state = Yoshi::CRASHED;
    yoshi.invincibleTimer = 0;
    yoshi.crashTimer = 96;
    Sound::playGameSFX(Sound::SFX_VS_BAL_FALL);
    setAnimation(yoshi, Yoshi::ANIMATION_CRASH);
}

void BalloonRacing::updateHit(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.animationFrame == yoshiAnimationLengths[yoshi.animation] - 1) {
        yoshi.state = Yoshi::RISING;
        setAnimation(yoshi, Yoshi::ANIMATION_HANG);
    }
}

void BalloonRacing::updateInGoal(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.y >> 12 != GOAL_STAND_Y) {
        yoshi.y += yoshi.velocity;
        yoshi.velocity += 0x100;
        return;
    }
    if (yoshi.animation == Yoshi::ANIMATION_HANG) {
        yoshi.y = GOAL_STAND_Y << 12;
        yoshi.velocity = 0;
        setAnimation(yoshi, Yoshi::ANIMATION_GOAL_FIRST);
    }
}

void BalloonRacing::updateRising(s32 player)
{
    if (!App::isSleeping()) {
        Microphone::update();
        blow = BlowDetector::detect();
    }
    moveYoshi(player);
    Yoshi& yoshi = yoshis[player];
    if (yoshi.y >> 12 > GOAL_Y >> 12)
        return;
    inGoal++;
    yoshi.y = GOAL_Y;
    yoshi.state = Yoshi::IN_GOAL;
    yoshi.velocity = -FX32(0.75);
    yoshi.goalTime = RACE_FRAMES - timer.framesLeft;
    yoshi.invincibleTimer = 0;
    setPoints(yoshi.goalTime);
    Sound::playGameSFX(Sound::SFX_VS_BAL_GOAL);
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        if (yoshi.showsBalloon[i])
            yoshi.burstFrames[i] = 1;
    }
}

void BalloonRacing::updateStanding(s32 player)
{
    if (state == COUNTDOWN)
        return;
    yoshis[player].state = Yoshi::RISING;
    yoshis[player].lift = 0;
}

void BalloonRacing::drawYoshi()
{
    const Yoshi& yoshi = yoshis[0];
    if (yoshi.invincibleTimer & 8)
        return;
    for (s32 i = 0; i < BALLOON_COUNT; i++) {
        if (yoshi.showsBalloon[i]) {
            drawPictureOnBoth(balloonPictures[yoshi.burstFrames[i] + 4], yoshi.balloonX[i] >> 12,
                              ((yoshi.balloonY[i] - layers[2].y) >> 12) - SCREENS_DISTANCE, OWN_PALETTE, OWN_PRIORITY);
        }
    }
    if (yoshi.visible) {
        drawPictureOnBoth(greenYoshiPictures[yoshiAnimationFrames[yoshi.animation][yoshi.animationFrame]], yoshi.x >> 12,
                          ((yoshi.y - layers[2].y) >> 12) - SCREENS_DISTANCE, OWN_PALETTE, OWN_PRIORITY);
    }
}

void BalloonRacing::updateYoshi()
{
    if (!yoshis[0].active)
        return;
    animateYoshi(0);
    (this->*yoshiFunctions[yoshis[0].state])(0);
    updateBalloons(0);
    checkFlyGuys(0);
    updatePropellerSound(0);
}

void BalloonRacing::startYoshi()
{
    Yoshi& yoshi = yoshis[0];
    yoshi.active = true;
    yoshi.state = Yoshi::STANDING;
    yoshi.x = FX32(128);
    yoshi.y = GROUND_Y;
    yoshi.visible = true;
    setAnimation(yoshi, Yoshi::ANIMATION_STAND);
    yoshi.invincibleTimer = 0;
    yoshi.goalTime = 0;
    yoshi.propellerSound = 0;
}

void BalloonRacing::clearYoshi()
{
    Yoshi& yoshi = yoshis[0];
    yoshi.x = 0;
    yoshi.y = 0;
    yoshi.active = false;
    yoshi.visible = false;
    for (s32 i = 0; i < 3; i++) {
        yoshi.balloons[i] = false;
        yoshi.showsBalloon[i] = false;
    }
}

}
