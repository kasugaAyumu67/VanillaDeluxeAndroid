// ov128
#include "Minigame/Games/DangerBobomb.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The files of vs_escape.
#define FILE_LOWER_TILES 0xE400
#define FILE_LOWER_PALETTE 0xE401
#define FILE_LOWER_FLOOR 0xE402         // screen data, like the next three
#define FILE_WALL 0xE403
#define FILE_FACE_SHADOW 0xE404
#define FILE_ROCK 0xE405
#define FILE_UPPER_TILES 0xE406
#define FILE_UPPER_PALETTE 0xE407
#define FILE_SPRITE_TILES 0xE408
#define FILE_SPRITE_PALETTE 0xE409
#define EMPTY_TILE 0x37F

#define SCREEN_GAP 64
#define SECOND_FRAMES 60
#define MAX_FRAMES 999999
#define START_FRAME 60                          // of the countdown, "Start!"
#define COUNTDOWN_FRAMES 241

#define PUSH_FRICTION FX32(0.125)
#define INVINCIBLE_FRAMES 240
#define GONE_FRAMES 60                          // of INVINCIBLE_FRAMES

#define SPARK_COST 200
#define MAX_SPARK_RATE 400
#define MAX_SPARK_SPEED FX32(8)
#define SPARK_EDGE 16                           // pixels from the screen's edge: there they start

#define FACE_ACCELERATION FX32(0.03125)
#define FACE_MIN_WAY FX32(32)
#define FACE_MOUTH_FRAME 75                     // of faceTimer
#define FACE_OPEN_FRAME 60
#define FIRE_START_FRAME 180
#define FIRE_END_FRAME 480
#define FACE_MOVE_FRAME 900
#define FIREBALL_FRAMES 10                      // from one to the next

static const u32 dangerBobombArchives[] = { FS::Archive::ARCHIVE_VS_ESCAPE, FS::Archive::ARCHIVE_END };

GameProfile dangerBobombProfile = {
    DangerBobomb::create, SCENE_DANGER_BOB_OMB, SCENE_DANGER_BOB_OMB, GameScene::MUSIC_STARTS_OVER, Sound::BGM_VS_CASTLE,
    dangerBobombArchives
};

// 0 to count - 1. The network's random numbers, though nobody else needs the same ones.
static inline u32 getSharedRandomBelow(u32 count) { return (Net::getRandom() >> 16 & 0x7FFF) * count >> 15; }

static inline fx32 squaredLength(fx32 x, fx32 y) { return FX_Mul(x, x) + FX_Mul(y, y); }

DangerBobomb::~DangerBobomb()
{
}

DangerBobomb::Spark::~Spark()
{
}

DangerBobomb::Fireball::~Fireball()
{
}

// ---------------------------------------------------------------- the face in the rock

void DangerBobomb::updateDust()
{
    switch (dustStep) {
    case -1:
        if (faceSpeed == 0)
            return;
        setDustStep(faceSpeed > 0 ? 0 : 3, 1);
        break;
    case 0:
    case 3:
        if (dust.playing)
            return;
        setDustStep(dustStep + 1, SpriteAnimation::FOREVER);
        break;
    case 1:
    case 4:
        if (faceSpeed != 0)
            return;
        setDustStep(dustStep + 1, 1);
        break;
    case 2:
    case 5:
        if (!dust.playing)
            dustStep = -1;
        break;
    }
}

void DangerBobomb::updateFace()
{
    if (faceTimer == FACE_OPEN_FRAME)
        setFaceStep(1);
    else if (faceTimer == FIRE_END_FRAME)
        setFaceStep(3);
    else if (faceStep == 1 && !face.playing)
        setFaceStep(2);
    else if (faceStep == 3 && !face.playing)
        setFaceStep(0);
}

inline void DangerBobomb::chooseFaceTarget()
{
    do {
        faceTarget = (getSharedRandomBelow(224) + 16) << 12;
    } while (faceTarget > faceX - FACE_MIN_WAY && faceTarget < faceX + FACE_MIN_WAY);
}

