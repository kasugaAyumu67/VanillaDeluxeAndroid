// ov129
#include "Minigame/Games/VersusWhackAMonty.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Wifi.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// The files of vs_mogura.
#define FILE_LOWER_BACK 0xE600          // screen data
#define FILE_LOWER_FRONT 0xE601
#define FILE_LOWER_TILES 0xE602
#define FILE_LOWER_PALETTE 0xE603
#define FILE_UPPER_TILES 0xE604
#define FILE_UPPER_PALETTE 0xE605
#define FILE_UPPER_MAP 0xE606
#define FILE_SPRITE_TILES 0xE607
#define FILE_SPRITE_PALETTE 0xE608

#define SECOND_FRAMES 60
#define GAME_FRAMES (30 * SECOND_FRAMES)
#define FAST_FRAMES (10 * SECOND_FRAMES)            // the end of the game, where all are faster

#define HOLE_DEPTH FX32(32)
#define HIT_DEPTH FX32(8)               // a hit one goes down only this far
#define MONTY_HEIGHT 9                  // on a pile

const u32 VersusWhackAMonty::archives[] = { 0x26, 0x2E, 0x2F };
GameProfile versusWhackAMontyProfile = {
    VersusWhackAMonty::create, SCENE_VS_WHACK_A_MONTY, SCENE_VS_WHACK_A_MONTY, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINICOIN, VersusWhackAMonty::archives
};

s32 VersusWhackAMonty::Hole::luigiHits;

VersusWhackAMonty::~VersusWhackAMonty()
{
}

VersusWhackAMonty::Hole::~Hole()
{
}

VersusWhackAMonty::Pile::~Pile()
{
}

// ---------------------------------------------------------------- after the game

inline void VersusWhackAMonty::updateHoles()
{
    for (s32 i = 0; i < HOLE_COUNT; i++)
        holes[i].update();
}

void VersusWhackAMonty::updateEnd()
{
    updateHoles();
}

void VersusWhackAMonty::end()
{
    updateFunction = &VersusWhackAMonty::updateEnd;
    if (scoreboard.isDraw() == true)
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(Wifi::getCurrentAid()));
}

void VersusWhackAMonty::updateScoreFall()
{
    if (fallTimer > 0)
        fallTimer--;
    else
        updateFunction = &VersusWhackAMonty::end;
    updateHoles();
}

void VersusWhackAMonty::startScoreFall()
{
    scoreboard.startFall(FX32(40));
    fallTimer = 44;
    updateFunction = &VersusWhackAMonty::updateScoreFall;
}

void VersusWhackAMonty::updateStopping()
{
    stopTimer--;
    if (stopTimer <= 0) {
        updateFunction = &VersusWhackAMonty::startScoreFall;
        timeLeft = -1;
    }
    updateHoles();
}

void VersusWhackAMonty::stopPlaying()
{
    Sound::lowerMusic();
    updateFunction = &VersusWhackAMonty::updateStopping;
    stopTimer = 60;
}

// ---------------------------------------------------------------- the game

inline void VersusWhackAMonty::showRandom()
{
    // More and more often. Luigi only comes from level 1 on.
    u32 number = getSharedRandomBelow(timeLeft / 96 * 3 + 10);
    s32 state = Hole::EMPTY;
    if (gameLevel == 0) {
        if (number >= 1 && number <= 3)
            state = Hole::MONTY;
    } else if (gameLevel == 1) {
        if (number >= 1 && number <= 2)
            state = Hole::MONTY;
        else if (number == 3)
            state = Hole::LUIGI;
    } else {
        if (number >= 1 && number <= 3)
            state = getSharedRandomBelow(2) == 0 ? Hole::MONTY : Hole::LUIGI;
    }
    if (timeLeft < FAST_FRAMES) {
        if (state == Hole::MONTY)
            state = Hole::FAST_MONTY;
        else if (state == Hole::LUIGI)
            state = Hole::FAST_LUIGI;
    }
    if (state != Hole::EMPTY)
        holes[getSharedRandomBelow(HOLE_COUNT)].show(state);
}

