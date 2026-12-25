// ov129
#include "Minigame/Games/VersusLakituLaunch.hpp"
#include "Graphics/SpriteList.hpp"

// The Lakitus with the baskets: they come from above and fly around in one of three ways until the time is up.
namespace Minigame {

#define FLIGHT_CENTER_X FX32(128)
#define FLIGHT_CENTER_Y FX32(-128)
#define FLIGHT_RADIUS FX32(88)
#define EIGHT_RADIUS_Y FX32(72)
#define CIRCLE_SPEED 0x40               // of the angles, per frame
#define EIGHT_SPEED_Y 0x80              // up and down twice while they go to and fro once
#define SINK_SPEED FX32(1.5)

#define SQUARE_LEFT 40
#define SQUARE_RIGHT 216
#define SQUARE_TOP (-200)
#define SQUARE_BOTTOM (-56)
#define SQUARE_BRAKE 24                 // so far before a corner they get slower
#define MIN_SQUARE_SPEED FX32(0.5)
#define MAX_SQUARE_SPEED FX32(1)

#define COUNT_Y (-128)
#define GATHER_FRAMES 64                // before they fly there
#define COUNT_WAIT_FRAMES 64
#define NEXT_SHOT_FRAMES 48             // between two eggs out of the basket
#define LEAVE_FRAMES 136
#define LEFT_Y (-288)                   // not to be seen anymore

#define BASKET_REACH 16                 // an egg within it falls in
#define RIM_REACH 32
#define LAKITU_REACH 48
#define REBOUND_SPEED FX32(1.5)

// The tables for 2, 3 and 4 players. A game with fewer consoles uses the first one.
#define BY_PLAYERS(table) { table##2[0], table##2[0], table##2[0], table##3[0], table##4[0] }
#define Y_BY_PLAYERS(table) { table##2, table##2, table##2, table##3, table##4 }

// How they come in: rows of what each player's Lakitus have at first.
enum { START_X, START_SPEED, START_ANGLE_X, START_ANGLE_Y, START_SIDE = START_ANGLE_X };

static const s32 launchCircleStart2[][2] = { { -24, 280 }, { 0x400, -0x400 }, { 0x8000, 0 }, { 0x8000, 0x8000 } };
static const s32 launchCircleStart3[][3] = {
    { 6, 176, 250 }, { 0x400, -0x400, -0x400 }, { 0x9555, 0x4000, 0xEAAA }, { 0x9555, 0x4000, 0xEAAA }
};
static const s32 launchCircleStart4[][4] = {
    { -24, 176, 280, 80 }, { 0x400, -0x400, -0x400, 0x400 }, { 0x8000, 0x4000, 0, 0xC000 }, { 0x8000, 0x4000, 0, 0 }
};
static const s32 launchCircleStartY2[] = { -320, -320 };
static const s32 launchCircleStartY3[] = { -356, -254, -356 };
static const s32 launchCircleStartY4[] = { -320, -254, -320, -386 };
static const s32* const launchCircleStart[NET_CONSOLE_COUNT + 1] = BY_PLAYERS(launchCircleStart);
static const s32* const launchCircleStartY[NET_CONSOLE_COUNT + 1] = Y_BY_PLAYERS(launchCircleStartY);

static const s32 launchEightStart2[][2] = { { -24, 280 }, { 0x400, -0x400 }, { 0x8000, 0 }, { 0x8000, 0x8000 } };
static const s32 launchEightStart3[][3] = {
    { -24, 280, 128 }, { 0x400, -0x400, 0 }, { 0x8000, 0, 0x4000 }, { 0x8000, 0x8000, 0 }
};
static const s32 launchEightStart4[][4] = {
    { -8, 136, 264, 120 }, { 0x400, -0x400, -0x400, 0x400 }, { 0xA000, 0x6000, 0x2000, 0xE000 },
    { 0xC000, 0x4000, 0xC000, 0x4000 }
};
static const s32 launchEightStartY2[] = { -320, -320 };
static const s32 launchEightStartY3[] = { -320, -320, -320 };
static const s32 launchEightStartY4[] = { -392, -248, -392, -248 };
static const s32* const launchEightStart[NET_CONSOLE_COUNT + 1] = BY_PLAYERS(launchEightStart);
static const s32* const launchEightStartY[NET_CONSOLE_COUNT + 1] = Y_BY_PLAYERS(launchEightStartY);

static const s32 launchSquareStart2[][2] = {
    { -24, 280 }, { 0x400, -0x400 }, { VersusLakituLaunch::SIDE_VERTICAL, VersusLakituLaunch::SIDE_RIGHT }
};
static const s32 launchSquareStart3[][3] = {
    { -24, 128, 280 }, { 0x400, 0, -0x400 },
    { VersusLakituLaunch::SIDE_VERTICAL, VersusLakituLaunch::SIDE_TOP, VersusLakituLaunch::SIDE_RIGHT }
};
static const s32 launchSquareStart4[][4] = {
    { -24, 192, 280, 64 }, { 0x400, -0x400, -0x400, 0x400 },
    { VersusLakituLaunch::SIDE_VERTICAL, VersusLakituLaunch::SIDE_TOP, VersusLakituLaunch::SIDE_RIGHT,
      VersusLakituLaunch::SIDE_BACK }
};
static const s32 launchSquareStartY2[] = { -320, -320 };
static const s32 launchSquareStartY3[] = { -320, -392, -320 };
static const s32 launchSquareStartY4[] = { -320, -392, -320, -248 };
static const s32* const launchSquareStart[NET_CONSOLE_COUNT + 1] = BY_PLAYERS(launchSquareStart);
static const s32* const launchSquareStartY[NET_CONSOLE_COUNT + 1] = Y_BY_PLAYERS(launchSquareStartY);

// Where that ends and the flight begins, and the places for the counting: 2, 3 and 4 players one after the other.
#define PLACE_COUNT (2 + 3 + 4)
#define FIRST_PLACE_BY_PLAYERS { 0, 0, 0, 2, 2 + 3 }

static const s32 launchCircleFirst[NET_CONSOLE_COUNT + 1] = FIRST_PLACE_BY_PLAYERS;
static const s32 launchCircleX[PLACE_COUNT] = { 40, 216, 52, 128, 204, 40, 128, 216, 128 };
static const s32 launchCircleY[PLACE_COUNT] = { -128, -128, -164, -62, -164, -128, -62, -128, -194 };
static const s32 launchEightFirst[NET_CONSOLE_COUNT + 1] = FIRST_PLACE_BY_PLAYERS;
static const s32 launchEightX[PLACE_COUNT] = { 40, 216, 40, 216, 128, 64, 64, 192, 192 };
static const s32 launchEightY[PLACE_COUNT] = { -128, -128, -128, -128, -128, -200, -56, -200, -56 };
static const s32 launchSquareFirst[NET_CONSOLE_COUNT + 1] = FIRST_PLACE_BY_PLAYERS;
static const s32 launchSquareX[PLACE_COUNT] = { 40, 216, 40, 128, 216, 40, 128, 216, 128 };
static const s32 launchSquareY[PLACE_COUNT] = { -128, -128, -128, -200, -128, -128, -200, -128, -56 };
static const s32 launchCountFirst[NET_CONSOLE_COUNT + 1] = FIRST_PLACE_BY_PLAYERS;
static const s32 launchCountX[PLACE_COUNT] = { 80, 176, 48, 128, 208, 32, 96, 160, 224 };
static const s32 launchLeaveFirst[NET_CONSOLE_COUNT + 1] = FIRST_PLACE_BY_PLAYERS;
static const fx32 launchLeaveSpeeds[PLACE_COUNT] = {
    -0x400, 0x400, -0x400, 0, 0x400, -0x400, -0x400, 0x400, 0x400
};

static const GXOamAttr launchArrow3[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 4)
};

