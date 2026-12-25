// ov128
#include "Minigame/Games/LakituLaunch.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Program.hpp"

// The pipes and the Lakitus who carry them. They only move over the upper screen, but for a pipe that falls.
namespace Minigame {

#define PIPE_LEFT_X 32
#define PIPE_MIDDLE_X 128
#define PIPE_RIGHT_X 224
#define PIPE_START_Y -FX32(248)
#define PIPE_GROUND_Y 160
#define PIPE_SLOWEST FX32(0.25)
#define PIPE_ACCELERATION FX32(0.03125)
#define PIPE_BRAKE 8

#define RECTANGLE_TOP -192
#define RECTANGLE_BOTTOM -64
#define CIRCLE_RADIUS FX32(80)
#define CIRCLE_Y FX32(128)              // above the lower screen

#define CATCHES_PER_FALL 4

static GXOamAttr carriedPipeSprites[] = {
    SPRITE(-40, 0, SPRITE_32X16 | SPRITE_FLIP_H, 144, 1),
    SPRITE(-40, 16, SPRITE_32X16, 208, 1),
    SPRITE(8, 0, SPRITE_32X32, 144, 1),
    LAST_SPRITE(-32, -18, SPRITE_64X32, 152, 3)
};
static GXOamAttr* carriedPipePicture = carriedPipeSprites;

// All these by pattern, for each of the two pipes.
static const u8 pipeCounts[LakituLaunch::PATTERN_COUNT] = { 2, 2, 2, 2, 2, 2 };

static const fx32 pipeSpeeds0[2] = { FX32(0.75), FX32(0.75) };          // to and fro
static const fx32 pipeSpeeds1[2] = { FX32(0.75), FX32(0.75) };
static const fx32 pipeSpeeds2[2] = { FX32(2), FX32(0.5) };
static const fx32 pipeSpeeds3[2] = { FX32(0.75), FX32(0.75) };
static const fx32 pipeSpeeds4[2] = { FX32(0.75), FX32(0.75) };
static const fx32 pipeSpeeds5[2] = { FX32(0.75), FX32(0.75) };
static const fx32* const pipeSpeeds[LakituLaunch::PATTERN_COUNT] = {
    pipeSpeeds0, pipeSpeeds1, pipeSpeeds2, pipeSpeeds3, pipeSpeeds4, pipeSpeeds5
};

static const s32 countPlaces0[2] = { -80, -144 };                       // y while they throw the eggs out
static const s32 countPlaces1[2] = { -80, -144 };
static const s32 countPlaces2[2] = { -80, -144 };
static const s32 countPlaces3[2] = { -80, -144 };
static const s32 countPlaces4[2] = { -80, -144 };
static const s32 countPlaces5[2] = { -80, -144 };
static const s32* const countPlaces[LakituLaunch::PATTERN_COUNT] = {
    countPlaces0, countPlaces1, countPlaces2, countPlaces3, countPlaces4, countPlaces5
};

static const s32 pipePlaces0[2] = { -72, -168 };                        // y where they come to
static const s32 pipePlaces1[2] = { -128, -128 };
static const s32 pipePlaces2[2] = { -72, -168 };
static const s32 pipePlaces3[2] = { -128, -128 };
static const s32 pipePlaces4[2] = { -104, -152 };
static const s32 pipePlaces5[2] = { -104, -152 };
static const s32* const pipePlaces[LakituLaunch::PATTERN_COUNT] = {
    pipePlaces0, pipePlaces1, pipePlaces2, pipePlaces3, pipePlaces4, pipePlaces5
};

const s32 LakituLaunch::crossingPlaces[2] = { -104, -152 };             // y at the edges
static const fx32 leavingSpeeds[LakituLaunch::PIPE_COUNT] = { FX32(0.25), -FX32(0.25), 0 };

const LakituLaunch::Function LakituLaunch::pipeFunctions[PIPE_STATE_COUNT] = {
    &LakituLaunch::updatePipeWaiting, &LakituLaunch::updatePipeComing, &LakituLaunch::updatePipeToAndFro,
    &LakituLaunch::updatePipeInRectangle, &LakituLaunch::updatePipeInCircle, &LakituLaunch::updatePipeInWaves,
    &LakituLaunch::updatePipeCrossing, &LakituLaunch::updatePipeResting, &LakituLaunch::updatePipeSinking,
    &LakituLaunch::updatePipeFalling, &LakituLaunch::updatePipeShaking, &LakituLaunch::updatePipeRising,
    &LakituLaunch::updatePipeGoingToMiddle, &LakituLaunch::updatePipeThrowingOut, &LakituLaunch::updatePipeLeaving
};

void LakituLaunch::drawPipes()
{
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        if (pipes[i].visible)
            drawPictureOnBoth(carriedPipePicture, pipes[i].x >> 12, pipes[i].y >> 12, OWN_PALETTE, OWN_PRIORITY);
    }
}