void VersusWhackAMonty::updatePlaying()
{
    showRandom();
    for (s32 i = 0; i < HOLE_COUNT; i++) {
        Hole& hole = holes[i];
        hole.update();
        for (s32 j = 0; j < Net::connectedConsoleCount; j++) {
            s32 player = getPlayerInOrder(j);
            if (hole.isMontyTouched(player)) {
                hole.hit();
                VersusScoreboard::addPlayerScore(player, 1);
                hole.showPoints(player, 1);
                piles.add(player);
            } else if (hole.isLuigiTouched(player)) {
                hole.hit();
                VersusScoreboard::subtractPlayerScore(player, 3);
                hole.showPoints(player, -3);
            }
        }
    }
    if (timeLeft <= 0) {
        updateFunction = &VersusWhackAMonty::stopPlaying;
        return;
    }
    timeLeft--;
    if (timeLeft % SECOND_FRAMES != 0)
        return;
    if (timeLeft == 0)
        Sound::playSFX(Sound::SFX_VS_TIMEUP_A);
    else if (timeLeft <= 3 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A0);
    else if (timeLeft <= 6 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A1);
    else if (timeLeft <= 10 * SECOND_FRAMES)
        Sound::playSFX(Sound::SFX_VS_COUNT_A2);
}

void VersusWhackAMonty::startPlaying()
{
    timeLeft = GAME_FRAMES;
    updateFunction = &VersusWhackAMonty::updatePlaying;
}

void VersusWhackAMonty::updateCountdown()
{
    countdown--;
    if (countdown == SECOND_FRAMES) {
        showBanner(Banner::START, 128, 96, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else if (countdown == 2 * SECOND_FRAMES || countdown == 3 * SECOND_FRAMES || countdown == 4 * SECOND_FRAMES) {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    } else if (countdown <= 0) {
        removeBanners(Banner::START);
        updateFunction = &VersusWhackAMonty::startPlaying;
    }
}

void VersusWhackAMonty::startCountdown()
{
    updateFunction = &VersusWhackAMonty::updateCountdown;
    countdown = 4 * SECOND_FRAMES + 1;
}

void VersusWhackAMonty::restart(s32)
{
    Hole::luigiHits = 0;
    scoreboard.resetScores();
    for (s32 i = 0; i < HOLE_COUNT; i++) {
        Vec2 position;
        position.x = (i % HOLES_PER_ROW * 42 + 44) << 12;
        position.y = (i / HOLES_PER_ROW + 1) * FX32(40);
        holes[i].init(position);
    }
    piles.reset();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        piles.setX(i, scoreboard.position.x + scoreboard.names[i].x);
    countdown = 0;
    timeLeft = -1;
    stopTimer = 0;
    updateFunction = &VersusWhackAMonty::startCountdown;
    fallTimer = 0;
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
}

void VersusWhackAMonty::drawTimeLeft()
{
    if (timeLeft < 0)
        return;
    drawSpriteOnUpper(pictures[TIME], 128, 16, NULL);
    if (timeLeft == 0)
        drawLargeNumber(128, 40, 0, ON_UPPER, 0, FX32(0.5), 0, YELLOW_DIGITS);
    else
        drawLargeNumber(128, 40, (timeLeft - 1) / SECOND_FRAMES + 1, ON_UPPER, 0, FX32(0.5), 0, YELLOW_DIGITS);
}

void VersusWhackAMonty::drawCountdown()
{
    if (countdown > 4 * SECOND_FRAMES || countdown <= SECOND_FRAMES)
        return;
    s32 number = countdown / SECOND_FRAMES;
    if (number >= 4)
        number = 3;
    drawLargeNumber(128, 96, number, ON_BOTH, OWN_PRIORITY, FX32(0.5), 0, YELLOW_DIGITS);
}

s32 VersusWhackAMonty::onRender()
{
    scoreboard.draw();
    drawCountdown();
    drawTimeLeft();
    for (s32 i = 0; i < HOLE_COUNT; i++)
        holes[i].draw();
    piles.draw();
    return 1;
}

inline bool isSet(const VersusWhackAMonty::StateFunction& function) { return *(const u32*)&function != 0; }

s32 VersusWhackAMonty::onUpdate()
{
    if (isSet(updateFunction))
        (this->*updateFunction)();
    scoreboard.update();
    piles.update();
    return 1;
}

s32 VersusWhackAMonty::onCreate()
{
    G2_SetBG3Priority(0);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_UPPER_TILES, G2_GetBG3CharPtr);
    loadGraphics(FILE_UPPER_MAP, G2_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanes |= GX_PLANE_BG3;

    G2S_SetBG2Priority(1);
    G2S_SetBG3Priority(3);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 0x10, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0x18, 4, 0));
    void* tiles = FS::loadExtFile(FILE_LOWER_TILES);
    MI_UncompressLZ16(tiles, G2S_GetBG2CharPtr());
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    FS::unloadFile(tiles);
    loadGraphics(FILE_LOWER_FRONT, G2S_GetBG2ScrPtr);
    loadGraphics(FILE_LOWER_BACK, G2S_GetBG3ScrPtr);
    loadPaletteFlushed(FILE_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    visiblePlanesSub |= GX_PLANE_BG2 | GX_PLANE_BG3;

    loadGameSprites(FILE_SPRITE_TILES, FILE_SPRITE_PALETTE);
    scoreboard.setup();
    scoreboard.moveToBottom();
    scoreboard.negativeScores = true;
    restart(VersusEndSequence::NONE);
    return 1;
}

// To three quarters of the speed.
static inline void slowDown(Vec2& speed)
{
    fx32 length = speed.length() * 6;
    if (speed.normalizeSafe())
        speed *= length / 8;
}

// ---------------------------------------------------------------- Dirt

void VersusWhackAMonty::Dirt::draw()
{
    for (s32 i = 0; i < COUNT; i++) {
        if (active[i])
            drawSpriteOnUpper(dirtPictures[kinds[i]], positions[i].x >> 12, positions[i].y >> 12, OWN_PALETTE, 0, FX32(1),
                               angles[i]);
    }
}

void VersusWhackAMonty::Dirt::update()
{
    for (s32 i = 0; i < COUNT; i++) {
        if (!active[i])
            continue;
        positions[i].x += speeds[i].x;
        positions[i].y += speeds[i].y;
        slowDown(speeds[i]);
        timers[i]++;
        if (timers[i] >= 15) {
            active[i] = false;
            timers[i] = 0;
        }
    }
}

void VersusWhackAMonty::Dirt::burst(const Vec2& position)
{
    for (s32 i = 0; i < CLODS_PER_BURST; i++) {
        for (s32 j = 0; j < COUNT; j++) {
            if (active[j] == true)
                continue;
            positions[j].x = position.x;
            positions[j].y = position.y;
            u16 direction = getSharedRandomBelow(0x10000);
            fx16 scale = FX_Cos((u16)getSharedRandomBelow(0x10000));
            speeds[j].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(4)));
            speeds[j].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(2)));
            active[j] = true;
            timers[j] = 0;
            angles[j] = getSharedRandomBelow(0x10000);
            kinds[j] = getSharedRandomBelow(4);
            break;
        }
    }
}