static const GXOamAttr launchArrow2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 2)
};

static const GXOamAttr launchArrow1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 3)
};

static const GXOamAttr launchArrow0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 20, 7)
};

static const GXOamAttr launchLakitu2[] = {
    SPRITE(8, 0, SPRITE_32X32, 144, 1),
    SPRITE(-40, 1, SPRITE_32X16 | SPRITE_FLIP_H, 144, 1),
    SPRITE(-40, 17, SPRITE_32X16, 208, 1),
    SPRITE(-24, -13, SPRITE_32X32, 26, 2),
    LAST_SPRITE(8, -13, SPRITE_16X32, 30, 2)
};

static const GXOamAttr launchLakitu1[] = {
    SPRITE(8, 0, SPRITE_32X32, 144, 1),
    SPRITE(-40, 1, SPRITE_32X16 | SPRITE_FLIP_H, 144, 1),
    SPRITE(-40, 17, SPRITE_32X16, 208, 1),
    SPRITE(-24, -13, SPRITE_32X32, 26, 3),
    LAST_SPRITE(8, -13, SPRITE_16X32, 30, 3)
};

static const GXOamAttr launchLakitu3[] = {
    SPRITE(8, 0, SPRITE_32X32, 144, 1),
    SPRITE(-40, 1, SPRITE_32X16 | SPRITE_FLIP_H, 144, 1),
    SPRITE(-40, 17, SPRITE_32X16, 208, 1),
    SPRITE(-24, -13, SPRITE_32X32, 26, 4),
    LAST_SPRITE(8, -13, SPRITE_16X32, 30, 4)
};

