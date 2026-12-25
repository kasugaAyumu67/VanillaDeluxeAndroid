// ov129
#include "Minigame/Games/VersusLakituDuel.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"

// The parts around the Lakitus: stars, sparkles, shadows, the river and the stars that some of them carry.
namespace Minigame {

#define DEBRIS_PER_STAR 5
#define DEBRIS_STEPS 20
#define DEBRIS_OFFSET FX32(32)          // from the edge that the star has left
#define DEBRIS_GRAVITY 0x300

#define STARS_PER_COLLISION 4
#define STAR_STEPS 4
#define STAR_SPEED FX32(1.75)

#define SPARKLE_STEPS 4
#define SPARKLE_SPEED FX32(0.25)

#define WALL_SCALE FX32(1)
#define GROUND_SCALE FX32(1.5)          // of the pixels' distance: the shadow is smaller
#define SCALING_SPEED 0xE0
#define SHADOW_DISTANCE FX32(24)

#define RIVER_SPEED FX32(0.5)

#define ITEM_ACCELERATION FX32(0.03125)
#define ITEM_SPEED FX32(3)
#define ITEM_BOTTOM 224                 // where the first player gets it
#define ITEM_TOP DUEL_TURN_Y(ITEM_BOTTOM)

static const u8 duelStarNumbers[STAR_STEPS] = { 2, 0, 1, 2 };
static const u16 duelStarFrames[STAR_STEPS] = { 8, 3, 2, 2 };
static const u8 duelSparkleNumbers[2][SPARKLE_STEPS] = { { 2, 0, 1, 3 }, { 6, 4, 5, 7 } };
static const fx32 duelDebrisSpeedX[DEBRIS_PER_STAR] = { FX32(-2), FX32(-1), 0, FX32(1), FX32(2) };
static const fx32 duelDebrisSpeedY[DEBRIS_PER_STAR] = { FX32(3), FX32(3.5), FX32(4), FX32(3.5), FX32(3) };
static const u8 duelDebrisNumbers[DEBRIS_STEPS] = { 0, 1, 2, 3, 0, 1, 6, 7, 4, 5, 6, 7, 4, 5, 8, 9, 10, 11, 9, 11 };

const VersusLakituDuel::Function VersusLakituDuel::shadowFunctions[SHADOW_STATE_COUNT] = {
    &VersusLakituDuel::updateShadowOnGround, &VersusLakituDuel::updateShadowOnWall
};
const VersusLakituDuel::Function VersusLakituDuel::itemFunctions[ITEM_STATE_COUNT] = {
    &VersusLakituDuel::updateItemNew, &VersusLakituDuel::updateItemCarried, &VersusLakituDuel::updateItemFalling
};

static const GXOamAttr duelItem[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 22, 6)
};

static const GXOamAttr duelSparkle7[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 487, 4)
};

static const GXOamAttr duelSparkle6[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 455, 4)
};

static const GXOamAttr duelSparkle5[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 423, 4)
};

static const GXOamAttr duelSparkle4[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 391, 4)
};

static const GXOamAttr duelSparkle3[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 487, 7)
};

static const GXOamAttr duelSparkle2[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 455, 7)
};

static const GXOamAttr duelSparkle1[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 423, 7)
};

static const GXOamAttr duelSparkle0[] = {
    LAST_SPRITE(-8, -8, SPRITE_8X8, 391, 7)
};

static const GXOamAttr duelDebris11[] = {
    LAST_SPRITE(-4, -3, SPRITE_8X8, 487, 2)
};

static const GXOamAttr duelDebris10[] = {
    LAST_SPRITE(-4, -3, SPRITE_8X8, 423, 2)
};

static const GXOamAttr duelDebris9[] = {
    LAST_SPRITE(-4, -3, SPRITE_8X8, 391, 2)
};

static const GXOamAttr duelDebris8[] = {
    LAST_SPRITE(-4, -3, SPRITE_8X8, 455, 2)
};

static const GXOamAttr duelDebris7[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 453, 6)
};

static const GXOamAttr duelDebris6[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_FLIP_V, 451, 6)
};

static const GXOamAttr duelDebris5[] = {
    LAST_SPRITE(-9, -7, SPRITE_16X16 | SPRITE_FLIP_V, 453, 6)
};

static const GXOamAttr duelDebris4[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16, 451, 6)
};

static const GXOamAttr duelDebris3[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16 | SPRITE_FLIP_H | SPRITE_FLIP_V, 426, 6)
};

