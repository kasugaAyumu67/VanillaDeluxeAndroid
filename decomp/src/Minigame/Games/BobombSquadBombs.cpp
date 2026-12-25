// ov128
#include "Minigame/Games/BobombSquad.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Program.hpp"

// The Bob-ombs, the balls and the game itself.
namespace Minigame {

#define BOMB_START_Y -FX32(256)
#define BOMB_LEFT 16                    // where they turn around while they sway
#define BOMB_RIGHT 240
#define BOMB_LEAN 0x1800
#define BOMB_LEAN_SPEED 0x80
#define BOMB_BRAKE FX32(0.0078125)
#define THROWN_BOMB_Y -FX32(96)
#define THROWN_BOMB_SPEED 0xE80
#define HIT_BOMB_SPEED FX32(2)
#define HIT_DISTANCE 24
#define HIT_COUNT 6                     // kinds of points

#define FIRST_BOMB_TIME 96
#define BOMB_TIME 80
#define SHORTEST_BOMB_TIME 32
#define BOMBS_PER_LEVEL 10
#define MAX_LEVEL 40

#define FIRST_BALL_TIME 16
#define BALL_GRAVITY FX32(0.00390625)   // added in every frame
#define MAX_FALL_SPEED FX32(8)
#define MAX_SHOT_SPEED FX32(10)
#define BALL_FALL_FRAMES 64             // from its highest point on

#define EMPTY_AIRSHIP_TILE 0x3073
#define AIRSHIP_SCREEN_SIZE 0x1000

static GXOamAttr parachuteSprites[] = { LAST_SPRITE(-16, -8, SPRITE_32X32, 16, 1) };
static GXOamAttr* parachutePicture[] = { parachuteSprites };
static GXOamAttr cannonballSprites[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 24, 1) };
static GXOamAttr* cannonballPicture = cannonballSprites;

static const s32 bombStartX[5] = { 24, 80, 128, 176, 224 };
static const s32 hitSounds[HIT_COUNT] = {
    Sound::SFX_MGM_PCH_HIT1, Sound::SFX_MGM_PCH_HIT2, Sound::SFX_MGM_PCH_HIT3, Sound::SFX_MGM_PCH_HIT4,
    Sound::SFX_MGM_PCH_HIT5, Sound::SFX_MGM_PCH_HIT5
};
static const u16 hitPoints[HIT_COUNT] = { 100, 200, 400, 800, 1600, 3200 };

static const u32 bobombSquadArchives[] = {
    FS::Archive::ARCHIVE_PACHINKO, FS::Archive::ARCHIVE_VS_TAMAIRE, FS::Archive::ARCHIVE_END
};

GameProfile bobombSquadProfile = {
    BobombSquad::create, SCENE_BOB_OMB_SQUAD, SCENE_BOB_OMB_SQUAD, GameScene::MUSIC_STARTS_OVER, Sound::BGM_BOMB,
    bobombSquadArchives
};

// Whether a Bob-omb is thrown from the side, more and more often. It looks like one line of 16 for each of five steps,
// but addBombs() goes only four further with each.
static const u8 sideChances[5 * 16] = {
    1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1,
    1, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0,
    0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 0
};

const BobombSquad::Function BobombSquad::ballFunctions[BALL_STATE_COUNT] = {
    &BobombSquad::updateBallWaiting, &BobombSquad::updateBallPulled, &BobombSquad::updateBallFlying,
    &BobombSquad::updateBallRolling, &BobombSquad::removeBall
};

const BobombSquad::Function BobombSquad::bombFunctions[BOMB_STATE_COUNT] = {
    &BobombSquad::updateBombWaiting, &BobombSquad::updateBombFalling, &BobombSquad::updateBombSwaying,
    &BobombSquad::updateBombThrown, &BobombSquad::updateBombDiving, &BobombSquad::updateBombHit,
    &BobombSquad::updateBombBlowingUp
};

// ---------------------------------------------------------------- the Bob-ombs