static const GXOamAttr launchLakitu0[] = {
    SPRITE(8, 0, SPRITE_32X32, 144, 1),
    SPRITE(-40, 1, SPRITE_32X16 | SPRITE_FLIP_H, 144, 1),
    SPRITE(-40, 17, SPRITE_32X16, 208, 1),
    SPRITE(-24, -13, SPRITE_32X32, 26, 7),
    LAST_SPRITE(8, -13, SPRITE_16X32, 30, 7)
};

static const GXOamAttr* const launchArrowPictures[LAUNCH_PLAYERS] = {
    launchArrow0, launchArrow1, launchArrow2, launchArrow3
};

static const GXOamAttr* const launchLakituPictures[LAUNCH_PLAYERS] = {
    launchLakitu0, launchLakitu1, launchLakitu2, launchLakitu3
};

const VersusLakituLaunch::Function VersusLakituLaunch::squareFunctions[FLIGHT_STEP_COUNT] = {
    &VersusLakituLaunch::startSquare, &VersusLakituLaunch::comeDownForSquare, &VersusLakituLaunch::flySquare
};
const VersusLakituLaunch::Function VersusLakituLaunch::eightFunctions[FLIGHT_STEP_COUNT] = {
    &VersusLakituLaunch::startEight, &VersusLakituLaunch::comeDownForEight, &VersusLakituLaunch::flyEight
};
const VersusLakituLaunch::Function VersusLakituLaunch::circleFunctions[FLIGHT_STEP_COUNT] = {
    &VersusLakituLaunch::startCircle, &VersusLakituLaunch::comeDownForCircle, &VersusLakituLaunch::flyCircle
};
const VersusLakituLaunch::Function VersusLakituLaunch::lakituFunctions[LAKITU_STATE_COUNT] = {
    &VersusLakituLaunch::updateLakituWaiting, &VersusLakituLaunch::updateLakituCircling,
    &VersusLakituLaunch::updateLakituSquare, &VersusLakituLaunch::updateLakituEight,
    &VersusLakituLaunch::updateLakituGathering, &VersusLakituLaunch::updateLakituCounting,
    &VersusLakituLaunch::updateLakituLeaving
};

// ---------------------------------------------------------------- the end of the game

void VersusLakituLaunch::finish()
{
    s32 player = Net::localAid;
    s32 newResult;
    if (scoreboard.isDraw())
        newResult = DRAWN;
    else
        newResult = scoreboard.isFirst(player) ? WON : LOST;
    state = FINISHED;
    timer = 64;
    clearSlingBand();
    result = newResult;
    clearShots();
}

