// ov129
#include "Minigame/Games/RunBobombRun.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_BOBOMB_RUN_LOWER_TILES 0xE400
#define FILE_BOBOMB_RUN_LOWER_PALETTE 0xE401
#define FILE_BOBOMB_RUN_LOWER_FLOOR 0xE402      // screen data, like the next three
#define FILE_BOBOMB_RUN_WALL 0xE403
#define FILE_BOBOMB_RUN_FACE_SHADOW 0xE404
#define FILE_BOBOMB_RUN_ROCK 0xE405
#define FILE_BOBOMB_RUN_UPPER_TILES 0xE406
#define FILE_BOBOMB_RUN_UPPER_PALETTE 0xE407
#define FILE_BOBOMB_RUN_SPRITE_TILES 0xE408
#define FILE_BOBOMB_RUN_SPRITE_PALETTE 0xE409
#define EMPTY_TILE 0x37F

#define SCREEN_GAP 64
#define SECOND_FRAMES 60
#define MAX_FRAMES 999999
#define START_FRAME 60                          // of the countdown, "Start!"
#define COUNTDOWN_FRAMES 241

#define BOMB_DISTANCE FX32(16)                  // two of them touch each other
#define PUSH_FRICTION FX32(0.125)
#define INVINCIBLE_FRAMES 240
#define GONE_FRAMES 60                          // of INVINCIBLE_FRAMES

#define SPARK_COST 200
#define MAX_SPARK_RATE 400
#define SPARK_EDGE 16                           // pixels from the screen's edge: there they start

#define FACE_ACCELERATION FX32(0.03125)
#define FACE_MOUTH_FRAME 75                     // of faceTimer
#define FACE_OPEN_FRAME 60
#define FIRE_START_FRAME 180
#define FIRE_END_FRAME 480
#define FACE_MOVE_FRAME 900
#define FIREBALL_FRAMES 10                      // from one to the next

static const u32 runBobombRunArchives[] = { FS::Archive::ARCHIVE_VS_ESCAPE, FS::Archive::ARCHIVE_END };

GameProfile runBobombRunProfile = {
    RunBobombRun::create, SCENE_VS_RUN_BOB_OMB_RUN, SCENE_VS_RUN_BOB_OMB_RUN, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_VS_CASTLE, runBobombRunArchives
};

static inline fx32 squaredLength(fx32 x, fx32 y) { return FX_Mul(x, x) + FX_Mul(y, y); }

RunBobombRun::~RunBobombRun()
{
}

// ---------------------------------------------------------------- the face in the rock

void RunBobombRun::updateDust()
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

void RunBobombRun::updateFace()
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

void RunBobombRun::moveFace()
{
    if (gameLevel == 0)
        return;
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
            do {
                faceTarget = (getSharedRandomBelow(224) + 16) << 12;
            } while (faceTarget > faceX - FX32(32) && faceTarget < faceX + FX32(32));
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

void RunBobombRun::updateOver()
{
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bombs[i].updateAtEnd();
}

void RunBobombRun::startOver()
{
    state = &RunBobombRun::updateOver;
    s32 best = VersusScoreboard::getPlayerScore(0);
    bool isDraw = true;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (best < VersusScoreboard::getPlayerScore(i)) {
            best = VersusScoreboard::getPlayerScore(i);
            isDraw = false;
        } else if (best > VersusScoreboard::getPlayerScore(i)) {
            isDraw = false;
        }
    }
    if (isDraw)
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(Net::localAid));
}

void RunBobombRun::updateLastOne()
{
    endTimer--;
    if (endTimer <= 0)
        state = &RunBobombRun::startOver;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bombs[i].updateAtEnd();
}

void RunBobombRun::startLastOne()
{
    Sound::lowerMusic();
    state = &RunBobombRun::updateLastOne;
    scoreboard.startFall(FX32(40));
    endTimer = 60;
    showsName = false;
}