void DangerBobomb::moveFace()
{
    fx32 brakingDistance = 0;
    fx32 speed = faceSpeed;
    if (faceSpeed < 0)
        speed = -faceSpeed;
    while (speed > 0) {
        brakingDistance += speed;
        speed -= FACE_ACCELERATION;
    }

    if (faceSpeed == 0 && faceTarget == faceX) {
        faceTimer++;
        if (faceTimer >= FACE_MOVE_FRAME) {
            faceTimer = 0;
            chooseFaceTarget();
        } else if (faceTimer >= FIRE_START_FRAME && faceTimer < FIRE_END_FRAME) {
            fireSound = Sound::runSound(fireSound, Sound::SFX_ARCHIVE, Sound::SFX_VS_YOKE_FIRE_LV, 0);
            if (faceTimer % FIREBALL_FRAMES == 0) {
                Vec2 mouth(faceTarget, (-128 - getScreenGap()) << 12);
                Vec2 velocity(0, FX32(3));
                fireballs[nextFireball].start(mouth, faceTarget, velocity);
                nextFireball++;
                if (nextFireball >= FIREBALL_COUNT)
                    nextFireball = 0;
            }
        } else if (faceTimer == FACE_MOUTH_FRAME) {
            Sound::playSFXAt(Sound::SFX_VS_YOKE_KUPPA_MOUTH, faceX);
        }
    } else {
        moveSound = Sound::runSound(moveSound, Sound::SFX_ARCHIVE, Sound::SFX_VS_YOKE_KUPPA_LV, Sound::SET_PAN, 0, 0,
                                    Sound::getPan(faceX), 0);
        if (faceX == faceTarget) {
            if (faceSpeed > 0) {
                faceSpeed -= FACE_ACCELERATION;
                if (faceSpeed <= 0)
                    faceSpeed = 0;
            } else {
                faceSpeed += FACE_ACCELERATION;
                if (faceSpeed >= 0)
                    faceSpeed = 0;
            }
            faceX += faceSpeed;
            faceTarget = faceX;
        } else if (faceX < faceTarget) {
            fx32 way = faceTarget - faceX;
            if (way <= brakingDistance)
                faceSpeed -= FACE_ACCELERATION;
            if (way > brakingDistance && faceSpeed < FX32(1))
                faceSpeed += FACE_ACCELERATION;
            faceX += faceSpeed;
            if (faceX >= faceTarget) {
                faceX = faceTarget;
                if (faceSpeed <= 0)
                    faceSpeed = 0;
            }
        } else {
            fx32 way = faceTarget - faceX;
            if (way >= -brakingDistance)
                faceSpeed += FACE_ACCELERATION;
            if (way < -brakingDistance && faceSpeed > FX32(-1))
                faceSpeed -= FACE_ACCELERATION;
            faceX += faceSpeed;
            if (faceX <= faceTarget) {
                faceX = faceTarget;
                if (faceSpeed >= 0)
                    faceSpeed = 0;
            }
        }
    }
    moveRock();
}

// ---------------------------------------------------------------- the game

void DangerBobomb::updateOver()
{
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bomb.animate();
}

void DangerBobomb::startOver()
{
    state = &DangerBobomb::updateOver;
    startEndSequence(EndSequence::GAME_OVER);
}

void DangerBobomb::updateHit()
{
    endTimer--;
    if (endTimer <= 0)
        state = &DangerBobomb::startOver;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bomb.animate();
}

void DangerBobomb::startHit()
{
    hidePauseHint();
    state = &DangerBobomb::updateHit;
    endTimer = 60;
}