// Goes on when all baskets are empty and all eggs gone. The fourth player's Lakitus aren't asked: when only they have caught
// any, nothing here waits for their first egg.
void VersusLakituLaunch::checkCounted()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS - 1; i++) {
        if (lakitus[i].caughtCount != 0 && lakitus[i].used)
            return;
    }
    for (s32 i = 0; i < LAUNCH_PLAYERS - 1; i++) {
        if (lakitus[i].state != LAKITU_COUNTS && lakitus[i].used)
            return;
    }
    s32 shotCount = 0;
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        if (shots[i].used) {
            shotCount++;
            break;
        }
    }
    if (shotCount != 0)
        return;
    finish();
    sendLakitusAway();
}

// ---------------------------------------------------------------- the Lakitus

void VersusLakituLaunch::drawLakitus()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        const Lakitu& lakitu = lakitus[i];
        if (!lakitu.visible)
            continue;
        s32 x = lakitu.x >> 12;
        s32 y = lakitu.y >> 12;
        if (i == Net::localAid && !lakitu.nameHidden) {
            drawPictureOnBoth(launchArrowPictures[i], x, y - 16, -1, -1);
            drawPlayerName(i, x, y - 32, ON_BOTH, -1);
        }
        drawPictureOnBoth(launchLakituPictures[i], x, y, -1, -1);
    }
}

void VersusLakituLaunch::sendLakitusAway()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        if (lakitus[i].used) {
            lakitus[i].state = LAKITU_LEAVES;
            lakitus[i].timer = LEAVE_FRAMES;
        }
    }
}

void VersusLakituLaunch::gatherLakitu(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (!lakitu.used)
        return;
    lakitu.direction = 0;
    lakitu.speed = 0;
    lakitu.timer = GATHER_FRAMES;
    lakitu.state = LAKITU_GATHERS;
    lakitu.nameHidden = true;
}

// Eggs that come down on this player's Lakitus: into the basket, or back up from its rim.
void VersusLakituLaunch::checkCatch(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.state == LAKITU_WAITS || lakitu.step == FLIGHT_STARTS || lakitu.state >= LAKITU_GATHERS)
        return;
    for (s32 i = 0; i < LAUNCH_SHOTS; i++) {
        Shot& shot = shots[i];
        if (!shot.used || shot.state < SHOT_FLIES || shot.speedY <= FX32(2))
            continue;
        s32 distanceX = (lakitu.x - shot.x) >> 12;
        s32 distanceY = (lakitu.y - shot.y) >> 12;
        if (distanceX < -LAKITU_REACH || distanceX > LAKITU_REACH || distanceY < 0 || distanceY > 8)
            continue;
        if (distanceX >= -BASKET_REACH && distanceX <= BASKET_REACH) {
            caughtShots[index][lakitu.caughtCount & 0x7F] = shot.player;
            lakitu.caughtCount++;
            shot.visible = false;
            shot.used = false;
            addCloud(shot.x, shot.y);
            Sound::playSFXAt(Sound::SFX_MGM_BALL_IN, shot.x);
            if (!lakitu.nameHidden && index == shot.player)
                lakitu.nameHidden = true;
        } else if (distanceX >= -RIM_REACH && distanceX <= RIM_REACH) {
            shot.speedX = lakitu.speedX + (distanceX < 0 ? -REBOUND_SPEED : REBOUND_SPEED);
            shot.speedY = FX32(-2);
            Sound::playGameSFX(Sound::SFX_MGM_BALL_FLICK);
        } else {
            shot.speedX = distanceX >= 0 ? -REBOUND_SPEED : REBOUND_SPEED;
            shot.speedY = FX32(-2.5);
            Sound::playGameSFX(Sound::SFX_MGM_BALL_FLICK);
        }
    }
}

// A frame less to wait. False: it was over.
static inline bool waitLakitu(VersusLakituLaunch::Lakitu& lakitu)
{
    if (lakitu.timer == 0)
        return false;
    lakitu.timer--;
    if ((s16)lakitu.timer < 0)
        lakitu.timer = 0;
    return true;
}

