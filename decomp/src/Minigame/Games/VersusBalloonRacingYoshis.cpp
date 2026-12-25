// ov129
#include "Minigame/Games/VersusBalloonRacing.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/BlowDetector.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "System/App.hpp"

// Balloon Racing's Yoshis and their balloons.
namespace Minigame {

#define GOAL_Y FX32(64)
#define GOAL_STAND_Y 69                         // where they come down again, in pixels
#define SCREENS_DISTANCE 224                    // see VersusBalloonRacing.cpp

#define MAX_LIFT_SPEED FX32(1.875)
#define LIFT 0x2C                               // for each step of the strength that the microphone tells
#define SINK_SPEED FX32(0.125)

#define HIT_FRAMES 192                          // invincible,
#define HIT_DISTANCE 40                         // or until it is so far away
#define ANIMATION_STAYS 0xFF                    // instead of a time; there is none

const VersusBalloonRacing::BalloonFunction VersusBalloonRacing::balloonFunctions[] = {
    &VersusBalloonRacing::updateNew,
    &VersusBalloonRacing::updateHanging,
    &VersusBalloonRacing::updateBlown
};

const VersusBalloonRacing::PlayerFunction VersusBalloonRacing::yoshiFunctions[] = {
    &VersusBalloonRacing::updateStanding,
    &VersusBalloonRacing::updateRising,
    &VersusBalloonRacing::updateInGoal,
    &VersusBalloonRacing::updateHit,
    &VersusBalloonRacing::updateFalling,
    &VersusBalloonRacing::updateCrashed
};

// By Yoshi::Animation: for each picture its number in redYoshiPictures and so on, and how long it is shown.
static const u8 versusStandFrames[] = { 0, 1, 2, 1 };
static const u8 versusHangFrames[] = { 3, 4, 5 };
static const u8 versusHitFrames[] = { 6, 7, 8, 7, 8, 7, 8, 7, 6 };
static const u8 versusFallFrames[] = { 6, 7, 9, 10 };
static const u8 versusGoalFrames[] = { 26, 27, 28, 15 };
static const u8 versusGoalFirstFrames[] = { 18, 19, 20, 21, 22, 23, 24, 25 };
static const u8 versusSitFrames[] = { 17, 15, 17, 15 };
static const u8 versusCrashFrames[] = { 11, 12, 13, 14, 15, 16, 15 };

static const u8 versusStandTimes[] = { 12, 12, 12, 12 };
static const u8 versusHangTimes[] = { 120, 4, 4 };
static const u8 versusHitTimes[] = { 4, 3, 3, 3, 3, 3, 3, 3, 4 };
static const u8 versusFallTimes[] = { 4, 4, 5, 5 };
static const u8 versusGoalTimes[] = { 9, 6, 4, 120 };
static const u8 versusGoalFirstTimes[] = { 6, 1, 2, 5, 13, 2, 4, 8 };
static const u8 versusSitTimes[] = { 200, 8, 10, 8 };
static const u8 versusCrashTimes[] = { 2, 4, 6, 6, 4, 4, 120 };

static const u8 versusYoshiAnimationLengths[VersusBalloonRacing::Yoshi::ANIMATION_COUNT] = { 4, 3, 9, 4, 4, 8, 4, 7 };
static const u8* const versusYoshiAnimationFrames[VersusBalloonRacing::Yoshi::ANIMATION_COUNT] = {
    versusStandFrames, versusHangFrames, versusHitFrames, versusFallFrames, versusGoalFrames,
    versusGoalFirstFrames, versusSitFrames, versusCrashFrames
};
static const u8* const versusYoshiAnimationTimes[VersusBalloonRacing::Yoshi::ANIMATION_COUNT] = {
    versusStandTimes, versusHangTimes, versusHitTimes, versusFallTimes, versusGoalTimes,
    versusGoalFirstTimes, versusSitTimes, versusCrashTimes
};

// Where the balloons hang, in pixels from the Yoshi, for one, two and three of them.
static const s32 versusOneBalloonX[] = { 0 };
static const s32 versusTwoBalloonsX[] = { -8, 8 };
static const s32 versusThreeBalloonsX[] = { -12, 0, 12 };
static const s32* const versusBalloonPlacesX[] = {
    versusOneBalloonX, versusOneBalloonX, versusTwoBalloonsX, versusThreeBalloonsX
};

static const s32 versusOneBalloonY[] = { -28 };
static const s32 versusTwoBalloonsY[] = { -28, -28 };
static const s32 versusThreeBalloonsY[] = { -28, -30, -28 };
static const s32* const versusBalloonPlacesY[] = {
    versusOneBalloonY, versusOneBalloonY, versusTwoBalloonsY, versusThreeBalloonsY
};

static inline bool isPaired(s32 player) { return Net::consoleStates[player] & Net::CONSOLE_PAIRED; }

// ---------------------------------------------------------------- the balloons

// Where a balloon is on the course.
inline void VersusBalloonRacing::placeBalloon(Yoshi& yoshi, s32 balloon)
{
    yoshi.balloonX[balloon] = yoshi.x + yoshi.offsetX[balloon];
    yoshi.balloonY[balloon] = yoshi.y + yoshi.offsetY[balloon];
}

// After a blow a balloon is pulled down, stays there for a moment, and then goes up, down and up again.
void VersusBalloonRacing::updateBlown(s32 player, s32 balloon)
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
            s32 blow = yoshi.blows[balloon];
            yoshi.targetY[balloon] = (getBalloonY(player, balloon) - (blow >> 2)) << 12;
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
                s32 blow = yoshi.blows[balloon];
                yoshi.bounceSteps[balloon]++;
                yoshi.offsetY[balloon] = yoshi.targetY[balloon];
                yoshi.targetY[balloon] = (getBalloonY(player, balloon) + blow) << 12;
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
            s32 blow = yoshi.blows[balloon];
            s32 x = getBalloonX(player, balloon);
            if (x != 0) {
                yoshi.swayX[balloon] = blow * FX32(0.75);
                if (yoshi.swayX[balloon] >= FX32(12))
                    yoshi.swayX[balloon] = FX32(12);
                if (x > 0)
                    yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) - yoshi.swayX[balloon];
                else
                    yoshi.targetX[balloon] = (getBalloonX(player, balloon) << 12) + yoshi.swayX[balloon];
            } else {                            // the only one swings up and down
                yoshi.swayY[balloon] = blow * FX32(0.75);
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

void VersusBalloonRacing::updateHanging(s32 player, s32 balloon)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.blowStep == BLOW_BEGINS) {
        s32 blow = blowByte.read(player);
        yoshi.balloonStates[balloon] = BLOWN;
        yoshi.waits[balloon] = 0;
        yoshi.bounceSteps[balloon] = 0;
        yoshi.liftSpeed[balloon] = blow << 8;
        yoshi.swaySpeed[balloon] = 0x700;
        yoshi.targetY[balloon] = yoshi.offsetY[balloon] + (blow << 12);
        if (yoshi.targetY[balloon] >= 0)
            yoshi.targetY[balloon] = 0;
        if (yoshi.liftSpeed[balloon] < 0x400)
            yoshi.liftSpeed[balloon] = 0x400;
        yoshi.targetX[balloon] = getBalloonX(player, balloon) << 12;
        yoshi.targetX[balloon] = yoshi.targetX[balloon] >> 8;
        yoshi.blows[balloon] = blow;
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

void VersusBalloonRacing::updateNew(s32 player, s32 balloon)
{
    yoshis[player].balloonStates[balloon] = HANGING;
    placeBalloon(yoshis[player], balloon);
}

inline void VersusBalloonRacing::setAnimation(Yoshi& yoshi, s32 animation)
{
    yoshi.animation = animation;
    yoshi.animationFrame = 0;
    yoshi.animationTimer = 0;
}

void VersusBalloonRacing::burstBalloons(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    s32 count = 0;
    for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
        if (yoshi.balloons[i] && yoshi.burstFrames[i] == 0) {
            yoshi.burstFrames[i] = 1;
            yoshi.state = Yoshi::FALLING;
            yoshi.invincibleTimer = 0;
            yoshi.velocity = -FX32(1);
            setAnimation(yoshi, Yoshi::ANIMATION_FALL);
            count++;
        }
    }
    if (count != 0)
        Sound::playGameSFX(Sound::SFX_VS_BAL_BURST_LAST);
}