void BobombSquad::drawBombs()
{
    for (s32 i = 0; i < BOMB_COUNT; i++) {
        const Bomb& bomb = bombs[i];
        if (bomb.visible) {
            MtxFx22 matrix;
            setRotation(&matrix, bomb.angle, bomb.scale);
            drawSpriteOnBoth(parachutePicture[bomb.picture], (bomb.x + bomb.offsetX) >> 12,
                             (bomb.y + bomb.offsetY) >> 12, OWN_PALETTE, &matrix);
        }
    }
}

void BobombSquad::checkBombLeft(s32 index)
{
    const Bomb& bomb = bombs[index];
    if (bomb.state == BOMB_HIT)
        return;
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    if (y >= 208 || x >= 288 || x <= -32)
        removeBomb(index);
}

void BobombSquad::checkFlowers(s32 index)
{
    const Bomb& bomb = bombs[index];
    if (bomb.state == BOMB_HIT)
        return;
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        const Flower& flower = flowers[i];
        if (!flower.active)
            continue;
        s32 distanceX = (flower.x - bomb.x) >> 12;
        s32 distanceY = (flower.y - bomb.y) >> 12;
        if (distanceX >= -16 && distanceX <= 24 && distanceY >= -16 && distanceY <= 24) {
            removeBomb(index);
            addBlast(flower.x, flower.y, LARGE_BLAST, 0, i + 1);
            stopToads(0);
            Sound::playSFXAt(Sound::SFX_MGM_KINO_DEAD, bomb.x);
            return;
        }
    }
}

void BobombSquad::chooseFlower(s32 index)
{
    s32 count = 0;
    for (s32 i = 0; i < FLOWER_COUNT; i++) {
        if (flowers[i].active) {
            count++;
            break;
        }
    }
    if (count == 0)
        return;
    Bomb& bomb = bombs[index];
    if (bomb.y >> 12 < 0)
        return;
    s32 speed = Math::sqrt64((s64)bomb.speedX * bomb.speedX + (s64)bomb.speedY * bomb.speedY) * 9 / 10;
    s32 target;
    do {
        target = getRandomBelow(FLOWER_COUNT);
    } while (!flowers[target].active);
    bomb.direction = Math::atan2((flowers[target].y - bomb.y) >> 12, (flowers[target].x - bomb.x) >> 12);
    bomb.speedX = FX_Mul(FX_Cos(bomb.direction), speed);
    bomb.speedY = FX_Mul(FX_Sin(bomb.direction), speed);
    Sound::playSFX(Sound::SFX_MGM_BOMB_FALL, Sound::SET_PITCH | Sound::SET_PAN, 0, bomb.level * 384 / MAX_LEVEL - 128,
                   Sound::getPan(bomb.x));
    bomb.state = BOMB_DIVES;
    bomb.target = target;
}

void BobombSquad::playBombSound(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.soundPlayed || bomb.y >> 12 < -242)
        return;
    bomb.soundPlayed++;
    Sound::playSFXAt(Sound::SFX_MGM_BOMB_APPEAR, bomb.x);
}

void BobombSquad::updateBombBlowingUp(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        if (bomb.timer != 0)
            return;
        addBlast(bomb.x, bomb.y, LARGE_BLAST, hitPoints[0], 0);
        Sound::playSFXAt(Sound::SFX_MGM_BAKUHATSU, bomb.x);
        return;
    }
    removeBomb(index);
}

void BobombSquad::updateBombHit(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.x += bomb.speedX;
    bomb.y += bomb.speedY;
    bomb.angle += 0x800;
    if (bomb.radius <= FX32(48))
        bomb.radius += FX32(0.5);
    bomb.offsetX = FX_Mul(FX_Cos(bomb.angle), bomb.radius);
    bomb.offsetY = FX_Mul(FX_Sin(bomb.angle), bomb.radius);
    s32 x = (bomb.x + bomb.offsetX) >> 12;
    s32 y = (bomb.y + bomb.offsetY) >> 12;
    bomb.soundID = Sound::runSound(bomb.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGM_BOMB_AWAY, 0);
    if (x >= 304 || x <= -48 || y >= 240 || y <= -272)
        removeBomb(index);
}