static const GXOamAttr duelDebris2[] = {
    LAST_SPRITE(-8, -7, SPRITE_16X16 | SPRITE_FLIP_V, 424, 6)
};

static const GXOamAttr duelDebris1[] = {
    LAST_SPRITE(-9, -7, SPRITE_16X16 | SPRITE_FLIP_V, 426, 6)
};

static const GXOamAttr duelDebris0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 424, 6)
};

static const GXOamAttr duelStar2[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 279, 5)
};

static const GXOamAttr duelStar1[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 277, 5)
};

static const GXOamAttr duelStar0[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16, 275, 5)
};

const GXOamAttr* duelItemPicture = duelItem;

static const GXOamAttr* const duelSparklePictures[2 * SPARKLE_STEPS] = {        // red, then blue
    duelSparkle0, duelSparkle1, duelSparkle2, duelSparkle3, duelSparkle4, duelSparkle5, duelSparkle6, duelSparkle7
};

static const GXOamAttr* const duelDebrisPictures[12] = {
    duelDebris0, duelDebris1, duelDebris2, duelDebris3, duelDebris4, duelDebris5, duelDebris6, duelDebris7, duelDebris8,
    duelDebris9, duelDebris10, duelDebris11
};

static const GXOamAttr* const duelStarPictures[3] = {
    duelStar0, duelStar1, duelStar2
};

// ---------------------------------------------------------------- small stars for a player who gets a large one

void VersusLakituDuel::addDebris(s32 item)
{
    for (s32 i = 0; i < DEBRIS_PER_STAR; i++) {
        for (s32 j = 0; j < DUEL_DEBRIS; j++) {
            Debris& piece = debris[j];
            if (piece.used)
                continue;
            piece.used = true;
            piece.visible = true;
            piece.step = 0;
            piece.timer = 0;
            piece.x = items[item].x;
            piece.speedX = duelDebrisSpeedX[i];
            piece.speedY = duelDebrisSpeedY[i];
            if (items[item].y > 0) {
                piece.fallsUp = false;
                piece.speedY = -piece.speedY;
                piece.y = items[item].y - DEBRIS_OFFSET;
            } else {
                piece.fallsUp = true;
                piece.y = items[item].y + DEBRIS_OFFSET;
            }
            break;
        }
    }
}

void VersusLakituDuel::drawDebris()
{
    for (s32 i = 0; i < DUEL_DEBRIS; i++) {
        if (debris[i].visible)
            draw(duelDebrisPictures[duelDebrisNumbers[debris[i].step]], debris[i].x, debris[i].y);
    }
}

void VersusLakituDuel::updateDebris()
{
    for (s32 i = 0; i < DUEL_DEBRIS; i++) {
        Debris& piece = debris[i];
        if (!piece.used)
            continue;
        piece.x += piece.speedX;
        piece.y += piece.speedY;
        if (piece.fallsUp)
            piece.speedY -= DEBRIS_GRAVITY;
        else
            piece.speedY += DEBRIS_GRAVITY;
        if (piece.speedX > 0)
            piece.speedX -= piece.speedX >> 8;
        else if (piece.speedX < 0)
            piece.speedX += piece.speedX >> 8;
        piece.timer++;
        if (piece.timer >= 2) {
            piece.timer = 0;
            piece.step++;
            if (piece.step >= DEBRIS_STEPS) {
                piece.visible = false;
                piece.used = false;
            }
        }
    }
}

void VersusLakituDuel::clearDebris()
{
    for (s32 i = 0; i < DUEL_DEBRIS; i++) {
        debris[i].used = false;
        debris[i].visible = false;
    }
}

// ---------------------------------------------------------------- stars where two shots hit each other

// One against the way of each shot, two across them.
void VersusLakituDuel::addStars(s32 shot, s32 otherShot)
{
    for (s32 i = 0; i < STARS_PER_COLLISION; i++) {
        for (s32 j = 0; j < DUEL_STARS; j++) {
            Star& star = stars[j];
            if (star.used)
                continue;
            star.used = true;
            star.x = (shots[shot].x + shots[otherShot].x) >> 1;
            star.y = (shots[shot].y + shots[otherShot].y) >> 1;
            star.visible = true;
            star.step = 0;
            star.picture = duelStarNumbers[0];
            star.timer = 0;
            star.speed = STAR_SPEED;
            if (i == 0) {
                star.angle = -shots[shot].angle;
            } else if (i == 1) {
                star.angle = -shots[otherShot].angle;
            } else {
                u16 angle = -(shots[shot].angle + shots[otherShot].angle);
                star.angle = angle >> 1;
                if (i == 3)
                    star.angle += 0x8000;
            }
            break;
        }
    }
}

