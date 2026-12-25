// ov129
#include "Minigame/Games/VersusLakituDuel.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"

// The clock and the Lakitus: how each kind flies and what happens when one is hit.
namespace Minigame {

#define GAME_SECONDS 40
#define SECOND_FRAMES 60

#define LEFT_END -16                    // pixels: outside of the screen
#define RIGHT_END (DUEL_TURN_X(LEFT_END))
#define LAKITU_PAUSE 32                 // frames, between two new ones
#define HIT_DISTANCE 24                 // pixels
#define HIT_POINT_COUNT 4
#define HIT_SOUND_COUNT 5

#define TO_AND_FRO_HEIGHTS 8
#define TURN_LEFT FX32(16)
#define TURN_RIGHT FX32(240)

#define CIRCLE_MIDDLE FX32(128)
#define LARGE_RADIUS FX32(144)          // on the way in and out
#define SMALL_RADIUS FX32(112)
#define RADIUS_SPEED FX32(0.25)
#define LOWER_CIRCLE_Y FX32(64)
#define UPPER_CIRCLE_Y FX32(-96)

#define WAVE_HEIGHT FX32(144)
#define SLOW_ANGLE_SPEED 0x80
#define FAST_ANGLE_SPEED 0xC0

static const s32 duelHitPoints[HIT_POINT_COUNT] = { 100, 200, 400, 800 };
static const s32 duelLakituHeights[TO_AND_FRO_HEIGHTS] = { -176, -144, -80, -48, 16, 48, 112, 144 };

const VersusLakituDuel::Function VersusLakituDuel::waveFunctions[] = {
    &VersusLakituDuel::startWave, &VersusLakituDuel::updateWave, &VersusLakituDuel::endWave
};
const VersusLakituDuel::Function VersusLakituDuel::circleFunctions[] = {
    &VersusLakituDuel::startCircle, &VersusLakituDuel::updateCircle, &VersusLakituDuel::leaveCircle
};
const VersusLakituDuel::Function VersusLakituDuel::lakituFunctions[LAKITU_KIND_COUNT] = {
    &VersusLakituDuel::chooseKind, &VersusLakituDuel::updateToAndFroKind, &VersusLakituDuel::updateCircleKind,
    &VersusLakituDuel::updateWaveKind
};
const VersusLakituDuel::Function VersusLakituDuel::toAndFroFunctions[] = {
    &VersusLakituDuel::startToAndFro, &VersusLakituDuel::updateToAndFro, &VersusLakituDuel::turnToAndFro,
    &VersusLakituDuel::leaveToAndFro
};

// ---------------------------------------------------------------- the clock

void VersusLakituDuel::drawClock()
{
    if (!clockVisible)
        return;
    // It moves down with the scoreboard at the end.
    s32 y = (scoreboard.position.y >> 12) - 184 - getScreenGap();
    drawSpriteOnBoth(pictures[TIME], 128, y, NULL);
    drawNumber(128, y + 16, seconds, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
}

void VersusLakituDuel::updateClock()
{
    if (!clockRunning)
        return;
    frames++;
    if (frames < SECOND_FRAMES)
        return;
    frames = 0;
    seconds--;
    if (seconds <= 0) {
        seconds = 0;
        clockRunning = false;
    }
    if (seconds > 10)
        return;
    if (seconds >= 7)
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A2);
    else if (seconds >= 4)
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A1);
    else if (seconds >= 1)
        Sound::playGameSFX(Sound::SFX_VS_COUNT_A0);
    else
        Sound::playGameSFX(Sound::SFX_VS_TIMEUP_A);
}

void VersusLakituDuel::startClock()
{
    clockRunning = true;
    clockVisible = true;
}

void VersusLakituDuel::resetClock()
{
    seconds = GAME_SECONDS;
    frames = 0;
    clockVisible = false;
    clockRunning = false;
}

// ---------------------------------------------------------------- in a wave from one side to the other

void VersusLakituDuel::endWave(s32 index)
{
    removeItem(index, lakitus[index].item);
    hideLakitu(index);
}

void VersusLakituDuel::updateWave(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    lakitu.angle += lakitu.angleSpeed;
    lakitu.x += lakitu.speed;
    lakitu.y = FX_Mul(FX_Sin(lakitu.angle), lakitu.radius) + DUEL_RIVER_Y * FX32(1);
    s32 x = lakitu.x >> 12;
    if (lakitu.toRight) {
        if (x >= RIGHT_END)
            lakitu.state = LAKITU_DONE;
    } else {
        if (x <= LEFT_END)
            lakitu.state = LAKITU_DONE;
    }
}