void LakituLaunch::sendPipesAway()
{
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        if (pipes[i].active) {
            pipes[i].state = PIPE_LEAVES;
            pipes[i].timer = 136;
        }
    }
}

void LakituLaunch::sendPipeToMiddle(s32 index)
{
    Pipe& pipe = pipes[index];
    if (!pipe.active)
        return;
    pipe.angle = 0;
    pipe.speed = 0;
    pipe.timer = 64;
    pipe.state = PIPE_GOES_TO_MIDDLE;
}

// Falling eggs go in, or bounce off the rim: from its inner half to the middle, from the outer one away from it.
void LakituLaunch::checkCaught(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.state == PIPE_WAITS || pipe.state >= PIPE_GOES_TO_MIDDLE)
        return;
    for (s32 i = 0; i < EGG_COUNT; i++) {
        Egg& egg = eggs[i];
        if (!egg.active || egg.state < EGG_FLIES || egg.speedY <= FX32(2))
            continue;
        s32 distanceX = (pipe.x - egg.x) >> 12;
        s32 distanceY = (pipe.y - egg.y) >> 12;
        if (distanceX < -48 || distanceX > 48 || distanceY < 0 || distanceY > 8)
            continue;
        if (distanceX >= -16 && distanceX <= 16) {
            pipe.eggs++;
            egg.visible = false;
            egg.active = false;
            addCloud(egg.x, egg.y);
            Sound::playSFXAt(Sound::SFX_MGM_BALL_IN, egg.x);
            countCatch(index);
        } else if (distanceX >= -32 && distanceX <= 32) {
            if (distanceX >= 0)
                egg.speedX = pipe.speedX + FX32(1.5);
            else
                egg.speedX = pipe.speedX - FX32(1.5);
            egg.speedY = -FX32(2);
            Sound::playGameSFX(Sound::SFX_MGM_BALL_FLICK);
        } else {
            if (distanceX < 0)
                egg.speedX = FX32(1.5);
            else
                egg.speedX = -FX32(1.5);
            egg.speedY = -FX32(2.5);
            Sound::playGameSFX(Sound::SFX_MGM_BALL_FLICK);
        }
    }
}

void LakituLaunch::updatePipeLeaving(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        if ((s16)pipe.timer > 0)
            return;
        pipe.speedY = 0;
        pipe.speedX = leavingSpeeds[index];
        pipe.toRight = index;           // here 0 is to the right
        return;
    }
    pipe.x += pipe.speedX;
    pipe.y += pipe.speedY;
    pipe.speedY -= FX32(0.0078125);
    if (pipe.toRight == 0) {
        if (pipe.speedX <= FX32(0.75))
            pipe.speedX += PIPE_ACCELERATION;
    } else if (pipe.toRight == 1) {
        if (pipe.speedX >= -FX32(0.75))
            pipe.speedX -= PIPE_ACCELERATION;
    }
    if (pipe.y >> 12 <= -288) {
        pipe.active = false;
        pipe.visible = false;
    }
}

void LakituLaunch::updatePipeThrowingOut(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        if ((s16)pipe.timer < 0)
            pipe.timer = 0;
        return;
    }
    if (pipe.eggs == 0)
        return;
    pipe.eggs--;
    pipe.timer = 48;
    throwOutEgg(pipe.x >> 12, pipe.y >> 12, pipe.eggs & 1);
}

