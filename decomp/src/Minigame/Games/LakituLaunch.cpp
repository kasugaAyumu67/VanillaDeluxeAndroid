// ov128
#include "Minigame/Games/LakituLaunch.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"

// The Toads, the numbers and clouds and the end; the pipes and the eggs have units of their own.
namespace Minigame {

#define TOAD_Y 104
#define TOAD_PICTURE_FRAMES 4
#define TOAD_TURN_PICTURES 3
#define TOAD_RUN_PICTURES 6
#define TOAD_HOP_PICTURES 8
#define TOAD_STAND_PICTURES 7
#define TOAD_FRONT 16                   // his picture from the front
#define TOAD_START_SPEED FX32(1.5)

#define SIGN_FRAMES 64
#define SIGN_LEFT_X FX32(92)
#define SIGN_RIGHT_X FX32(164)
#define END_FRAMES 64

// toadPictures[]
static const u8 toadTurnLeftPictures[TOAD_TURN_PICTURES] = { 6, 5, 4 };
static const u8 toadTurnRightPictures[TOAD_TURN_PICTURES] = { 4, 5, 6 };
static const u8 toadRunRightPictures[TOAD_RUN_PICTURES] = { 7, 8, 9, 10, 9, 8 };
static const u8 toadRunLeftPictures[TOAD_RUN_PICTURES] = { 0, 1, 2, 3, 2, 1 };
static const u8 toadHopFrames[TOAD_HOP_PICTURES] = { 4, 2, 3, 2, 4, 2, 3, 2 };
static const u8 toadHopPictures[TOAD_HOP_PICTURES] = { 11, 12, 13, 14, 15, 14, 13, 12 };

static const u16 toadStandPictures0[TOAD_STAND_PICTURES] = { 16, 19, 20, 19, 20, 19, 16 };
static const u16 toadStandPictures1[TOAD_STAND_PICTURES] = { 16, 17, 18, 17, 18, 17, 16 };
static const u16* const toadStandPictures[LakituLaunch::TOAD_COUNT] = { toadStandPictures0, toadStandPictures1 };
static const u16 toadStandFrames[TOAD_STAND_PICTURES] = { 5, 5, 80, 8, 80, 5, 75 };

// Where each Toad turns around, from where on he gets slower, and his place.
static const s32 toadPlaces[LakituLaunch::TOAD_COUNT] = { 64, 192 };
static const s32 toadLeftPlaces[3][LakituLaunch::TOAD_COUNT] = { { 32, 160 }, { 40, 168 }, { 64, 192 } };
static const s32 toadRightPlaces[3][LakituLaunch::TOAD_COUNT] = { { 96, 224 }, { 88, 216 }, { 64, 192 } };

const LakituLaunch::Function LakituLaunch::toadFunctions[TOAD_STATE_COUNT] = {
    &LakituLaunch::updateToadNew, &LakituLaunch::updateToadStanding, &LakituLaunch::updateToadRunningLeft,
    &LakituLaunch::updateToadRunningRight, &LakituLaunch::updateToadChoosing
};

LakituLaunch::~LakituLaunch()
{
}

// ---------------------------------------------------------------- the Toads

void LakituLaunch::drawToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        const Toad& toad = toads[i];
        if (toad.visible)
            drawPictureOnBoth(toadPictures[toad.picture], toad.x >> 12, toad.y >> 12, OWN_PALETTE, 2);
    }
}

void LakituLaunch::exciteToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        toads[i].excited = true;
        toads[i].lastChoice = NO_CHOICE;
        toads[i].repeats = 0;
        toads[i].sameChoices = 0;
    }
}