void VersusLakituLaunch::updateLakituLeaving(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 first = launchLeaveFirst[Net::connectedConsoleCount];
    if (lakitu.timer != 0) {
        lakitu.timer--;
        if ((s16)lakitu.timer > 0)
            return;
        lakitu.speedY = 0;
        lakitu.speedX = launchLeaveSpeeds[first + index];
        return;
    }
    lakitu.x += lakitu.speedX;
    lakitu.y += lakitu.speedY;
    lakitu.speedY -= 0x20;
    if (lakitu.speedX > 0) {
        if (lakitu.speedX <= FX32(0.75))
            lakitu.speedX += 0x80;
    } else if (lakitu.speedX < 0) {
        if (lakitu.speedX >= FX32(-0.75))
            lakitu.speedX -= 0x80;
    }
    if (lakitu.y >> 12 <= LEFT_Y) {
        lakitu.used = false;
        lakitu.visible = false;
    }
}

void VersusLakituLaunch::updateLakituCounting(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (waitLakitu(lakitu) || lakitu.caughtCount == 0)
        return;
    lakitu.caughtCount--;
    lakitu.timer = NEXT_SHOT_FRAMES;
    addCountedShot(lakitu.x >> 12, lakitu.y >> 12, lakitu.caughtCount & 1, index);
}

void VersusLakituLaunch::updateLakituGathering(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (waitLakitu(lakitu))
        return;
    s32 countX = launchCountX[launchCountFirst[Net::connectedConsoleCount] + index];
    lakitu.direction = Math::atan2(COUNT_Y - (lakitu.y >> 12), countX - (lakitu.x >> 12));
    lakitu.x += FX_Mul(FX_Cos(lakitu.direction), lakitu.speed);
    lakitu.y += FX_Mul(FX_Sin(lakitu.direction), lakitu.speed);
    lakitu.speed += 0x100;
    s32 distanceX = (lakitu.x >> 12) - countX;
    s32 distanceY = (lakitu.y >> 12) - COUNT_Y;
    if (distanceX < -3 || distanceX > 3 || distanceY < -3 || distanceY > 3)
        return;
    lakitu.x = countX << 12;
    lakitu.y = FX32(COUNT_Y);
    lakitu.state = LAKITU_COUNTS;
    startCheering();
    lakitu.timer = COUNT_WAIT_FRAMES;
    if (index & 1)
        lakitu.timer += 32;
}

static inline void playFlightSound(VersusLakituLaunch::Lakitu& lakitu)
{
    lakitu.soundID = Sound::runSound(lakitu.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_JUGEM_FLOAT, Sound::SET_PAN, 0, 0,
                                     Sound::getPan(lakitu.x), 0);
}

// On the way in, faster and faster, to where the flight begins.
static inline void comeToX(VersusLakituLaunch::Lakitu& lakitu, s32 placeX, fx32 acceleration)
{
    lakitu.x += lakitu.speedX;
    s32 x = lakitu.x >> 12;
    if (lakitu.speedX > 0) {
        lakitu.speedX += acceleration;
        if (x >= placeX) {
            lakitu.x = placeX << 12;
            lakitu.speedX = 0;
        }
    } else if (lakitu.speedX < 0) {
        lakitu.speedX -= acceleration;
        if (x <= placeX) {
            lakitu.x = placeX << 12;
            lakitu.speedX = 0;
        }
    }
}

// ---------------------------------------------------------------- an eight that lies on its side

void VersusLakituLaunch::flyEight(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    lakitu.x = FX_Mul(FX_CosIdx(lakitu.angleX), lakitu.radiusX) + FLIGHT_CENTER_X;
    lakitu.y = FX_Mul(FX_SinIdx(lakitu.angleY), lakitu.radiusY) + FLIGHT_CENTER_Y;
    lakitu.angleX += lakitu.speedX;
    lakitu.angleX &= 0xFFFF;
    lakitu.angleY += lakitu.speedY;
    lakitu.angleY &= 0xFFFF;
}