void BobombSquad::updateBombDiving(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.x += bomb.speedX;
    bomb.y += bomb.speedY;
    s16 target = bomb.direction - 0x4000;
    if ((s16)bomb.angle > target) {
        bomb.angle -= 0x100;
        if ((s16)bomb.angle <= target)
            bomb.angle = target;
    } else if ((s16)bomb.angle < target) {
        bomb.angle += 0x100;
        if ((s16)bomb.angle >= target)
            bomb.angle = target;
    }
    checkBombHit(index);
    checkFlowers(index);
    checkBombLeft(index);
}

void BobombSquad::updateBombThrown(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        if (bomb.timer == 0)
            Sound::playSFXAt(Sound::SFX_MGM_BOMB_APPEAR2, bomb.x);
    }
    bomb.x += bomb.speedX;
    bomb.y += bomb.speedY;
    fx32 maxSpeed;
    if (level > 12)
        maxSpeed = (level - 12) * FX32(0.03125) + 0xD80;
    else
        maxSpeed = level * 0xA0 + FX32(0.375);
    if (bomb.speedY <= maxSpeed)
        bomb.speedY += level * 4 + 8;
    checkBombHit(index);
    checkFlowers(index);
    checkBombLeft(index);
    bomb.direction = Math::atan2(bomb.speedY, bomb.speedX);
    bomb.angle = bomb.direction - 0x4000;
    chooseFlower(index);
}

inline fx32 BobombSquad::getStartSpeed()
{
    if (level > 12)
        return getRandomBelow(8) * FX32(0.03125) + 0xB80 + (level - 12) * FX32(0.03125);
    return getRandomBelow(8) * FX32(0.03125) + FX32(0.25) + level * 0xA0;
}

inline void BobombSquad::leanRight(s32 index)
{
    bombs[index].angle -= BOMB_LEAN_SPEED;
    if ((s16)bombs[index].angle <= -BOMB_LEAN)
        bombs[index].angle = -BOMB_LEAN;
}

inline void BobombSquad::leanLeft(s32 index)
{
    bombs[index].angle += BOMB_LEAN_SPEED;
    if ((s16)bombs[index].angle >= BOMB_LEAN)
        bombs[index].angle = BOMB_LEAN;
}

static inline void turnSway(BobombSquad::Bomb& bomb)
{
    bomb.speedX = -bomb.speedX;
    if (bomb.sway != BobombSquad::SWAY_SLOWS_DOWN)
        bomb.sway = bomb.sway == BobombSquad::SWAY_RIGHT ? BobombSquad::SWAY_LEFT : BobombSquad::SWAY_RIGHT;
}

static inline void startSway(BobombSquad::Bomb& bomb)
{
    bomb.sway = getRandomBelow(2) + BobombSquad::SWAY_RIGHT;
    bomb.timer = getRandomBelow(16) * 4;
    bomb.angle = 0;
}

void BobombSquad::updateBombSwaying(s32 index)
{
    playBombSound(index);
    Bomb& bomb = bombs[index];
    if (!bomb.started) {
        bomb.started++;
        bomb.speedY = getStartSpeed();
        if (getRandomBelow(2))
            bomb.speedX = getSwaySpeed();
        else
            bomb.speedX = -getSwaySpeed();
        bomb.sway = SWAY_SLOWS_DOWN;
        bomb.timer = getRandomBelow(32) * 8 + 32;
        chooseFlower(index);
        return;
    }

    bomb.y += bomb.speedY;
    bomb.x += bomb.speedX;
    s32 x = bomb.x >> 12;
    if (x > BOMB_RIGHT) {
        turnSway(bomb);
        bomb.x = FX32(BOMB_RIGHT);
    }
    if (x < BOMB_LEFT) {
        turnSway(bomb);
        bomb.x = FX32(BOMB_LEFT);
    }
    checkBombHit(index);
    checkFlowers(index);
    checkBombLeft(index);

    if (bomb.timer != 0) {
        bomb.timer--;
        if (bomb.speedX > 0)
            leanRight(index);
        else if (bomb.speedX < 0)
            leanLeft(index);
        if ((s16)bomb.timer < 0)
            bomb.timer = 0;
        return;
    }
    if (bomb.sway == SWAY_SLOWS_DOWN) {
        if (bomb.speedX > 0) {
            bomb.speedX -= BOMB_BRAKE;
            bomb.angle += BOMB_LEAN_SPEED;
            if ((s16)bomb.angle >= 0)
                bomb.angle = 0;
            if (bomb.speedX <= 0)
                startSway(bomb);
        } else if (bomb.speedX < 0) {
            bomb.speedX += BOMB_BRAKE;
            bomb.angle -= BOMB_LEAN_SPEED;
            if ((s16)bomb.angle < 0)
                bomb.angle = 0;
            if (bomb.speedX >= 0)
                startSway(bomb);
        }
    } else if (bomb.sway == SWAY_RIGHT) {
        bomb.speedX += BOMB_BRAKE;
        leanRight(index);
        if (bomb.speedX >= getSwaySpeed()) {
            bomb.sway = SWAY_SLOWS_DOWN;
            bomb.speedX = getSwaySpeed();
            bomb.timer = getRandomBelow(32) * 8 + 16;
        }
    } else {
        bomb.speedX -= BOMB_BRAKE;
        leanLeft(index);
        if (bomb.speedX <= -getSwaySpeed()) {
            bomb.sway = SWAY_SLOWS_DOWN;
            bomb.speedX = -getSwaySpeed();
            bomb.timer = getRandomBelow(32) * 8 + 16;
        }
    }
    chooseFlower(index);
}

