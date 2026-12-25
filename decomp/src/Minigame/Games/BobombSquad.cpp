// ov128
#include "Minigame/Games/BobombSquad.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"

// All but the Bob-ombs, the balls and the game itself: BobombSquadBombs.cpp.
namespace Minigame {

#define OAR_ANGLE 0x1000
#define OAR_SPEED 0x40

#define AIRSHIP_WAIT_FRAMES 600
#define AIRSHIP_START_X 256
#define AIRSHIP_START_Y 64

#define FLOWER_Y 160
#define BLAST_FRAMES 6                  // for each picture
#define SIGN_FRAMES 48
#define END_FRAMES 64

#define LAKITU_LEFT 16                  // where he turns around,
#define LAKITU_RIGHT 240
#define LAKITU_LEFT_SLOW 64             // and slows down for it
#define LAKITU_RIGHT_SLOW 192
#define LAKITU_Y -192
#define HIT_DISTANCE 24

#define TOAD_Y 104
#define TOAD_PICTURE_FRAMES 4
#define TOAD_TURN_PICTURES 3
#define TOAD_RUN_PICTURES 6
#define TOAD_HOP_PICTURES 8

static GXOamAttr oarSprites[] = { LAST_SPRITE(-24, 0, SPRITE_32X64, 284, 1) };
static GXOamAttr* oarPicture = oarSprites;

static GXOamAttr eatenFlowerSprites[] = { LAST_SPRITE(-16, 8, SPRITE_32X8, 392, 3) };
static GXOamAttr flowerSprites[] = {
    SPRITE(-16, 8, SPRITE_32X8, 360, 3),
    SPRITE(-16, -16, SPRITE_32X16, 264, 1),
    LAST_SPRITE(-16, 0, SPRITE_32X8, 328, 1)
};
static GXOamAttr* flowerPictures[] = { flowerSprites, eatenFlowerSprites };

static GXOamAttr smallBlast0[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 388, 5) };
static GXOamAttr smallBlast2[] = {
    SPRITE(-14, -16, SPRITE_8X8, 325, 5),
    SPRITE(8, -16, SPRITE_8X8, 326, 5),
    SPRITE(8, 7, SPRITE_8X8, 359, 5),
    LAST_SPRITE(-14, 7, SPRITE_8X8 | SPRITE_FLIP_H | SPRITE_FLIP_V, 326, 5)
};
static GXOamAttr smallBlast1[] = {
    SPRITE(-13, -15, SPRITE_8X16, 260, 5),
    SPRITE(-5, -17, SPRITE_8X8 | SPRITE_FLIP_H, 261, 5),
    SPRITE(-1, -15, SPRITE_16X8, 262, 5),
    SPRITE(7, -5, SPRITE_8X8, 293, 5),
    SPRITE(-3, 4, SPRITE_16X8, 357, 5),
    LAST_SPRITE(-14, -5, SPRITE_8X16, 324, 5)
};
static GXOamAttr* smallBlastPictures[] = { smallBlast0, smallBlast1, smallBlast2 };

// toadPictures[]
static const u8 turnLeftPictures[TOAD_TURN_PICTURES] = { 6, 5, 4 };
static const u8 turnRightPictures[TOAD_TURN_PICTURES] = { 4, 5, 6 };
static const u8 runRightPictures[TOAD_RUN_PICTURES] = { 7, 8, 9, 10, 9, 8 };
static const u8 runLeftPictures[TOAD_RUN_PICTURES] = { 0, 1, 2, 3, 2, 1 };
static const u8 hoppingPictures[TOAD_HOP_PICTURES] = { 11, 12, 13, 14, 15, 14, 13, 12 };
static const u8 hoppingFrames[TOAD_HOP_PICTURES] = { 4, 2, 3, 2, 4, 2, 3, 2 };

static const s32 firstRuns[2] = { BobombSquad::TOAD_RUNS_LEFT, BobombSquad::TOAD_RUNS_RIGHT };
static const s32 toadStartX[BobombSquad::TOAD_COUNT] = { 56, 200 };

// Where each Toad turns around, and from where on he gets slower.
static const s32 toadLeftX[2][BobombSquad::TOAD_COUNT] = { { 16, 148 }, { 32, 164 } };
static const s32 toadRightX[2][BobombSquad::TOAD_COUNT] = { { 108, 240 }, { 92, 224 } };

