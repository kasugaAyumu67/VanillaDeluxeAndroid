// ov129
#include "Minigame/Games/VersusHideAndBooSeek.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define LEVEL_COUNT 5
#define SLOW_BOO 8                          // Boo::kind

#define SMALLEST_NAME_Y 8                   // so that they stay on the screen
#define LARGEST_NAME_Y 184
#define FADE_STEPS 16
#define FADE_STEP_FRAMES 4

// ---------------------------------------------------------------- the names of the finders

inline s32 keepOnScreen(s32 y)
{
    if (y <= SMALLEST_NAME_Y)
        y = SMALLEST_NAME_Y;
    if (y >= LARGEST_NAME_Y)
        y = LARGEST_NAME_Y;
    return y;
}

void VersusHideAndBooSeek::drawNames()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (names[i].visible)
            drawPlayerName(names[i].player, names[i].x >> 12, keepOnScreen(names[i].y >> 12), ON_LOWER, OWN_PRIORITY);
    }
}

void VersusHideAndBooSeek::clearNames()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        names[i].active = false;
        names[i].visible = false;
    }
}

BOOL VersusHideAndBooSeek::areNamesMoving()
{
    s32 count = 0;
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (names[i].active && names[i].state != NAME_STILL)
            count++;
    }
    return count != 0;
}

void VersusHideAndBooSeek::updateNames()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        Name& name = names[i];
        if (!name.active)
            continue;
        if (name.state == NAME_WAIT) {
            if (name.timer != 0) {
                name.timer--;
                if ((s16)name.timer < 0)
                    name.timer = 0;
            } else {
                Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
                name.speed = -FX32(0.25);
                name.timer = 16;
                name.state++;
                name.visible = true;
            }
        } else if (name.state == NAME_RISE) {
            name.y += name.speed;
            name.speed -= 0x80;
            if (name.timer != 0) {
                name.timer--;
                if ((s16)name.timer < 0)
                    name.timer = 0;
            } else {
                name.timer = 24;
                name.state++;
                VersusScoreboard::addPlayerScore(name.player, 1);
            }
        }
    }
}

void VersusHideAndBooSeek::addName(s32 boo)
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        Name& name = names[i];
        if (name.active)
            continue;
        name.active = true;
        name.visible = false;
        name.x = boos[boo].x;
        name.y = boos[boo].y - FX32(16);
        name.timer = boos[boo].number * 30 + 16;
        name.state = NAME_WAIT;
        name.number = boos[boo].number;
        name.player = boos[boo].player;
        return;
    }
}

void VersusHideAndBooSeek::addNames()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (boos[i].active && boos[i].state == BOO_FOUND)
            addName(i);
    }
}

// ---------------------------------------------------------------- smoke and the marks

void VersusHideAndBooSeek::drawSmoke()
{
    for (s32 i = 0; i < SMOKE_COUNT; i++) {
        if (smokes[i].visible)
            drawPictureOnLower(smokePictures[smokes[i].frame], smokes[i].x >> 12, smokes[i].y >> 12, OWN_PALETTE,
                               OWN_PRIORITY);
    }
}

void VersusHideAndBooSeek::updateSmoke()
{
    for (s32 i = 0; i < SMOKE_COUNT; i++) {
        Smoke& smoke = smokes[i];
        if (!smoke.active)
            continue;
        smoke.timer++;
        if (smoke.timer >= 4) {
            smoke.timer = 0;
            smoke.frame++;
            if (smoke.frame >= 5) {
                smoke.frame = 0;
                smoke.visible = false;
                smoke.active = false;
            }
        }
    }
}

void VersusHideAndBooSeek::addSmoke(s32 boo)
{
    for (s32 i = 0; i < SMOKE_COUNT; i++) {
        Smoke& smoke = smokes[i];
        if (smoke.active)
            continue;
        smoke.x = boos[boo].x;
        smoke.y = boos[boo].y;
        smoke.timer = 0;
        smoke.frame = 0;
        smoke.active = true;
        smoke.visible = true;
        return;
    }
}

void VersusHideAndBooSeek::drawMarks()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (marks[i].visible)
            drawPictureOnLower(exclamationPicture, marks[i].x >> 12, keepOnScreen(marks[i].y >> 12), OWN_PALETTE,
                               OWN_PRIORITY);
    }
}

void VersusHideAndBooSeek::updateMarks()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (!marks[i].active)
            continue;
        if (marks[i].timer != 0) {
            marks[i].timer--;
        } else {
            marks[i].active = false;
            marks[i].visible = false;
        }
    }
}

void VersusHideAndBooSeek::addMark(s32 boo)
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (marks[i].active)
            continue;
        marks[i].active = true;
        marks[i].visible = true;
        marks[i].x = boos[boo].x;
        marks[i].y = boos[boo].y - FX32(24);
        marks[i].timer = 96;
        return;
    }
}

