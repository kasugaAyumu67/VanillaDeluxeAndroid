// ov129
#include "Minigame/Games/VersusSnowballSlalom.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Games/SnowballSlam.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

// The files of the game's archives
#define FILE_BG3_MAP 0xDF00
#define FILE_BG_TILES 0xDF01
#define FILE_BG_PALETTE 0xDF02
#define FILE_SPRITE_TILES 0xE904
#define FILE_SPRITE_PALETTE 0xE905

#define SCREEN_GAP 80
#define LOWER_SCREEN_Y (192 + SCREEN_GAP)       // from the top of the upper screen
#define VIEW_HEIGHT (LOWER_SCREEN_Y + 192)
#define BALL_SCREEN_Y 400                       // where the ball stays on its way up

#define START_Y 12224
#define GOAL_Y 400
#define TIME_LIMIT 3600                         // frames
#define COUNTDOWN_FRAMES 241
#define NAME_TIME 120

#define BUMP_TIME 10
#define SPIN_TIME 60                            // of a ball that is too late, before it melts
#define RACE_OVER_TIME 90

#define ANIMATION_FRAMES 32

void VersusSnowballSlalom::playDistantSFX(s32 sfxID, const Vec2& place)
{
    Vec2 distance = snowballs[Net::localAid]->position.sub(place);
    distance.x = 0;
    s32 volume = 127 - distance.length() / FX32(4);
    if (volume > 0)
        Sound::playSFXAt(sfxID, place.x, volume);
}

// The cameras are far away and have a narrow view, so that a unit is a pixel of the screen.
void VersusSnowballSlalom::updateCameras()
{
    fx32 distance = FX_Div(FX32(192), FX_Sin(0x400));
    lowerCamera->target.x = 0;
    lowerCamera->target.y = -FX32(96);
    lowerCamera->target.z = 0;
    lowerCamera->position.x = 0;
    lowerCamera->position.y = 0;
    lowerCamera->position.z = distance;
    lowerCamera->halfFieldOfView = 0x200;
    upperCamera->target.x = 0;
    upperCamera->target.y = FX32(LOWER_SCREEN_Y - 96);
    upperCamera->target.z = 0;
    upperCamera->position.x = 0;
    upperCamera->position.y = 0;
    upperCamera->position.z = distance;
    upperCamera->halfFieldOfView = 0x200;
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL)
            snowballs[i]->updateMatrix();
    }
}

// How large a ball is for the others.
static inline fx32 getBumpArea(fx32 radius)
{
    fx32 size = radius * 5 / 4;
    return FX_Mul(size, size);
}

// Two balls that meet exchange their speeds in the direction from one to the other. The larger one pushes harder, and the
// upper one always gets a kick up and to the side.
void VersusSnowballSlalom::collideSnowballs()
{
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL && snowballs[i]->bumpTimer > 0)
            snowballs[i]->bumpTimer--;
    }
    for (s32 a = 0; a < 4; a++) {
        if (!(Net::consoleStates[a] & Net::CONSOLE_PAIRED) || snowballs[a]->bumpTimer > 0 || snowballs[a]->arrived)
            continue;
        fx32 areaA = getBumpArea(snowballs[a]->radius);
        for (s32 b = a + 1; b < 4; b++) {
            if (!(Net::consoleStates[b] & Net::CONSOLE_PAIRED) || snowballs[b]->bumpTimer > 0 || snowballs[b]->arrived)
                continue;
            fx32 areaB = getBumpArea(snowballs[b]->radius);
            Vec2 distance(snowballs[a]->position.x - snowballs[b]->position.x,
                          snowballs[a]->position.y - snowballs[b]->position.y);
            if (distance.magnitudeSquared() >= areaA + areaB)
                continue;

            Vec2 velocityA(snowballs[a]->velocity.x, snowballs[a]->velocity.y);
            Vec2 velocityB(snowballs[b]->velocity.x, snowballs[b]->velocity.y);
            fx32 speedA = velocityA.length();
            fx32 speedB = velocityB.length();
            if (!velocityA.normalizeSafe()) {
                velocityA.x = 0;
                velocityA.y = 0;
            } else {
                velocityA *= FX_Div(areaA, areaB);
                velocityA *= speedA;
            }
            if (!velocityB.normalizeSafe()) {
                velocityB.x = 0;
                velocityB.y = 0;
            } else {
                velocityB *= FX_Div(areaB, areaA);
                velocityB *= speedB;
            }

            s16 angle = Math::atan2(distance.y, distance.x);
            velocityA.applyRot(-angle);
            velocityB.applyRot(-angle);
            fx32 x = velocityA.x;
            velocityA.x = velocityB.x;
            velocityB.x = x;
            velocityA.applyRot(angle);
            velocityB.applyRot(angle);
            if (distance.normalizeSafe()) {
                distance *= FX32(0.5);
                velocityA.x += distance.x;
                velocityA.y += distance.y;
                velocityB.x -= distance.x;
                velocityB.y -= distance.y;
            }
            if (snowballs[a]->position.y < snowballs[b]->position.y) {
                if (snowballs[a]->position.x < snowballs[b]->position.x)
                    velocityA.x -= FX32(1);
                else
                    velocityA.x += FX32(1);
                velocityB.y -= FX32(1);
            } else {
                if (snowballs[b]->position.x < snowballs[a]->position.x)
                    velocityB.x -= FX32(1);
                else
                    velocityB.x += FX32(1);
                velocityA.y -= FX32(1);
            }
            snowballs[a]->velocity.x = velocityA.x;
            snowballs[a]->velocity.y = velocityA.y;
            snowballs[a]->bumpTimer = BUMP_TIME;
            snowballs[b]->velocity.x = velocityB.x;
            snowballs[b]->velocity.y = velocityB.y;
            snowballs[b]->bumpTimer = BUMP_TIME;
            snowballs[a]->loseSnow(speedB, snowballs[a]->position);
            snowballs[b]->loseSnow(speedA, snowballs[b]->position);
        }
    }
}