void VersusBalloonRacing::updateBurst(s32 player, s32 balloon)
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

void VersusBalloonRacing::updateBalloons(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    s32 movingCount = 0;
    for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
        if (yoshi.balloons[i] && yoshi.balloonStates[i] != HANGING)
            movingCount++;
    }
    s32 blow = blowByte.read(player);
    if (blow != 0 && yoshi.blowStep == BLOW_BEGINS)
        yoshi.blowStep++;
    if (movingCount == 0 && blow != 0 && yoshi.blowStep == NOT_BLOWN)
        yoshi.blowStep++;

    movingCount = 0;
    for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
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

void VersusBalloonRacing::startBalloons()
{
    for (s32 player = 0; player < 4; player++) {
        if (!isPaired(player))
            continue;
        Yoshi& yoshi = yoshis[player];
        yoshi.blowStep = NOT_BLOWN;
        for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
            yoshi.balloonStates[i] = NEW;
            yoshi.balloons[i] = true;
            yoshi.showsBalloon[i] = true;
        }
        for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
            yoshi.offsetX[i] = 0;
            yoshi.offsetY[i] = -FX32(16);
            yoshi.swayX[i] = 0;
            yoshi.swayY[i] = 0;
            placeBalloon(yoshi, i);
            yoshi.swaySpeed[i] = FX32(0.75);
        }
        setAnimation(yoshi, Yoshi::ANIMATION_HANG);
    }
}