void VersusWhackAMonty::Dirt::reset()
{
    for (s32 i = 0; i < COUNT; i++) {
        active[i] = false;
        timers[i] = 0;
    }
}

// ---------------------------------------------------------------- Piles

void VersusWhackAMonty::Piles::setX(s32 player, fx32 x)
{
    piles[player].setX(x);
}

void VersusWhackAMonty::Piles::add(s32 player)
{
    piles[player].add();
}

void VersusWhackAMonty::Piles::draw()
{
    for (s32 i = 0; i < 4; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            piles[i].draw();
    }
}

void VersusWhackAMonty::Piles::update()
{
    for (s32 i = 0; i < 4; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            piles[i].update();
    }
}

void VersusWhackAMonty::Piles::reset()
{
    for (s32 i = 0; i < 4; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED)
            piles[i].reset();
    }
}

// ---------------------------------------------------------------- Pile

void VersusWhackAMonty::Pile::setX(fx32 x)
{
    this->x = x;
}

void VersusWhackAMonty::Pile::add()
{
    count++;
    fx32 y;
    if (count <= 5)
        y = (152 - count * MONTY_HEIGHT) << 12;
    else if (count <= 15)
        y = (152 - ((count - 5) / 2 + 5) * MONTY_HEIGHT) << 12;
    else if (count <= FULL)
        y = (152 - ((count - 15) / 3 + 10) * MONTY_HEIGHT) << 12;
    else
        y = 152 - FX32(15) * MONTY_HEIGHT;          // meant to be the top of the pile, but it is above the screen
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        if (active[i] == true || (i <= FULL && i != count - 1))
            continue;
        positions[i].x = x;
        positions[i].y = -FX32(32);
        targets[i].x = x;
        targets[i].y = y;
        speeds[i].x = 0;
        speeds[i].y = 0;
        active[i] = true;
        vanishing[i] = false;
        numbers[i] = count;
        if (count <= 5)
            return;
        if (count <= 15) {
            if ((count - 5) % 2 != 0)
                vanishing[i] = true;
        } else if (count <= FULL) {
            if ((count - 15) % 3 != 0)
                vanishing[i] = true;
        } else {
            vanishing[i] = true;
        }
        return;
    }
}