void LakituLaunch::updatePipeGoingToMiddle(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        if ((s16)pipe.timer < 0)
            pipe.timer = 0;
        return;
    }
    s32 y = countPlaces[pattern][index];
    pipe.angle = Math::atan2(y - (pipe.y >> 12), PIPE_MIDDLE_X - (pipe.x >> 12));
    pipe.x += FX_Mul(FX_Cos(pipe.angle), pipe.speed);
    pipe.y += FX_Mul(FX_Sin(pipe.angle), pipe.speed);
    pipe.speed += FX32(0.0625);
    s32 distanceX = (pipe.x >> 12) - PIPE_MIDDLE_X;
    s32 distanceY = (pipe.y >> 12) - y;
    if (distanceX < -3 || distanceX > 3 || distanceY < -3 || distanceY > 3)
        return;
    pipe.x = FX32(PIPE_MIDDLE_X);
    pipe.y = y << 12;
    pipe.state = PIPE_THROWS_OUT;
    exciteToads();
    pipe.timer = 64;
    if (index & 1)                      // by turns with the other
        pipe.timer += 32;
}

void LakituLaunch::updatePipeRising(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        return;
    }
    pipe.y += pipe.speedY;
    pipe.speedY -= FX32(0.0625);
    if (pipe.y > pipe.savedY)
        return;
    pipe.y = pipe.savedY;
    pipe.state = pipe.savedState;
    pipe.speedX = pipe.savedSpeedX;
    pipe.speedY = pipe.savedSpeedY;
}

void LakituLaunch::updatePipeShaking(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.x += pipe.speedX;
    if (pipe.shakesLeft == 0) {
        pipe.speedX += FX32(0.125);
        if (pipe.speedX >= FX32(1.5))
            pipe.shakesLeft = 1;
    } else if (pipe.shakesLeft == 1) {
        pipe.speedX -= FX32(0.125);
        if (pipe.speedX <= -FX32(1.5))
            pipe.shakesLeft = 0;
    }
    if (pipe.timer != 0) {
        pipe.timer--;
        return;
    }
    s32 distance = (pipe.x - pipe.savedX) >> 12;
    if (distance < -2 || distance > 2)
        return;
    pipe.timer = 16;
    pipe.speedY = 0;
    pipe.state = PIPE_RISES;
    pipe.x = pipe.savedX;
    pipe.speedX = 0;
}

void LakituLaunch::updatePipeFalling(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.y += pipe.speedY;
    s32 y = pipe.y >> 12;
    if (pipe.speedY <= FX32(4))
        pipe.speedY += FX32(0.125);
    if (y < PIPE_GROUND_Y)
        return;
    pipe.y = FX32(PIPE_GROUND_Y);
    pipe.state = PIPE_SHAKES;
    pipe.speedY = 0;
    pipe.timer = 64;
    if (getRandomBelow(2)) {
        pipe.speedX = FX32(1);
        pipe.shakesLeft = 0;
    } else {
        pipe.speedX = -FX32(1);
        pipe.shakesLeft = 1;
    }
}

void LakituLaunch::updatePipeSinking(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.y += pipe.speedY;
    s32 distance = (pipe.y - pipe.savedY) >> 12;
    if (distance >= 64) {
        if (pipe.speedY >= FX32(1))
            pipe.speedY -= FX32(0.0625);
    } else if (pipe.speedY <= FX32(4)) {
        pipe.speedY += FX32(0.125);
    }
    if (distance < 96)
        return;
    pipe.timer = 16;
    pipe.speedY = 0;
    pipe.state = PIPE_RISES;
}

void LakituLaunch::countCatch(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.state >= PIPE_SINKS)
        return;
    pipe.catches++;
    if (pipe.catches < CATCHES_PER_FALL)
        return;
    pipe.savedX = pipe.x;
    pipe.savedY = pipe.y;
    pipe.savedState = pipe.state;
    pipe.savedSpeedX = pipe.speedX;
    pipe.savedSpeedY = pipe.speedY;
    pipe.speedX = 0;
    pipe.speedY = FX32(2);
    if (pipe.falls)
        pipe.state = PIPE_FALLS;
    else
        pipe.state = PIPE_SINKS;
    pipe.catches = 0;
    pipe.falls ^= 1;
}

// ---------------------------------------------------------------- the patterns