// From a random place at one of the edges to where the Bob-omb is now.
inline void DangerBobomb::addSpark()
{
    for (s32 i = 0; i < SPARK_COUNT; i++) {
        if (sparks[i].active)
            continue;
        s32 x;
        s32 y;
        switch (getSharedRandomBelow(4)) {
        case 0:
            x = getSharedRandomBelow(256 + 2 * SPARK_EDGE) - SPARK_EDGE;
            y = -SPARK_EDGE;
            break;
        case 1:
            x = getSharedRandomBelow(256 + 2 * SPARK_EDGE) - SPARK_EDGE;
            y = 192 + SPARK_EDGE;
            break;
        case 2:
            x = -SPARK_EDGE;
            y = getSharedRandomBelow(192 + 2 * SPARK_EDGE) - SPARK_EDGE;
            break;
        case 3:
            x = 256 + SPARK_EDGE;
            y = getSharedRandomBelow(192 + 2 * SPARK_EDGE) - SPARK_EDGE;
            break;
        }
        x <<= 12;
        y <<= 12;
        Net::getRandom();
        fx32 speed = (frames + FX32(1.5)) / 2;
        if (speed >= MAX_SPARK_SPEED)
            speed = MAX_SPARK_SPEED;
        Vec2 velocity(bomb.position.x - x, bomb.position.y - y);
        if (velocity.normalizeSafe())
            velocity *= speed;
        sparks[i].start(Vec2(x, y), velocity);
        return;
    }
}

void DangerBobomb::updatePlay()
{
    frames++;
    if (frames >= MAX_FRAMES)
        frames = MAX_FRAMES;
    setPoints(frames);
    bomb.update();
    if (bomb.state == Bomb::WALKING && bomb.blinkTimer <= 0) {
        for (s32 i = 0; i < SPARK_COUNT; i++) {
            if (sparks[i].active && sparks[i].hits(bomb.position)) {
                bomb.blowUp();
                break;
            }
        }
        for (s32 i = 0; i < FIREBALL_COUNT; i++) {
            if (fireballs[i].active && fireballs[i].hits(bomb.position)) {
                bomb.blowUp();
                break;
            }
        }
    }
    if (bomb.state != Bomb::WALKING)
        state = &DangerBobomb::startHit;

    sparkRate = (frames / 120 + 10) / 2;
    if (sparkRate > MAX_SPARK_RATE)
        sparkRate = MAX_SPARK_RATE;
    sparkCredit += sparkRate;
    while (sparkCredit >= SPARK_COST) {
        sparkCredit -= SPARK_COST;
        addSpark();
    }
    for (s32 i = 0; i < SPARK_COUNT; i++)
        sparks[i].update();
}

void DangerBobomb::startPlay()
{
    state = &DangerBobomb::updatePlay;
}

void DangerBobomb::updateCountdown()
{
    countdown--;
    if (countdown == START_FRAME) {
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else if (countdown == START_FRAME + SECOND_FRAMES || countdown == START_FRAME + 2 * SECOND_FRAMES
               || countdown == START_FRAME + 3 * SECOND_FRAMES) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    } else if (countdown <= 0) {
        removeBanners(Banner::START);
        state = &DangerBobomb::startPlay;
    }
    bomb.updateBeforeStart();
}

void DangerBobomb::startCountdown()
{
    showPauseHint();
    state = &DangerBobomb::updateCountdown;
    countdown = COUNTDOWN_FRAMES;
}

void DangerBobomb::restart(s32)
{
    setPoints(0);
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bomb.setup(0, Vec2(FX32(128), FX32(128)));
    for (s32 i = 0; i < SPARK_COUNT; i++)
        sparks[i].clear();
    for (s32 i = 0; i < FIREBALL_COUNT; i++)
        fireballs[i].clear();
    countdown = 0;
    endTimer = 0;
    state = &DangerBobomb::startCountdown;
    sparkRate = 10;
    sparkCredit = 0;
    faceTimer = 0;
    nextFireball = 0;
    frames = 0;
    fireSound = 0;
    faceX = FX32(128);
    moveRock();
    chooseFaceTarget();
    faceSpeed = 0;
    face.start(&rockFaceAnimations[0], TOP_SCREEN, 1, true, true);
    face.playing = true;
    face.screenGap = getScreenGap();
    dust.start(&rockFaceDustAnimations[0], TOP_SCREEN, 1, true, true);
    dust.playing = false;
    dust.screenGap = getScreenGap();
    faceStep = 0;
    dustStep = -1;
    moveSound = 0;
}