void VersusLakituDuel::drawStars()
{
    for (s32 i = 0; i < DUEL_STARS; i++) {
        if (stars[i].visible)
            draw(duelStarPictures[stars[i].picture], stars[i].x, stars[i].y);
    }
}

void VersusLakituDuel::updateStars()
{
    for (s32 i = 0; i < DUEL_STARS; i++) {
        Star& star = stars[i];
        if (!star.used)
            continue;
        star.x += FX_Mul(FX_Cos(star.angle), star.speed);
        star.y += FX_Mul(FX_Sin(star.angle), star.speed);
        star.timer++;
        if (star.timer >= duelStarFrames[star.step]) {
            star.timer = 0;
            star.step++;
            if (star.step >= STAR_STEPS) {
                star.used = false;
                star.visible = false;
            } else {
                star.picture = duelStarNumbers[star.step];
            }
        }
    }
}

void VersusLakituDuel::clearStars()
{
    for (s32 i = 0; i < DUEL_STARS; i++) {
        stars[i].used = false;
        stars[i].visible = false;
    }
}

// ---------------------------------------------------------------- sparkles behind a falling star

void VersusLakituDuel::addSparkle(s32 item)
{
    for (s32 i = 0; i < DUEL_SPARKLES; i++) {
        Sparkle& sparkle = sparkles[i];
        if (sparkle.used)
            continue;
        sparkle.used = true;
        sparkle.visible = true;
        sparkle.step = 0;
        sparkle.timer = 0;
        sparkle.x = items[item].x;
        sparkle.y = items[item].y;
        if (getSharedRandomBelow(2) != 0) {
            sparkle.speed = SPARKLE_SPEED;
            sparkle.x += getSharedRandomBelow(16) * FX32(0.5);
        } else {
            sparkle.speed = -SPARKLE_SPEED;
            sparkle.x -= getSharedRandomBelow(16) * FX32(0.5);
        }
        if (getSharedRandomBelow(2) != 0)
            sparkle.y -= getSharedRandomBelow(8) * FX32(0.5);
        else
            sparkle.y += getSharedRandomBelow(8) * FX32(0.5);
        sparkle.blue = (getSharedRandomBelow(8) & 1) ? true : false;
        break;
    }
}

void VersusLakituDuel::drawSparkles()
{
    for (s32 i = 0; i < DUEL_SPARKLES; i++) {
        const Sparkle& sparkle = sparkles[i];
        if (sparkle.visible)
            draw(duelSparklePictures[duelSparkleNumbers[sparkle.blue][sparkle.step]], sparkle.x, sparkle.y);
    }
}

void VersusLakituDuel::updateSparkles()
{
    for (s32 i = 0; i < DUEL_SPARKLES; i++) {
        Sparkle& sparkle = sparkles[i];
        if (!sparkle.used)
            continue;
        sparkle.x += sparkle.speed;
        s32 frames = sparkle.step == 0 ? 12 : 4;
        sparkle.timer++;
        if (sparkle.timer >= frames) {
            sparkle.timer = 0;
            sparkle.step++;
            if (sparkle.step >= SPARKLE_STEPS) {
                sparkle.visible = false;
                sparkle.used = false;
            }
        }
    }
}

void VersusLakituDuel::clearSparkles()
{
    for (s32 i = 0; i < DUEL_SPARKLES; i++) {
        sparkles[i].used = false;
        sparkles[i].visible = false;
        sparkles[i].blue = false;
    }
}

// ---------------------------------------------------------------- the Lakitus' shadows

void VersusLakituDuel::scaleShadow(s32 index)
{
    Shadow& shadow = shadows[index];
    switch (shadow.scaling) {
    case SCALING_OFF:
        break;
    case SCALING_DOWN:
        if (shadow.scale == GROUND_SCALE)
            break;
        shadow.scale += SCALING_SPEED;
        if (shadow.scale >= GROUND_SCALE) {
            shadow.scale = GROUND_SCALE;
            shadow.scaling = SCALING_DONE;
        }
        break;
    case SCALING_UP:
        if (shadow.scale == WALL_SCALE)
            break;
        shadow.scale -= SCALING_SPEED;
        if (shadow.scale <= WALL_SCALE) {
            shadow.scale = WALL_SCALE;
            shadow.scaling = SCALING_DONE;
        }
        break;
    }
}

// The wall of the lower player and the part of it that sticks out with the sling.
static inline bool isOnWall(s32 x, s32 y, s32 wallY, s32 slingY, s32 left, s32 right)
{
    return y >= wallY || (y >= slingY && x >= left && x <= right);
}