void VersusLakituLaunch::comeDownForEight(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 place = launchEightFirst[Net::connectedConsoleCount] + index;
    lakitu.y += lakitu.speedY;
    if (lakitu.speedY < SINK_SPEED)
        lakitu.speedY += 0x30;
    if (lakitu.y >> 12 >= launchEightY[place]) {
        lakitu.y = launchEightY[place] << 12;
        lakitu.speedX = CIRCLE_SPEED;
        lakitu.speedY = EIGHT_SPEED_Y;
        lakitu.step = FLIGHT_GOES_ON;
        return;
    }
    comeToX(lakitu, launchEightX[place], 0x14);
}

void VersusLakituLaunch::startEight(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 count = Net::connectedConsoleCount;
    const s32* start = launchEightStart[count];
    lakitu.step = FLIGHT_COMES_DOWN;
    lakitu.visible = true;
    lakitu.x = start[START_X * count + index] << 12;
    lakitu.speedX = start[START_SPEED * count + index];
    lakitu.y = launchEightStartY[count][index] << 12;
    lakitu.radiusX = FLIGHT_RADIUS;
    lakitu.radiusY = EIGHT_RADIUS_Y;
    lakitu.angleX = start[START_ANGLE_X * count + index];
    lakitu.angleY = start[START_ANGLE_Y * count + index];
    lakitu.speedY = SINK_SPEED;
}

void VersusLakituLaunch::updateLakituEight(s32 index)
{
    (this->*eightFunctions[lakitus[index].step])(index);
    playFlightSound(lakitus[index]);
}

// ---------------------------------------------------------------- a square

// Along one side: slower again before the corner. direction: 1 or -1. True when it is there.
static inline bool flyToCorner(fx32& place, fx32& speed, s32 corner, s32 direction)
{
    place += speed;
    s32 pixel = place >> 12;
    if (pixel * direction >= corner * direction - SQUARE_BRAKE && speed * direction > MIN_SQUARE_SPEED)
        speed -= 0x10 * direction;
    else if (speed * direction < MAX_SQUARE_SPEED)
        speed += 0x40 * direction;
    if (pixel * direction < corner * direction)
        return false;
    place = corner << 12;
    return true;
}

void VersusLakituLaunch::flySquare(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 nextSide;
    if (lakitu.side & SIDE_VERTICAL) {
        if (lakitu.side & SIDE_BACK) {
            if (!flyToCorner(lakitu.y, lakitu.speedY, SQUARE_TOP, -1))
                return;
            nextSide = SIDE_TOP;
        } else {
            if (!flyToCorner(lakitu.y, lakitu.speedY, SQUARE_BOTTOM, 1))
                return;
            nextSide = SIDE_BACK;
        }
    } else {
        if (lakitu.side & SIDE_BACK) {
            if (!flyToCorner(lakitu.x, lakitu.speedX, SQUARE_RIGHT, 1))
                return;
            nextSide = SIDE_RIGHT;
        } else {
            if (!flyToCorner(lakitu.x, lakitu.speedX, SQUARE_LEFT, -1))
                return;
            nextSide = SIDE_VERTICAL;
        }
    }
    lakitu.speedX = 0;
    lakitu.speedY = 0;
    lakitu.side = nextSide;
}

void VersusLakituLaunch::comeDownForSquare(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 place = launchSquareFirst[Net::connectedConsoleCount] + index;
    lakitu.y += lakitu.speedY;
    lakitu.speedY += 0x40;
    if (lakitu.y >> 12 >= launchSquareY[place]) {
        lakitu.y = launchSquareY[place] << 12;
        lakitu.speedX = 0;
        lakitu.speedY = 0;
        lakitu.step = FLIGHT_GOES_ON;
    }
    comeToX(lakitu, launchSquareX[place], 0x28);
}

