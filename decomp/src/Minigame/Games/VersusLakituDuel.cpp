// ov129
#include "Minigame/Games/VersusLakituDuel.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_WALL_TILES 0xE700          // this console's side
#define FILE_WALL_PALETTE 0xE701
#define FILE_WALL_SCREEN 0xE702
#define FILE_RIVER_SCREEN 0xE703
#define FILE_OTHER_WALL_TILES 0xE704    // the other side, upside down
#define FILE_OTHER_WALL_PALETTE 0xE705
#define FILE_OTHER_WALL_SCREEN 0xE706
#define FILE_OTHER_RIVER_SCREEN 0xE707
#define FILE_SPRITE_TILES 0xDD00        // those of Lakitu Launch
#define FILE_SPRITE_PALETTE 0xDD01

#define END_FRAMES 64
#define RELOAD_FRAMES 16

#define BLAST_STEPS 5
#define POPUP_FRAMES 48
#define POPUP_DIGIT_WIDTH 14

// The sling in pixels, as its own player sees it. The first player's place for the ball is a little lower than the point
// that it is shot through.
#define SLING_X 128
#define SLING_Y 64
#define BALL_Y FX32(72)
#define OTHER_BALL_Y FX32(-104)
#define LEFT_POST_X 108
#define RIGHT_POST_X 148
#define POST_Y 66
#define OTHER_POST_Y 126
#define BAND_COLOR 2
#define UPPER_SCREEN_Y (192 + DUEL_SCREEN_GAP)      // from the first player's y to the pixels of the upper screen

#define MIN_X 8                         // how far the ball can be pulled
#define MAX_X 248
#define MIN_Y 8
#define MAX_Y 184

#define SHOT_LENGTH 28                  // pulled less far, the ball goes back
#define LOUD_SHOT_LENGTH 64
#define MAX_SHOT_SPEED FX32(10)
#define SLOW_SHOT_SPEED FX32(3)
#define SMALLEST_SHOT_SCALE FX32(2)

static const u32 duelArchives[] = { 0x27, 0x1D, 0x2F };
GameProfile versusLakituDuelProfile = {
    VersusLakituDuel::create, SCENE_VS_LAKITU_LAUNCH_1_ON_1, SCENE_VS_LAKITU_LAUNCH_1_ON_1, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_BOMB, duelArchives
};

const VersusLakituDuel::Function VersusLakituDuel::shotFunctions[SHOT_STATE_COUNT] = {
    &VersusLakituDuel::updateShotWaiting, &VersusLakituDuel::updateShotPulled, &VersusLakituDuel::updateShotFlying,
    &VersusLakituDuel::removeShot
};

static const GXOamAttr duelShot1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 24, 3)
};

static const GXOamAttr duelShot0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 24, 7)
};

static const GXOamAttr* const duelShotPictures[DUEL_SLINGS] = {     // red and green
    duelShot0, duelShot1
};

// ---------------------------------------------------------------- the blast where a Lakitu was hit

void VersusLakituDuel::drawBlasts()
{
    for (s32 i = 0; i < DUEL_BLASTS; i++) {
        if (blasts[i].visible)
            draw(blastPictures[blasts[i].frame], blasts[i].x, blasts[i].y);
    }
}

// The points come at the end.
void VersusLakituDuel::updateBlasts()
{
    for (s32 i = 0; i < DUEL_BLASTS; i++) {
        Blast& blast = blasts[i];
        if (!blast.used)
            continue;
        blast.timer++;
        if (blast.timer < 6)
            continue;
        blast.timer = 0;
        blast.frame++;
        if (blast.frame < BLAST_STEPS)
            continue;
        blast.visible = false;
        blast.used = false;
        if (blast.points != 0) {
            VersusScoreboard::addPlayerScore(blast.player, (s16)blast.points);
            addPopup(blast.x, blast.y, blast.points, blast.player);
        }
    }
}

void VersusLakituDuel::addBlast(fx32 x, fx32 y, s32 player, s32 points)
{
    for (s32 i = 0; i < DUEL_BLASTS; i++) {
        Blast& blast = blasts[i];
        if (blast.used)
            continue;
        blast.x = x;
        blast.y = y;
        blast.used = true;
        blast.visible = true;
        blast.timer = 0;
        blast.frame = 0;
        blast.player = player;
        blast.points = points;
        break;
    }
}