void DangerBobomb::drawCountdown()
{
    if (countdown > START_FRAME + 3 * SECOND_FRAMES || countdown <= START_FRAME)
        return;
    s32 number = countdown / SECOND_FRAMES;
    if (number >= 4)
        number = 3;
    drawLargeNumber(128, 96, number, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0);
}

s32 DangerBobomb::onRender()
{
    drawPoints(getPoints(), 6);
    drawRecord(getRecord());
    drawCountdown();
    bomb.draw();
    for (s32 i = 0; i < SPARK_COUNT; i++)
        sparks[i].draw();
    for (s32 i = 0; i < FIREBALL_COUNT; i++)
        fireballs[i].draw();
    dust.priority = 1;
    face.priority = 1;
    if (dustStep >= 0) {
        if (dustStep < 3)
            dust.draw(faceX / FX32(1) - 32, 116);
        else
            dust.draw(faceX / FX32(1) + 32, 116);
    }
    face.draw(faceX / FX32(1), 64);
    return true;
}

s32 DangerBobomb::onUpdate()
{
    face.update();
    dust.update();
    moveFace();
    updateFace();
    updateDust();
    for (s32 i = 0; i < FIREBALL_COUNT; i++)
        fireballs[i].update();
    if (isSet(state))
        (this->*state)();
    return true;
}

s32 DangerBobomb::onCreate()
{
    setScreenGap(SCREEN_GAP);
    G2_SetBG0Priority(3);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_WALL, G2_GetBG0ScrPtr);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(1, 0, 0x14, 4, 0));
    loadGraphics(FILE_FACE_SHADOW, G2_GetBG2ScrPtr);
    MIi_CpuClear16(EMPTY_TILE, (u8*)G2_GetBG2ScrPtr() + 0x800, 0x800);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(1, 0, 0x16, 4, 0));
    loadGraphics(FILE_ROCK, G2_GetBG3ScrPtr);
    MIi_CpuClear16(EMPTY_TILE, (u8*)G2_GetBG3ScrPtr() + 0x800, 0x800);
    loadGraphics(FILE_UPPER_TILES, G2_GetBG3CharPtr);
    loadPaletteFlushed(FILE_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    G2_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG0, 6, 10);
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    visiblePlanesSub |= GX_PLANE_BG3;

    G2S_SetBG3Priority(3);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_LOWER_TILES, G2S_GetBG3CharPtr);
    loadGraphics(FILE_LOWER_FLOOR, G2S_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGameSprites(FILE_SPRITE_TILES, FILE_SPRITE_PALETTE);
    restart(EndSequence::NONE);
    return true;
}

// ---------------------------------------------------------------- fireballs

bool DangerBobomb::Fireball::hits(const Vec2& place)
{
    Vec2 way = position.sub(place);
    return squaredLength(way.x, way.y) <= FX32(28 * 28);
}

void DangerBobomb::Fireball::draw()
{
    if (!active)
        return;
    drawSpriteOnBoth(fireballPicture, position.x / FX32(1), position.y / FX32(1), OWN_PALETTE, 1, FX_Div(FX32(1), scale),
                     angle);
}

void DangerBobomb::Fireball::update()
{
    if (!active)
        return;
    position.x += velocity.x;
    position.y += velocity.y;
    if (velocity.x >= 0) {
        if (position.x > targetX) {
            position.x = targetX;
            velocity.x = 0;
        }
    } else if (position.x < targetX) {
        position.x = targetX;
        velocity.x = 0;
    }
    scale += getSharedRandomBelow(256);
    if (scale >= FX32(2))
        scale = FX32(2);
    angle += spin;
    if (position.y >= FX32(224))
        active = false;
}