// ---------------------------------------------------------------- the Boos

void VersusHideAndBooSeek::checkAllHidden()
{
    if (searching)
        return;
    s32 count = 0;
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (boos[i].active && boos[i].state <= BOO_FADE_OUT) {
            count++;
            break;
        }
    }
    if (count != 0)
        return;
    removeBanners(Banner::START);
    startTime();
    searching++;
}

void VersusHideAndBooSeek::checkEnd()
{
    if (seconds == 0 && searching) {
        won = false;
        phase = COUNT;
        waitTimer = 96;
        timeUp = true;
        turnLampOff();
        visiblePlanes &= ~GX_PLANE_BG2;
        setLight(false);
        Sound::lowerMusic();
        return;
    }
    s32 count = 0;
    s32 numbers[4] = { 0, 0, 0, 0 };            // for each player
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (boos[i].active) {
            numbers[boos[i].player]++;
            if (!boos[i].found) {
                count++;
                break;
            }
        }
    }
    if (count != 0)
        return;
    s32 most = numbers[0];
    for (s32 i = 1; i < 4; i++) {
        if (numbers[i] > most)
            most = numbers[i];
    }
    if (numbers[Net::localAid] >= most) {
        won = true;
    } else {
        won = false;
        timeUp = true;
    }
    phase = COUNT;
    waitTimer = 96;
    turnLampOff();
    visiblePlanes &= ~GX_PLANE_BG2;
    setLight(false);
}

void VersusHideAndBooSeek::drawBoos()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        const Boo& boo = boos[i];
        if (!boo.visible)
            continue;
        s32 number = boo.facesRight * BOO_FRAMES + boo.frame;
        const GXOamAttr* picture = booPictures[number];
        if (boo.player != Net::localAid && phase == SEARCH && boo.state == BOO_FOUND)
            picture = foundBooPictures[number];
        drawPicture(BOTTOM_SCREEN, picture, boo.x >> 12, boo.y >> 12, OWN_PALETTE, boo.priority, FX32(1), FX32(1), 0,
                    boo.fade != 0 ? GX_OAM_MODE_XLU : OWN_MODE);
    }
}

void VersusHideAndBooSeek::showHiddenBoos()
{
    s32 count = 0;
    for (s32 i = 0; i < BOO_COUNT; i++) {
        Boo& boo = boos[i];
        if (!boo.active)
            continue;
        if (boo.state == BOO_HIDDEN || boo.state == BOO_HIDDEN_AND_STILL) {
            boo.state = BOO_COME_OUT;
            boo.timer = 0;
            boo.fade = 0;
            boo.unk19 = 1;
            boo.frame = BOO_TONGUE_FRAME;
            boo.loud = false;
            loudBoo = i;
            boo.laughTimer = 1;
            count++;
        }
    }
    if (count != 0)
        boos[loudBoo].loud = true;
    else
        boos[loudBoo].loud = false;
}

struct Point {
    s32 x;
    s32 y;
};

// Of a Boo: its middle, then the corners.
static const Point versusBooPoints[5] = { { 0, 0 }, { -6, -6 }, { -6, 6 }, { 6, -6 }, { 6, 6 } };

inline bool isLit(s32 x, s32 y)
{
    const u32* rows = (const u32*)((u32)G2S_GetBG0CharPtr() + (((x >> 3) + (y >> 3 << 5)) << 5) + ((y & 7) << 2));
    return (*rows >> ((x & 7) << 2) & 0xF) == 0;
}

// All consoles tell which ones their players have uncovered, and all come to the same finder.
void VersusHideAndBooSeek::checkFound(s32 index)
{
    Boo& boo = boos[index];
    if (boo.found)
        return;
    u32 bit = 1 << index;
    for (s32 i = 0; i < 4; i++) {
        s32 player = getPlayerInOrder(i);
        if (!(foundBoos.read(player) & bit))
            continue;
        boo.found = true;
        boo.priority = 0;
        boo.state = BOO_FOUND;
        boo.number = foundCount;
        boo.timer = 64;
        boo.player = player;
        foundCount++;
        if (Net::localAid == player)
            addMark(index);
        Sound::playSFXAt(Sound::SFX_MGS_TFOUND, boo.x);
        if (firstFound == NO_BOO)
            firstFound = index;
        return;
    }
    s32 lit = 0;
    s32 middleLit = 0;
    for (s32 i = 0; i < 5; i++) {
        s32 x = (boo.x >> 12) - versusBooPoints[i].x;
        s32 y = (boo.y >> 12) - versusBooPoints[i].y;
        if (isLit(x, y)) {
            lit++;
            if (i == 0)
                middleLit++;
        }
    }
    if (lit < 2 || middleLit == 0)
        return;
    foundBoos.write(foundBoos.read(Net::localAid) | bit);
}