void BobombSquad::updateBombFalling(s32 index)
{
    Bomb& bomb = bombs[index];
    if (!bomb.started) {
        bomb.started++;
        bomb.speedY = getStartSpeed();
    } else {
        bomb.y += bomb.speedY;
    }
    playBombSound(index);
    checkBombHit(index);
    checkFlowers(index);
    checkBombLeft(index);
    chooseFlower(index);
}

void BobombSquad::updateBombWaiting(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        return;
    }
    bomb.state = getRandomBelow(2) + BOMB_FALLS;
    bomb.started = false;
    bomb.visible = true;
    bomb.picture = 0;
    bomb.angle = 0;
    bomb.radius = 0;
    bomb.offsetX = 0;
    bomb.offsetY = 0;
    bomb.scale = FX32(1);
    bomb.soundPlayed = false;
}

void BobombSquad::updateBombs()
{
    for (s32 i = 0; i < BOMB_COUNT; i++) {
        if (bombs[i].active)
            (this->*bombFunctions[bombs[i].state])(i);
    }
}

void BobombSquad::checkBombHit(s32 index)
{
    Bomb& bomb = bombs[index];
    for (s32 i = 0; i < BALL_COUNT; i++) {
        Ball& ball = balls[i];
        if (!ball.active || ball.state < BALL_FLIES)
            continue;
        s32 distanceX = (bomb.x - ball.x) >> 12;
        s32 distanceY = (bomb.y - ball.y) >> 12;
        if (Math::sqrt64((s64)distanceX * distanceX + (s64)distanceY * distanceY) > HIT_DISTANCE)
            continue;
        bomb.state = BOMB_HIT;
        bomb.angle = ball.angle;
        bomb.speedX = FX_Mul(FX_Cos(bomb.angle), HIT_BOMB_SPEED);
        bomb.speedY = FX_Mul(FX_Sin(bomb.angle), HIT_BOMB_SPEED);
        bomb.radius = 0;
        bomb.offsetX = FX_Mul(FX_Cos(bomb.angle), bomb.radius);
        bomb.offsetY = FX_Mul(FX_Sin(bomb.angle), bomb.radius);
        s32 hits = ball.hits;
        if (hits >= HIT_COUNT - 1)
            hits = HIT_COUNT - 1;
        Sound::playSFXAt(hitSounds[hits], bomb.x);
        addBlast(bomb.x, bomb.y, LARGE_BLAST, hitPoints[hits], 0);
        ball.hits++;
        return;
    }
}

