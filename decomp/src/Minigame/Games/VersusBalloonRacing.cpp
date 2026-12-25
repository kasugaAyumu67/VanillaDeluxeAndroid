// ov129
#include "Minigame/Games/VersusBalloonRacing.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/BlowDetector.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

// The Yoshis and their balloons are in VersusBalloonRacingYoshis.cpp.
namespace Minigame {

#define FILE_RACE_SPRITE_TILES 0xE300
#define FILE_RACE_SPRITE_PALETTE 0xE301
#define FILE_RACE_SKY_MAP 0xE302                // BG3: three files for the parts of the course, from the top
#define FILE_RACE_CLOUD_TILES 0xE305
#define FILE_RACE_CLOUD_PALETTE 0xE306
#define FILE_RACE_CLOUD_MAP 0xE307              // BG2: the same
#define FILE_RACE_SKY_TILES 0xE30A
#define FILE_RACE_SKY_PALETTE 0xE30B
#define FILE_RACE_FRONT_MAP 0xE30C              // BG0: the same, with BG2's tiles

#define RACE_MAPS_OFFSET 0x8000                 // behind BG3's tiles: the maps of all parts, from BG3's to BG0's
#define RACE_MAP_PART_SIZE 0x1000

#define START_SCROLL FX32(608)
#define SCREENS_DISTANCE 224                    // from the top of the upper screen to that of the lower one
#define ROW_SHIFT 15                            // 8 pixels
#define ROWS_AHEAD 27
#define ROWS_BEHIND (-3)

#define RACE_SECONDS 20
#define SECOND_FRAMES 60
#define PROMPT_FRAMES 180                       // without blowing
#define PROMPT_BLINK_FRAMES 30

#define MICROPHONE_BUFFER_SIZE 0x400

const u32 VersusBalloonRacing::archives[] = { 0x23, 0x2F };
GameProfile versusBalloonRacingProfile = {
    VersusBalloonRacing::create, SCENE_VS_BALLOON_RACING, SCENE_VS_BALLOON_RACING, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_MINIMUTEKI, VersusBalloonRacing::archives
};

const VersusBalloonRacing::StateFunction VersusBalloonRacing::stateFunctions[] = {
    &VersusBalloonRacing::updateStart,
    &VersusBalloonRacing::updateCountdownState,
    &VersusBalloonRacing::updateRace,
    &VersusBalloonRacing::updateEnd
};

const VersusBalloonRacing::FlyGuyFunction VersusBalloonRacing::flyGuyFunctions[] = {
    &VersusBalloonRacing::updateWaiting,
    &VersusBalloonRacing::updateFlying,
    &VersusBalloonRacing::updateLookingAround,
    &VersusBalloonRacing::updateCircling
};

static inline bool isPaired(s32 player) { return Net::consoleStates[player] & Net::CONSOLE_PAIRED; }

// ---------------------------------------------------------------- "Blow!"

inline bool VersusBalloonRacing::isBlowing()
{
    return blowByte.read(Net::localAid) != 0;
}

void VersusBalloonRacing::updateBlowPrompt()
{
    if (!blowPrompt.active)
        return;
    if (!blowPrompt.showing) {
        if (isBlowing()) {
            blowPrompt.timer = 0;
        } else {
            blowPrompt.timer++;
            if (blowPrompt.timer >= PROMPT_FRAMES) {
                blowPrompt.timer = 0;
                blowPrompt.showing = true;
                blowPrompt.visible = true;
                blowPrompt.on = true;
                blowPrompt.ending = false;
                setBannerVisible(Banner::BLOW, blowPrompt.visible);
            }
        }
    } else {
        blowPrompt.blinkTimer++;
        if (blowPrompt.blinkTimer >= PROMPT_BLINK_FRAMES) {
            blowPrompt.blinkTimer = 0;
            blowPrompt.on = !blowPrompt.on;
            blowPrompt.visible = !blowPrompt.visible;
            setBannerVisible(Banner::BLOW, blowPrompt.visible);
        }
        if (isBlowing())
            blowPrompt.ending = true;
        if (blowPrompt.ending && !blowPrompt.on) {
            blowPrompt.showing = false;
            blowPrompt.visible = false;
            blowPrompt.timer = 0;
            setBannerVisible(Banner::BLOW, blowPrompt.visible);
        }
    }
    if (goalByte.read(Net::localAid) != 0)
        stopBlowPrompt();
}

void VersusBalloonRacing::startBlowPrompt()
{
    blowPrompt.active = true;
    blowPrompt.showing = false;
    blowPrompt.timer = 90;
    showBanner(Banner::BLOW, 128, 96, ON_LOWER, -1, Banner::USUAL_MOTION);
    setBannerVisible(Banner::BLOW, blowPrompt.visible);
}

void VersusBalloonRacing::stopBlowPrompt()
{
    blowPrompt.active = false;
    blowPrompt.showing = false;
    blowPrompt.visible = false;
}

// ---------------------------------------------------------------- the wings at the goal

void VersusBalloonRacing::drawWings()
{
    if (layers[2].y >> 12 >= 160)
        return;
    for (s32 i = 0; i < 3; i++) {
        if (wings[i].visible) {
            drawPicture(TOP_SCREEN, wingPicture, wings[i].x >> 12, (wings[i].y - layers[2].y) >> 12, OWN_PALETTE,
                        OWN_PRIORITY, FX32(1), FX32(1), u16(wings[i].angle), OWN_MODE);
        }
    }
}

void VersusBalloonRacing::updateWings()
{
    for (s32 i = 0; i < 3; i++) {
        Wing& wing = wings[i];
        if (wing.turnsBack) {
            wing.angle -= 0x80;
            if (wing.angle <= -0x1000) {
                wing.angle = -0x1000;
                wing.turnsBack = false;
            }
        } else {
            wing.angle += 0x80;
            if (wing.angle >= 0x1000) {
                wing.angle = 0x1000;
                wing.turnsBack = true;
            }
        }
    }
}

void VersusBalloonRacing::startWings()
{
    static const s32 places[3] = { 48, 112, 176 };

    for (s32 i = 0; i < 3; i++) {
        Wing& wing = wings[i];
        if (!wing.active) {
            wing.active = true;
            wing.visible = true;
            wing.x = places[i] << 12;
            wing.y = FX32(104);
            wing.unk12 = 0;
            wing.angle = 0;
            wing.turnsBack = false;
        }
    }
}

void VersusBalloonRacing::clearWings()
{
    for (s32 i = 0; i < 3; i++) {
        wings[i].active = false;
        wings[i].visible = false;
    }
}

// ---------------------------------------------------------------- the time

void VersusBalloonRacing::drawTimer()
{
    if (!timer.visible)
        return;
    s32 x = timer.x >> 12;
    s32 y = timer.y >> 12;
    drawSpriteOnBoth(pictures[TIME], x - 40, y, NULL);
    x -= 8;
    if (timer.seconds >= 10)
        x += 4;
    drawNumber(x, y, timer.seconds, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    x += 16;
    if (timer.seconds >= 10)
        x += 4;
    drawSpriteOnBoth(pictures[YELLOW_MINUTE], x, y, NULL);
    s32 hundredths = (SECOND_FRAMES - timer.frames) * 100 / SECOND_FRAMES;
    s32 tenths = 0;
    while (hundredths >= 10) {
        hundredths -= 10;
        tenths++;
    }
    if (timer.frames == 0) {
        tenths = 0;
        hundredths = 0;
    }
    x += 16;
    drawNumber(x, y, tenths, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    x += 16;
    drawNumber(x, y, hundredths, ON_BOTH, 0, CENTERED, YELLOW_DIGITS);
    drawSpriteOnBoth(pictures[YELLOW_SECOND], x + 12, y, NULL);
}

void VersusBalloonRacing::updateTimer()
{
    if (!timer.active)
        return;
    timer.frames++;
    if (timer.frames < SECOND_FRAMES)
        return;
    timer.frames = 0;
    timer.seconds--;
    s16 seconds = timer.seconds;
    if (seconds < 10) {
        if (seconds >= 6)
            Sound::playSFX(Sound::SFX_VS_COUNT_A2);
        else if (seconds >= 3)
            Sound::playSFX(Sound::SFX_VS_COUNT_A1);
        else if (seconds >= 0)
            Sound::playSFX(Sound::SFX_VS_COUNT_A0);
    }
    if (s16(timer.seconds) < 0) {
        timer.visible = false;
        timer.active = false;
        timer.frames = 0;
        timer.seconds = 0;
    }
}

void VersusBalloonRacing::startTimer()
{
    timer.visible = true;
    timer.active = true;
    timer.seconds = RACE_SECONDS;
    timer.frames = SECOND_FRAMES;               // the first one is over at once
    timer.x = FX32(128);
    timer.y = -FX32(208);
    timer.unk8 = FX32(2);
}

void VersusBalloonRacing::clearTimer()
{
    timer.visible = false;
    timer.active = false;
}

// ---------------------------------------------------------------- the end of this console's player

void VersusBalloonRacing::updateFinish()
{
    if (!finish.active || finish.timer == 0)
        return;
    finish.timer--;
    if (finish.timer == 0)
        finishByte.write(1);
}

void VersusBalloonRacing::startFinish(s32 place)
{
    finish.active = true;
    finish.visible = true;
    finish.timer = 128;
    finish.place = place;
    finish.x = 128;
    finish.y = 96;
}

void VersusBalloonRacing::clearFinish()
{
    finish.active = false;
    finish.visible = false;
}

// ---------------------------------------------------------------- the Fly Guys

void VersusBalloonRacing::animateFlyGuy(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.animationTimer++;
    if (flyGuy.animationTimer < 2)
        return;
    flyGuy.animationTimer = 0;
    flyGuy.animationFrame++;
    if (flyGuy.animationFrame >= 3)
        flyGuy.animationFrame = 0;
}

void VersusBalloonRacing::updateCircling(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.x = flyGuy.centerX + FX_Mul(FX_CosIdx(flyGuy.angle), FX32(112));
    flyGuy.y = flyGuy.centerY + (FX_Mul(FX_SinIdx(flyGuy.angle), FX32(112)) * 3 >> 2);
    flyGuy.angle += 0x40;
    flyGuy.facesRight = FX_CosIdx(flyGuy.angle) < 0;
}

void VersusBalloonRacing::updateLookingAround(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    flyGuy.turnTimer++;
    if (flyGuy.turnTimer >= 32) {
        flyGuy.facesRight = !flyGuy.facesRight;
        flyGuy.turnTimer = 0;
    }
    if (flyGuy.timer != 0)
        flyGuy.timer--;
    else
        flyGuy.state = FlyGuy::WAITING;
}

void VersusBalloonRacing::updateFlying(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    s32 x = flyGuy.x >> 12;
    if (!flyGuy.facesRight) {
        if (x < 48) {                           // slower near the side
            if (flyGuy.velocity < -FX32(0.21875))
                flyGuy.velocity += 0x10;
            if (flyGuy.velocity > -FX32(0.21875))
                flyGuy.velocity -= 0x20;
        } else if (flyGuy.velocity > -FX32(0.875)) {
            flyGuy.velocity -= 0x20;
        }
    } else {
        if (x >= 208) {
            if (flyGuy.velocity > FX32(0.21875))
                flyGuy.velocity -= 0x10;
            if (flyGuy.velocity < FX32(0.21875))
                flyGuy.velocity += 0x20;
        } else if (flyGuy.velocity < FX32(0.875)) {
            flyGuy.velocity += 0x20;
        }
    }

    bool atSide = false;
    flyGuy.x += flyGuy.velocity;
    x = flyGuy.x >> 12;
    if (x < 8) {
        atSide = true;
        flyGuy.x = FX32(8);
    }
    if (x > 248) {
        atSide = true;
        flyGuy.x = FX32(248);
    }
    if (!atSide)
        return;
    flyGuy.state = FlyGuy::WAITING;
    flyGuy.facesRight = !flyGuy.facesRight;
    flyGuy.timer = getSharedRandomBelow(4) << 4;
}

void VersusBalloonRacing::updateWaiting(s32 index)
{
    FlyGuy& flyGuy = flyGuys[index];
    if (flyGuy.timer != 0) {
        flyGuy.timer--;
    } else {
        flyGuy.state = FlyGuy::FLYING;
        flyGuy.velocity = 0;
    }
}

void VersusBalloonRacing::drawFlyGuys()
{
    for (s32 i = 0; i < RACING_FLY_GUY_COUNT; i++) {
        const FlyGuy& flyGuy = flyGuys[i];
        if (flyGuy.visible) {
            drawPictureOnBoth(flyGuyPictures[flyGuy.color * 6 + (flyGuy.facesRight * 3 + flyGuy.animationFrame)],
                              flyGuy.x >> 12, ((flyGuy.y - layers[2].y) >> 12) - SCREENS_DISTANCE, -1, -1);
        }
    }
}

void VersusBalloonRacing::updateFlyGuys()
{
    for (s32 i = 0; i < RACING_FLY_GUY_COUNT; i++) {
        if (flyGuys[i].active) {
            (this->*flyGuyFunctions[flyGuys[i].state])(i);
            animateFlyGuy(i);
        }
    }
}

// Two for each height. The longer games have twice as many rows, and one of the two can circle around the other.
void VersusBalloonRacing::startFlyGuys()
{
    static const s32 circleX[4] = { 112, 0, -112, 0 };
    static const s32 circleY[4] = { 0, 84, 0, -84 };
    static const u16 angles[4] = { 0, 0x4000, 0x8000, 0xC000 };
    static const u8 facesRight[4] = { false, false, true, true };

    s8 level = gameLevel;
    circlingCount = 0;
    s32 y = 208;
    for (s32 i = 0;; i += 2) {
        FlyGuy& first = flyGuys[i];
        first.active = true;
        first.visible = true;
        first.facesRight = !(getSharedRandomBelow(8) & 1);
        u32 column = getSharedRandomBelow(4);
        y += 96;
        first.x = (column * 48 + 56) << 12;
        first.y = y << 12;
        s32 color = getSharedRandomBelow(8) & 1 ? 3 : 0;
        first.color = color;
        first.animationFrame = 0;
        first.state = FlyGuy::WAITING;
        first.timer = 0;

        if (level != 0) {
            bool circles = false;
            u32 random = getSharedRandomBelow(8);
            if (level == 1) {
                if ((random == 1 || random == 6) && circlingCount == 0)
                    circles = true;
            } else {
                if ((random == 1 || random == 3 || random == 5 || random == 6) && circlingCount == 0)
                    circles = true;
            }
            if (circles) {
                u32 place = getSharedRandomBelow(4);
                first.centerX = FX32(128);
                first.centerY = y << 12;
                first.x = first.centerX + (circleX[place] << 12);
                first.y = first.centerY + (circleY[place] << 12);
                first.angle = angles[place];
                first.state = FlyGuy::CIRCLING;
                first.facesRight = facesRight[place];
                first.color = getSharedRandomBelow(8) & 1 ? 1 : 2;
                circlingCount++;
            } else {
                circlingCount = 0;
            }
        }

        FlyGuy& second = flyGuys[i + 1];
        second.active = true;
        second.visible = true;
        second.facesRight = !first.facesRight;
        second.x = (((column + getSharedRandomBelow(3) + 1) & 3) * 48 + 56) << 12;
        second.y = y << 12;
        second.color = getSharedRandomBelow(4);
        second.animationFrame = 0;
        second.state = FlyGuy::WAITING;
        second.timer = 0;
        second.color = color;                   // instead of the random one
        if (y >= 640)
            break;
        if (level == 0)
            y += 96;
    }
}

void VersusBalloonRacing::clearFlyGuys()
{
    for (s32 i = 0; i < RACING_FLY_GUY_COUNT; i++) {
        flyGuys[i].active = false;
        flyGuys[i].visible = false;
    }
}

// ---------------------------------------------------------------- the arrow above this console's Yoshi

void VersusBalloonRacing::drawArrows()
{
    for (s32 i = 0; i < 4; i++) {
        if (arrows[i].visible) {
            s32 x = arrows[i].x;
            s32 y = arrows[i].y - SCREENS_DISTANCE - (layers[2].y >> 12);
            drawPlayerName(i, x, y - 16, ON_BOTH, -1);
            drawPictureOnBoth(yoshiArrowPictures[i], x, y, -1, -1);
        }
    }
}

void VersusBalloonRacing::updateArrows()
{
    for (s32 i = 0; i < 4; i++) {
        Arrow& arrow = arrows[i];
        if (arrow.active) {
            arrow.y = (yoshis[i].y >> 12) - 32;
            arrow.timer++;
            if (arrow.timer >= 32) {
                arrow.timer = 0;
                arrow.blinks++;
                arrow.visible = !(arrow.blinks & 1);
            }
        }
    }
    if (isBlowing())
        clearArrows();
}

void VersusBalloonRacing::startArrows()
{
    for (s32 i = 0; i < 4; i++) {
        if (isPaired(i) && i == Net::localAid) {
            arrows[i].active = true;
            arrows[i].visible = true;
            arrows[i].x = yoshis[i].x >> 12;
            arrows[i].y = (yoshis[i].y >> 12) - 32;
            arrows[i].timer = 0;
            arrows[i].blinks = 0;
        }
    }
}

void VersusBalloonRacing::clearArrows()
{
    for (s32 i = 0; i < 4; i++) {
        arrows[i].active = false;
        arrows[i].visible = false;
    }
}

// ---------------------------------------------------------------- 3, 2, 1

void VersusBalloonRacing::drawCountdown()
{
    if (countdown.active)
        drawLargeNumber(128, 96, countdown.seconds, ON_LOWER, 0, FX32(0.5), 0, YELLOW_DIGITS);
}

void VersusBalloonRacing::updateCountdown()
{
    if (!countdown.active || countdown.seconds == 0)
        return;
    countdown.frames++;
    if (countdown.frames < SECOND_FRAMES)
        return;
    countdown.frames = 0;
    countdown.seconds--;
    if (countdown.seconds == 0) {
        countdown.active = false;
        countdown.visible = false;
        stateTimer = 0;
        showBanner(Banner::START, 128, 96, ON_LOWER, -1, Banner::USUAL_MOTION);
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_0);
    } else {
        Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
    }
}

void VersusBalloonRacing::startCountdown()
{
    countdown.active = true;
    countdown.visible = true;
    countdown.seconds = 3;
    countdown.frames = 0;
    Sound::playSFX(Sound::SFX_SYS_START_COUNT_1);
}

void VersusBalloonRacing::clearCountdown()
{
    countdown.active = false;
    countdown.visible = false;
}

// ---------------------------------------------------------------- the background

inline void VersusBalloonRacing::setScroll()
{
    setBG0Offset(0, layers[0].y >> 12);
    setBG2Offset(0, layers[1].y >> 12);
    setBG3Offset(0, layers[2].y >> 12);
    setSubBG0Offset(0, (layers[0].y >> 12) + SCREENS_DISTANCE);
    setSubBG2Offset(0, (layers[1].y >> 12) + SCREENS_DISTANCE);
    setSubBG3Offset(0, (layers[2].y >> 12) + SCREENS_DISTANCE);
}

void VersusBalloonRacing::scroll()
{
    const Yoshi& yoshi = yoshis[Net::localAid];
    for (s32 i = 0; i < 3; i++) {
        Layer& layer = layers[i];
        s32 y = yoshi.y >> 12;
        if (y >= 928)
            layer.y = START_SCROLL;
        else if (y <= 320)
            layer.y = 0;
        else
            layer.y = yoshi.y - FX32(320);
        if (layer.y >> ROW_SHIFT != layer.drawnY >> ROW_SHIFT) {
            loadRows(i);
            layer.drawnY = layer.y;
        }
    }
    setScroll();
}

// A row of a layer's map into the one that the hardware shows, which has room for 64.
static inline void loadRow(u32 mapOffset, s32 row, u16* map)
{
    u16* to = map + (((row & 0x20) << 5) + ((row & 0x1F) << 5));
    for (s32 i = 0; i < 32; i++)
        MIi_CpuClear16(((u16*)G2_GetBG3CharPtr())[row * 32 + i + mapOffset], to + i, 2);
}

void VersusBalloonRacing::loadRows(s32 index)
{
    static const u16 mapOffsets[3] = { 0x7000, 0x5800, 0x4000 };        // in the maps' elements

    const Layer& layer = layers[index];
    s32 ahead = layer.y < layer.drawnY ? ROWS_BEHIND : ROWS_AHEAD;
    void* map;
    if (index == 0)
        map = G2_GetBG0ScrPtr();
    else if (index == 1)
        map = G2_GetBG2ScrPtr();
    else
        map = G2_GetBG3ScrPtr();
    loadRow(mapOffsets[index], ahead + (layer.y >> ROW_SHIFT), (u16*)map);

    if (index == 0)
        map = G2S_GetBG0ScrPtr();
    else if (index == 1)
        map = G2S_GetBG2ScrPtr();
    else
        map = G2S_GetBG3ScrPtr();
    loadRow(mapOffsets[index], ahead + ((layer.y + (SCREENS_DISTANCE << 12)) >> ROW_SHIFT), (u16*)map);
}

void VersusBalloonRacing::resetScrolling()
{
    for (s32 i = 0; i < 3; i++) {
        layers[i].x = 0;
        layers[i].y = START_SCROLL;
        layers[i].drawnY = START_SCROLL;
    }
    setScroll();
}

// ---------------------------------------------------------------- the course of the game

bool VersusBalloonRacing::findPlaces()
{
    if (!timer.active) {
        // The time is up. Those who are still on their way get the next places, by height.
        s32 crashedCount = 0;
        while (true) {
            s32 bestY;
            s32 count = 0;
            for (s32 i = 0; i < 4; i++) {
                if (places[i] == NO_PLACE && isPaired(i)) {
                    bestY = yoshis[i].y >> 12;
                    burstBalloons(i);
                    count++;
                }
            }
            if (count == 0)
                break;
            for (s32 i = 0; i < 4; i++) {
                if (places[i] == NO_PLACE && isPaired(i)) {
                    if (yoshis[i].y >> 12 < bestY)
                        bestY = yoshis[i].y >> 12;
                }
            }
            s32 sameCount = 0;
            for (s32 i = 0; i < 4; i++) {
                if (places[i] == NO_PLACE && isPaired(i) && bestY == yoshis[i].y >> 12) {
                    sameCount++;
                    places[i] = finishedCount;
                    if (yoshis[i].state != Yoshi::CRASHED) {
                        ranking.lines[i].meters = ((RACING_GROUND_Y - yoshis[i].y) >> 16) * 220 >> 8;
                        ranking.lines[i].showsMeters = true;
                    } else {
                        crashedCount++;
                    }
                }
            }
            finishedCount += sameCount;
        }
        // One who has crashed is behind one who hasn't even left the ground.
        if (crashedCount != 0) {
            s32 standingCount = 0;
            for (s32 i = 0; i < 4; i++) {
                if (yoshis[i].y >> 12 == RACING_GROUND_Y >> 12 && yoshis[i].state != Yoshi::CRASHED)
                    standingCount++;
            }
            if (standingCount != 0) {
                for (s32 i = 0; i < 4; i++) {
                    if (yoshis[i].y >> 12 == RACING_GROUND_Y >> 12 && yoshis[i].state == Yoshi::CRASHED)
                        places[i] += standingCount;
                }
            }
        }
        s32 otherPlaces = 0;
        for (s32 i = 0; i < 4; i++) {
            if (i != 0 && places[0] != places[i] && isPaired(i))
                otherPlaces++;
            if (i == Net::localAid && isPaired(i))
                startFinish(places[i]);
        }
        if (otherPlaces == 0)
            draw = true;
        return true;
    }

    s32 missingCount = 0;
    for (s32 i = 0; i < 4; i++) {
        if (finishByte.read(i) == 0 && isPaired(i))
            missingCount++;
        if (yoshis[i].state == Yoshi::CRASHED)
            missingCount--;
    }
    s32 arrivedCount = 0;                       // in this frame: they share the place
    for (s32 i = 0; i < 4; i++) {
        s32 player = getPlayerInOrder(i);
        if (goalByte.read(player) != 0 && places[player] == NO_PLACE && isPaired(player)) {
            places[player] = finishedCount;
            times[player] = (RACE_SECONDS - 1 - timer.seconds) * SECOND_FRAMES + timer.frames;
            Sound::playGameSFX(Sound::SFX_VS_BAL_GOAL);
            for (s32 balloon = 0; balloon < RACING_BALLOON_COUNT; balloon++) {
                if (yoshis[player].showsBalloon[balloon])
                    yoshis[player].burstFrames[balloon] = 1;
            }
            if (player == Net::localAid)
                startFinish(finishedCount);
            arrivedCount++;
        }
    }
    finishedCount += arrivedCount;
    if (missingCount != 0)
        return false;

    for (s32 i = 0; i < 4; i++) {
        if (places[i] == NO_PLACE && isPaired(i))
            places[i] = finishedCount;
    }
    s32 otherPlaces = 0;
    for (s32 i = 0; i < 4; i++) {
        if (places[i] != 0 && places[i] != NO_PLACE)
            otherPlaces++;
    }
    if (otherPlaces == 0)
        draw = true;
    return true;
}

void VersusBalloonRacing::updateEnd()
{
    updateFlyGuys();
    updateYoshis();
    scroll();
    if (!ranking.done || stateTimer == 0)
        return;
    stateTimer--;
    if (stateTimer != 0)
        return;
    clearFinish();
    VersusEndSequence::setSide(ON_UPPER);
    if (draw)
        startEndSequence(VersusEndSequence::DRAW);
    else
        startEndSequence(places[Net::localAid] + VersusEndSequence::FIRST_ABOVE);
}

void VersusBalloonRacing::updateRace()
{
    updateTimer();
    updateBlowPrompt();
    if (findPlaces()) {
        for (s32 i = 0; i < 4; i++) {
            ranking.setPlace(places[i], i);
            ranking.setScore(i, times[i]);
        }
        clearArrows();
        removeBanners(Banner::ALL_KINDS);
        ranking.start();
        state = END;
        stateTimer = 32;
        stopBlowPrompt();
        removeBanners(Banner::BLOW);
        Sound::lowerMusic();
        return;
    }
    updateFlyGuys();
    updateYoshis();
    scroll();
}

void VersusBalloonRacing::updateCountdownState()
{
    updateCountdown();
    updateYoshis();
    updateFlyGuys();
    if (countdown.active)
        return;
    stateTimer++;
    if (stateTimer < 60)
        return;
    removeBanners(Banner::START);
    state = RACE;
    startBalloons();
    startTimer();
    startBlowPrompt();
}

void VersusBalloonRacing::updateStart()
{
    startCountdown();
    startArrows();
    state = COUNTDOWN;
}

void VersusBalloonRacing::reset()
{
    clearYoshis();
    resetScrolling();
    clearCountdown();
    clearArrows();
    clearFlyGuys();
    clearFinish();
    clearTimer();
    clearWings();
    stopBlowPrompt();
    blowByte.write(0);
    goalByte.write(0);
    finishByte.write(0);
    for (s32 i = 0; i < 4; i++) {
        places[i] = NO_PLACE;
        times[i] = VersusRanking::NO_TIME;
    }
    finishedCount = 0;
    draw = false;
}

VersusBalloonRacing::VersusBalloonRacing()
{
}

VersusBalloonRacing::~VersusBalloonRacing()
{
    Microphone::stop();
    if (BlowDetector::isOn())
        BlowDetector::turnOff();
    if (recording != NULL) {
        Memory::deallocate(recording);
        recording = NULL;
    }
    if (samples != NULL) {
        Memory::deallocate(samples);
        samples = NULL;
    }
}

void VersusBalloonRacing::restart(s32 step)
{
    reset();
    startYoshis();
    startFlyGuys();
    startWings();
    state = START;
}

s32 VersusBalloonRacing::onRender()
{
    ranking.draw();
    drawCountdown();
    drawTimer();
    drawArrows();
    drawYoshis();
    drawFlyGuys();
    drawWings();
    return 1;
}

s32 VersusBalloonRacing::onUpdate()
{
    (this->*stateFunctions[state])();
    updateArrows();
    updateFinish();
    updateWings();
    ranking.update();
    return 1;
}

s32 VersusBalloonRacing::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(2, GX_BGCNT_256_COLORS, 0x12, 5, 0));
    loadGraphics(FILE_RACE_SKY_TILES, G2_GetBG3CharPtr);
    loadGraphics(FILE_RACE_SKY_MAP + 2, G2_GetBG3ScrPtr);