// Stops when there is light anywhere near its middle.
void VersusHideAndBooSeek::avoidLight(s32 index)
{
    Boo& boo = boos[index];
    s32 lit = 0;
    for (s32 y = 0; y < 8; y++) {
        for (s32 x = 0; x < 8; x++) {
            if (isLit((boo.x >> 12) - 4 + x, (boo.y >> 12) - 4 + y))
                lit++;
        }
    }
    if (lit != 0 && boo.kind != 0)
        boo.speed = 0;
}

void VersusHideAndBooSeek::moveHidden(s32 index)
{
    if (boos[index].kind == 0)
        return;
    move(index);
    bounce(index);
}

static inline void turnTowardsAngle(VersusHideAndBooSeek::Boo& boo)
{
    if (FX_Cos(boo.angle) >= 0)
        boo.facesRight = true;
    else
        boo.facesRight = false;
}

void VersusHideAndBooSeek::updateBooEscape(s32 index)
{
    Boo& boo = boos[index];
    if (boo.laughTimer != 0) {
        boo.laughTimer--;
        if (boo.laughTimer == 0)
            Sound::playGameSFX(Sound::SFX_MGS_TFLYING);
    }
    if (boo.frame != BOO_BACK_FRAME) {
        boo.frameTimer++;
        if (boo.frameTimer >= 15) {
            boo.frameTimer = 0;
            boo.frame++;
            if (boo.frame >= BOO_BACK_FRAME)
                boo.frame = BOO_TONGUE_FRAME;
        }
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    if (boo.turnTimer != 0) {
        boo.turnTimer--;
        if (boo.turnTimer != 0)
            return;
        boo.angle += 0x8000;
        boo.frame = BOO_BACK_FRAME;
        if (boo.loud)
            Sound::playGameSFX(Sound::SFX_MGS_TDISAP);
        return;
    }
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.timer = 0;
    if (index == loudBoo)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG2, FADE_STEPS - boo.fade, 16);
    if (boo.fade >= FADE_STEPS) {
        boo.active = false;
        boo.visible = false;
    }
}

void VersusHideAndBooSeek::updateBooComeOut(s32 index)
{
    Boo& boo = boos[index];
    if (boo.laughTimer != 0) {
        boo.laughTimer--;
        if (boo.laughTimer == 0 && boo.loud)
            Sound::playGameSFX(Sound::SFX_MGS_TFLYING);
    }
    boo.frameTimer++;
    if (boo.frameTimer >= 15) {
        boo.frameTimer = 0;
        boo.frame++;
        if (boo.frame >= BOO_BACK_FRAME)
            boo.frame = BOO_TONGUE_FRAME;
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    if (boo.fade >= FADE_STEPS)
        return;
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.priority = 0;
    boo.timer = 0;
    if (index == loudBoo)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, boo.fade, 16);
    if (boo.fade < FADE_STEPS)
        return;
    boo.turnTimer = 128;
    boo.timer = 0;
    boo.fade = 0;
    boo.state = BOO_ESCAPE;
}

void VersusHideAndBooSeek::updateBooFound(s32 index)
{
    if (phase != FINISH)
        return;
    if (boos[index].timer != 0) {
        boos[index].timer--;
        return;
    }
    addSmoke(index);
    boos[index].visible = false;
    boos[index].active = false;
    if (firstFound == index)
        Sound::playGameSFX(Sound::SFX_MGS_KIERU);
}

void VersusHideAndBooSeek::updateBooHiddenAndStill(s32 index)
{
    Boo& boo = boos[index];
    if (boo.timer != 0) {
        boo.timer--;
        if ((s16)boo.timer <= 0) {
            boo.timer = 0;
            boo.state = BOO_HIDDEN;
            return;
        }
    }
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    checkFound(index);
}

void VersusHideAndBooSeek::updateBooHidden(s32 index)
{
    moveHidden(index);
    avoidLight(index);
    checkFound(index);
    turnTowardsAngle(boos[index]);
}

void VersusHideAndBooSeek::updateBooFadeOut(s32 index)
{
    Boo& boo = boos[index];
    move(index);
    bounce(index);
    turnTowardsAngle(boo);
    boo.timer++;
    if (boo.timer < FADE_STEP_FRAMES)
        return;
    boo.fade++;
    boo.timer = 0;
    if (index == 0)
        G2S_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, FADE_STEPS - boo.fade, 16);
    if (boo.fade < FADE_STEPS)
        return;
    boo.fade = 0;
    boo.state = BOO_HIDDEN;
    boo.priority = 1;
}