static const s32 oarX[BobombSquad::OAR_COUNT] = { 48, 112, 176 };           // from the airship's place
static const s32 flowerX[BobombSquad::FLOWER_COUNT] = { 56, 104, 152, 200 };

const BobombSquad::Function BobombSquad::toadFunctions[TOAD_STATE_COUNT] = {
    &BobombSquad::updateToadNew, &BobombSquad::updateToadRunningLeft, &BobombSquad::updateToadRunningRight,
    &BobombSquad::updateToadHopping
};

const BobombSquad::Function BobombSquad::airshipFunctions[AIRSHIP_STATE_COUNT] = {
    &BobombSquad::updateAirshipWaiting, &BobombSquad::updateAirshipComing, &BobombSquad::updateAirshipFlying,
    &BobombSquad::updateAirshipLeaving
};

const BobombSquad::Function BobombSquad::lakituFunctions[LAKITU_STATE_COUNT] = {
    &BobombSquad::updateLakituWaiting, &BobombSquad::updateLakituComing, &BobombSquad::updateLakituFlying,
    &BobombSquad::updateLakituTurning, &BobombSquad::updateLakituLeaving
};

BobombSquad::~BobombSquad()
{
}

// ---------------------------------------------------------------- the airship

void BobombSquad::drawOars()
{
    for (s32 i = 0; i < OAR_COUNT; i++) {
        const Oar& oar = oars[i];
        if (oar.visible) {
            drawPicture(TOP_SCREEN, oarPicture, oar.x >> 12, oar.y >> 12, OWN_PALETTE, OWN_PRIORITY, FX32(1), FX32(1),
                        (u16)oar.angle, OWN_MODE);
        }
    }
}

void BobombSquad::updateOars()
{
    for (s32 i = 0; i < OAR_COUNT; i++) {
        Oar& oar = oars[i];
        oar.x = (oarX[i] << 12) - airship.x;
        oar.y = -airship.y;
        if (oar.swingsBack) {
            oar.angle -= OAR_SPEED;
            if (oar.angle <= -OAR_ANGLE) {
                oar.angle = -OAR_ANGLE;
                oar.swingsBack = false;
            }
        } else {
            oar.angle += OAR_SPEED;
            if (oar.angle >= OAR_ANGLE) {
                oar.angle = OAR_ANGLE;
                oar.swingsBack++;
            }
        }
    }
}

void BobombSquad::addOars()
{
    for (s32 i = 0; i < OAR_COUNT; i++) {
        Oar& oar = oars[i];
        if (!oar.active) {
            oar.active = true;
            oar.visible = true;
            oar.x = (oarX[i] << 12) - airship.x;
            oar.y = -airship.y;
            oar.unk12 = 0;
            oar.angle = 0;
            oar.swingsBack = false;
        }
    }
}

void BobombSquad::clearOars()
{
    for (s32 i = 0; i < OAR_COUNT; i++) {
        oars[i].active = false;
        oars[i].visible = false;
    }
}

// These four are only called with index 0: there is one airship.
void BobombSquad::updateAirshipLeaving(s32 index)
{
    Airship& ship = (&airship)[index];
    ship.x += ship.speedX;
    ship.y += ship.speedY;
    if (ship.speedX <= -FX32(1))
        ship.speedX += FX32(0.015625);
    if (ship.speedY >= FX32(3))
        ship.speedY += FX32(0.0625);
    s32 y = ship.y >> 12;
    setBG2Offset(ship.x >> 12, y);
    if (y >= AIRSHIP_START_Y) {
        ship.timer = AIRSHIP_WAIT_FRAMES;
        ship.state = AIRSHIP_WAITS;
        visiblePlanes &= ~GX_PLANE_BG2;
        clearOars();
    }
}

void BobombSquad::updateAirshipFlying(s32 index)
{
    Airship& ship = (&airship)[index];
    ship.x += ship.speedX;
    if (ship.speedX <= -FX32(2))
        ship.speedX -= FX32(0.0625);
    s32 x = ship.x >> 12;
    setBG2Offset(x, ship.y >> 12);
    if (x <= -144) {
        ship.speedY = FX32(0.5);
        ship.state = AIRSHIP_LEAVES;
    }
}