inline s32 VersusBalloonRacing::countBalloons(s32 player)
{
    s32 count = 0;
    for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
        if (yoshis[player].balloons[i])
            count++;
    }
    return count;
}

inline s32 VersusBalloonRacing::getBalloonNumber(s32 player, s32 balloon, s32 count)
{
    s32 number = 0;
    for (s32 i = 0; i < count && i != balloon; i++) {
        if (yoshis[player].balloons[i])
            number++;
    }
    return number;
}

s32 VersusBalloonRacing::getBalloonY(s32 player, s32 balloon)
{
    s32 count = countBalloons(player);
    return versusBalloonPlacesY[count][getBalloonNumber(player, balloon, count)];
}

s32 VersusBalloonRacing::getBalloonX(s32 player, s32 balloon)
{
    s32 count = countBalloons(player);
    return versusBalloonPlacesX[count][getBalloonNumber(player, balloon, count)];
}

void VersusBalloonRacing::loseBalloon(s32 player)
{
    if (countBalloons(player) != 1) {
        Sound::playGameSFX(Sound::SFX_VS_BAL_BURST);
        return;
    }
    stopBlowPrompt();
    removeBanners(Banner::BLOW);
    Sound::playGameSFX(Sound::SFX_VS_BAL_BURST_LAST);
    Yoshi& yoshi = yoshis[player];
    yoshi.state = Yoshi::FALLING;
    yoshi.animation = Yoshi::ANIMATION_FALL;
    yoshi.velocity = -FX32(1);
    yoshi.invincibleTimer = 0;
}

// ---------------------------------------------------------------- the Yoshis