void VersusWhackAMonty::Pile::draw()
{
    dirt.draw();
    for (s32 i = MAX_MONTYS - 1; i >= 0; i--) {
        if (active[i])
            drawPictureOnUpper(montyHitPictures[i % 4], positions[i].x >> 12, positions[i].y >> 12, OWN_PALETTE,
                               OWN_PRIORITY);
    }
    if (count > 0)
        drawPictureOnUpper(holePicture, targets[0].x >> 12, targets[0].y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void VersusWhackAMonty::Pile::update()
{
    dirt.update();
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        if (!active[i] || landed[i] == true)
            continue;
        speeds[i].y += FX32(0.125);
        positions[i].x += speeds[i].x;
        positions[i].y += speeds[i].y;
        if (positions[i].y < targets[i].y)
            continue;
        speeds[i].x = 0;
        speeds[i].y = 0;
        positions[i].y = targets[i].y;
        landed[i] = true;
        dirt.burst(positions[i]);
        if (vanishing[i] == true) {
            active[i] = false;
            landed[i] = false;
            vanishing[i] = false;
        }
    }
}

void VersusWhackAMonty::Pile::reset()
{
    dirt.reset();
    for (s32 i = 0; i < MAX_MONTYS; i++) {
        positions[i].x = 0;
        positions[i].y = 0;
        targets[i].x = 0;
        targets[i].y = 0;
        speeds[i].x = 0;
        speeds[i].y = 0;
        active[i] = false;
        landed[i] = false;
        vanishing[i] = false;
        numbers[i] = 0;
    }
    count = 0;
}

// ---------------------------------------------------------------- Hole

void VersusWhackAMonty::Hole::hit()
{
    if (state == MONTY) {
        state = MONTY_HIT;
        Sound::playSFXAt(Sound::SFX_VS_MOG_CHOROHIT, position.x);
        hitTimer = 20;
    } else if (state == LUIGI) {
        state = LUIGI_HIT;
        luigiHits++;
        if (luigiHits < 10) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_0, position.x);
        } else if (luigiHits < 20) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_1, position.x);
        } else if (luigiHits < 30) {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_2, position.x);
        } else {
            Sound::playSFXAt(Sound::SFX_VS_MOG_LUIGIHIT_3, position.x);
            luigiHits = 0;
        }
        hitTimer = 20;
    }
}

bool VersusWhackAMonty::Hole::isLuigiTouched(s32 player) const
{
    return state == LUIGI ? isTouched(player) : false;
}

bool VersusWhackAMonty::Hole::isMontyTouched(s32 player) const
{
    return state == MONTY ? isTouched(player) : false;
}

bool VersusWhackAMonty::Hole::isTouched(s32 player) const
{
    const Touch::State& touch = Touch::consoles[player];
    if (!Touch::isPressed(touch))
        return false;
    if (offset.y >= FX32(24))
        return false;
    s32 distanceY = touch.y - (position.y >> 12);
    s32 distanceX = touch.x - (position.x >> 12);
    return distanceX * distanceX + distanceY * distanceY <= 16 * 16;
}

inline void VersusWhackAMonty::Hole::drawPart(const GXOamAttr* picture, s32 priority) const
{
    drawPictureOnLower(picture, (position.x >> 12) + (offset.x >> 12), (position.y >> 12) + (offset.y >> 12), OWN_PALETTE,
                       priority);
}