void RunBobombRun::updatePlay()
{
    frames++;
    if (frames >= MAX_FRAMES)
        frames = MAX_FRAMES;

    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        bombs[i].update();
        if (bombs[i].state != Bomb::WALKING || bombs[i].blinkTimer > 0)
            continue;
        for (s32 j = 0; j < SPARK_COUNT; j++) {
            if (sparks[j].active && sparks[j].hits(bombs[i].position))
                bombs[i].blowUp();
        }
        for (s32 j = 0; j < FIREBALL_COUNT; j++) {
            if (fireballs[j].active && fireballs[j].hits(bombs[i].position))
                bombs[i].blowUp();
        }
        if (bombs[i].state == Bomb::WALKING)
            VersusScoreboard::addPlayerScore(i, 1);
    }

    s32 level = gameLevel;
    if (level == 0)
        sparkRate = (frames / 120 + 10) / 4;
    else if (level == 1)
        sparkRate = (frames / 120 + 10) / 2;
    else
        sparkRate = (frames / 120 + 10) * 4 / 5;
    if (sparkRate > MAX_SPARK_RATE)
        sparkRate = MAX_SPARK_RATE;
    sparkCredit += sparkRate;
    while (sparkCredit >= SPARK_COST) {
        sparkCredit -= SPARK_COST;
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
            s32 target = getSharedRandomBelow(Net::connectedConsoleCount);
            Net::getRandom();
            fx32 speed = frames + FX32(1.5);
            if (level == 0)
                speed /= 4;
            else if (level == 1)
                speed /= 2;
            if (speed >= FX32(8))
                speed = FX32(8);
            Vec2 velocity(bombs[target].position.x - x, bombs[target].position.y - y);
            if (velocity.normalizeSafe())
                velocity *= speed;
            sparks[i].start(Vec2(x, y), velocity);
            break;
        }
    }
    for (s32 i = 0; i < SPARK_COUNT; i++)
        sparks[i].update();

    s32 outCount = 0;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (bombs[i].lives <= 0)
            outCount++;
        if (outCount >= Net::connectedConsoleCount - 1)
            state = &RunBobombRun::startLastOne;
    }

    bool isPushed = false;
    bool goesOn;
    fx32 soundX;
    do {
        goesOn = false;
        for (s32 i = 0; i < Net::connectedConsoleCount - 1; i++) {
            if (bombs[i].state != Bomb::WALKING)
                continue;
            for (s32 j = i + 1; j < Net::connectedConsoleCount; j++) {
                if (bombs[j].state != Bomb::WALKING)
                    continue;
                // The game takes the second one's position twice; the first one's is meant.
                Vec2 before(bombs[j].position.x, bombs[j].position.y);
                Vec2 otherBefore(bombs[j].position.x, bombs[j].position.y);
                if (Bomb::pushApart(&bombs[i], &bombs[j])) {
                    soundX = (before.x + otherBefore.x) / 2;
                    isPushed = true;
                    bombs[i].push(before, bombs[j].position);
                    bombs[j].push(otherBefore, bombs[i].position);
                    goesOn = true;
                }
            }
        }
    } while (goesOn);
    if (isPushed)
        Sound::playSFXAt(Sound::SFX_VS_YOKE_FLIP, soundX);
}

void RunBobombRun::startPlay()
{
    state = &RunBobombRun::updatePlay;
}

void RunBobombRun::updateCountdown()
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
        state = &RunBobombRun::startPlay;
    }
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bombs[i].updateBeforeStart();
}

void RunBobombRun::startCountdown()
{
    state = &RunBobombRun::updateCountdown;
    countdown = COUNTDOWN_FRAMES;
}