// Both screens get their pictures from the main engine, by turns: so its backgrounds go to the one whose turn it is. The
// upper screen's half of BG2 is the left one, x 0.
inline void VersusSnowballSlalom::scrollBackgrounds()
{
    if (screen3D == 0) {
        setBG2Offset(256, (getScroll().y >> 12) + LOWER_SCREEN_Y);
        setBG3Offset(0, (getScroll().y >> 12) + LOWER_SCREEN_Y);
        G2_SetBG2Offset(256, (getScroll().y >> 12) + LOWER_SCREEN_Y);
        G2_SetBG3Offset(0, (getScroll().y >> 12) + LOWER_SCREEN_Y);
    } else {
        setBG2Offset(0, getScroll().y >> 12);
        setBG3Offset(0, getScroll().y >> 12);
        G2_SetBG2Offset(0, getScroll().y >> 12);
        G2_SetBG3Offset(0, getScroll().y >> 12);
    }
}

void VersusSnowballSlalom::reset()
{
    startY = START_Y;
    goalY = GOAL_Y;
    length = COURSE_LENGTH;
    GX_SetDispSelect(false);
    onLowerScreen = true;
    setScreenGap(SCREEN_GAP);
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL) {
            snowballs[i]->reset();
            arrived[i] = false;
            times[i] = 0;
            scroll[i].x = 0;
            scroll[i].y = snowballs[i]->position.y - FX32(BALL_SCREEN_Y);
            nameTimers[i] = 0;
        }
    }
    timeLeft = TIME_LIMIT;
    scrollBackgrounds();
    updateCameras();
    clockTimer = TIME_LIMIT;
    state = COUNTDOWN;
    startFlakes();
    countdown = COUNTDOWN_FRAMES;
    endTimer = 0;
    animationTimer = 0;
    blinkTimer = 0;
    timeShownTimer = 0;
    arrivedCount = 0;
    for (s32 i = 0; i < 4; i++)
        ranks[i] = i;
}

// Where a ball is on the bar beside the course.
inline void VersusSnowballSlalom::drawBarMarker(s32 player)
{
    drawPictureOnBoth(snowballPicture, 240,
                      ((snowballs[player]->position.y >> 12) - goalY) * 124 / (startY - goalY) + 34, OWN_PALETTE, 0);
    drawPictureOnBoth(barArrows[player], 228,
                      ((snowballs[player]->position.y >> 12) - goalY) * 124 / (startY - goalY) + 34, OWN_PALETTE, 0);
}