void LakituLaunch::checkSpinies(s32 index)
{
    Toad& toad = toads[index];
    s32 count = 0;
    for (s32 i = 0; i < EGG_COUNT; i++) {
        const Egg& egg = eggs[i];
        if (!egg.active || egg.state < EGG_FALLS)
            continue;
        s32 distanceX = (egg.x - toad.x) >> 12;
        s32 distanceY = (egg.y - toad.y) >> 12;
        if (distanceX >= -24 && distanceX <= 24 && distanceY >= 0 && distanceY <= 64) {
            count++;
            break;
        }
    }
    if (count == 0)
        return;
    if (getRandomBelow(2)) {
        toad.state = TOAD_RUNS_RIGHT;
        toad.step = TOAD_RUNS;
        toad.speed = TOAD_START_SPEED;
        toad.picture = TOAD_FRONT;
        toad.frame = 0;
        toad.timer = 0;
        toad.toRight = true;
    } else {
        toad.state = TOAD_RUNS_LEFT;
        toad.step = TOAD_RUNS;
        toad.speed = -TOAD_START_SPEED;
        toad.picture = TOAD_FRONT;
        toad.frame = 0;
        toad.timer = 0;
        toad.toRight = false;
    }
}

static inline void startHopping(LakituLaunch::Toad& toad)
{
    toad.state = LakituLaunch::TOAD_STANDS;
    toad.repeats = getRandomBelow(2);
}

static inline void startRunning(LakituLaunch::Toad& toad, bool toRight)
{
    if (toRight) {
        toad.state = LakituLaunch::TOAD_RUNS_RIGHT;
        toad.speed = TOAD_START_SPEED;
    } else {
        toad.state = LakituLaunch::TOAD_RUNS_LEFT;
        toad.speed = -TOAD_START_SPEED;
    }
    toad.repeats = getRandomBelow(6) + 1;
}

// While he is excited: he hops or runs, but never more than twice the same.
void LakituLaunch::updateToadChoosing(s32 index)
{
    Toad& toad = toads[index];
    s32 choice = 0;
    if (getRandomBelow(2)) {
        choice = 1;
        startRunning(toad, getRandomBelow(4) != 0);
    } else {
        startHopping(toad);
    }
    if (toad.lastChoice != NO_CHOICE) {
        if (choice == toad.lastChoice) {
            toad.sameChoices++;
            if (toad.sameChoices >= 2) {
                if (choice != 0) {
                    startHopping(toad);
                    choice = 0;
                } else {
                    startRunning(toad, getRandomBelow(2) != 0);
                    choice = 1;
                }
            }
        } else {
            toad.sameChoices = 0;
        }
    }
    toad.lastChoice = choice;
    toad.step = TOAD_RUNS;
    toad.picture = TOAD_FRONT;
    toad.frame = 0;
    toad.timer = 0;
    toad.toRight = true;
}

void LakituLaunch::updateToadRunningRight(s32 index)
{
    Toad& toad = toads[index];
    if (toad.step == TOAD_TURNS) {
        toad.timer++;
        if (toad.timer < TOAD_PICTURE_FRAMES)
            return;
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_TURN_PICTURES) {
            toad.frame = 0;
            toad.state = TOAD_RUNS_LEFT;
            if (toad.excited && toad.repeats != 0) {
                toad.step = TOAD_RUNS;
                toad.repeats--;
                return;
            }
            toad.step = TOAD_RETURNS;
            return;
        }
        toad.picture = toadTurnLeftPictures[toad.frame];
        return;
    }
    toad.timer++;
    if (toad.timer >= TOAD_PICTURE_FRAMES) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_RUN_PICTURES)
            toad.frame = 0;
        toad.picture = toadRunRightPictures[toad.frame];
    }
    toad.x += toad.speed;
    s32 x = toad.x >> 12;
    if (toad.step == TOAD_RETURNS && x >= toadRightPlaces[2][index]) {
        toad.x = toadRightPlaces[2][index] << 12;
        toad.speed = 0;
        toad.step = TOAD_RUNS;
        toad.state = TOAD_NEW;
        return;
    }
    if (x >= toadRightPlaces[1][index]) {
        if (toad.speed >= FX32(0.5))
            toad.speed -= FX32(0.03125);
    } else {
        toad.speed += FX32(0.03125);
    }
    if (x < toadRightPlaces[0][index])
        return;
    toad.x = toadRightPlaces[0][index] << 12;
    toad.speed = -FX32(1);
    toad.step++;
    toad.timer = 0;
    toad.frame = 0;
    toad.picture = toadTurnLeftPictures[0];
}