static inline bool isOnGround(s32 x, s32 y, s32 wallY, s32 slingY)
{
    return y <= slingY || (y <= wallY && (x <= 64 || x >= 192));
}

// The scaling begins a little before the edge.
void VersusLakituDuel::checkGround(s32 index)
{
    Shadow& shadow = shadows[index];
    s32 x = shadow.x >> 12;
    s32 y = shadow.y >> 12;
    if (y < DUEL_RIVER_Y)
        y = DUEL_TURN_Y(y);             // the upper half is the same upside down

    if (isOnGround(x, y, 136, 56)) {
        if (shadow.scale != GROUND_SCALE) {
            shadow.scaling = SCALING_DOWN;
            shadow.state = ON_GROUND;
        } else {
            shadow.scaling = SCALING_OFF;
        }
    } else if (isOnWall(x, y, 152, 72, 88, 184)) {
        if (shadow.scale != WALL_SCALE) {
            shadow.scaling = SCALING_UP;
            shadow.state = ON_WALL;
        } else {
            shadow.scaling = SCALING_OFF;
        }
    }

    if (shadow.scaling != SCALING_OFF)
        return;
    if (shadow.state == ON_GROUND) {
        if (isOnWall(x, y, 136, 56, 64, 192))
            shadow.scaling = SCALING_UP;
    } else {
        if (isOnGround(x, y, 152, 72))
            shadow.scaling = SCALING_DOWN;
    }
}

void VersusLakituDuel::updateShadowOnWall(s32 index)
{
    scaleShadow(index);
    Shadow& shadow = shadows[index];
    shadow.x = lakitus[shadow.lakitu].x;
    if (Net::localAid == 0)
        shadow.y = lakitus[shadow.lakitu].y + SHADOW_DISTANCE;
    else
        shadow.y = lakitus[shadow.lakitu].y - SHADOW_DISTANCE;
    checkGround(index);
}

void VersusLakituDuel::updateShadowOnGround(s32 index)
{
    scaleShadow(index);
    Shadow& shadow = shadows[index];
    shadow.x = lakitus[shadow.lakitu].x;
    if (Net::localAid == 0)
        shadow.y = lakitus[shadow.lakitu].y + SHADOW_DISTANCE;
    else
        shadow.y = lakitus[shadow.lakitu].y - SHADOW_DISTANCE;
    checkGround(index);
}

void VersusLakituDuel::drawShadows()
{
    u16 angle = 0;
    fx16 sin = FX_Sin(angle);
    fx16 cos = FX_Cos(angle);
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        const Shadow& shadow = shadows[i];
        if (!shadow.visible)
            continue;
        MtxFx22 matrix;
        matrix.m[0][0] = FX_Mul(cos, shadow.scale);
        matrix.m[0][1] = FX_Mul(sin, shadow.scale);
        matrix.m[1][0] = -matrix.m[0][1];
        matrix.m[1][1] = matrix.m[0][0];
        s32 x, y;
        getScreenPosition(shadow.x, shadow.y, x, y);
        drawSpriteOnBoth(lakituPictures[4], x, y, -1, 0, &matrix);
    }
}

void VersusLakituDuel::updateShadows()
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        if (!shadows[i].used)
            continue;
        (this->*shadowFunctions[shadows[i].state])(i);
        if (!shadows[i].visible)
            shadows[i].visible = true;
    }
}

s32 VersusLakituDuel::addShadow(s32 lakitu)
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++) {
        Shadow& shadow = shadows[i];
        if (shadow.used)
            continue;
        shadow.used = true;
        shadow.lakitu = lakitu;
        shadow.scale = GROUND_SCALE;
        shadow.state = ON_GROUND;
        shadow.scaling = SCALING_OFF;
        shadow.visible = false;
        return i;
    }
    return NO_SHADOW;
}

void VersusLakituDuel::clearShadows()
{
    for (s32 i = 0; i < DUEL_LAKITUS; i++)
        hideShadow(i);
}

// ---------------------------------------------------------------- the river

void VersusLakituDuel::updateRiver()
{
    riverX += riverSpeed;
    G2_SetBG0Offset(riverX >> 12, 0);
    G2S_SetBG0Offset(riverX >> 12, 0);
}

void VersusLakituDuel::startRiver()
{
    riverX = 0;
    if (Net::localAid & 1)
        riverSpeed = RIVER_SPEED;
    else
        riverSpeed = -RIVER_SPEED;
}