inline void VersusSnowballSlalom::drawOwnName()
{
    s32 player = Net::localAid;
    if (snowballs[player] == NULL)
        return;
    if ((blinkTimer >= 30 && state == COUNTDOWN) || state == RACE) {
        drawPlayerName(player, (snowballs[player]->position.x - scroll[player].x) >> 12,
                       ((snowballs[player]->position.y + snowballs[player]->radius - scroll[player].y) >> 12)
                       - LOWER_SCREEN_Y + 24, ON_BOTH, OWN_PRIORITY);
        player = Net::localAid;
        drawPictureOnBoth(snowballNameArrows[player], (snowballs[player]->position.x - scroll[player].x) >> 12,
                          ((snowballs[player]->position.y + snowballs[player]->radius - scroll[player].y) >> 12)
                          - LOWER_SCREEN_Y + 16, OWN_PALETTE, 0);
    }
    drawBarMarker(Net::localAid);
}

inline void VersusSnowballSlalom::drawOtherNames()
{
    for (s32 i = 0; i < 4; i++) {
        if (i == Net::localAid || snowballs[i] == NULL)
            continue;
        if (state == COUNTDOWN || nameTimers[i] > 0) {
            drawPlayerName(i, (snowballs[i]->position.x - getScroll().x) >> 12,
                           ((snowballs[i]->position.y - snowballs[i]->radius - getScroll().y) >> 12)
                           - LOWER_SCREEN_Y - 8, ON_BOTH, OWN_PRIORITY);
        }
        drawBarMarker(i);
    }
}

inline void VersusSnowballSlalom::drawObstacles()
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacleActive[i] != true || obstacles[i].y < getScroll().y - FX32(32)
            || obstacles[i].y >= getScroll().y + FX32(416) + FX32(getScreenGap()))
            continue;
        s32 x = (obstacles[i].x - getScroll().x) >> 12;
        s32 y = ((obstacles[i].y - getScroll().y) >> 12) - LOWER_SCREEN_Y;
        if (obstacleKinds[i] == PENGUIN) {
            s32 frame = animationTimer / 4 & 7;
            if (obstacleHit[i] == true)
                frame += 8;
            drawPictureOnBoth(penguinPictures[frame], x, y, OWN_PALETTE, OWN_PRIORITY);
        } else if (obstacleKinds[i] == SNOWMAN)
            snowmen[i].draw(x, y);
        else
            drawPictureOnBoth(rockPicture, x, y, OWN_PALETTE, 2);
    }
}

inline void VersusSnowballSlalom::drawDecorations()
{
    for (s32 i = 0; i < MAX_DECORATIONS; i++) {
        if (decorationActive[i] != true || decorations[i].y < getScroll().y - FX32(64)
            || decorations[i].y >= getScroll().y + FX32(448) + FX32(getScreenGap()))
            continue;
        s32 x = (decorations[i].x - getScroll().x) >> 12;
        s32 y = ((decorations[i].y - getScroll().y) >> 12) - LOWER_SCREEN_Y;
        switch (decorationKinds[i]) {
        case TREE:
        case TREE + 1:
        case TREE + 2:
            drawPictureOnBoth(treePicture, x, y, OWN_PALETTE, 1);
            break;
        case STANDING_SNOWMAN:                          // each side waves with the other hand
            drawPictureOnBoth(snowmanPictures[decorations[i].x < FX32(128) ? 1 : 0], x, y, OWN_PALETTE, 1);
            break;
        }
    }
}