void RunBobombRun::restart(s32 step)
{
    scoreboard.resetScores();
    scoreboard.useSmallDigits();
    VersusScoreboard::hidePlayerScore(ALL_PLAYERS);
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        bombs[i].setup(i, Vec2((i % 2 * 128 + 64) << 12, (i / 2 * 64 + 64) << 12));
    for (s32 i = 0; i < SPARK_COUNT; i++)
        sparks[i].clear();
    for (s32 i = 0; i < FIREBALL_COUNT; i++)
        fireballs[i].clear();
    countdown = 0;
    endTimer = 0;
    state = &RunBobombRun::startCountdown;
    frames = 0;
    sparkRate = 10;
    sparkCredit = 0;
    faceTimer = 0;
    nextFireball = 0;
    showsName = true;
    fireSound = 0;
    faceX = FX32(128);
    moveRock();
    do {
        faceTarget = (getSharedRandomBelow(224) + 16) << 12;
    } while (faceTarget > faceX - FX32(16) && faceTarget < faceX + FX32(16));
    faceSpeed = 0;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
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

void RunBobombRun::drawCountdown()
{
    if (countdown > START_FRAME + 3 * SECOND_FRAMES || countdown <= START_FRAME)
        return;
    s32 number = countdown / SECOND_FRAMES;
    if (number >= 4)
        number = 3;
    drawLargeNumber(128, 96, number, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0, YELLOW_DIGITS);
}

s32 RunBobombRun::onRender()
{
    scoreboard.draw();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        for (s32 j = 0; j < LIVES; j++) {
            s32 x = (scoreboard.position.x + scoreboard.scores[i].x) / FX32(1) + j * 16 - 16;
            s32 y = scoreboard.getScoreY(i) / FX32(1) - 192 - getScreenGap();
            if (j < bombs[i].lives)
                drawPictureOnBoth(bobombLifePictures[i], x, y, OWN_PALETTE, 0);
            else
                drawPictureOnBoth(pictures[CROSS], x, y, OWN_PALETTE, 0);
        }
    }
    drawCountdown();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        bombs[i].draw();
        if (i == Net::localAid && bombs[i].state == Bomb::WALKING && showsName) {
            drawPlayerName(i, bombs[i].position.x / FX32(1), bombs[i].position.y / FX32(1) - 32, ON_BOTH, OWN_PRIORITY);
            drawPictureOnBoth(bobombNameArrows[i], bombs[i].position.x / FX32(1), bombs[i].position.y / FX32(1) - 24,
                              OWN_PALETTE, 0);
        }
    }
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

s32 RunBobombRun::onUpdate()
{
    face.update();
    dust.update();
    moveFace();
    updateFace();
    updateDust();
    for (s32 i = 0; i < FIREBALL_COUNT; i++)
        fireballs[i].update();
    scoreboard.update();
    if (isSet(state))
        (this->*state)();
    if (showsName && bombs[Net::localAid].isHeld())
        showsName = false;
    return true;
}

s32 RunBobombRun::onCreate()
{
    setScreenGap(SCREEN_GAP);
    G2_SetBG0Priority(3);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_BOBOMB_RUN_WALL, G2_GetBG0ScrPtr);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(1, 0, 0x14, 4, 0));
    loadGraphics(FILE_BOBOMB_RUN_FACE_SHADOW, G2_GetBG2ScrPtr);
    MIi_CpuClear16(EMPTY_TILE, (u8*)G2_GetBG2ScrPtr() + 0x800, 0x800);
    G2_SetBG3Priority(1);
    G2_SetBG3Control(GX_BGCNT(1, 0, 0x16, 4, 0));
    loadGraphics(FILE_BOBOMB_RUN_ROCK, G2_GetBG3ScrPtr);
    MIi_CpuClear16(EMPTY_TILE, (u8*)G2_GetBG3ScrPtr() + 0x800, 0x800);
    loadGraphics(FILE_BOBOMB_RUN_UPPER_TILES, G2_GetBG3CharPtr);
    loadPaletteFlushed(FILE_BOBOMB_RUN_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    G2_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG0, 6, 10);
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG2 | GX_PLANE_BG3;
    visiblePlanesSub |= GX_PLANE_BG3;

    G2S_SetBG3Priority(3);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_BOBOMB_RUN_LOWER_TILES, G2S_GetBG3CharPtr);
    loadGraphics(FILE_BOBOMB_RUN_LOWER_FLOOR, G2S_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_BOBOMB_RUN_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGameSprites(FILE_BOBOMB_RUN_SPRITE_TILES, FILE_BOBOMB_RUN_SPRITE_PALETTE);
    scoreboard.setup();
    scoreboard.moveToBottom();
    restart(VersusEndSequence::NONE);
    return true;
}