static inline void playPipeSound(LakituLaunch::Pipe& pipe)
{
    pipe.soundID = Sound::runSound(pipe.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_JUGEM_FLOAT, 0);
}

// A pipe on its way from one end to the other gets faster up to some point and slower from there on. The second one is
// for the way back.
static inline void accelerate(fx32& speed, bool pastMiddle, fx32 maxSpeed)
{
    if (pastMiddle) {
        if (speed >= PIPE_SLOWEST)
            speed -= PIPE_BRAKE;
    } else if (speed <= maxSpeed) {
        speed += PIPE_ACCELERATION;
    }
}

static inline void accelerateBack(fx32& speed, bool pastMiddle, fx32 maxSpeed)
{
    if (pastMiddle) {
        if (speed <= -PIPE_SLOWEST)
            speed += PIPE_BRAKE;
    } else if (speed >= -maxSpeed) {
        speed -= PIPE_ACCELERATION;
    }
}

void LakituLaunch::updatePipeResting(s32 index)
{
    Pipe& pipe = pipes[index];
    playPipeSound(pipe);
    if (pipe.timer != 0) {
        pipe.timer--;
        if ((s16)pipe.timer < 0)
            pipe.timer = 0;
        return;
    }
    if (pattern == RECTANGLE)
        pipe.state = PIPE_IN_RECTANGLE;
    else
        pipe.state = PIPE_TO_AND_FRO;
}

// To each other after the middle.
static inline void crossPaths(LakituLaunch::Pipe& pipe, s32 index)
{
    if (index == 0) {
        if (pipe.speedY <= FX32(0.75))
            pipe.speedY += FX32(0.00390625);
    } else {
        if (pipe.speedY >= -FX32(0.75))
            pipe.speedY -= FX32(0.00390625);
    }
}

// And before it back to the own height.
static inline void returnToPath(LakituLaunch::Pipe& pipe, s32 y, s32 index)
{
    if (index == 0) {
        if (y != LakituLaunch::crossingPlaces[index]) {
            if (pipe.speedY >= -FX32(0.75))
                pipe.speedY -= FX32(0.01171875);
        } else {
            pipe.speedY = 0;
        }
    } else {
        if (y != LakituLaunch::crossingPlaces[index]) {
            if (pipe.speedY <= FX32(0.75))
                pipe.speedY += FX32(0.01171875);
        } else {
            pipe.speedY = 0;
        }
    }
}

void LakituLaunch::updatePipeCrossing(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        return;
    }
    pipe.x += pipe.speedX;
    pipe.y += pipe.speedY;
    s32 x = pipe.x >> 12;
    s32 y = pipe.y >> 12;
    if (pipe.step == 0) {               // to the right
        if (x >= PIPE_RIGHT_X) {
            pipe.timer = 64;
            pipe.step++;
            pipe.speedX = 0;
            pipe.speedY = 0;
            return;
        }
        if (x >= PIPE_MIDDLE_X) {
            if (pipe.speedX >= PIPE_SLOWEST)
                pipe.speedX -= PIPE_BRAKE;
            crossPaths(pipe, index);
        } else {
            if (pipe.speedX <= FX32(0.75))
                pipe.speedX += FX32(0.0078125);
            returnToPath(pipe, y, index);
        }
    } else if (pipe.step == 1) {
        if (x <= PIPE_LEFT_X) {
            pipe.timer = 64;
            pipe.step = 0;
            pipe.speedX = 0;
            pipe.speedY = 0;
            return;
        }
        if (x <= PIPE_MIDDLE_X) {
            if (pipe.speedX <= -PIPE_SLOWEST)
                pipe.speedX += PIPE_BRAKE;
            crossPaths(pipe, index);
        } else {
            if (pipe.speedX >= -FX32(0.75))
                pipe.speedX -= FX32(0.0078125);
            returnToPath(pipe, y, index);
        }
    }
    playPipeSound(pipe);
}

static inline void moveInWave(LakituLaunch::Pipe& pipe)
{
    if (pipe.step == 0) {
        if (pipe.speedY <= FX32(1))
            pipe.speedY += 12;
    } else {
        if (pipe.speedY >= -FX32(1))
            pipe.speedY -= 12;
    }
}