void BobombSquad::updateAirshipComing(s32 index)
{
    Airship& ship = (&airship)[index];
    ship.x += ship.speedX;
    ship.y += ship.speedY;
    if (ship.speedX <= -FX32(2))
        ship.speedX -= FX32(0.0625);
    if (ship.speedY <= -FX32(0.75))
        ship.speedY += FX32(0.015625);
    s32 x = ship.x >> 12;
    s32 y = ship.y >> 12;
    if (y <= 0) {
        y = 0;
        ship.y = 0;
        ship.speedY = 0;
        ship.state = AIRSHIP_FLIES;
    }
    setBG2Offset(x, y);
}

void BobombSquad::updateAirshipWaiting(s32 index)
{
    if (state == OVER)
        return;
    Airship& ship = (&airship)[index];
    if (ship.timer != 0) {
        ship.timer--;
        return;
    }
    visiblePlanes |= GX_PLANE_BG2;
    ship.x = FX32(AIRSHIP_START_X);
    ship.y = FX32(AIRSHIP_START_Y);
    ship.speedX = -FX32(1);
    ship.speedY = -FX32(1);
    ship.state = AIRSHIP_COMES;
    G2_SetBG2Offset(ship.x >> 12, ship.y >> 12);
    addOars();
}

void BobombSquad::updateAirship()
{
    if (airship.active)
        (this->*airshipFunctions[airship.state])(0);
    updateOars();
}

void BobombSquad::startAirship()
{
    airship.active = true;
    airship.x = FX32(AIRSHIP_START_X);
    airship.y = FX32(AIRSHIP_START_Y);
    airship.speedX = 0;
    airship.speedY = 0;
    airship.state = AIRSHIP_WAITS;
    airship.timer = 0;
    G2_SetBG2Offset(airship.x >> 12, airship.y >> 12);
}

void BobombSquad::hideAirship()
{
    visiblePlanes &= ~GX_PLANE_BG2;
    airship.active = false;
}

// ---------------------------------------------------------------- the flowers

void BobombSquad::drawFlowers()
{
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        const Flower& flower = flowers[i];
        if (flower.visible)
            drawPictureOnBoth(flowerPictures[flower.picture], flower.x >> 12, flower.y >> 12, OWN_PALETTE, 1);
    }
}

void BobombSquad::growFlowers()
{
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        flowers[i].active = true;
        flowers[i].visible = true;
        flowers[i].x = flowerX[i] << 12;
        flowers[i].y = FX32(FLOWER_Y);
        flowers[i].picture = BLOOMING;
    }
}

void BobombSquad::clearFlowers()
{
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        flowers[i].active = false;
        flowers[i].visible = false;
    }
}

// ---------------------------------------------------------------- the Lakitu