    visiblePlanes |= GX_PLANE_BG2;
    G2_BG3Mosaic(false);                        // BG2 must have been meant
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0x14, 3, 0));
    loadGraphics(FILE_RACE_CLOUD_TILES, G2_GetBG2CharPtr);
    loadPalette(FILE_RACE_CLOUD_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_RACE_CLOUD_MAP + 2, G2_GetBG2ScrPtr);

    visiblePlanes |= GX_PLANE_BG0;
    G2_SetBG0Priority(1);
    G2_SetBG0Control(GX_BGCNT(2, 0, 0x16, 3, 0));
    loadGraphics(FILE_RACE_FRONT_MAP + 2, G2_GetBG0ScrPtr);

    void* spriteTiles = FS::loadExtFile(FILE_RACE_SPRITE_TILES);
    void* spritePalette = FS::loadExtFile(FILE_RACE_SPRITE_PALETTE);
    MI_UncompressLZ16(spriteTiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);

    // The same for the lower screen.
    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(2, GX_BGCNT_256_COLORS, 0x12, 5, 0));
    loadGraphics(FILE_RACE_SKY_TILES, G2S_GetBG3CharPtr);
    loadGraphics(FILE_RACE_SKY_MAP + 2, G2S_GetBG3ScrPtr);

    visiblePlanesSub |= GX_PLANE_BG2;
    G2S_BG3Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(2);
    G2S_SetBG2Control(GX_BGCNT(2, 0, 0x14, 3, 0));
    loadGraphics(FILE_RACE_CLOUD_TILES, G2S_GetBG2CharPtr);
    loadPalette(FILE_RACE_CLOUD_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_RACE_CLOUD_MAP + 2, G2S_GetBG2ScrPtr);

    visiblePlanesSub |= GX_PLANE_BG0;
    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(GX_BGCNT(2, 0, 0x16, 3, 0));
    loadGraphics(FILE_RACE_FRONT_MAP + 2, G2S_GetBG0ScrPtr);

    MI_UncompressLZ16(spriteTiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(spritePalette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(spriteTiles);
    FS::unloadFile(spritePalette);

    // All parts of the maps, for loadRows().
    loadGraphics(FILE_RACE_SKY_MAP, G2_GetBG3CharPtr, RACE_MAPS_OFFSET);
    loadGraphics(FILE_RACE_SKY_MAP + 1, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_SKY_MAP + 2, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 2 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_CLOUD_MAP, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 3 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_CLOUD_MAP + 1, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 4 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_CLOUD_MAP + 2, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 5 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_FRONT_MAP, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 6 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_FRONT_MAP + 1, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 7 * RACE_MAP_PART_SIZE);
    loadGraphics(FILE_RACE_FRONT_MAP + 2, G2_GetBG3CharPtr, RACE_MAPS_OFFSET + 8 * RACE_MAP_PART_SIZE);

    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_BeginLoadBGExtPltt();
    void* palette = FS::loadExtFile(FILE_RACE_SKY_PALETTE);
    GX_LoadBGExtPltt(palette, 0x6000, 0x200);
    GX_EndLoadBGExtPltt();
    GX_SetBankForSubBGExtPltt(GX_VRAM_H);
    GXS_BeginLoadBGExtPltt();
    GXS_LoadBGExtPltt(palette, 0x6000, 0x200);
    GXS_EndLoadBGExtPltt();
    FS::unloadFile(palette);

    recording = Memory::allocate(MICROPHONE_BUFFER_SIZE, 32);
    samples = Memory::allocate(MICROPHONE_BUFFER_SIZE, 32);
    microphone.buffer = recording;
    microphone.bufferSize = MICROPHONE_BUFFER_SIZE;
    microphone.samples = samples;
    microphone.maxSamples = 1000;
    microphone.type = MIC_SAMPLING_TYPE_SIGNED_8BIT;
    microphone.frequency = 8000;
    microphone.measurements = Microphone::MEASURE_PEAK;
    Microphone::init();
    Microphone::setup(&microphone);
    Microphone::setGain(Microphone::MAX_GAIN);
    BlowDetector::setup();
    Microphone::start();
    BlowDetector::turnOn();
    BlowDetector::setStrictness(BlowDetector::NORMAL);

    setScreenGap(32);
    restart(VersusEndSequence::NONE);
    ranking.init();
    ranking.setupTimes();
    return 1;
}

Object* VersusBalloonRacing::create()
{
    return new VersusBalloonRacing;
}

}