void VersusLakituDuel::checkTimeUp()
{
    if (seconds != 0 || state != PLAY)
        return;
    state = TIME_UP;
    endTimer = END_FRAMES;
    MI_CpuClear16(G2_GetBG2CharPtr(), DUEL_BAND_SIZE);
    MI_CpuClear16(G2S_GetBG2CharPtr(), DUEL_BAND_SIZE);
    clearShots();
    scoreboard.startFall(FX32(192));
    Sound::lowerMusic();
}

// ---------------------------------------------------------------- points

void VersusLakituDuel::drawPopups()
{
    for (s32 i = 0; i < DUEL_POPUPS; i++) {
        const Popup& popup = popups[i];
        if (popup.timer == 0)
            continue;
        s32 number = popup.number;
        s32 x, y;
        getScreenPosition(popup.x, popup.y, x, y);
        s32 digitCount = 0;
        for (u32 rest = number; rest != 0; rest /= 10)
            digitCount++;

        // From the last digit on.
        s32 offset = (1 - digitCount) * -(POPUP_DIGIT_WIDTH / 2);
        while (number > 0) {
            s32 digit = number % 10;
            if (digit == 1)
                offset += 2;
            s32 digits;
            switch (popup.player) {
            case 0:
                digits = RED_DIGITS;
                break;
            case 1:
                digits = GREEN_DIGITS;
                break;
            case 2:
                digits = YELLOW_DIGITS;
                break;
            case 3:
                digits = BLUE_DIGITS;
                break;
            default:
                digits = WHITE_DIGITS;
                break;
            }
            drawSpriteOn(digitPictures[digit + digits], x + offset, y, ON_BOTH, 0);
            number /= 10;
            offset -= POPUP_DIGIT_WIDTH;
        }
    }
}

// Those for a star come in from the edge until they can be seen.
void VersusLakituDuel::updatePopups()
{
    for (s32 i = 0; i < DUEL_POPUPS; i++) {
        Popup& popup = popups[i];
        if (popup.timer == 0)
            continue;
        popup.timer--;
        if ((s16)popup.timer < 0)
            popup.timer = 0;
        if (popup.speed == 0)
            continue;
        if (popup.speed > 0)
            popup.speed += FX32(0.0625);
        else
            popup.speed -= FX32(0.0625);
        popup.y += popup.speed;
        s32 y = popup.y >> 12;
        if ((y > 0 && y <= 160) || (y >= DUEL_TURN_Y(160) && y < 0))
            popup.speed = 0;
    }
}

void VersusLakituDuel::addPopup(fx32 x, fx32 y, s32 number, u8 player)
{
    if (state == TIME_UP)
        return;
    for (s32 i = DUEL_POPUPS - 1; i >= 0; i--) {
        Popup& popup = popups[i];
        if (popup.timer != 0)
            continue;
        popup.x = x;
        popup.y = y;
        popup.timer = POPUP_FRAMES;
        popup.number = number;
        popup.player = player;
        if (number == DUEL_BONUS_POINTS) {
            if (y > 0)
                popup.speed = -FX32(0.25);
            else
                popup.speed = FX32(0.25);
        } else {
            popup.speed = 0;
        }
        break;
    }
}

// ---------------------------------------------------------------- the slings

void VersusLakituDuel::checkSling(s32 player)
{
    if (loadedShots[player] == 0)
        return;
    const Shot& shot = shots[loadedShots[player] - 1];
    s32 distanceX = SLING_X - (shot.x >> 12);
    s32 distanceY;
    if (player == 0)
        distanceY = SLING_Y - (shot.y >> 12);
    else
        distanceY = DUEL_TURN_Y(SLING_Y) - (shot.y >> 12);
    bool atSling = distanceX >= -6 && distanceX <= 6 && distanceY >= -6 && distanceY <= 6;
    if ((atSling || shot.collided) && shot.state == SHOT_FLIES) {
        loadedShots[player] = 0;
        clearBand(player);
    }
}

// 2 x 2 pixels; x and y are the screen's own.
void VersusLakituDuel::drawBandDot(s32 x, s32 y, s32 color, s32 player)
{
    for (s32 i = 0; i < 2; i++) {
        s32 dotY = y - 1 + i;
        for (s32 j = 0; j < 2; j++) {
            s32 dotX = x - 1 + j;
            u8* tiles = (u8*)getBandTiles((Net::localAid & 1) ? player != 0 : player == 0);
            u32* row = (u32*)(tiles + ((dotX >> 3) + (dotY >> 3) * 32) * 32) + (dotY & 7);
            *row |= color << ((dotX & 7) << 2);
        }
    }
}