void LakituLaunch::updateToadRunningLeft(s32 index)
{
    Toad& toad = toads[index];
    if (toad.step == TOAD_TURNS) {
        toad.timer++;
        if (toad.timer < TOAD_PICTURE_FRAMES)
            return;
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_TURN_PICTURES) {
            toad.frame = 0;
            toad.state = TOAD_RUNS_RIGHT;
            if (toad.excited && toad.repeats != 0) {
                toad.step = TOAD_RUNS;
                toad.repeats--;
                return;
            }
            toad.step = TOAD_RETURNS;
            return;
        }
        toad.picture = toadTurnRightPictures[toad.frame];
        return;
    }
    toad.timer++;
    if (toad.timer >= TOAD_PICTURE_FRAMES) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_RUN_PICTURES)
            toad.frame = 0;
        toad.picture = toadRunLeftPictures[toad.frame];
    }
    toad.x += toad.speed;
    s32 x = toad.x >> 12;
    if (toad.step == TOAD_RETURNS && x <= toadLeftPlaces[2][index]) {
        toad.x = toadLeftPlaces[2][index] << 12;
        toad.speed = 0;
        toad.step = TOAD_RUNS;
        toad.state = TOAD_NEW;
        return;
    }
    if (x <= toadLeftPlaces[1][index]) {
        if (toad.speed <= -FX32(0.5))
            toad.speed += FX32(0.03125);
    } else {
        toad.speed -= FX32(0.03125);
    }
    if (x > toadLeftPlaces[0][index])
        return;
    toad.x = toadLeftPlaces[0][index] << 12;
    toad.speed = FX32(1);
    toad.step++;
    toad.timer = 0;
    toad.frame = 0;
    toad.picture = toadTurnRightPictures[0];
}

void LakituLaunch::updateToadStanding(s32 index)
{
    Toad& toad = toads[index];
    if (toad.excited) {
        toad.timer++;
        if (toad.timer >= toadHopFrames[toad.frame]) {
            toad.timer = 0;
            toad.frame++;
            if (toad.frame >= TOAD_HOP_PICTURES) {
                toad.frame = 0;
                if (toad.repeats == 0) {
                    toad.state = TOAD_CHOOSES;
                    toad.picture = TOAD_FRONT;
                    return;
                }
                toad.repeats--;
            }
        }
        toad.picture = toadHopPictures[toad.frame];
        return;
    }
    toad.timer++;
    if (toad.timer >= toadStandFrames[toad.frame]) {
        toad.timer = 0;
        toad.frame++;
        if (toad.frame >= TOAD_STAND_PICTURES)
            toad.frame = 0;
        toad.picture = toadStandPictures[index][toad.frame];
    }
    checkSpinies(index);
}

void LakituLaunch::updateToadNew(s32 index)
{
    Toad& toad = toads[index];
    toad.picture = TOAD_FRONT;
    toad.frame = 0;
    toad.timer = 0;
    toad.visible = true;
    toad.state = TOAD_STANDS;
}

void LakituLaunch::updateToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        if (toads[i].active)
            (this->*toadFunctions[toads[i].state])(i);
    }
}

void LakituLaunch::addToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        toads[i].active = true;
        toads[i].visible = false;
        toads[i].state = TOAD_NEW;
        toads[i].step = TOAD_RUNS;
        toads[i].picture = 0;
        toads[i].frame = 0;
        toads[i].toRight = false;
        toads[i].x = toadPlaces[i] << 12;
        toads[i].y = FX32(TOAD_Y);
    }
}

void LakituLaunch::clearToads()
{
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        toads[i].active = false;
        toads[i].visible = false;
        toads[i].excited = false;
    }
}