void VersusLakituLaunch::startSquare(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 count = Net::connectedConsoleCount;
    const s32* start = launchSquareStart[count];
    lakitu.step = FLIGHT_COMES_DOWN;
    lakitu.visible = true;
    lakitu.x = start[START_X * count + index] << 12;
    lakitu.speedX = start[START_SPEED * count + index];
    lakitu.y = launchSquareStartY[count][index] << 12;
    lakitu.side = start[START_SIDE * count + index];
    lakitu.speedY = SINK_SPEED;
}

void VersusLakituLaunch::updateLakituSquare(s32 index)
{
    (this->*squareFunctions[lakitus[index].step])(index);
    playFlightSound(lakitus[index]);
}

// ---------------------------------------------------------------- a circle, a little flat

void VersusLakituLaunch::flyCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    lakitu.x = FX_Mul(FX_CosIdx(lakitu.angleX), lakitu.radiusX) + FLIGHT_CENTER_X;
    fx32 height = FX_Mul(FX_SinIdx(lakitu.angleX), lakitu.radiusY);
    lakitu.y = (height >> 1) + (height >> 2) + FLIGHT_CENTER_Y;
    lakitu.angleX += lakitu.speedX;
    lakitu.angleX &= 0xFFFF;
}

void VersusLakituLaunch::comeDownForCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 place = launchCircleFirst[Net::connectedConsoleCount] + index;
    lakitu.y += lakitu.speedY;
    if (lakitu.speedY < SINK_SPEED)
        lakitu.speedY += 0x30;
    if (lakitu.y >> 12 >= launchCircleY[place]) {
        lakitu.y = launchCircleY[place] << 12;
        lakitu.speedX = CIRCLE_SPEED;
        lakitu.speedY = CIRCLE_SPEED;
        lakitu.step = FLIGHT_GOES_ON;
        return;
    }
    comeToX(lakitu, launchCircleX[place], 0x14);
}

void VersusLakituLaunch::startCircle(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    s32 count = Net::connectedConsoleCount;
    const s32* start = launchCircleStart[count];
    lakitu.step = FLIGHT_COMES_DOWN;
    lakitu.visible = true;
    lakitu.x = start[START_X * count + index] << 12;
    lakitu.speedX = start[START_SPEED * count + index];
    lakitu.y = launchCircleStartY[count][index] << 12;
    lakitu.radiusX = FLIGHT_RADIUS;
    lakitu.radiusY = FLIGHT_RADIUS;
    lakitu.angleX = start[START_ANGLE_X * count + index];
    lakitu.speedY = SINK_SPEED;
}

void VersusLakituLaunch::updateLakituCircling(s32 index)
{
    (this->*circleFunctions[lakitus[index].step])(index);
    playFlightSound(lakitus[index]);
}

// ----------------------------------------------------------------

void VersusLakituLaunch::updateLakituWaiting(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (waitLakitu(lakitu))
        return;
    lakitu.state = LAKITU_CIRCLES + pattern;
    lakitu.step = FLIGHT_STARTS;
}

void VersusLakituLaunch::updateLakitus()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        s32 player = getPlayerInOrder(i);
        if (!lakitus[player].used)
            continue;
        (this->*lakituFunctions[lakitus[player].state])(player);
        checkCatch(player);
    }
}

void VersusLakituLaunch::setupLakitus()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        Lakitu& lakitu = lakitus[i];
        lakitu.used = true;
        lakitu.state = LAKITU_WAITS;
        lakitu.step = FLIGHT_STARTS;
        lakitu.timer = 16;
        lakitu.soundID = 0;
        lakitu.radiusX = 0;
        lakitu.radiusY = 0;
        lakitu.unk3C = 0;
        lakitu.unk3D = 0;
        lakitu.unk3E = 0;
        lakitu.nameHidden = false;
    }
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++)
        unk14E6[i] = 0;
}

void VersusLakituLaunch::clearLakitus()
{
    for (s32 i = 0; i < LAUNCH_PLAYERS; i++) {
        lakitus[i].used = false;
        lakitus[i].visible = false;
    }
}

}