void DangerBobomb::Fireball::start(const Vec2& from, fx32 targetX, const Vec2& velocity)
{
    if (active == true)
        return;
    position.x = from.x;
    position.y = from.y;
    this->targetX = targetX;
    this->velocity.x = velocity.x;
    this->velocity.y = velocity.y;
    this->velocity.x = this->velocity.y * ((this->targetX - position.x) / 128) / FX32(1);
    spin = getSharedRandomBelow(0x1000) + 0x100;
    scale = FX32(0.25);
    angle = 0;
    active = true;
}

void DangerBobomb::Fireball::clear()
{
    active = false;
}

// ---------------------------------------------------------------- the Bob-omb

void DangerBobomb::Bomb::draw()
{
    if (blinkTimer > 0 && blinkTimer % 10 < 5)
        return;
    switch (state) {
    case WALKING:
        drawPictureOnLower(bobombPictures[player * 2 + frame], position.x / FX32(1), position.y / FX32(1), OWN_PALETTE,
                           OWN_PRIORITY);
        break;
    case SWOLLEN:
        drawPictureOnLower(swollenBobombPictures[player * 2 + 1], position.x / FX32(1), position.y / FX32(1), OWN_PALETTE,
                           OWN_PRIORITY);
        break;
    case BLAST:
        drawPictureOnLower(bobombBlastPictures[frame], position.x / FX32(1), position.y / FX32(1), OWN_PALETTE, OWN_PRIORITY);
        break;
    case GONE:
        break;
    }
}

void DangerBobomb::Bomb::blowUp()
{
    if (state != WALKING)
        return;
    frameTimer = 0;
    frame = 0;
    state = SWOLLEN;
}

void DangerBobomb::Bomb::animate()
{
    switch (state) {
    case WALKING:
        frameTimer++;
        if (frameTimer < 8)
            return;
        frameTimer = 0;
        frame++;
        if (walked == true) {
            Sound::playSFXAt(Sound::SFX_VS_YOKE_BOMBSTEP, position.x);
            walked = false;
        }
        if (frame >= 2)
            frame = 0;
        break;
    case SWOLLEN:
        frameTimer++;
        if (frameTimer < 12)
            return;
        frameTimer = 0;
        frame = 0;
        Sound::playSFXAt(Sound::SFX_MGS_BOMBOM, position.x);
        state = BLAST;
        break;
    case BLAST:
        frameTimer++;
        if (frameTimer < 6)
            return;
        frameTimer = 0;
        frame++;
        if (frame < 5)
            return;
        frameTimer = 0;
        frame = 0;
        blinkTimer = INVINCIBLE_FRAMES;
        state = GONE;
        break;
    // It would come back, but by then the list of the best results is there and nobody counts blinkTimer down.
    case GONE:
        if (blinkTimer > INVINCIBLE_FRAMES - GONE_FRAMES)
            return;
        position.x = startPosition.x;
        position.y = startPosition.y;
        lastPosition.x = position.x;
        lastPosition.y = position.y;
        state = WALKING;
        break;
    }
}

void DangerBobomb::Bomb::updateBeforeStart()
{
    lastPosition.x = position.x;
    lastPosition.y = position.y;
    readTouch();
    animate();
}

void DangerBobomb::Bomb::readTouch()
{
    lastTouch.x = touch.x;
    lastTouch.y = touch.y;
    if (!held) {
        if (!Touch::isPressed(Touch::consoles[player]))
            return;
        touch.x = Touch::consoles[player].x - touchOffset.x;
        touch.y = Touch::consoles[player].y - touchOffset.y;
        lastTouch.x = touch.x;
        lastTouch.y = touch.y;
    } else if (!Touch::consoles[player].down) {
        held = false;
    } else {
        touch.x = Touch::consoles[player].x - touchOffset.x;
        touch.y = Touch::consoles[player].y - touchOffset.y;
    }
}