void VersusHideAndBooSeek::bounce(s32 index)
{
    Boo& boo = boos[index];
    s32 x = boo.x >> 12;
    s32 y = boo.y >> 12;
    if (x + 8 > 254) {
        boo.angle = 0x8000 - boo.angle;
        boo.x = FX32(246);
    } else if (x - 8 < 2) {
        boo.angle = 0x8000 - boo.angle;
        boo.x = FX32(10);
    }
    if (y + 8 > 190) {
        boo.angle = -boo.angle;
        boo.y = FX32(182);
    } else if (y - 8 < 2) {
        boo.angle = -boo.angle;
        boo.y = FX32(10);
    }
}

void VersusHideAndBooSeek::move(s32 index)
{
    Boo& boo = boos[index];
    boo.x += FX_Mul(FX_Cos(boo.angle), boo.speed);
    boo.y += FX_Mul(FX_Sin(boo.angle), boo.speed);
}

void VersusHideAndBooSeek::hideBoos()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (boos[i].active && boos[i].state == BOO_IN_LIGHT)
            boos[i].state = BOO_FADE_OUT;
    }
}

void VersusHideAndBooSeek::updateBooInLight(s32 index)
{
    boos[index].timer = 0;
    move(index);
    bounce(index);
    turnTowardsAngle(boos[index]);
}

void VersusHideAndBooSeek::updateBooStart(s32 index)
{
    Boo& boo = boos[index];
    boo.visible = true;
    boo.timer = 96;
    boo.unk19 = 0;
    boo.state = BOO_IN_LIGHT;
    boo.speed = FX32(0.75);
    if (boo.kind == 0)
        return;
    if (boo.kind == SLOW_BOO)
        boo.speed -= FX32(0.125);
    else
        boo.speed += FX32(0.125) * (boo.kind - 1);
}

void VersusHideAndBooSeek::animate(s32 index)
{
    Boo& boo = boos[index];
    if (boo.state >= BOO_COME_OUT)
        return;
    boo.frameTimer++;
    if (boo.frameTimer < 15)
        return;
    boo.frameTimer = 0;
    boo.frame++;
    if (boo.frame >= BOO_TONGUE_FRAME)
        boo.frame = 0;
}

void VersusHideAndBooSeek::updateBoos()
{
    for (s32 i = 0; i < BOO_COUNT; i++) {
        if (boos[i].active) {
            (this->*booFunctions[boos[i].state])(i);
            animate(i);
        }
    }
}

static const s32 versusBooKinds[LEVEL_COUNT] = { 1, 3, 7, 1, 7 };
// 0: anywhere, otherwise they start in the same place, each in another direction. Not used in this game.
static const s32 versusLevelsFromOnePlace[LEVEL_COUNT] = { 0, 0, 0, 0, 0 };
static const s32 versusBooCounts[3][LEVEL_COUNT] = {        // for 2, 3 and 4 players
    { 6, 10, 3, 12, 4 },
    { 10, 16, 4, 20, 5 },
    { 12, 20, 5, 24, 6 }
};

void VersusHideAndBooSeek::setupLevel()
{
    s32 number = score;
    if (number >= LEVEL_COUNT) {
        number = getSharedRandomBelow(LEVEL_COUNT);
        if (number == level) {
            number += getSharedRandomBelow(LEVEL_COUNT - 1) + 1;
            if (number >= LEVEL_COUNT)
                number -= LEVEL_COUNT;
        }
    }
    level = number;
    s32 row = 0;
    if (Net::connectedConsoleCount == 3)
        row = 1;
    else if (Net::connectedConsoleCount == 4)
        row = 2;
    s32 count = versusBooCounts[row][number];
    booCount = count;
    u16 angle = getSharedRandomBelow(16) << 12;
    fx32 x = FX32(getSharedRandomBelow(8) * 8 + 96);
    fx32 y = FX32(getSharedRandomBelow(8) * 8 + 96);
    for (s32 i = 0; i < count; i++) {
        Boo& boo = boos[i];
        if (versusLevelsFromOnePlace[number] == 0) {
            boo.x = FX32(getSharedRandomBelow(15) * 16 + 16);
            boo.y = FX32(getSharedRandomBelow(11) * 16 + 16);
            boo.angle = getSharedRandomBelow(32) << 11;
        } else {
            boo.x = x;
            boo.y = y;
            boo.angle = 0x10000 / count * i + angle;
        }
        boo.kind = versusBooKinds[number];
        boo.timer = 0;
        boo.frameTimer = 0;
        boo.turnTimer = 0;
        boo.laughTimer = 0;
        boo.active = true;
        boo.state = BOO_START;
        boo.unk19 = 0;
        boo.priority = 0;
        boo.found = false;
        boo.frame = 0;
        turnTowardsAngle(boo);
    }
}

}