void VersusLakituDuel::startWave(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    lakitu.toRight = getSharedRandomBelow(2);
    if (lakitu.toRight) {
        lakitu.x = LEFT_END * FX32(1);
        lakitu.speed = FX32(1);
        if (lakitu.item != NO_ITEM)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_STAR_APPEAR_L);
    } else {
        lakitu.x = RIGHT_END * FX32(1);
        lakitu.speed = FX32(-1);
        if (lakitu.item != NO_ITEM)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_STAR_APPEAR_R);
    }
    lakitu.visible = true;
    lakitu.state = LAKITU_MOVES;
    lakitu.angle = getSharedRandomBelow(16) << 12;
    if (seconds >= DUEL_LATE_SECONDS)
        lakitu.angleSpeed = SLOW_ANGLE_SPEED;
    else
        lakitu.angleSpeed = FAST_ANGLE_SPEED;
    lakitu.radius = WAVE_HEIGHT;
    s32 shadow = addShadow(index);
    if (shadow != NO_SHADOW)
        lakitu.shadow = shadow;
}

void VersusLakituDuel::updateWaveKind(s32 index)
{
    playStarSound(index);
    (this->*waveFunctions[lakitus[index].state])(index);
}

// ---------------------------------------------------------------- in circles over one half

void VersusLakituDuel::leaveCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.radius < LARGE_RADIUS)
        lakitu.radius += RADIUS_SPEED;
    moveInCircle(lakitu);
    s32 x = lakitu.x >> 12;
    if (x >= RIGHT_END || x <= LEFT_END) {
        removeItem(index, lakitu.item);
        hideLakitu(index);
    }
}

void VersusLakituDuel::updateCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.radius > SMALL_RADIUS)
        lakitu.radius -= RADIUS_SPEED;
    moveInCircle(lakitu);
    u16 startAngle = 0;
    if (lakitu.angleSpeed < 0)
        startAngle = 0x8000;
    if (lakitu.angle == startAngle) {
        lakitu.turns--;
        if (lakitu.turns == 0)
            lakitu.state = LAKITU_DONE;
    }
}

void VersusLakituDuel::startCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 fromLeft = getSharedRandomBelow(2);
    s32 angleSpeed = FAST_ANGLE_SPEED;
    if (seconds >= DUEL_LATE_SECONDS)
        angleSpeed = SLOW_ANGLE_SPEED;
    if (fromLeft) {
        if (lakitu.item != NO_ITEM)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_STAR_APPEAR_L);
        lakitu.x = LEFT_END * FX32(1);
        lakitu.angle = 0x8000;
        lakitu.angleSpeed = -angleSpeed;
    } else {
        if (lakitu.item != NO_ITEM)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_STAR_APPEAR_R);
        lakitu.x = RIGHT_END * FX32(1);
        lakitu.angle = 0;
        lakitu.angleSpeed = angleSpeed;
    }
    if (getSharedRandomBelow(2) != 0)
        lakitu.centerY = LOWER_CIRCLE_Y;
    else
        lakitu.centerY = UPPER_CIRCLE_Y;
    lakitu.radius = LARGE_RADIUS;
    lakitu.turns = getSharedRandomBelow(4) + 1;
    lakitu.state = LAKITU_MOVES;
    lakitu.visible = true;
    s32 shadow = addShadow(index);
    if (shadow != NO_SHADOW)
        lakitu.shadow = shadow;
}

void VersusLakituDuel::updateCircleKind(s32 index)
{
    playStarSound(index);
    (this->*circleFunctions[lakitus[index].state])(index);
    lakitus[index].toRight = lakitus[index].x >> 12 < 128;
}

// ---------------------------------------------------------------- to and fro at one height

void VersusLakituDuel::leaveToAndFro(s32 index)
{
    playStarSound(index);
    Lakitu& lakitu = lakitus[index];
    lakitu.x += lakitu.speed;
    s32 x = lakitu.x >> 12;
    if (x >= RIGHT_END || x <= LEFT_END) {
        hideLakitu(index);
        removeItem(index, lakitu.item);
    }
}

void VersusLakituDuel::turnToAndFro(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.timer != 0) {
        lakitu.timer--;
        if ((s16)lakitu.timer < 0)
            lakitu.timer = 0;
        return;
    }
    lakitu.state = LAKITU_MOVES;
    lakitu.turns--;
}

void VersusLakituDuel::updateToAndFro(s32 index)
{
    playStarSound(index);
    Lakitu& lakitu = lakitus[index];
    lakitu.x += lakitu.speed;
    s32 x = lakitu.x >> 12;
    fx32 maxSpeed = seconds >= DUEL_LATE_SECONDS ? FX32(1.5) : FX32(2);

    // Slower towards the end.
    fx32 turnX;
    if (lakitu.toRight) {
        if (x >= 192) {
            if (lakitu.speed >= maxSpeed >> 1)
                lakitu.speed -= FX32(0.03125);
        } else {
            if (lakitu.speed <= maxSpeed)
                lakitu.speed += FX32(0.125);
        }
        turnX = TURN_RIGHT;
        if (x < TURN_RIGHT >> 12)
            return;
    } else {
        if (x <= 64) {
            if (lakitu.speed < -(maxSpeed >> 1))
                lakitu.speed += FX32(0.03125);
        } else {
            if (lakitu.speed >= -maxSpeed)
                lakitu.speed -= FX32(0.125);
        }
        turnX = TURN_LEFT;
        if (x > TURN_LEFT >> 12)
            return;
    }

    if (lakitu.turns != 0 && seconds != 0) {
        lakitu.x = turnX;
        lakitu.speed = 0;
        lakitu.toRight ^= 1;
        lakitu.timer = getSharedRandomBelow(8) * 2 + 16;
        lakitu.state = LAKITU_TURNS;
    } else {
        lakitu.state = LAKITU_LEAVES;
    }
}