// It comes to the stylus with 4 pixels in a frame. Once it is there it only falls behind when the stylus goes 16 pixels or
// more in a frame, and then follows with 16.
void DangerBobomb::Bomb::update()
{
    pushed = false;
    lastPosition.x = position.x;
    lastPosition.y = position.y;
    if (blinkTimer > 0)
        blinkTimer--;
    readTouch();
    if (state == WALKING) {
        if (pushVelocity.x != 0 || pushVelocity.y != 0) {
            position.x += pushVelocity.x;
            position.y += pushVelocity.y;
            fx32 speed = pushVelocity.length();
            if (speed - PUSH_FRICTION < 0) {
                pushVelocity.x = 0;
                pushVelocity.y = 0;
            } else if (!pushVelocity.normalizeSafe()) {
                pushVelocity.x = 0;
                pushVelocity.y = 0;
            } else {
                pushVelocity *= speed - PUSH_FRICTION;
            }
        } else if (Touch::consoles[player].down) {
            position.x = (Touch::consoles[player].x - touchOffset.x) << 12;
            position.y = (Touch::consoles[player].y - touchOffset.y) << 12;
            Vec2 way(position.x - lastPosition.x, position.y - lastPosition.y);
            fx32 distance = way.length();
            if (held == true && distance >= FX32(16)) {
                if (way.normalizeSafe()) {
                    position.x = lastPosition.x;
                    position.y = lastPosition.y;
                    for (s32 i = 0; i < 16; i++) {
                        position.x += way.x;
                        position.y += way.y;
                    }
                }
            } else if (distance >= FX32(4)) {
                if (way.normalizeSafe()) {
                    position.x = lastPosition.x;
                    position.y = lastPosition.y;
                    for (s32 i = 0; i < 4; i++) {
                        position.x += way.x;
                        position.y += way.y;
                    }
                }
            } else {
                position.x = (Touch::consoles[player].x - touchOffset.x) << 12;
                position.y = (Touch::consoles[player].y - touchOffset.y) << 12;
                held = true;
            }
            walked = true;
        }
    }
    if (position.x < FX32(16))
        position.x = FX32(16);
    else if (position.x > FX32(240))
        position.x = FX32(240);
    if (position.y < FX32(8))
        position.y = FX32(8);
    else if (position.y > FX32(168))
        position.y = FX32(168);
    animate();
}

void DangerBobomb::Bomb::setup(s32 player, const Vec2& position)
{
    this->player = player;
    this->position.x = position.x;
    this->position.y = position.y;
    lastPosition.x = this->position.x;
    lastPosition.y = this->position.y;
    startPosition.x = lastPosition.x;
    startPosition.y = lastPosition.y;
    state = WALKING;
    frameTimer = 0;
    frame = 0;
    held = false;
    pushVelocity.x = 0;
    pushVelocity.y = 0;
    pushed = false;
    blinkTimer = 0;
    walked = false;
    touchOffset.x = 0;
    touchOffset.y = 14;
}

// ---------------------------------------------------------------- sparks

bool DangerBobomb::Spark::hits(const Vec2& place)
{
    Vec2 way = position.sub(place);
    return squaredLength(way.x, way.y) <= FX32(6 * 6);
}

void DangerBobomb::Spark::draw()
{
    if (active)
        drawPictureOnLower(fireballSparkPicture, position.x / FX32(1), position.y / FX32(1), OWN_PALETTE, OWN_PRIORITY);
}

void DangerBobomb::Spark::update()
{
    if (!active)
        return;
    position.x += velocity.x;
    position.y += velocity.y;
    if (position.x < FX32(-16) || position.x >= FX32(288) || position.y < FX32(-32) || position.y > FX32(224))
        active = false;
}

void DangerBobomb::Spark::start(const Vec2& from, const Vec2& velocity)
{
    position.x = from.x;
    position.y = from.y;
    this->velocity.x = velocity.x;
    this->velocity.y = velocity.y;
    active = true;
}

void DangerBobomb::Spark::clear()
{
    position.x = 0;
    position.y = 0;
    velocity.x = 0;
    velocity.y = 0;
    active = false;
}

Object* DangerBobomb::create()
{
    return new DangerBobomb();
}

DangerBobomb::Fireball::Fireball()
{
}

DangerBobomb::Spark::Spark()
{
}

}