void BobombSquad::drawLakitu()
{
    if (lakitu.visible)
        drawPictureOnBoth(lakituPictures[lakitu.toRight], lakitu.x >> 12, lakitu.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

// By a ball: all Bob-ombs blow up with him. The functions for him are only called with index 0, too.
void BobombSquad::checkLakituHit(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    if (enemy.state == LAKITU_WAITS)
        return;
    for (s32 i = 0; i < BALL_COUNT; i++) {
        Ball& ball = balls[i];
        if (!ball.active || ball.state < BALL_FLIES)
            continue;
        s32 distanceX = (enemy.x - ball.x) >> 12;
        s32 distanceY = (enemy.y - ball.y) >> 12;
        if (Math::sqrt64(distanceX * distanceX + distanceY * distanceY) > HIT_DISTANCE)
            continue;
        freezeTimer = 32;
        ball.active = false;
        ball.visible = false;
        addBlast(enemy.x, enemy.y, LARGE_BLAST, 0, 0);
        for (s32 j = 0; j < BOMB_COUNT; j++) {
            Bomb& bomb = bombs[j];
            if (bomb.active && bomb.state != BOMB_WAITS && bomb.state < BOMB_HIT) {
                bomb.state = BOMB_BLOWS_UP;
                bomb.timer = 16;
            }
        }
        enemy.visible = false;
        enemy.active = false;
        lakituActive = false;
        Sound::playGameSFX(Sound::SFX_MGM_JUGEM_DEAD);
        return;
    }
}

static inline void playLakituSound(BobombSquad::Lakitu& lakitu)
{
    lakitu.soundID = Sound::runSound(lakitu.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_JUGEM_MOVE, Sound::SET_PAN, 0,
                                     0, Sound::getPan(lakitu.x), 0);
}

void BobombSquad::updateLakituLeaving(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    playLakituSound(enemy);
    enemy.x += enemy.speedX;
    s32 x = enemy.x >> 12;
    if (x >= 272 || x <= -16) {
        enemy.active = false;
        enemy.visible = false;
        lakituActive = false;
    }
}

void BobombSquad::updateLakituTurning(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    if (enemy.timer != 0) {
        enemy.timer--;
        if ((s16)enemy.timer < 0)
            enemy.timer = 0;
        return;
    }
    enemy.state = LAKITU_FLIES;
    enemy.turns--;
}

void BobombSquad::updateLakituFlying(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    playLakituSound(enemy);
    enemy.x += enemy.speedX;
    s32 x = enemy.x >> 12;
    if (enemy.toRight) {
        if (x >= LAKITU_RIGHT_SLOW)
            enemy.speedX -= FX32(0.03125);
        if (x < LAKITU_RIGHT_SLOW && enemy.speedX <= FX32(3))
            enemy.speedX += FX32(0.125);
        if (x < LAKITU_RIGHT)
            return;
        if (enemy.turns == 0) {
            enemy.state = LAKITU_LEAVES;
            return;
        }
        enemy.x = FX32(LAKITU_RIGHT);
    } else {
        if (x <= LAKITU_LEFT_SLOW)
            enemy.speedX += FX32(0.03125);
        if (x > LAKITU_LEFT_SLOW && enemy.speedX >= -FX32(3))
            enemy.speedX -= FX32(0.125);
        if (x > LAKITU_LEFT)
            return;
        if (enemy.turns == 0) {
            enemy.state = LAKITU_LEAVES;
            return;
        }
        enemy.x = FX32(LAKITU_LEFT);
    }
    enemy.speedX = 0;
    enemy.toRight ^= 1;
    enemy.timer = getRandomBelow(8) * 2 + 16;
    enemy.state = LAKITU_TURNS;
}

void BobombSquad::updateLakituComing(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    enemy.y += enemy.speedY;
    if (enemy.y >> 12 >= LAKITU_Y) {
        enemy.y = FX32(LAKITU_Y);
        enemy.speedY = 0;
    } else {
        enemy.speedY -= FX32(0.0234375);
    }
    updateLakituFlying(index);
}

void BobombSquad::updateLakituWaiting(s32 index)
{
    Lakitu& enemy = (&lakitu)[index];
    if (enemy.timer != 0) {
        enemy.timer--;
        if ((s16)enemy.timer < 0)
            enemy.timer = 0;
        return;
    }
    Sound::playGameSFX(Sound::SFX_MGM_JUGEM_APPEAR);
    enemy.state = LAKITU_COMES;
    enemy.toRight = getRandomBelow(2);
    enemy.visible = true;
    if (enemy.toRight) {
        enemy.x = -FX32(16);
        enemy.speedX = FX32(0.25);
    } else {
        enemy.x = FX32(272);
        enemy.speedX = -FX32(0.25);
    }
    enemy.y = -FX32(248);
    enemy.turns = getRandomBelow(3) + 2;
    enemy.speedY = FX32(2);
}

void BobombSquad::updateLakitu()
{
    if (lakitu.active) {
        (this->*lakituFunctions[lakitu.state])(0);
        checkLakituHit(0);
    }
}

void BobombSquad::callLakitu()
{
    if (lakituActive)
        return;
    lakitu.active = true;
    lakitu.state = LAKITU_WAITS;
    lakitu.soundID = 0;
    lakitu.timer = getRandomBelow(32) * 8 + 512;
    s32 count = 0;
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        if (flowers[i].active)
            count++;
    }
    if (count == 1)                     // help comes earlier
        lakitu.timer = getRandomBelow(32) * 4 + 512;
    lakituActive++;
}

// ---------------------------------------------------------------- blasts

void BobombSquad::drawBlasts()
{
    for (s32 i = 0; i < BLAST_COUNT; i++) {
        const Blast& blast = blasts[i];
        if (!blast.visible)
            continue;
        s32 x = blast.x >> 12;
        s32 y = blast.y >> 12;
        if (blast.kind != LARGE_BLAST)
            drawPictureOnBoth(smallBlastPictures[blast.frame], x, y, OWN_PALETTE, OWN_PRIORITY);
        else
            drawPictureOnBoth(blastPictures[blast.frame], x, y, OWN_PALETTE, OWN_PRIORITY);
    }
}

void BobombSquad::updateBlasts()
{
    for (s32 i = 0; i < BLAST_COUNT; i++) {
        Blast& blast = blasts[i];
        if (!blast.active)
            continue;
        blast.timer++;
        if (blast.timer < BLAST_FRAMES)
            continue;
        blast.timer = 0;
        blast.frame++;
        s32 count = blast.kind == LARGE_BLAST ? 5 : 3;
        if (blast.flower != 0 && blast.frame == count - 2) {
            flowers[blast.flower - 1].active = false;
            flowers[blast.flower - 1].picture = EATEN;
        }
        if (blast.frame >= count) {
            blast.visible = false;
            blast.active = false;
            if (blast.points != 0)
                addPoints(i, blast.points);
        }
    }
}

void BobombSquad::addBlast(fx32 x, fx32 y, s32 kind, s32 points, s32 flower)
{
    for (s32 i = 0; i < BLAST_COUNT; i++) {
        Blast& blast = blasts[i];
        if (!blast.active) {
            blast.x = x;
            blast.y = y;
            blast.active = true;
            blast.visible = true;
            blast.timer = 0;
            blast.frame = 0;
            blast.kind = kind;
            blast.points = points;
            blast.flower = flower;
            return;
        }
    }
}

// ---------------------------------------------------------------- points

void BobombSquad::checkEnd()
{
    s32 count = 0;
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        if (flowers[i].active) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    state = OVER;
    endTimer = END_FRAMES;
    clearSlingBand();
    unk3AF0 = 0;
    clearBalls();
    stopToads(1);
}

void BobombSquad::drawPointCount()
{
    drawPoints(getPoints(), 6);
}

void BobombSquad::drawRecordCount()
{
    drawRecord(getRecord());
}

void BobombSquad::drawSigns()
{
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        const Sign& sign = signs[i];
        if (sign.timer != 0)
            drawNumber(sign.x >> 12, sign.y >> 12, sign.points, ON_BOTH, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
    }
}

void BobombSquad::updateSigns()
{
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        if (signs[i].timer != 0) {
            signs[i].timer--;
            if ((s16)signs[i].timer < 0)
                signs[i].timer = 0;
        }
    }
}