// ---------------------------------------------------------------- fireballs

bool RunBobombRun::Fireball::hits(const Vec2& place)
{
    if (gameLevel == 0)
        return false;
    Vec2 way = position.sub(place);
    return squaredLength(way.x, way.y) <= FX32(28 * 28);
}

void RunBobombRun::Fireball::draw()
{
    if (!active)
        return;
    if (gameLevel == 0) {
        s32 gap = getScreenGap();
        drawSpriteOnUpper(fireballPicture, position.x / FX32(1), position.y / FX32(1) + 192 + gap, OWN_PALETTE, 1,
                          FX_Div(FX32(1), scale), angle);
    } else {
        drawSpriteOnBoth(fireballPicture, position.x / FX32(1), position.y / FX32(1), OWN_PALETTE, 1,
                         FX_Div(FX32(1), scale), angle);
    }
}

void RunBobombRun::Fireball::update()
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
    if (position.y >= (gameLevel == 0 ? FX32(32) : FX32(224)))
        active = false;
}

void RunBobombRun::Fireball::start(const Vec2& from, fx32 targetX, const Vec2& velocity)
{
    if (active)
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

void RunBobombRun::Fireball::clear()
{
    active = false;
}

// ---------------------------------------------------------------- Bob-ombs

bool RunBobombRun::Bomb::isHeld()
{
    return held;
}

void RunBobombRun::Bomb::draw()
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
    case OUT:
        break;
    }
}

void RunBobombRun::Bomb::blowUp()
{
    if (state != WALKING)
        return;
    lives--;
    frameTimer = 0;
    frame = 0;
    state = SWOLLEN;
    pushVelocity.x = 0;
    pushVelocity.y = 0;
}

void RunBobombRun::Bomb::move(Vec2 way)
{
    position.x += way.x;
    position.y += way.y;
}

bool RunBobombRun::Bomb::pushApart(Bomb* a, Bomb* b)
{
    Vec2 way(a->position.x - b->position.x, a->position.y - b->position.y);
    if (squaredLength(way.x, way.y) > FX32(16 * 16))
        return false;
    fx32 distance = BOMB_DISTANCE - way.length();
    if (way.normalizeSafe()) {
        distance -= 16;
        if (distance <= 0)
            return false;
        way *= distance;
        a->move(way);
        b->move(Vec2(-way.x, -way.y));
    } else {
        a->move(Vec2(FX32(8), 0));
        b->move(Vec2(FX32(-8), 0));
    }
    return true;
}