// Comes down to the lower screen when ten seconds are left.
inline void VersusSnowballSlalom::drawTimeLeft()
{
    s32 seconds = timeLeft / 60;
    s32 hundredths = timeLeft % 60 * 100 / 60;
    s32 y;
    if (clockTimer < 600)
        y = 12;
    else if (clockTimer >= 630)
        y = 12 - LOWER_SCREEN_Y;
    else
        y = 12 + (600 - clockTimer) * LOWER_SCREEN_Y / 30;
    drawNumber(132, y, seconds, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
    drawNumber(156, y, hundredths / 10, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
    s32 digit = hundredths % 10;                        // 60 frames never give some of them; others take their place
    if (digit == 5 || digit == 0)
        drawNumber(172, y, digit, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
    else
        drawNumber(172, y, digit + 1, ON_BOTH, OWN_PRIORITY, RIGHT_ALIGNED, YELLOW_DIGITS);
    drawSpriteOnBoth(pictures[TIME], 92, y, NULL);
    drawSpriteOnBoth(pictures[YELLOW_SECOND], 144, y, NULL);
}

s32 VersusSnowballSlalom::onRender()
{
    ranking.draw();
    animationTimer++;
    if (animationTimer >= ANIMATION_FRAMES)
        animationTimer = 0;
    blinkTimer++;
    if (blinkTimer >= 60)
        blinkTimer = 0;

    if (state == RACE && snowballs[Net::localAid] != NULL && !snowballs[Net::localAid]->arrived)
        drawPictureOnLower(rankPictures[ranks[Net::localAid]], 32, 32, OWN_PALETTE, 0);
    drawOwnName();
    drawOtherNames();
    drawPictureOnBoth(courseBarPicture, 240, 96, OWN_PALETTE, 0);

    Vec3 light(0, 0, -0xFF8);
    light.applyRotYZ(-0x2000);
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightColor(0, 0x7FFF);
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL)
            snowballs[i]->draw();
    }

    drawCourse();
    drawObstacles();
    drawDecorations();
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL) {
            drawPictureOnBoth(boardPicture, (snowballs[i]->start.x - getScroll().x) >> 12,
                              ((snowballs[i]->start.y - getScroll().y) >> 12) - LOWER_SCREEN_Y, OWN_PALETTE, 2);
        }
    }

    if (countdown <= 240 && countdown > 60) {
        s32 number = countdown / 60;
        if (number >= 4)
            number = 3;
        drawLargeNumber(128, 96, number, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0, YELLOW_DIGITS);
    } else if (state == RACE || state == GOAL || (state == ROLL_ON && timeShownTimer > 0)
               || (state == RACE_OVER && endTimer <= SPIN_TIME))
        drawTimeLeft();
    drawFlakes();
    return true;
}

// Who has arrived is in front, by time; then the highest.
void VersusSnowballSlalom::updateRanks()
{
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL && snowballs[i]->arrived) {
            s32 rank = 0;
            count++;
            for (s32 k = 0; k < 4; k++) {
                if (snowballs[k] != NULL && snowballs[k]->arrived && times[i] > times[k])
                    rank++;
            }
            ranks[i] = rank;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL && !snowballs[i]->arrived) {
            s32 rank = count;
            for (s32 k = 0; k < 4; k++) {
                if (snowballs[k] != NULL && !snowballs[k]->arrived
                    && snowballs[i]->position.y > snowballs[k]->position.y)
                    rank++;
            }
            ranks[i] = rank;
        }
    }
}

s32 VersusSnowballSlalom::getRank(s32 player)
{
    return ranks[player];
}

bool VersusSnowballSlalom::isDraw()
{
    for (s32 i = 0; i < 4; i++) {
        if ((Net::consoleStates[i] & Net::CONSOLE_PAIRED) && ranks[i] > 0)
            return false;
    }
    return true;
}

inline void VersusSnowballSlalom::updateCountdown()
{
    countdown--;
    if (countdown == 60) {
        state = RACE;
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else if (countdown == 120 || countdown == 180 || countdown == 240)
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
}

// Every second in the last ten.
inline void VersusSnowballSlalom::updateClock()
{
    timeLeft--;
    if (timeLeft <= 0) {
        state = RACE_OVER;
        Sound::lowerMusic();
    }
    if (timeLeft % 60 == 0 && timeLeft >= 0) {
        if (timeLeft == 0)
            Sound::playSFX(Sound::SFX_VS_TIMEUP_A);
        else if (timeLeft <= 180)
            Sound::playSFX(Sound::SFX_VS_COUNT_A0);
        else if (timeLeft <= 360)
            Sound::playSFX(Sound::SFX_VS_COUNT_A1);
        else if (timeLeft <= 600)
            Sound::playSFX(Sound::SFX_VS_COUNT_A2);
    }
    if (clockTimer > 0)
        clockTimer--;
}

inline void VersusSnowballSlalom::updateArrivals()
{
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] == NULL)
            continue;
        snowballs[i]->steer();
        if (arrived[i] == true)
            continue;
        times[i]++;
        if (snowballs[i]->position.y - snowballs[i]->radius < FX32(goalY) + FX32(BLOCK_SIZE)) {
            snowballs[i]->arrived = true;
            arrived[i] = true;
            if (i == Net::localAid)
                showBanner(Banner::GOAL, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
            Sound::playGameSFX(Sound::SFX_MGH_SB_GOAL);
            arrivedCount++;
            if (state != RACE_OVER && arrivedCount >= Net::connectedConsoleCount) {
                Sound::lowerMusic();
                state = RACE_OVER;
            }
        }
    }
}