void BobombSquad::addPoints(s32 blast, s32 points)
{
    for (s32 i = SIGN_COUNT - 1; i >= 0; i--) {
        Sign& sign = signs[i];
        if (sign.timer == 0) {
            sign.x = blasts[blast].x;
            sign.y = blasts[blast].y;
            sign.timer = SIGN_FRAMES;
            sign.points = points;
            setPoints(getPoints() + sign.points);
            if (getPoints() >= 3000 && pauseHintVisible)
                hidePauseHint();
            return;
        }
    }
}

// ---------------------------------------------------------------- the sling

void BobombSquad::checkSling()
{
    if (loadedBall == 0)
        return;
    const Ball& ball = balls[loadedBall - 1];
    if (ball.isAtSling() && ball.state == BALL_FLIES) {
        loadedBall = 0;
        clearSlingBand();
    }
}

void BobombSquad::drawBandDot(s32 x, s32 y, s32 color)
{
    drawSlingBandDot(x, y, color);
}

void BobombSquad::drawBand()
{
    if (loadedBall != 0)
        drawSlingBand(this, balls[loadedBall - 1]);
}

// ---------------------------------------------------------------- the Toads

void BobombSquad::drawToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        const Toad& toad = toads[i];
        if (toad.visible)
            drawPictureOnBoth(toadPictures[toad.picture], toad.x >> 12, toad.y >> 12, OWN_PALETTE, 2);
    }
}