static inline void turnWave(LakituLaunch::Pipe& pipe, fx32 x)
{
    pipe.x = x;
    pipe.speedX = 0;
    pipe.speedY = 0;
    pipe.toRight ^= 1;
    pipe.step ^= 1;
    pipe.timer = 64;
}

void LakituLaunch::updatePipeInWaves(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        return;
    }
    pipe.x += pipe.speedX;
    pipe.y += pipe.speedY;
    s32 x = pipe.x >> 12;
    if (pipe.toRight) {
        accelerate(pipe.speedX, x >= PIPE_MIDDLE_X, FX32(1));
        if (x < PIPE_MIDDLE_X)
            moveInWave(pipe);
        if (x >= PIPE_RIGHT_X)
            turnWave(pipe, FX32(PIPE_RIGHT_X));
    } else {
        accelerateBack(pipe.speedX, x <= PIPE_MIDDLE_X, FX32(1));
        if (x > PIPE_MIDDLE_X)
            moveInWave(pipe);
        if (x <= PIPE_LEFT_X)
            turnWave(pipe, FX32(PIPE_LEFT_X));
    }
    playPipeSound(pipe);
}

void LakituLaunch::updatePipeInCircle(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.x = FX_Mul(FX_Cos(pipe.angle), CIRCLE_RADIUS) + FX32(PIPE_MIDDLE_X);
    pipe.y = FX_Mul(FX_Sin(pipe.angle), CIRCLE_RADIUS) - CIRCLE_Y;
    if (pipe.step == 0)
        pipe.angle += 0x40;
    else
        pipe.angle -= 0x40;
    playPipeSound(pipe);
}

void LakituLaunch::updatePipeInRectangle(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        return;
    }
    if (pipe.step == RECTANGLE_DOWN) {
        pipe.y += pipe.speedY;
        s32 y = pipe.y >> 12;
        accelerate(pipe.speedY, y >= RECTANGLE_BOTTOM - 32, FX32(1));
        if (y >= RECTANGLE_BOTTOM) {
            pipe.y = FX32(RECTANGLE_BOTTOM);
            pipe.speedY = 0;
            pipe.speedX = 0;
            pipe.timer = 0;
            pipe.step++;
            return;
        }
    } else if (pipe.step == RECTANGLE_RIGHT) {
        pipe.x += pipe.speedX;
        s32 x = pipe.x >> 12;
        accelerate(pipe.speedX, x >= PIPE_MIDDLE_X, FX32(1));
        if (x >= PIPE_RIGHT_X) {
            pipe.x = FX32(PIPE_RIGHT_X);
            pipe.speedY = 0;
            pipe.speedX = 0;
            pipe.timer = 0;
            pipe.step++;
            return;
        }
    } else if (pipe.step == RECTANGLE_UP) {
        pipe.y += pipe.speedY;
        s32 y = pipe.y >> 12;
        accelerateBack(pipe.speedY, y <= RECTANGLE_TOP + 32, FX32(1));
        if (y <= RECTANGLE_TOP) {
            pipe.y = FX32(RECTANGLE_TOP);
            pipe.speedX = 0;
            pipe.speedY = 0;
            pipe.timer = 0;
            pipe.step++;
        }
    } else {
        pipe.x += pipe.speedX;
        s32 x = pipe.x >> 12;
        accelerateBack(pipe.speedX, x <= PIPE_MIDDLE_X, FX32(1));
        if (x <= PIPE_LEFT_X) {
            pipe.x = FX32(PIPE_LEFT_X);
            pipe.speedX = 0;
            pipe.speedY = 0;
            pipe.timer = 0;
            pipe.step = RECTANGLE_DOWN;
        }
    }
    playPipeSound(pipe);
}

static inline void restAtEdge(LakituLaunch::Pipe& pipe, fx32 x)
{
    pipe.x = x;
    pipe.speedX = 0;
    pipe.toRight ^= 1;
    pipe.timer = getRandomBelow(8) * 3 + 64;
    pipe.state = LakituLaunch::PIPE_RESTS;
}