// Not the same as in the last game.
void LakituLaunch::choosePattern()
{
    if (score != 0) {
        s32 newPattern = getRandomBelow(PATTERN_COUNT);
        if (pattern == newPattern) {
            newPattern += getRandomBelow(PATTERN_COUNT - 1) + 1;
            if (newPattern >= PATTERN_COUNT)
                newPattern -= PATTERN_COUNT;
        }
        pattern = newPattern;
    } else {
        pattern = getRandomBelow(PATTERN_COUNT);
    }
}

// ---------------------------------------------------------------- numbers and clouds

void LakituLaunch::drawSigns()
{
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        const Sign& sign = signs[i];
        if (sign.visible)
            drawNumber(sign.x >> 12, sign.y >> 12, sign.number, ON_BOTH, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
    }
}

void LakituLaunch::updateSigns()
{
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        Sign& sign = signs[i];
        if (!sign.active)
            continue;
        if (!sign.stopped) {
            sign.y += sign.speed;
            sign.speed -= FX32(0.125);
            if (sign.timer == 48)
                sign.stopped++;
        }
        if (sign.timer != 0) {
            sign.timer--;
        } else {
            sign.visible = false;
            sign.active = false;
            sign.timer = 0;
        }
    }
}

void LakituLaunch::addSign(fx32 x, fx32 y, s32 number)
{
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        Sign& sign = signs[i];
        if (!sign.active) {
            sign.active = true;
            sign.visible = true;
            if (x >= FX32(128))
                sign.x = SIGN_RIGHT_X;
            else
                sign.x = SIGN_LEFT_X;
            sign.y = y + FX32(72);
            sign.unkC = 0;
            sign.speed = 0;
            sign.number = number;
            sign.stopped = false;
            sign.timer = SIGN_FRAMES;
            return;
        }
    }
}

void LakituLaunch::drawClouds()
{
    for (s32 i = 0; i < CLOUD_COUNT; i++) {
        const Cloud& cloud = clouds[i];
        if (cloud.visible)
            drawPictureOnBoth(toadCloudPictures[cloud.picture], cloud.x >> 12, cloud.y >> 12, OWN_PALETTE,
                              OWN_PRIORITY);
    }
}

void LakituLaunch::updateClouds()
{
    for (s32 i = 0; i < CLOUD_COUNT; i++) {
        Cloud& cloud = clouds[i];
        if (!cloud.active)
            continue;
        cloud.timer++;
        if (cloud.timer >= 8) {         // stays there: the others come in every frame
            cloud.picture++;
            if (cloud.picture >= 4) {
                cloud.active = false;
                cloud.picture = 0;
                cloud.visible = false;
            }
        }
    }
}

void LakituLaunch::addCloud(fx32 x, fx32 y)
{
    for (s32 i = 0; i < CLOUD_COUNT; i++) {
        Cloud& cloud = clouds[i];
        if (!cloud.active) {
            cloud.x = x;
            cloud.y = y;
            cloud.active = true;
            cloud.timer = 0;
            cloud.unk8 = 0;
            cloud.unkC = 0;
            cloud.visible = true;
            cloud.picture = 0;
            return;
        }
    }
}

// ---------------------------------------------------------------- the end

void LakituLaunch::drawPointCount()
{
    if (state >= COUNT_EGGS)
        drawPoints(getPoints(), 6);
}

void LakituLaunch::drawRecordCount()
{
    if (state >= COUNT_EGGS)
        drawRecord(getRecord());
}

void LakituLaunch::end(s32 newRecord)
{
    state = OVER;
    endTimer = END_FRAMES;
    clearSlingBand();
    this->newRecord = newRecord;
    clearEggs();
}

void LakituLaunch::checkCounted()
{
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        if (pipes[i].eggs != 0 && pipes[i].active)
            return;
    }
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        if (pipes[i].state != PIPE_THROWS_OUT && pipes[i].active)
            return;
    }
    s32 count = 0;
    for (s32 i = 0; i < EGG_COUNT; i++) {
        if (eggs[i].active) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    if (isNewRecord())
        end(true);
    else
        end(false);
    sendPipesAway();
}

}