inline void VersusSnowballSlalom::followBalls(const fx32* lastScrollY)
{
    fx32 lowest = length * FX32(BLOCK_SIZE) - FX32(VIEW_HEIGHT);
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] == NULL)
            continue;
        scroll[i].y = snowballs[i]->position.y - FX32(BALL_SCREEN_Y);
        if (scroll[i].y > lastScrollY[i])
            scroll[i].y = lastScrollY[i];
        if (scroll[i].y < 0)
            scroll[i].y = 0;
        if (scroll[i].y >= lowest)
            scroll[i].y = lowest;
    }
}

inline void VersusSnowballSlalom::updateRace()
{
    if (countdown > 0) {
        countdown--;
        if (countdown == 0)
            removeBanners(Banner::START);
    }
    updateClock();
    updateArrivals();
    onLowerScreen = snowballs[Net::localAid]->position.y >= FX32(232);
}

// The names of those who have just overtaken this console's player.
inline void VersusSnowballSlalom::showOvertakers()
{
    s32 player = Net::localAid;
    for (s32 i = 0; i < 4; i++) {
        if (i != player && snowballs[i] != NULL && snowballs[player]->position.y > snowballs[i]->position.y
            && snowballs[player]->lastPosition.y <= snowballs[i]->lastPosition.y && nameTimers[i] < NAME_TIME)
            nameTimers[i] = NAME_TIME;
    }
}

// Who has arrived rolls up to the end. The balls of the others spin faster and faster on the spot, then they melt and burst.
inline void VersusSnowballSlalom::updateRaceOver()
{
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] == NULL)
            continue;
        if (arrived[i] == true) {
            snowballs[i]->collide();
            snowballs[i]->slowDown();
            snowballs[i]->position.x += snowballs[i]->velocity.x;
            snowballs[i]->position.y += snowballs[i]->velocity.y;
            onLowerScreen = snowballs[Net::localAid]->position.y >= FX32(232);
        } else if (endTimer < SPIN_TIME) {
            snowballs[i]->speedUp();
        } else if (snowballs[i]->radius > 0) {
            snowballs[i]->radius -= FX32(1);
            if (snowballs[i]->radius <= 0) {
                snowballs[i]->radius = 0;
                throwSnow(snowballs[i]->position.x, snowballs[i]->position.y, FX32(32));
                Sound::playSFXAt(Sound::SFX_MGM_SB_OVER, snowballs[i]->position.x);
            }
        }
        snowballs[i]->roll();
    }
}

inline bool VersusSnowballSlalom::areAllMelted()
{
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL && !arrived[i] && snowballs[i]->radius > 0)
            return false;
    }
    return true;
}

// Like updateRanks(), but players with the same time or height all get the best place.
inline void VersusSnowballSlalom::rankAll()
{
    for (s32 i = 0; i < 4; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        s32 rank = 0;
        if (snowballs[i]->arrived) {
            for (s32 k = 0; k < 4; k++) {
                if ((Net::consoleStates[k] & Net::CONSOLE_PAIRED) && snowballs[k]->arrived && times[k] < times[i])
                    rank++;
            }
        } else {
            for (s32 k = 0; k < 4; k++) {
                if (!(Net::consoleStates[k] & Net::CONSOLE_PAIRED))
                    continue;
                if (snowballs[k]->arrived)
                    rank++;
                else if (snowballs[k]->position.y < snowballs[i]->position.y)
                    rank++;
            }
        }
        ranks[i] = rank;
    }
}

// With the time, or for those who haven't arrived with how far they have come.
inline void VersusSnowballSlalom::showRanking()
{
    for (s32 i = 0; i < 4; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (snowballs[i]->arrived) {
            ranking.setPlace((s16)ranks[i], i);
            ranking.setScore(i, (s16)times[i]);
        } else {
            s32 meters = (startY - (snowballs[i]->position.y >> 12)) / 8;
            if (meters < 0)
                meters = 0;
            ranking.setPlace((s16)ranks[i], i);
            ranking.lines[i].meters = meters;
            ranking.lines[i].showsMeters = true;
        }
    }
    removeBanners(Banner::GOAL);
    ranking.start();
    state = RANKING;
}