// They are drawn in parts, from the head down: only as many as are out of the hole. The edges of the holes, on BG2, are in
// front of priorities 2 and 3.
void VersusWhackAMonty::Hole::draw()
{
    if (starTimer > 0) {
        for (s32 i = 0; i < 3; i++)
            drawPictureOnLower(montyStarPicture, starPositions[i].x >> 12, starPositions[i].y >> 12, OWN_PALETTE, 0);
    }
    if (pointsTimer > 0) {
        drawPlayerName(player, pointsPosition.x >> 12, (pointsPosition.y >> 12) - 8, ON_LOWER, 1);
        if (points > 0) {
            drawSpriteOnLower(pictures[RED_PLUS + player], (pointsPosition.x >> 12) - 8, (pointsPosition.y >> 12) + 8,
                              OWN_PALETTE, 1, NULL);
            drawNumber((pointsPosition.x >> 12) + 8, (pointsPosition.y >> 12) + 8, points, ON_LOWER, 1, CENTERED,
                       getPlayerDigits(player));
        } else if (points < 0) {
            drawSpriteOnLower(pictures[RED_MINUS + player], (pointsPosition.x >> 12) - 8, (pointsPosition.y >> 12) + 8,
                              OWN_PALETTE, 1, NULL);
            drawNumber((pointsPosition.x >> 12) + 8, (pointsPosition.y >> 12) + 8, -points, ON_LOWER, 1, CENTERED,
                       getPlayerDigits(player));
        }
    }
    switch (state) {
    case MONTY:
        if (offset.y >= FX32(24))
            break;
        if (offset.y >= FX32(16)) {
            drawPart(montyPictures[0], 3);
        } else if (offset.y >= FX32(8)) {
            drawPart(montyPictures[0], 2);
        } else {
            drawPart(montyPictures[0], 2);
            drawPart(montyPictures[1], 3);
        }
        break;
    case MONTY_HIT:
        if (player != Net::localAid) {
            drawSpriteOnLower(pictures[HAND], (position.x >> 12) + (offset.x >> 12),
                              (position.y >> 12) + (offset.y >> 12) - 20, OWN_PALETTE, 0, NULL);
        }
        drawPart(montyPictures[2], 2);
        if (offset.y < FX32(8))
            drawPart(montyPictures[3], 3);
        break;
    case LUIGI:
        if (offset.y >= FX32(24)) {
            drawPart(montyLuigiPictures[0], 3);
        } else if (offset.y >= FX32(16)) {
            drawPart(montyLuigiPictures[0], 3);
            drawPart(montyLuigiPictures[1], 3);
        } else if (offset.y >= FX32(8)) {
            drawPart(montyLuigiPictures[0], 1);
            drawPart(montyLuigiPictures[1], 3);
            drawPart(montyLuigiPictures[2], 3);
        } else {
            drawPart(montyLuigiPictures[0], 1);
            drawPart(montyLuigiPictures[1], 2);
            drawPart(montyLuigiPictures[2], 3);
            drawPart(montyLuigiPictures[3], 3);
        }
        break;
    case LUIGI_HIT:
        if (player != Net::localAid) {
            drawSpriteOnLower(pictures[HAND], (position.x >> 12) + (offset.x >> 12),
                              (position.y >> 12) + (offset.y >> 12) - 28, OWN_PALETTE, 0, NULL);
        }
        drawPart(montyLuigiPictures[4], 1);
        drawPart(montyLuigiPictures[5], 3);
        if (offset.y < FX32(8)) {
            drawPart(montyLuigiPictures[6], 3);
            drawPart(montyLuigiPictures[7], 3);
        }
        break;
    }
}