void BobombSquad::addBombs()
{
    if (bombTimer != 0) {
        bombTimer--;
        if ((s16)bombTimer < 0)
            bombTimer = 0;
        return;
    }
    bombTimer = BOMB_TIME;
    for (s32 i = 0; i < BOMB_COUNT; i++) {
        Bomb& bomb = bombs[i];
        if (bomb.active)
            continue;
        bomb.active = true;
        s32 offset = getRandomBelow(4) * 8;
        bomb.x = (bombStartX[getRandomBelow(5)] + offset) << 12;
        bomb.y = BOMB_START_Y;
        bomb.speedX = 0;
        bomb.speedY = 0;
        bomb.state = BOMB_WAITS;
        bomb.started = false;
        bomb.timer = getRandomBelow(8) * 16;
        bomb.angle = 0;
        bomb.soundID = 0;
        bomb.level = level;
        bombCount++;
        if (level == 0)
            break;
        u32 chance = getRandomBelow(16);
        s32 row = level >> 1;
        if (row >= 4)
            row = 4;
        if (sideChances[chance + row * 4] == 0)
            break;
        if (getRandomBelow(2)) {
            bomb.x = FX32(256);
            bomb.direction = 0xC000 - ((getRandomBelow(12) + 1) << 9);
        } else {
            bomb.x = 0;
            bomb.direction = 0xC000 + ((getRandomBelow(12) + 1) << 9);
        }
        bomb.radius = 0;
        bomb.offsetX = 0;
        bomb.offsetY = 0;
        bomb.angle = bomb.direction - 0x4000;
        bomb.y = THROWN_BOMB_Y;
        bomb.speedX = FX_Mul(FX_Cos(bomb.direction), THROWN_BOMB_SPEED);
        bomb.speedY = FX_Mul(FX_Sin(bomb.direction), THROWN_BOMB_SPEED);
        bomb.state = BOMB_THROWN;
        bomb.visible = true;
        bomb.picture = 0;
        bomb.scale = FX32(1);
        bomb.timer = 16;
        break;
    }
    if (bombCount / BOMBS_PER_LEVEL != 0 && bombCount % BOMBS_PER_LEVEL == 0)
        level++;
    if (level > MAX_LEVEL)
        level = MAX_LEVEL - 1;
    bombTimer -= level * 4;
    if ((s16)bombTimer <= SHORTEST_BOMB_TIME)
        bombTimer = SHORTEST_BOMB_TIME;
}

// ---------------------------------------------------------------- the balls

void BobombSquad::clearBalls()
{
    for (s32 i = 0; i < BALL_COUNT; i++) {
        balls[i].active = false;
        balls[i].visible = false;
    }
}

void BobombSquad::drawBalls()
{
    for (s32 i = 0; i < BALL_COUNT; i++) {
        const Ball& ball = balls[i];
        if (ball.visible)
            drawSpriteOnBoth(cannonballPicture, ball.x >> 12, ball.y >> 12, OWN_PALETTE, OWN_PRIORITY, FX32(1), 0);
    }
}

void BobombSquad::updateBalls()
{
    for (s32 i = 0; i < BALL_COUNT; i++) {
        if (balls[i].active)
            (this->*ballFunctions[balls[i].state])(i);
    }
}

void BobombSquad::startTime()
{
    if (!timeStarted)
        timeStarted++;
}

void BobombSquad::updateBallWaiting(s32 index)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (Touch::isPressed(touch)) {
        Ball& ball = balls[index];
        ball.grab(touch);
        ball.state = BALL_PULLED;
        ball.hits = 0;
    }
    drawBand();
}

void BobombSquad::updateBallPulled(s32 index)
{
    Ball& ball = balls[index];
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (touch.down) {
        ball.follow(touch);
    } else {
        ball.state = BALL_FLIES;
        s32 distanceX = ball.getDistanceX();
        s32 distanceY = ball.getDistanceY();
        s32 squared = distanceX * distanceX + distanceY * distanceY;
        s32 pull = Math::sqrt64(squared);
        if (pull >= SLING_SHORT_PULL) {
            ball.angle = Math::atan2(distanceY, distanceX);
            ball.speed = Math::sqrt64(squared) << 8;
            ball.speed += ball.speed >> 2;
            ball.speed += ball.speed >> 2;
            ball.speed += ball.speed >> 2;
            if (ball.speed >= MAX_SHOT_SPEED)
                ball.speed = MAX_SHOT_SPEED;
            ballTimer = ball.speed >> 10;
            if (ballTimer == 0)
                ballTimer = 1;
            unk3AF1 = 0;
            ball.speedX = FX_Mul(FX_Cos(ball.angle), ball.speed);
            ball.speedY = FX_Mul(FX_Sin(ball.angle), ball.speed);
            ball.timer = 0;
            Sound::playGameSFX(pull >= SLING_LONG_PULL ? Sound::SFX_MGM_PCH_BALL2 : Sound::SFX_MGM_PCH_BALL1);
        } else {
            ball.x = FX32(SLING_X);
            ball.y = FX32(SLING_BALL_Y);
            ball.state = BALL_WAITS;
        }
    }
    drawBand();
}