void LakituLaunch::updatePipeToAndFro(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.x += pipe.speedX;
    s32 x = pipe.x >> 12;
    if (pipe.toRight) {
        accelerate(pipe.speedX, x >= PIPE_MIDDLE_X, pipeSpeeds[pattern][index]);
        if (x >= PIPE_RIGHT_X)
            restAtEdge(pipe, FX32(PIPE_RIGHT_X));
    } else {
        accelerateBack(pipe.speedX, x <= PIPE_MIDDLE_X, pipeSpeeds[pattern][index]);
        if (x <= PIPE_LEFT_X)
            restAtEdge(pipe, FX32(PIPE_LEFT_X));
    }
    playPipeSound(pipe);
}

void LakituLaunch::updatePipeComing(s32 index)
{
    Pipe& pipe = pipes[index];
    pipe.y += pipe.speedY;
    s32 y = pipePlaces[pattern][index];
    if (pipe.y >> 12 >= y) {
        pipe.y = y << 12;
        pipe.speedY = 0;
        if (index & 2) {
            if (pipe.speedX > 0)
                pipe.speedX = FX32(0.78125);
            else
                pipe.speedX = -FX32(0.78125);
        }
        switch (pattern) {
        case CIRCLE:
            pipe.state = PIPE_IN_CIRCLE;
            pipe.angle = pipe.speedX > 0 ? 0x8000 : 0;
            break;
        case RECTANGLE:
            pipe.state = PIPE_IN_RECTANGLE;
            pipe.speedX = 0;
            if (pipe.toRight) {
                pipe.speedY = FX32(0.75);
                pipe.step = RECTANGLE_DOWN;
            } else {
                pipe.speedY = -FX32(0.75);
                pipe.step = RECTANGLE_UP;
            }
            return;
        case WAVES:
            pipe.state = PIPE_IN_WAVES;
            pipe.step = index == 0 ? 0 : 1;
            break;
        case CROSSING:
            pipe.state = PIPE_CROSSES;
            pipe.step = pipe.toRight ? 0 : 1;
            return;
        }
    } else {
        pipe.speedY -= FX32(0.0078125);
    }
    updatePipeToAndFro(index);
}

void LakituLaunch::updatePipeWaiting(s32 index)
{
    Pipe& pipe = pipes[index];
    if (pipe.timer != 0) {
        pipe.timer--;
        if ((s16)pipe.timer < 0)
            pipe.timer = 0;
        return;
    }
    pipe.state = PIPE_COMES;
    s32 toRight = getRandomBelow(2);
    if (index & 1)
        toRight = pipes[0].toRight ^ 1;
    pipe.toRight = toRight;
    pipe.visible = true;
    if (toRight) {
        pipe.x = -FX32(16);
        pipe.speedX = FX32(0.125);
        if (pattern == CIRCLE) {
            pipe.speedX = FX32(0.9375);
            if (index != 0)
                pipe.step = pipes[0].step;
            else
                pipe.step = getRandomBelow(2);
        }
    } else {
        pipe.x = FX32(272);
        pipe.speedX = -FX32(0.125);
        if (pattern == CIRCLE) {
            pipe.speedX = -FX32(0.9375);
            if (index != 0)
                pipe.step = pipes[0].step;
            else
                pipe.step = getRandomBelow(2);
        }
    }
    pipe.y = PIPE_START_Y;
    pipe.eggs = 0;
    pipe.speedY = FX32(2);
    pipe.soundID = Sound::runSound(pipe.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_JUGEM_FLOAT, Sound::SET_PAN, 0, 0,
                                   Sound::getPan(pipe.x), 0);
}

void LakituLaunch::updatePipes()
{
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        if (pipes[i].active) {
            (this->*pipeFunctions[pipes[i].state])(i);
            checkCaught(i);
        }
    }
}

void LakituLaunch::addPipes()
{
    s32 count = pipeCounts[pattern];
    for (s32 i = 0; i < count; i++) {
        pipes[i].active = true;
        pipes[i].state = PIPE_WAITS;
        pipes[i].step = 0;
        pipes[i].timer = 32;
        pipes[i].soundID = 0;
        pipes[i].unk14 = 0;
        pipes[i].unk18 = 0;
        pipes[i].catches = 0;
        pipes[i].falls = false;
    }
}

void LakituLaunch::clearPipes()
{
    for (s32 i = 0; i < PIPE_COUNT; i++) {
        pipes[i].active = false;
        pipes[i].visible = false;
    }
}

}