// Up in 64 frames, up there for 32, and down again; twice as fast in level 2. A fast one only needs less time for the way.
inline void VersusWhackAMonty::Hole::updateComing()
{
    bool hard = !(gameLevel == 0 || gameLevel == 1);
    timer++;
    if (fast == true) {
        if (!hard) {
            if (timer <= 64) {
                offset.y -= FX32(0.75);
                if (offset.y <= 0) {
                    offset.y = 0;
                    timer = 65;
                }
            } else if (timer > 96) {
                offset.y += FX32(0.75);
            }
        } else {
            if (timer <= 32) {
                offset.y -= FX32(1.5);
                if (offset.y <= 0) {
                    offset.y = 0;
                    timer = 33;
                }
            } else if (timer > 48) {
                offset.y += FX32(1.5);
            }
        }
    } else {
        if (!hard) {
            if (timer <= 64)
                offset.y -= FX32(0.5);
            else if (timer > 96)
                offset.y += FX32(0.5);
        } else {
            if (timer <= 32)
                offset.y -= FX32(1);
            else if (timer > 48)
                offset.y += FX32(1);
        }
    }
    if (offset.y >= HOLE_DEPTH) {
        offset.y = HOLE_DEPTH;
        state = EMPTY;
        timer = 0;
    }
}

inline void VersusWhackAMonty::Hole::updateStars()
{
    if (starTimer <= 0)
        return;
    starTimer--;
    for (s32 i = 0; i < 3; i++) {
        starPositions[i].x += starSpeeds[i].x;
        starPositions[i].y += starSpeeds[i].y;
        slowDown(starSpeeds[i]);
    }
}

inline void VersusWhackAMonty::Hole::updatePoints()
{
    if (pointsTimer <= 0)
        return;
    pointsTimer--;
    if (pointsTimer < 32)
        return;
    if (points >= 0) {
        pointsPosition.y -= FX32(2);
    } else {
        pointsPosition.y += FX32(2);
        if (pointsPosition.y >= FX32(176))
            pointsPosition.y = FX32(176);
    }
}

void VersusWhackAMonty::Hole::update()
{
    if (state == MONTY || state == LUIGI) {
        updateComing();
    } else if (state == MONTY_HIT || state == LUIGI_HIT) {
        if (hitTimer > 0) {
            hitTimer--;
        } else {
            offset.y += FX32(1);
            if (offset.y >= HIT_DEPTH) {
                offset.y = HIT_DEPTH;
                state = EMPTY;
                timer = 0;
            }
        }
    }
    updateStars();
    updatePoints();
}

void VersusWhackAMonty::Hole::show(s32 state)
{
    if (state != EMPTY && this->state != EMPTY)
        return;
    fast = false;
    if (state == FAST_MONTY) {
        this->state = MONTY;
        fast = true;
    } else if (state == FAST_LUIGI) {
        this->state = LUIGI;
        fast = true;
    } else {
        this->state = state;
    }
    if (this->state == MONTY || this->state == LUIGI)
        offset.y = HOLE_DEPTH;
    timer = 0;
}

void VersusWhackAMonty::Hole::showPoints(s32 player, s32 points)
{
    for (s32 i = 0; i < 3; i++) {
        u16 direction = getSharedRandomBelow(0x10000);
        fx16 scale = FX_Cos((u16)getSharedRandomBelow(0x4000));
        starPositions[i].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(8)));
        starPositions[i].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(8)));
        starPositions[i].x += position.x;
        starPositions[i].y += position.y;
        starSpeeds[i].x = FX_Mul(scale, FX_Mul(FX_Cos(direction), FX32(4)));
        starSpeeds[i].y = FX_Mul(scale, FX_Mul(FX_Sin(direction), FX32(4)));
    }
    starTimer = 16;
    pointsPosition.x = position.x;
    pointsPosition.y = position.y;
    pointsTimer = 48;
    this->player = player;
    this->points = points;
}

void VersusWhackAMonty::Hole::init(const Vec2& position)
{
    this->position.x = position.x;
    this->position.y = position.y;
    offset.x = 0;
    offset.y = HOLE_DEPTH;
    state = EMPTY;
    timer = 0;
    for (s32 i = 0; i < 3; i++) {
        starPositions[i].x = 0;
        starPositions[i].y = 0;
        starSpeeds[i].x = 0;
        starSpeeds[i].y = 0;
    }
    starTimer = 0;
    pointsPosition.x = 0;
    pointsPosition.y = 0;
    pointsTimer = 0;
    player = 0;
    points = 0;
    hitTimer = 0;
    fast = false;
}

Object* VersusWhackAMonty::create()
{
    return new VersusWhackAMonty;
}

VersusWhackAMonty::Pile::Pile()
{
}

VersusWhackAMonty::Hole::Hole()
{
}

}