// ---------------------------------------------------------------- stars that the Lakitus carry

void VersusLakituDuel::updateItemFalling(s32 index)
{
    Item& item = items[index];
    item.timer++;
    if (item.timer >= 4) {
        item.timer = 0;
        addSparkle(index);
    }

    fx32 speed = item.speed;
    if (speed < 0) {
        if (speed > -ITEM_SPEED)
            speed -= ITEM_ACCELERATION;
    } else {
        if (speed < ITEM_SPEED)
            speed += ITEM_ACCELERATION;
    }
    item.speed = speed;
    item.y += item.speed;

    s32 sides = 0;                      // bit 0: the upper player has it, bit 1: the lower one
    s32 y = item.y >> 12;
    if (speed < 0) {
        if (y <= ITEM_TOP) {
            item.used = false;
            item.visible = false;
            sides = 1;
        }
    } else {
        if (y >= ITEM_BOTTOM) {
            item.used = false;
            item.visible = false;
            sides = 2;
        }
    }
    if (sides == 0 || state != PLAY)
        return;

    // Written for two against two, too.
    if (sides & 1) {
        VersusScoreboard::addPlayerScore(1, DUEL_BONUS_POINTS);
        VersusScoreboard::addPlayerScore(3, DUEL_BONUS_POINTS);
        addPopup(item.x, item.y, DUEL_BONUS_POINTS, 1);
    } else {
        VersusScoreboard::addPlayerScore(0, DUEL_BONUS_POINTS);
        VersusScoreboard::addPlayerScore(2, DUEL_BONUS_POINTS);
        addPopup(item.x, item.y, DUEL_BONUS_POINTS, 0);
    }
    if (Net::localAid != 0)             // whoever got it
        Sound::playGameSFX(Sound::SFX_VS_JUGEM_STAR_POINT);
    addDebris(index);
}

void VersusLakituDuel::updateItemCarried(s32 index)
{
    Item& item = items[index];
    item.x = lakitus[item.lakitu].x;
    item.y = lakitus[item.lakitu].y;
}

void VersusLakituDuel::updateItemNew(s32 index)
{
    Item& item = items[index];
    item.x = lakitus[item.lakitu].x;
    item.y = lakitus[item.lakitu].y;
    item.visible = true;
    item.state = ITEM_CARRIED;
}

// The Lakitu was hit: the star falls to the player who is closer.
void VersusLakituDuel::dropItem(s32 lakitu, s32 index)
{
    if (index == NO_ITEM)
        return;
    Item& item = items[index];
    if (!item.used || item.lakitu != lakitu || item.state != ITEM_CARRIED)
        return;
    item.state = ITEM_FALLS;
    item.lakitu = 0xFF;
    item.timer = 0;
    item.startX = item.x;
    item.startY = item.y;
    if (item.y >> 12 < DUEL_RIVER_Y) {
        item.speed = -FX32(0.0625);
        if (Net::localAid & 1)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT_STAR_OK);
        else
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT_STAR_NG);
    } else {
        item.speed = FX32(0.0625);
        if (Net::localAid & 1)
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT_STAR_NG);
        else
            Sound::playGameSFX(Sound::SFX_VS_JUGEM_HIT_STAR_OK);
    }
}

// It leaves with its Lakitu.
void VersusLakituDuel::removeItem(s32 lakitu, s32 index)
{
    if (index == NO_ITEM)
        return;
    Item& item = items[index];
    if (item.used && item.lakitu == lakitu) {
        item.used = false;
        item.visible = false;
    }
}

void VersusLakituDuel::drawItems()
{
    for (s32 i = 0; i < DUEL_ITEMS; i++) {
        if (items[i].visible)
            draw(duelItemPicture, items[i].x, items[i].y);
    }
}

void VersusLakituDuel::updateItems()
{
    for (s32 i = 0; i < DUEL_ITEMS; i++) {
        if (items[i].used)
            (this->*itemFunctions[items[i].state])(i);
    }
}

s32 VersusLakituDuel::addItem(s32 lakitu)
{
    for (s32 i = 0; i < DUEL_ITEMS; i++) {
        if (items[i].used)
            continue;
        items[i].used = true;
        items[i].visible = false;
        items[i].state = ITEM_NEW;
        items[i].lakitu = lakitu;
        return i;
    }
    return NO_ITEM;
}

void VersusLakituDuel::clearItems()
{
    for (s32 i = 0; i < DUEL_ITEMS; i++) {
        items[i].used = false;
        items[i].visible = false;
        items[i].state = ITEM_NEW;
    }
}

}