void BobombSquad::updateBallFlying(s32 index)
{
    Ball& ball = balls[index];
    ball.x += ball.speedX;
    ball.y += ball.speedY;
    ball.gravity += BALL_GRAVITY;
    fx32 lastSpeed = ball.speedY;
    ball.speedY += ball.gravity;
    if (ball.speedY >= MAX_FALL_SPEED)
        ball.speedY = MAX_FALL_SPEED;
    ball.angle = Math::atan2(ball.speedY >> 12, ball.speedX >> 12);
    if (lastSpeed < 0 && ball.speedY >= 0)
        ball.timer = BALL_FALL_FRAMES;
    if (ball.timer != 0) {
        ball.timer--;
        if ((s16)ball.timer <= 0)
            ball.state = BALL_GONE;
    }
    s32 x = ball.x >> 12;
    s32 y = ball.y >> 12;
    if (y <= -288)
        ball.state = BALL_GONE;
    if (y >= 208)
        ball.state = BALL_GONE;
    if (x >= 320 || x <= -64)
        ball.state = BALL_GONE;
    checkSling();
    if (loadedBall != 0)
        drawBand();
}

void BobombSquad::updateBallRolling(s32 index)
{
    Ball& ball = balls[index];
    ball.speed += ball.gravity;
    ball.gravity += BALL_GRAVITY;
    ball.x += FX_Mul(FX_Cos(ball.angle), FX32(0.5));
    ball.y += FX_Mul(FX_Sin(ball.angle), ball.speed);
    if (ball.timer != 0) {
        ball.timer--;
        if ((s16)ball.timer < 0)
            ball.timer = 0;
        return;
    }
    ball.state = BALL_GONE;
}

void BobombSquad::removeBall(s32 index)
{
    balls[index].active = false;
    balls[index].visible = false;
}

void BobombSquad::loadBall()
{
    if (ballTimer == 0)
        return;
    ballTimer--;
    if ((s16)ballTimer > 0)
        return;
    ballTimer = 0;
    for (s32 i = 0; i < BALL_COUNT; i++) {
        Ball& ball = balls[i];
        if (ball.active)
            continue;
        ball.active = true;
        ball.visible = true;
        ball.state = BALL_WAITS;
        ball.gravity = 0;
        ball.x = FX32(SLING_X);
        ball.y = FX32(SLING_BALL_Y);
        ball.grabX = 0;
        ball.grabY = 0;
        ball.hits = 0;
        ball.speedX = 0;
        ball.speedY = 0;
        ball.timer = 0;
        ball.soundID = 0;
        ball.pull = 4;
        loadedBall = i + 1;
        if (firstBallLoaded == 0)
            firstBallLoaded++;
        else
            Sound::playGameSFX(Sound::SFX_MGM_BOMB_LOAD_BALL);
        return;
    }
}

// ---------------------------------------------------------------- the game