void VersusLakituDuel::drawBandOf(s32 index)
{
    for (s32 i = 0; i < DUEL_SLINGS; i++) {
        if (loadedShots[i] != 0 && index + 1 == loadedShots[i])
            drawBand(index);
    }
}

// Lines from both posts to the ball. Nothing to do when it hasn't moved.
void VersusLakituDuel::drawBand(s32 index)
{
    Shot& shot = shots[index];
    if (shot.x != shot.bandX || shot.y != shot.bandY) {
        clearBand(shot.player);
        for (s32 i = 0; i < 2; i++) {
            s32 endX = shot.x >> 12;
            s32 endY = shot.y >> 12;
            if (Net::localAid != 0) {
                endX = DUEL_TURN_X(endX);
                endY = DUEL_TURN_Y(endY);
            }
            s32 y;
            if (Net::localAid == 0 ? shot.player == 0 : shot.player != 0) {
                y = POST_Y;
            } else {
                endY += UPPER_SCREEN_Y;
                y = OTHER_POST_Y;
            }
            if (endY >= y)
                endY += 4;
            else
                endY -= 4;
            s32 x;
            if (i == 0) {
                x = LEFT_POST_X;
                endX -= 4;
            } else {
                x = RIGHT_POST_X;
                endX += 4;
            }

            s32 distanceX = endX - x;
            s32 distanceY = endY - y;
            s32 width = MATH_ABS(distanceX);
            s32 height = MATH_ABS(distanceY);
            if (width >= height) {
                lineError = width / 2;
                do {
                    if (distanceX == 0) {
                        drawBandDot(x, y, BAND_COLOR, shot.player);
                        break;
                    }
                    x += distanceX > 0 ? 1 : -1;
                    lineError += height;
                    if (lineError > width) {
                        lineError -= width;
                        y += distanceY >= 0 ? 1 : -1;
                    }
                    drawBandDot(x, y, BAND_COLOR, shot.player);
                } while (x != endX);
            } else {
                lineError = height / 2;
                do {
                    if (distanceY == 0) {
                        drawBandDot(x, y, BAND_COLOR, shot.player);
                        break;
                    }
                    y += distanceY > 0 ? 1 : -1;
                    lineError += width;
                    if (lineError > height) {
                        lineError -= height;
                        x += distanceX >= 0 ? 1 : -1;
                    }
                    drawBandDot(x, y, BAND_COLOR, shot.player);
                } while (y != endY);
            }
        }
    }
    shot.bandX = shot.x;
    shot.bandY = shot.y;
}

// ---------------------------------------------------------------- shots

void VersusLakituDuel::clearShots()
{
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        shots[i].used = false;
        shots[i].visible = false;
        shots[i].collided = false;
    }
}

void VersusLakituDuel::drawShots()
{
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        const Shot& shot = shots[i];
        if (!shot.visible)
            continue;
        s32 x, y;
        getScreenPosition(shot.x, shot.y, x, y);
        drawSpriteOnBoth(duelShotPictures[shot.player], x, y, -1, -1, shot.scale, 0);
    }
}

void VersusLakituDuel::updateShots()
{
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        if (shots[i].used)
            (this->*shotFunctions[shots[i].state])(i);
    }
}

// Where a player's stylus is, in the first player's view.
static inline s32 getTouchX(s32 player)
{
    return player == 0 ? Touch::consoles[player].x : DUEL_TURN_X(Touch::consoles[player].x);
}

static inline s32 getTouchY(s32 player)
{
    return player == 0 ? Touch::consoles[player].y : DUEL_TURN_Y(Touch::consoles[player].y);
}

// The ball follows the stylus from anywhere on the screen.
void VersusLakituDuel::updateShotWaiting(s32 index)
{
    for (s32 i = 0; i < DUEL_SLINGS; i++) {
        Shot& shot = shots[index];
        if (Touch::isPressed(Touch::consoles[i]) && i == shot.player) {
            s32 grabX = getTouchX(i) - (shot.x >> 12);
            s32 grabY = getTouchY(i) - (shot.y >> 12);
            shot.state = SHOT_PULLED;
            shot.grabX = grabX << 12;
            shot.grabY = grabY << 12;
            shot.hits = 0;
        }
        drawBandOf(index);
    }
}