void BobombSquad::stopToads(s32 step)
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        if (toads[i].active) {
            toads[i].state = TOAD_HOPS;
            toads[i].rounds = 0;
            toads[i].step = step;
        }
    }
}

void BobombSquad::updateToadHopping(s32 index)
{
    Toad& toad = toads[index];
    toad.timer++;
    if (toad.timer >= hoppingFrames[toad.frame]) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_HOP_PICTURES) {
            toad.frame = 0;
            toad.rounds++;
        }
        toad.picture = hoppingPictures[toad.frame];
    }
    if (toad.step != 0) {
        toad.rounds = 0;
        return;
    }
    if (toad.rounds >= 2) {
        toad.state = TOAD_NEW;
        toad.rounds = 0;
    }
}

void BobombSquad::updateToadRunningRight(s32 index)
{
    Toad& toad = toads[index];
    if (toad.step != 0) {
        toad.timer++;
        if (toad.timer < TOAD_PICTURE_FRAMES)
            return;
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_TURN_PICTURES) {
            toad.frame = 0;
            toad.state = TOAD_RUNS_LEFT;
            toad.step = 0;
            return;
        }
        toad.picture = turnLeftPictures[toad.frame];
        return;
    }
    toad.timer++;
    if (toad.timer >= TOAD_PICTURE_FRAMES) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_RUN_PICTURES)
            toad.frame = 0;
        toad.picture = runRightPictures[toad.frame];
    }
    toad.x += toad.speed;
    s32 x = toad.x >> 12;
    if (x >= toadRightX[1][index]) {
        if (toad.speed >= FX32(0.5))
            toad.speed -= FX32(0.03125);
    } else {
        toad.speed += FX32(0.03125);
    }
    if (x < toadRightX[0][index])
        return;
    toad.x = toadRightX[0][index] << 12;
    toad.speed = -FX32(1);
    toad.step++;
    toad.timer = 0;
    toad.frame = 0;
    toad.picture = turnLeftPictures[0];
}

void BobombSquad::updateToadRunningLeft(s32 index)
{
    Toad& toad = toads[index];
    if (toad.step != 0) {
        toad.timer++;
        if (toad.timer < TOAD_PICTURE_FRAMES)
            return;
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_TURN_PICTURES) {
            toad.frame = 0;
            toad.state = TOAD_RUNS_RIGHT;
            toad.step = 0;
            return;
        }
        toad.picture = turnRightPictures[toad.frame];
        return;
    }
    toad.timer++;
    if (toad.timer >= TOAD_PICTURE_FRAMES) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_RUN_PICTURES)
            toad.frame = 0;
        toad.picture = runLeftPictures[toad.frame];
    }
    toad.x += toad.speed;
    s32 x = toad.x >> 12;
    if (x <= toadLeftX[1][index]) {
        if (toad.speed <= -FX32(0.5))
            toad.speed += FX32(0.03125);
    } else {
        toad.speed -= FX32(0.03125);
    }
    if (x > toadLeftX[0][index])
        return;
    toad.x = toadLeftX[0][index] << 12;
    toad.speed = FX32(1);
    toad.step++;
    toad.timer = 0;
    toad.frame = 0;
    toad.picture = turnRightPictures[0];
}

void BobombSquad::updateToadNew(s32 index)
{
    Toad& toad = toads[index];
    toad.state = firstRuns[getRandomBelow(2)];
    toad.step = 0;
    if (toad.state == TOAD_RUNS_RIGHT) {
        toad.toRight = true;
        toad.speed = FX32(1);
    } else {
        toad.toRight = false;
        toad.speed = -FX32(1);
    }
    toad.timer = 0;
    toad.frame = 0;
    toad.visible = true;
}

void BobombSquad::updateToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        if (toads[i].active)
            (this->*toadFunctions[toads[i].state])(i);
    }
}

void BobombSquad::addToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        Toad& toad = toads[i];
        toad.active = true;
        toad.visible = false;
        toad.state = TOAD_NEW;
        toad.step = 0;
        toad.picture = 0;
        toad.timer = 0;
        toad.x = toadStartX[i] << 12;
        toad.y = FX32(TOAD_Y);
        toad.speed = 0;
        toad.unkC = 0;
        toad.toRight = false;
        toad.rounds = 0;
    }
}

}