void RunBobombRun::Bomb::animate()
{
    switch (state) {
    case WALKING:
        frameTimer++;
        if (frameTimer < 8)
            return;
        frameTimer = 0;
        frame++;
        if (walked) {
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
        if (lives <= 0) {
            blinkTimer = 0;
            state = OUT;
        } else {
            blinkTimer = INVINCIBLE_FRAMES;
            state = GONE;
        }
        break;
    case GONE:
        if (blinkTimer > INVINCIBLE_FRAMES - GONE_FRAMES)
            return;
        position.x = startPosition.x;
        position.y = startPosition.y;
        lastPosition.x = position.x;
        lastPosition.y = position.y;
        state = WALKING;
        break;
    case OUT:
        break;
    }
}

// It goes away from the other one, the faster the less it has walked toward it.
void RunBobombRun::Bomb::push(Vec2 before, Vec2 other)
{
    if (pushed)
        return;
    pushed = true;
    Vec2 away = position.sub(other);
    away.length();
    Vec2 way(before.x - lastPosition.x, before.y - lastPosition.y);
    if (!away.normalizeSafe())
        return;
    if (way.normalizeSafe()) {
        s16 wayAngle = Math::atan2(way.y, way.x);
        s16 angle = wayAngle - Math::atan2(away.y, away.x);
        if (angle < 0)
            angle = -angle;
        pushVelocity.x = away.x;
        pushVelocity.y = away.y;
        if (angle >= 0x6000)
            pushVelocity *= FX32(1);
        else if (angle >= 0x4000)
            pushVelocity *= FX32(1.3984375);
        else
            pushVelocity *= FX32(2);
    } else {
        pushVelocity.x = away.x;
        pushVelocity.y = away.y;
        pushVelocity *= FX32(2);
    }
}

void RunBobombRun::Bomb::updateBeforeStart()
{
    lastPosition.x = position.x;
    lastPosition.y = position.y;
    readTouch();
    animate();
}

void RunBobombRun::Bomb::readTouch()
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

void RunBobombRun::Bomb::updateAtEnd()
{
    if (blinkTimer > 0)
        blinkTimer--;
    animate();
}

// It comes to the stylus with 4 pixels in a frame. Once it is there it only falls behind when the stylus goes 16 pixels or
// more in a frame, and then follows with 16.
void RunBobombRun::Bomb::update()
{
    walked = false;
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
            if (held && distance >= FX32(16)) {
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

void RunBobombRun::Bomb::setup(s32 player, Vec2 position)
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
    lives = LIVES;
    touchOffset.x = 0;
    touchOffset.y = 14;
}

// ---------------------------------------------------------------- sparks

bool RunBobombRun::Spark::hits(const Vec2& place)
{
    Vec2 way = position.sub(place);
    return squaredLength(way.x, way.y) <= FX32(6 * 6);
}

void RunBobombRun::Spark::draw()
{
    if (active)
        drawPictureOnLower(fireballSparkPicture, position.x / FX32(1), position.y / FX32(1), OWN_PALETTE, OWN_PRIORITY);
}

void RunBobombRun::Spark::update()
{
    if (!active)
        return;
    position.x += velocity.x;
    position.y += velocity.y;
    if (position.x < FX32(-16) || position.x >= FX32(288) || position.y < FX32(-32) || position.y > FX32(224))
        active = false;
}

void RunBobombRun::Spark::start(const Vec2& from, const Vec2& velocity)
{
    position.x = from.x;
    position.y = from.y;
    this->velocity.x = velocity.x;
    this->velocity.y = velocity.y;
    active = true;
}

void RunBobombRun::Spark::clear()
{
    position.x = 0;
    position.y = 0;
    velocity.x = 0;
    velocity.y = 0;
    active = false;
}

Object* RunBobombRun::create()
{
    return new RunBobombRun();
}

// ---------------------------------------------------------------- sprites, tiles of FILE_BOBOMB_RUN_SPRITE_TILES

static GXOamAttr bobombLife0[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 26, 0) };
static GXOamAttr bobombLife1[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 26, 4) };
static GXOamAttr bobombLife2[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 26, 3) };
static GXOamAttr bobombLife3[] = { LAST_SPRITE(-8, -24, SPRITE_16X32, 26, 2) };

GXOamAttr* bobombLifePictures[4] = { bobombLife0, bobombLife1, bobombLife2, bobombLife3 };

static GXOamAttr bobombNameArrow0[] = { LAST_SPRITE(-8, 0, SPRITE_16X16, 157, 0) };
static GXOamAttr bobombNameArrow1[] = { LAST_SPRITE(-8, 0, SPRITE_16X16, 157, 4) };
static GXOamAttr bobombNameArrow2[] = { LAST_SPRITE(-8, 0, SPRITE_16X16, 157, 1) };
static GXOamAttr bobombNameArrow3[] = { LAST_SPRITE(-8, 0, SPRITE_16X16, 157, 2) };

GXOamAttr* bobombNameArrows[4] = { bobombNameArrow0, bobombNameArrow1, bobombNameArrow2, bobombNameArrow3 };

}