void VersusLakituDuel::updateShotPulled(s32 index)
{
    Shot& shot = shots[index];
    s32 player = shot.player;
    if (Touch::consoles[player].down) {
        s32 y = getTouchY(player) - (shot.grabY >> 12);
        if (player == 0) {
            if (y >= MAX_Y)
                y = MAX_Y;
            if (y <= MIN_Y)
                y = MIN_Y;
        } else {
            if (y >= DUEL_TURN_Y(MIN_Y))
                y = DUEL_TURN_Y(MIN_Y);
            if (y <= DUEL_TURN_Y(MAX_Y))
                y = DUEL_TURN_Y(MAX_Y);
        }
        s32 x = getTouchX(player) - (shot.grabX >> 12);
        if (x >= MAX_X)
            x = MAX_X;
        if (x <= MIN_X)
            x = MIN_X;
        shot.x = x << 12;
        shot.y = y << 12;
        shot.grabX = (getTouchX(player) - (shot.x >> 12)) << 12;
        shot.grabY = (getTouchY(player) - (shot.y >> 12)) << 12;

        s32 distanceX = SLING_X - (shot.x >> 12);
        s32 distanceY = (player == 0 ? SLING_Y : DUEL_TURN_Y(SLING_Y)) - (shot.y >> 12);
        s32 lastPull = shot.pull;
        shot.pull = Math::sqrt64(distanceX * distanceX + distanceY * distanceY);
        if (shot.pull > lastPull) {
            if (shot.pull > lastPull + 10)
                shot.soundID = Sound::runSound(shot.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_PCH_HIKU, 0);
            else
                shot.soundID = Sound::runSound(shot.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_PCH_TAME, 0);
        }
    } else {
        shot.state = SHOT_FLIES;
        s32 distanceX = SLING_X - (shot.x >> 12);
        s32 distanceY = (player == 0 ? SLING_Y : DUEL_TURN_Y(SLING_Y)) - (shot.y >> 12);
        s64 squared = (s64)distanceY * distanceY + (s64)distanceX * distanceX;
        s32 pull = Math::sqrt64(squared);
        if (pull >= SHOT_LENGTH) {
            shot.angle = Math::atan2(distanceY, distanceX);
            shot.speed = Math::sqrt64(squared) << 8;
            shot.speed += shot.speed >> 2;
            shot.speed += shot.speed >> 2;
            shot.speed += shot.speed >> 2;
            if (shot.speed >= MAX_SHOT_SPEED)
                shot.speed = MAX_SHOT_SPEED;
            reloadTimers[player] = shot.speed >> 10;
            if (reloadTimers[player] == 0)
                reloadTimers[player] = 1;
            shot.speedX = FX_Mul(FX_Cos(shot.angle), shot.speed);
            shot.speedY = FX_Mul(FX_Sin(shot.angle), shot.speed);
            shot.unk36 = 0;
            if (pull >= LOUD_SHOT_LENGTH)
                Sound::playGameSFX(Sound::SFX_MGM_PCH_BALL2);
            else
                Sound::playGameSFX(Sound::SFX_MGM_PCH_BALL1);
        } else {
            shot.x = FX32(SLING_X);
            if (player == 0)
                shot.y = BALL_Y;
            else
                shot.y = OTHER_BALL_Y;
            shot.state = SHOT_WAITS;
        }
    }
    drawBandOf(index);
}

// It gets slower, then smaller: it comes down.
void VersusLakituDuel::updateShotFlying(s32 index)
{
    Shot& shot = shots[index];
    shot.x += FX_Mul(FX_Cos(shot.angle), shot.speed);
    shot.y += FX_Mul(FX_Sin(shot.angle), shot.speed);
    if (shot.speed >= SLOW_SHOT_SPEED) {
        shot.friction += 0x10;
        // The game's limit begins with a variable that never gets a value. What happens to be in its place is the return
        // address, so in fact there is no limit.
        s32 noValue = (s32)__builtin_return_address(0);
        if (shot.friction > noValue + (shot.speed >> 7))
            shot.friction = noValue + (shot.speed >> 7);
        shot.speed -= shot.friction;
    } else if (shot.scale < SMALLEST_SHOT_SCALE) {
        shot.scale += 0x40;
    }

    s32 x = shot.x >> 12;
    s32 y = shot.y >> 12;
    if (y <= DUEL_TURN_Y(256))
        shot.state = SHOT_GONE;
    if (y >= 224)
        shot.state = SHOT_GONE;
    if (x >= 320 || x <= -64)
        shot.state = SHOT_GONE;
    if (shot.state == SHOT_FLIES)
        checkCollision(index);
    s32 player = shot.player;
    checkSling(player);
    if (loadedShots[player] != 0)
        drawBandOf(index);
}