void BobombSquad::reset()
{
    state = PREPARE;
    for (s32 i = 0; i < SIGN_COUNT; i++) {
        signs[i].x = 0;
        signs[i].y = 0;
        signs[i].points = 0;
        signs[i].timer = 0;
    }
    for (s32 i = 0; i < OAR_COUNT; i++) {
        oars[i].active = false;
        oars[i].visible = false;
    }
    for (s32 i = 0; i < TOAD_COUNT; i++) {
        toads[i].x = 0;
        toads[i].y = 0;
        toads[i].speed = 0;
        toads[i].unkC = 0;
        toads[i].timer = 0;
        toads[i].picture = 0;
        toads[i].state = TOAD_NEW;
        toads[i].unk12 = 0;
        toads[i].active = false;
        toads[i].visible = false;
    }
    for (s32 i = 0; i < BALL_COUNT; i++) {
        balls[i].x = 0;
        balls[i].y = 0;
        balls[i].bandX = 0;
        balls[i].bandY = 0;
        balls[i].speed = 0;
        balls[i].gravity = 0;
        balls[i].angle = 0;
        balls[i].timer = 0;
        balls[i].active = false;
        balls[i].state = BALL_WAITS;
        balls[i].visible = false;
    }
    for (s32 i = 0; i < BOMB_COUNT; i++) {
        bombs[i].active = false;
        bombs[i].visible = false;
        bombs[i].state = BOMB_WAITS;
    }
    for (s32 i = 0; i < BLAST_COUNT; i++) {
        blasts[i].active = false;
        blasts[i].visible = false;
    }
    lakitu.active = false;
    lakitu.state = LAKITU_WAITS;
    lakitu.visible = false;
    endTimer = 0;
    unk3AE2 = 0;
    unk3ADE = 0;
    unk3AF0 = 0;
    unk3AF1 = 0;
    timeStarted = false;
    bombTimer = 0;
    lakituActive = false;
    bombCount = 0;
    level = 0;
    freezeTimer = 0;
    firstBallLoaded = 0;
    setPoints(0);
    clearFlowers();
    hideAirship();
    startAirship();
}

void BobombSquad::restart(s32 step)
{
    state = PREPARE;
    if (step == EndSequence::CLEAR_ABOVE)
        setScore(score + 1);
    else
        setScore(0);
    hideAirship();
    startAirship();
}

s32 BobombSquad::onRender()
{
    drawRecordCount();
    drawPointCount();
    drawBlasts();
    drawSigns();
    drawBalls();
    drawLakitu();
    drawBombs();
    drawFlowers();
    drawToads();
    drawOars();
    return 1;
}

s32 BobombSquad::onUpdate()
{
    switch (state) {
    case PREPARE:
        removeBanners(Banner::ALL_KINDS);
        reset();
        addToads();
        growFlowers();
        state = PLAY;
        ballTimer = FIRST_BALL_TIME;
        bombTimer = FIRST_BOMB_TIME;
        break;
    case PLAY:
        showPauseHint();
        if (freezeTimer != 0) {
            updateBlasts();
            freezeTimer--;
            break;
        }
        addBombs();
        startTime();
        loadBall();
        updateBalls();
        updateBombs();
        callLakitu();
        updateLakitu();
        updateToads();
        updateSigns();
        checkEnd();
        updateBlasts();
        break;
    case OVER:
        if (endTimer != 0) {
            endTimer--;
            if ((s16)endTimer <= 0) {
                startEndSequence(EndSequence::SCORES);
                hidePauseHint();
            }
        }
        updateBlasts();
        updateBombs();
        updateLakitu();
        updateToads();
        updateSigns();
        break;
    }
    updateAirship();
    return 1;
}

s32 BobombSquad::onCreate()
{
    loadSlingUpperBackground();
    G2_SetBG2Priority(1);
    G2_BG2Mosaic(false);
    G2_SetBG2Control(GX_BGCNT(1, 0, 20, 6, 0));
    loadGraphics(FILE_AIRSHIP_TILES, G2_GetBG2CharPtr);
    MIi_CpuClear16(EMPTY_AIRSHIP_TILE, G2_GetBG2ScrPtr(), AIRSHIP_SCREEN_SIZE);
    loadPalette(FILE_AIRSHIP_SCREEN, GX_LoadBG2Scr, 0, 0x800);
    void* tiles = FS::loadExtFile(FILE_SLING_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SLING_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    setupSlingBandBackground();
    setupDrawing(false, 2, 0);
    fillSlingBandScreen();
    loadSlingLowerBackgrounds();
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    addToads();
    growFlowers();
    setScreenGap(32);
    unk68 = 1;
    ballTimer = FIRST_BALL_TIME;
    bombTimer = FIRST_BOMB_TIME;
    state = PLAY;
    unk68 = 1;
    return 1;
}

Object* BobombSquad::create()
{
    return new BobombSquad;
}

}