void VersusBalloonRacing::updatePropellerSound(s32 player)
{
    if (player != Net::localAid)
        return;
    Yoshi& yoshi = yoshis[player];
    s32 count = 0;
    fx32 nearest;
    for (s32 i = 0; i < RACING_FLY_GUY_COUNT; i++) {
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

void VersusBalloonRacing::checkFlyGuys(s32 player)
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
    for (s32 i = 0; i < RACING_FLY_GUY_COUNT; i++) {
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
            blowByte.write(0);
        yoshi.velocity = 0;
        yoshi.lift = 0;

        // The balloon on the Fly Guy's side bursts.
        s32 balloon = 0;
        if (x >= 4) {
            for (s32 k = 0; k < RACING_BALLOON_COUNT; k++) {
                if (yoshi.balloons[k]) {
                    balloon = k;
                    break;
                }
            }
        } else if (x <= -4) {
            for (s32 k = RACING_BALLOON_COUNT - 1; k >= 0; k--) {
                if (yoshi.balloons[k]) {
                    balloon = k;
                    break;
                }
            }
        } else if (yoshi.balloons[2]) {
            balloon = 1;
        } else {
            for (s32 k = 0; k < RACING_BALLOON_COUNT; k++) {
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

void VersusBalloonRacing::animateYoshi(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (versusYoshiAnimationTimes[yoshi.animation][yoshi.animationFrame] == ANIMATION_STAYS)
        return;
    yoshi.animationTimer++;
    if (yoshi.animationTimer < versusYoshiAnimationTimes[yoshi.animation][yoshi.animationFrame])
        return;
    yoshi.animationTimer = 0;
    yoshi.animationFrame++;
    if (yoshi.animationFrame < versusYoshiAnimationLengths[yoshi.animation])
        return;
    yoshi.animationFrame = 0;
    if (yoshi.animation == Yoshi::ANIMATION_FALL)
        yoshi.animationFrame = 2;
}

void VersusBalloonRacing::moveYoshi(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    yoshi.y += yoshi.velocity;
    s32 y = yoshi.y >> 12;
    if (y >= RACING_GROUND_Y >> 12) {
        yoshi.y = RACING_GROUND_Y;
        y = RACING_GROUND_Y >> 12;
    }
    s32 blow = blowByte.read(player);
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
    if (yoshi.velocity < 0) {
        yoshi.velocity += 124;
        if (yoshi.velocity > 0)
            yoshi.velocity = 0;
    } else {
        yoshi.velocity += 4;
    }
    if (yoshi.velocity >= SINK_SPEED) {
        yoshi.velocity = SINK_SPEED;
        if (y == RACING_GROUND_Y >> 12)
            yoshi.velocity >>= 1;
    }
}

void VersusBalloonRacing::updateCrashed(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.crashTimer == 0)
        return;
    yoshi.crashTimer--;
    if (yoshi.crashTimer == 0)
        setAnimation(yoshi, Yoshi::ANIMATION_SIT);
}

void VersusBalloonRacing::updateFalling(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    yoshi.y += yoshi.velocity;
    if (yoshi.velocity < FX32(3))
        yoshi.velocity += 0xC0;
    if (yoshi.y >> 12 < RACING_GROUND_Y >> 12)
        return;
    yoshi.y = RACING_GROUND_Y;
    yoshi.state = Yoshi::CRASHED;
    yoshi.invincibleTimer = 0;
    yoshi.crashTimer = 96;
    Sound::playGameSFX(Sound::SFX_VS_BAL_FALL);
    setAnimation(yoshi, Yoshi::ANIMATION_CRASH);
}

void VersusBalloonRacing::updateHit(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.animationFrame == versusYoshiAnimationLengths[yoshi.animation] - 1) {
        yoshi.state = Yoshi::RISING;
        setAnimation(yoshi, Yoshi::ANIMATION_HANG);
    }
}

void VersusBalloonRacing::updateInGoal(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (yoshi.y >> 12 != GOAL_STAND_Y) {
        yoshi.y += yoshi.velocity;
        yoshi.velocity += 0x100;
        return;
    }
    if (yoshi.animation == Yoshi::ANIMATION_GOAL && yoshi.animationFrame == 0 && yoshi.animationTimer == 0)
        yoshi.animation = Yoshi::ANIMATION_SIT;
    if (yoshi.animation == Yoshi::ANIMATION_HANG) {
        yoshi.y = GOAL_STAND_Y << 12;
        yoshi.velocity = 0;
        setAnimation(yoshi, places[player] != 0 ? Yoshi::ANIMATION_GOAL : Yoshi::ANIMATION_GOAL_FIRST);
    }
}

void VersusBalloonRacing::updateRising(s32 player)
{
    Yoshi& yoshi = yoshis[player];
    if (player == Net::localAid && !App::isSleeping()) {
        Microphone::update();
        blowByte.write(BlowDetector::detect());
    }
    moveYoshi(player);
    if (yoshi.y >> 12 > GOAL_Y >> 12)
        return;
    yoshi.y = GOAL_Y;
    yoshi.state = Yoshi::IN_GOAL;
    yoshi.velocity = -FX32(0.75);
    yoshi.goalTime = (timer.seconds + 1) * 60 - timer.frames;
    yoshi.invincibleTimer = 0;
    if (player == Net::localAid) {
        removeBanners(Banner::BLOW);
        showBanner(Banner::GOAL, 128, 96, ON_LOWER, -1, Banner::USUAL_MOTION);
        goalByte.write(1);
    }
}

void VersusBalloonRacing::updateStanding(s32 player)
{
    if (state == COUNTDOWN)
        return;
    yoshis[player].state = Yoshi::RISING;
    yoshis[player].lift = 0;
}

void VersusBalloonRacing::drawYoshis()
{
    for (s32 player = 0; player < 4; player++) {
        const Yoshi& yoshi = yoshis[player];
        if (yoshi.invincibleTimer & 8)
            continue;
        for (s32 i = 0; i < RACING_BALLOON_COUNT; i++) {
            if (yoshi.showsBalloon[i]) {
                drawPictureOnBoth(balloonPictures[yoshi.burstFrames[i] + player * 4], yoshi.balloonX[i] >> 12,
                                  ((yoshi.balloonY[i] - layers[2].y) >> 12) - SCREENS_DISTANCE, -1, -1);
            }
        }
        if (yoshi.visible) {
            s32 x = yoshi.x >> 12;
            s32 y = (yoshi.y - layers[2].y) >> 12;
            s32 frame = versusYoshiAnimationFrames[yoshi.animation][yoshi.animationFrame];
            const GXOamAttr* picture;
            if (player == 0)
                picture = redYoshiPictures[frame];
            else if (player == 1)
                picture = greenYoshiPictures[frame];
            else if (player == 2)
                picture = yellowYoshiPictures[frame];
            else
                picture = blueYoshiPictures[frame];
            drawPictureOnBoth(picture, x, y - SCREENS_DISTANCE, -1, -1);
        }
    }
}

void VersusBalloonRacing::updateYoshis()
{
    for (s32 i = 0; i < 4; i++) {
        if (yoshis[i].active) {
            animateYoshi(i);
            (this->*yoshiFunctions[yoshis[i].state])(i);
            updateBalloons(i);
            checkFlyGuys(i);
            updatePropellerSound(i);
        }
    }
}

void VersusBalloonRacing::startYoshis()
{
    struct Row {
        s32 x;                                  // of the first one, in pixels
        s32 distance;
    };
    // By the number of players.
    static const Row rows[5] = { { 0, 0 }, { 0, 0 }, { 80, 96 }, { 48, 80 }, { 32, 64 } };

    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (!isPaired(i))
            continue;
        Yoshi& yoshi = yoshis[i];
        const Row& row = rows[Net::connectedConsoleCount];
        yoshi.active = true;
        yoshi.x = count * row.distance + row.x;
        count++;
        yoshi.x <<= 12;
        yoshi.y = RACING_GROUND_Y;
        yoshi.visible = true;
        setAnimation(yoshi, Yoshi::ANIMATION_STAND);
        yoshi.invincibleTimer = 0;
        yoshi.goalTime = 0;
        yoshi.propellerSound = 0;
    }
}

void VersusBalloonRacing::clearYoshis()
{
    for (s32 i = 0; i < 4; i++) {
        yoshis[i].x = 0;
        yoshis[i].y = 0;
        yoshis[i].active = false;
        yoshis[i].visible = false;
        for (s32 k = 0; k < 3; k++) {
            yoshis[i].balloons[k] = false;
            yoshis[i].showsBalloon[k] = false;
        }
    }
}

}