s32 VersusSnowballSlalom::onUpdate()
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++)
        snowmen[i].update();
    ranking.update();
    fx32 lastScrollY[4];
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL) {
            lastScrollY[i] = scroll[i].y;
            snowballs[i]->saveLast();
            if (nameTimers[i] > 0)
                nameTimers[i]--;
        }
    }

    switch (state) {
    case COUNTDOWN:
        updateCountdown();
        break;
    case RACE:
        updateRace();
        followBalls(lastScrollY);
        for (s32 i = 0; i < 4; i++) {
            if (snowballs[i] != NULL)
                snowballs[i]->roll();
        }
        showOvertakers();
        break;
    case RACE_OVER:
        updateRaceOver();
        followBalls(lastScrollY);
        if (endTimer < SPIN_TIME || areAllMelted())
            endTimer++;
        if (endTimer >= RACE_OVER_TIME) {
            rankAll();
            showRanking();
        }
        break;
    case RANKING:
        if (ranking.done) {
            VersusEndSequence::setSide(ON_UPPER);
            if (isDraw())
                startEndSequence(VersusEndSequence::DRAW);
            else
                startEndSequence(VersusEndSequence::FIRST_ABOVE + getRank(Net::localAid));
            state = DONE;
        }
        break;
    }

    collideSnowballs();
    updateFlakes();
    updateCameras();
    updateRanks();
    return true;
}

bool VersusSnowballSlalom::commitFrame()
{
    if (!isPaused())
        scrollBackgrounds();
    return VersusGameDouble3D::commitFrame();
}

bool VersusSnowballSlalom::onVBlank()
{
    if (!VersusGameDouble3D::onVBlank())
        return false;
    copyMap();
    return true;
}

bool VersusSnowballSlalom::beginFrame()
{
    return VersusGameDouble3D::beginFrame();
}

s32 VersusSnowballSlalom::onDestroy()
{
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL) {
            delete snowballs[i];
            snowballs[i] = NULL;
        }
    }
    return true;
}

void VersusSnowballSlalom::restart(s32 step)
{
    reset();
}

s32 VersusSnowballSlalom::onCreate()
{
    Game::setFrameLength(1);
    GX_SetDispSelect(false);
    onLowerScreen = true;

    G2_SetBG2Control(GX_BGCNT(1, 0, 0x12, 5, 0));
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x16, 5, 0));
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(3);
    FS::loadFileLZ77(FILE_BG_TILES, (u8*)G2_GetBG2CharPtr() + 0x4000);
    FS::loadFileLZ77(FILE_BG3_MAP, G2_GetBG3ScrPtr());
    loadPaletteFlushed(FILE_BG_PALETTE, GX_LoadBGPltt, 0x100, 0x100);
    void* tiles = FS::loadExtFile(FILE_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    FS::unloadFile(tiles);
    loadPaletteFlushed(FILE_SPRITE_PALETTE, GX_LoadOBJPltt, 0, GAME_SPRITE_PALETTE_SIZE);

    G2_SetBG0Priority(1);
    G3X_SetFog(false, false, 2, 0x1000);
    G3X_AlphaBlend(true);
    G2_SetBG0Priority(1);
    for (s32 i = 0; i < 4; i++)
        snowballs[i] = NULL;
    for (s32 i = 0; i < 4; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            snowballs[i] = new Snowball(this, i);
    }
    for (s32 i = 0; i < 4; i++) {
        if (snowballs[i] != NULL)
            snowballs[i]->create();
    }
    ranking.init();
    ranking.setupTimes();
    reset();
    buildCourse();
    drawCourse();
    copyMap();
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    return true;
}

VersusSnowballSlalom::~VersusSnowballSlalom()
{
}

VersusSnowballSlalom::VersusSnowballSlalom()
{
}

Object* VersusSnowballSlalom::create()
{
    return new VersusSnowballSlalom;
}

static const u32 versusSlalomArchives[] = {
    FS::Archive::ARCHIVE_SNOWBALL, FS::Archive::ARCHIVE_VS_SNOWBALL, FS::Archive::ARCHIVE_END
};

GameProfile versusSnowballSlalomProfile = {
    VersusSnowballSlalom::create, SCENE_VS_SNOWBALL_SLALOM, SCENE_VS_SNOWBALL_SLALOM, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINISNOW2, versusSlalomArchives
};

}