void VersusLakituDuel::startToAndFro(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    lakitu.toRight = getSharedRandomBelow(2);
    if (lakitu.toRight) {
        lakitu.visible = true;
        lakitu.x = LEFT_END * FX32(1);
        lakitu.speed = FX32(0.25);
    } else {
        lakitu.visible = true;
        lakitu.x = RIGHT_END * FX32(1);
        lakitu.speed = FX32(-0.25);
    }
    lakitu.y = duelLakituHeights[getSharedRandomBelow(TO_AND_FRO_HEIGHTS)] << 12;
    lakitu.turns = getSharedRandomBelow(3) + 2;
    lakitu.state = LAKITU_MOVES;
    s32 shadow = addShadow(index);
    if (shadow != NO_SHADOW)
        lakitu.shadow = shadow;
}

void VersusLakituDuel::updateToAndFroKind(s32 index)
{
    (this->*toAndFroFunctions[lakitus[index].state])(index);
}

// ---------------------------------------------------------------- all Lakitus

// One with a star doesn't fly to and fro.
void VersusLakituDuel::chooseKind(s32 index)
{
    s32 kind = getSharedRandomBelow(3) + 1;
    if (lakitus[index].item != NO_ITEM && kind == LAKITU_TO_AND_FRO)
        kind = getSharedRandomBelow(2) + LAKITU_CIRCLES;
    lakitus[index].kind = kind;
}

void VersusLakituDuel::checkHit(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.kind == LAKITU_NEW || lakitu.state == LAKITU_STARTS)
        return;
    for (s32 i = 0; i < DUEL_SHOTS; i++) {
        Shot& shot = shots[i];
        if (!shot.used || shot.state < SHOT_FLIES)
            continue;
        s32 distanceY = (lakitu.y - shot.y) >> 12;
        s32 distanceX = (lakitu.x - shot.x) >> 12;
        if (Math::sqrt64(distanceX * distanceX + distanceY * distanceY) > HIT_DISTANCE)
            continue;

        s32 hits = shot.hits;
        if (hits >= HIT_POINT_COUNT - 1)
            hits = HIT_POINT_COUNT - 1;
        addBlast(lakitu.x, lakitu.y, shot.player, duelHitPoints[hits]);
        hideLakitu(index);
        if (shot.player == 0 ? Net::localAid == 0 : Net::localAid != 0) {
            if (lakitu.item == NO_ITEM) {
                hits = shot.hits;
                if (hits >= HIT_SOUND_COUNT - 1)
                    hits = HIT_SOUND_COUNT - 1;
                Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT1 + hits);
            }
        } else {
            if (lakitu.item == NO_ITEM)
                Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT_RV);
        }
        shot.hits++;
        dropItem(index, lakitu.item);
        return;
    }
}

void VersusLakituDuel::drawLakitus()
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        if (lakitus[i].visible)
            draw(lakituPictures[lakitus[i].toRight + 2], lakitus[i].x, lakitus[i].y);
    }
}

void VersusLakituDuel::updateLakitus()
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        if (!lakitus[i].used)
            continue;
        (this->*lakituFunctions[lakitus[i].kind])(i);
        checkHit(i);
    }
}

// The closer the end, the more there are. One of five has a star.
void VersusLakituDuel::addLakitus()
{
    if (lakituTimer != 0) {
        lakituTimer--;
        return;
    }

    s32 count = 0;
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        if (lakitus[i].used)
            count++;
    }
    s32 maxCount;
    if (seconds >= DUEL_LATE_SECONDS)
        maxCount = 2;
    else if (seconds >= DUEL_LAST_SECONDS)
        maxCount = 3;
    else
        maxCount = 4;
    if (count >= maxCount)
        return;

    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        Lakitu& lakitu = lakitus[i];
        if (lakitu.used)
            continue;
        lakitu.visible = false;
        lakitu.used = true;
        lakitu.kind = LAKITU_NEW;
        lakitu.state = LAKITU_STARTS;
        lakitu.soundID = 0;
        lakituTimer = LAKITU_PAUSE;
        s32 item = NO_ITEM;
        u32 number = getSharedRandomBelow(10);
        if (number == 1 || number == 8)
            item = addItem(i);
        lakitu.item = item;
        break;
    }
}

void VersusLakituDuel::clearLakitus()
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        lakitus[i].used = false;
        lakitus[i].kind = LAKITU_NEW;
        lakitus[i].state = LAKITU_STARTS;
        lakitus[i].visible = false;
    }
}

}