void VersusLakituDuel::removeShot(s32 index)
{
    shots[index].used = false;
    shots[index].visible = false;
    shots[index].collided = false;
}

// Two balls push each other: along the line between them they swap their speeds, across it they keep them.
void VersusLakituDuel::checkCollision(s32 index)
{
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        Shot& shot = shots[index];
        Shot& other = shots[i];
        if (!other.used || other.state != SHOT_FLIES || i == index)
            continue;
        s32 distance = Math::sqrt64((s64)(other.y - shot.y) * (other.y - shot.y) +
                                    (s64)(other.x - shot.x) * (other.x - shot.x));
        s32 minDistance = (FX32(8) / other.scale + FX32(8) / shot.scale) * 2;
        if (distance >> 12 >= minDistance)
            continue;

        addStars(index, i);
        u16 direction = Math::atan2(other.y - shot.y, other.x - shot.x);
        fx32 along = FX_Mul(FX_Cos(shot.angle - direction), shot.speed);
        fx32 across = FX_Mul(FX_Sin(shot.angle - direction), shot.speed);
        fx32 otherAlong = FX_Mul(FX_Cos(other.angle - direction), other.speed);
        fx32 otherAcross = FX_Mul(FX_Sin(other.angle - direction), other.speed);
        fx16 sin = FX_Sin(direction);
        fx16 cos = FX_Cos(direction);

        fx32 speedX = FX_Mul(cos, otherAlong) - FX_Mul(sin, across);
        fx32 speedY = FX_Mul(sin, otherAlong) + FX_Mul(cos, across);
        fx32 otherSpeedX = FX_Mul(cos, along) - FX_Mul(sin, otherAcross);
        fx32 otherSpeedY = FX_Mul(sin, along) + FX_Mul(cos, otherAcross);
        shot.angle = Math::atan2(speedY, speedX);
        shot.speed = Math::sqrt64((s64)speedY * speedY + (s64)speedX * speedX);
        shot.x = other.x - FX_Mul(cos, minDistance << 12);
        shot.y = other.y - FX_Mul(sin, minDistance << 12);
        other.angle = Math::atan2(otherSpeedY, otherSpeedX);
        other.speed = Math::sqrt64((s64)otherSpeedY * otherSpeedY + (s64)otherSpeedX * otherSpeedX);
        if (!other.collided)
            other.collided = true;
        if (!shot.collided)
            shot.collided = true;
        Sound::playSFXAt(Sound::SFX_VS_JUGEM_BALL_HIT, shot.x);
        return;
    }
}

void VersusLakituDuel::loadSlings()
{
    for (s32 i = 0; i < DUEL_SLINGS; i++) {
        s32 player = getPlayerInOrder(i);
        if (reloadTimers[player] == 0)
            continue;
        reloadTimers[player]--;
        if ((s16)reloadTimers[player] > 0)
            continue;
        reloadTimers[player] = 0;
        for (s32 j = 0; j < DUEL_SHOTS; j++) {
            Shot& shot = shots[j];
            if (shot.used)
                continue;
            shot.used = true;
            shot.visible = true;
            shot.state = SHOT_WAITS;
            shot.friction = 0;
            shot.collided = false;
            shot.x = FX32(SLING_X);
            if (player != 0)
                shot.y = OTHER_BALL_Y;
            else
                shot.y = BALL_Y;
            shot.grabX = 0;
            shot.grabY = 0;
            shot.hits = 0;
            shot.speedX = 0;
            shot.speedY = 0;
            shot.unk36 = 0;
            shot.soundID = 0;
            shot.pull = 4;
            shot.player = player;
            shot.scale = FX32(1);
            loadedShots[player] = j + 1;
            if (firstShotLoaded == 0)
                firstShotLoaded++;
            else
                Sound::playGameSFX(Sound::SFX_MGM_BOMB_LOAD_BALL);
            break;
        }
    }
}

// ---------------------------------------------------------------- the game

void VersusLakituDuel::reset()
{
    state = PREPARE;
    for (s32 i = 0; i < DUEL_POPUPS; i++) {
        popups[i].x = 0;
        popups[i].y = 0;
        popups[i].number = 0;
        popups[i].timer = 0;
    }
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        shots[i].x = 0;
        shots[i].y = 0;
        shots[i].bandX = 0;
        shots[i].bandY = 0;
        shots[i].speed = 0;
        shots[i].friction = 0;
        shots[i].angle = 0;
        shots[i].unk36 = 0;
        shots[i].used = false;
        shots[i].state = SHOT_WAITS;
        shots[i].visible = false;
    }
    for (s32 i = 0; i < DUEL_BLASTS; i++) {
        blasts[i].used = false;
        blasts[i].visible = false;
    }
    clearLakitus();
    clearItems();
    clearShadows();
    clearSparkles();
    clearStars();
    clearDebris();
    endTimer = 0;
    lakituTimer = 0;
    firstShotLoaded = 0;
}

void VersusLakituDuel::setupScoreboard()
{
    scoreboard.setNameX(FX32(32), ON_UPPER, 0);
    scoreboard.setNameX(FX32(176), ON_UPPER, 1);
    scoreboard.setScoreY(FX32(16), ON_UPPER, ALL_PLAYERS);
    scoreboard.setScoreX(FX32(56), ON_UPPER, 0);
    scoreboard.setScoreX(FX32(200), ON_UPPER, 1);
    scoreboard.setAlignment(LEFT_ALIGNED, ALL_PLAYERS);
    scoreboard.setLimit(2);
}

void VersusLakituDuel::restart(s32 step)
{
    state = PREPARE;
    setScore(0);
}

s32 VersusLakituDuel::onRender()
{
    scoreboard.draw();
    drawClock();
    drawBlasts();
    drawPopups();
    drawShots();
    drawItems();
    drawSparkles();
    drawStars();
    drawDebris();
    drawLakitus();
    drawShadows();
    return 1;
}

s32 VersusLakituDuel::onUpdate()
{
    updateRiver();
    updateClock();
    checkTimeUp();
    switch (state) {
    case PREPARE:
        state = PLAY;
        // The river shines through under the shadows.
        G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG0 | GX_PLANE_BG3, 11, 5);
        G2S_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG0 | GX_PLANE_BG3, 11, 5);
        break;
    case PLAY:
        loadSlings();
        updateShots();
        addLakitus();
        updateLakitus();
        updateShadows();
        updateItems();
        updateSparkles();
        updateStars();
        updateDebris();
        updatePopups();
        updateBlasts();
        break;
    case TIME_UP:
        if (endTimer != 0) {
            endTimer--;
            if ((s16)endTimer <= 0) {
                s32 player = Net::localAid;
                if (scoreboard.isDraw())
                    startEndSequence(VersusEndSequence::DRAW);
                else if (scoreboard.isFirst(player))
                    startEndSequence(VersusEndSequence::WIN);
                else
                    startEndSequence(VersusEndSequence::LOSE_2);
            }
        }
        updateBlasts();
        updateLakitus();
        updateShadows();
        updateItems();
        updateSparkles();
        updateStars();
        updatePopups();
        updateDebris();
        break;
    }
    scoreboard.update();
    return 1;
}

s32 VersusLakituDuel::onCreate()
{
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Control(GX_BGCNT(0, 0, 0x14, 6, 0));
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Control(GX_BGCNT(2, 0, 0x12, 0, 0));
    loadGraphics(FILE_OTHER_WALL_TILES, G2_GetBG3CharPtr);
    loadPalette(FILE_OTHER_WALL_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_OTHER_WALL_SCREEN, G2_GetBG3ScrPtr);
    G2_SetBG0Priority(1);
    G2_BG0Mosaic(false);
    G2_SetBG0Offset(0, 0);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0x16, 0, 0));
    loadGraphics(FILE_OTHER_RIVER_SCREEN, G2_GetBG0ScrPtr);
    void* tiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 4, 6, 0));
    setupDrawing(true, 2, 0);           // the rubber bands
    G2S_SetBG3Priority(2);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 2, 0));
    loadGraphics(FILE_WALL_TILES, G2S_GetBG3CharPtr);
    loadPalette(FILE_WALL_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_WALL_SCREEN, G2S_GetBG3ScrPtr);
    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 6, 2, 0));
    loadGraphics(FILE_RIVER_SCREEN, G2S_GetBG0ScrPtr);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    resetClock();
    startRiver();
    setScreenGap(DUEL_SCREEN_GAP);
    scoreboard.setup();
    scoreboard.useSmallDigits();
    scoreboard.scoreOnly = true;
    setupScoreboard();
    unk68 = 1;
    reloadTimers[1] = RELOAD_FRAMES;
    reloadTimers[0] = reloadTimers[1];
    startClock();
    unk68 = 1;
    return 1;
}

Object* VersusLakituDuel::create()
{
    return new VersusLakituDuel;
}

}
