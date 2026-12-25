// ov127
#include "Minigame/Banner.hpp"
#include "Math/Math.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Spark.hpp"
#include "Net/Net.hpp"
#include "System/App.hpp"

namespace Minigame {

#define SPARK_COUNT 32                  // thrown at once, in all directions
#define GROW_FRAMES FX32(20)            // to the largest size
#define GROWN_FRAMES FX32(30)           // to the normal size again; then the waves start
#define SHRINK_FRAMES FX32(24)

// The matrices are for the pixels on the screen, so what is to be twice as large gets half as much.
static inline void setScale(MtxFx22* matrix, fx32 scale)
{
    matrix->m[0][1] = 0;
    matrix->m[1][0] = 0;
    matrix->m[0][0] = scale;
    matrix->m[1][1] = scale;
}

static inline void setRotation(MtxFx22* matrix, s16 angle)
{
    fx32 sine = FX_Mul(FX_Sin(angle), FX32(1));
    fx32 cosine = FX_Mul(FX_Cos(angle), FX32(1));
    matrix->m[0][0] = cosine;
    matrix->m[0][1] = sine;
    matrix->m[1][0] = -sine;
    matrix->m[1][1] = cosine;
}

static inline s32 getSpriteX(const GXOamAttr* sprite)
{
    s32 x = sprite->x;
    return x > 0x100 ? x - 0x200 : x;
}

// All sprites with the same size, pushed together or pulled apart: at spread 1 they are where they belong.
static inline void drawScaled(Banner* banner, fx32 scale, fx32 spread)
{
    MtxFx22 matrix;
    setScale(&matrix, FX_Inv(scale));
    const GXOamAttr* sprite = banner->sprites;
    do {
        s16 shift = getSpriteX(sprite) * (FX32(1) - spread) >> 12;
        drawSpriteOn(sprite, banner->position.x - shift, banner->position.y, banner->side, banner->priority, &matrix);
    } while ((sprite++)->attr3 != PICTURE_END);
}

// One letter after the other grows for a moment; time: frames, 4 for a letter. extra: how much larger.
static inline void drawLetterWave(Banner* banner, fx32 time, fx32 extra)
{
    fx32 letter = FX32(1);
    const GXOamAttr* sprite = banner->sprites;
    do {
        fx32 distance = MATH_ABS(time / 4 - letter);
        fx32 scale = FX32(1);
        if (distance < FX32(1))
            scale += FX_Mul(FX32(1) - distance, extra);
        MtxFx22 matrix;
        setScale(&matrix, FX_Inv(scale));
        drawSpriteOn(sprite, banner->position.x, banner->position.y, banner->side, banner->priority, &matrix);
        letter += FX32(1);
    } while ((sprite++)->attr3 != PICTURE_END);
}

// The letters rock to and fro, each a quarter behind the one before it.
static inline void drawRocking(Banner* banner, u16 angle)
{
    const GXOamAttr* sprite = banner->sprites;
    do {
        MtxFx22 matrix;
        setRotation(&matrix, FX_Mul(FX_Sin(angle), 0x800));
        drawSpriteOn(sprite, banner->position.x, banner->position.y, banner->side, banner->priority, &matrix);
        angle += 0x4000;
    } while ((sprite++)->attr3 != PICTURE_END);
}

static inline void throwSparks(const Banner* banner, const Vec2* gravity)
{
    Vec2 turning(0, FX32(-2));          // these two point to where the spark goes
    Vec2 rising(0, FX32(-1.5));
    Vec2 offset(0, FX32(-4));
    Vec2 center(FX32(banner->position.x), FX32(banner->position.y));
    for (s32 i = 0; i < SPARK_COUNT; i++) {
        Vec2 position = center.add(offset);
        ((Vec3*)&turning)->applyRotXY(0x10000 / SPARK_COUNT);           // it only touches x and y
        ((Vec3*)&offset)->applyRotXY(0x10000 / SPARK_COUNT);
        Vec2 velocity = rising.add(turning);
        s32 duration = ((s32)((random.update() & 0x7FFFFFFF) >> 19) * 60 >> 12) + 90;
        startSpark(Spark::STAR, duration, &position, &velocity, gravity, NULL);
    }
}

// ---------------------------------------------------------------- BOUNCE_IN

void Banner::drawBounceIn()
{
    s16 y = position.y;
    if (time != endTime && time != 0)
        y -= FX_SinIdx((u16)time) >> 11;        // up to two pixels
    drawPictureOn(sprites, position.x, y, side, priority);
}

void Banner::updateBounceIn()
{
    if (Math::step<s16>(position.y, target.y, 8))
        Math::stepFx(time, endTime, FX32(0.5));
}

void Banner::startBounceIn()
{
    time = 0;
    endTime = FX32(8);
    position.y = -32;
    if (side == ON_BOTH)
        side = ON_LOWER;
    updateFunction = &Banner::updateBounceIn;
}

// ---------------------------------------------------------------- texts with something of their own

void Banner::drawWinners()
{
    s16 x = position.x;
    s16 y = position.y;
    drawPictureOn(sprites, x, y + 16, side, priority);

    u32 winners = bannerWinners;
    s32 winnerCount = 0;
    s32 nameX = 32;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (winners & 1 << i) {
            winnerCount++;
            nameX -= 32;
        }
    }
    if (App::region != 'J')
        nameX -= 8;

    s16 next = spriteCount;
    s32 named = 0;
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        if (!(winners & 1 << i))
            continue;
        drawPictureOn(&sprites[next], x + nameX, y - 16, side, priority);
        named++;
        next += nameSpriteCounts[i];
        if (App::region != 'J') {
            if (named == winnerCount - 1) {
                drawPictureOn(&sprites[next], x + nameX + 41, y - 16, side, priority);
                nameX += 16;
                next += andSpriteCount;
            } else if (winnerCount > 2 && named != winnerCount) {
                drawPictureOn(&sprites[commaSprite], x + nameX + 32, y - 10, side, priority);
            }
        }
        nameX += 64;
    }
}

void Banner::drawTurn()
{
    s32 player = kind - TURN;
    s32 nameX = position.x + getSpriteX(sprites) - (App::region == 'J' ? 16 : 12);
    drawPictureOn(sprites, position.x, position.y, side, priority);
    drawPictureOn(playerNamePictures[player], nameX, position.y, side, priority);
}

// ---------------------------------------------------------------- SLIDE_IN

void Banner::updateSlideIn()
{
    Math::step<s16>(position.x, target.x, bannerSpeed);
}

void Banner::startSlideIn()
{
    position.x = GX_LCD_WIDTH + 64;
    time = 0;
    endTime = 30;
}

// ---------------------------------------------------------------- LEVEL_NUMBER

void Banner::drawLevel()
{
    s32 level = GameScene::getScore() + 1;
    s32 numberX = position.x + MATH_ABS(getSpriteX(sprites)) + 16;
    s32 numberWidth = 16;
    for (s32 limit = 1; limit < level; limit *= 10)
        numberWidth += 16;
    drawPictureOn(sprites, position.x - (numberWidth >> 1), position.y, side, priority);
    OnePlayerGame::drawNumber(numberX - (numberWidth >> 1), position.y, level, side, priority, OnePlayerGame::LEFT_ALIGNED,
                              OnePlayerGame::YELLOW_DIGITS);
}

void Banner::startLevel()
{
}

// ---------------------------------------------------------------- DROP_ROCK

void Banner::drawRock()
{
    drawRocking(this, time);
}

void Banner::updateRock()
{
    if (Math::stepFx(time, endTime, FX32(1)))
        time = 0;
}

void Banner::startRock()
{
    time = 0;
    endTime = FX32(39);
    updateFunction = &Banner::updateRock;
    drawFunction = &Banner::drawRock;
}

void Banner::updateDrop()
{
    if (time < 48) {                    // here it counts the frames as they are
        time++;
        return;
    }
    if (Math::step<s16>(position.y, target.y, 16))
        startRock();
}

void Banner::startDrop()
{
    time = 0;
    position.y = -(screenGap + GX_LCD_HEIGHT / 2);
}

// ---------------------------------------------------------------- SPREAD_SPARKLE

void Banner::drawWave()
{
    drawLetterWave(this, time, FX32(0.25));
}

void Banner::updateWave()
{
    if (Math::stepFx(time, endTime, FX32(1)))
        time = 0;
}

void Banner::startWave()
{
    time = 0;
    endTime = FX32((spriteCount + 1) * 4);
    updateFunction = &Banner::updateWave;
    drawFunction = &Banner::drawWave;
    static Vec2 gravity(0, FX32(0.046875));
    throwSparks(this, &gravity);
}

void Banner::drawSpread()
{
    if (time == 0)
        return;
    fx32 scale = FX_Mul(time, FX32(1.0 / 20));
    drawScaled(this, scale, FX_Mul(FX_Div(scale, FX32(1)), FX32(1)));
}

void Banner::updateSpread()
{
    Math::stepFx(time, endTime, FX32(1));
    if (Math::step<s16>(position.y, target.y, 16))
        startWave();
}

void Banner::startSpread()
{
    time = 0;
    endTime = GROW_FRAMES;
    position.y = GX_LCD_HEIGHT / 2;
}

// ---------------------------------------------------------------- SHRINK_ROCK

static inline void drawShrinkingAndRocking(Banner* banner)
{
    if (banner->time == 0)
        return;
    if (banner->time >= SHRINK_FRAMES) {
        drawRocking(banner, banner->time - SHRINK_FRAMES);
        return;
    }
    fx32 scale = FX32(1);
    if (banner->time < FX32(20))
        scale = FX_Inv(FX32(2) - FX_Mul(banner->time, FX_Div(FX32(1), SHRINK_FRAMES)));
    MtxFx22 matrix;
    setScale(&matrix, scale);
    const GXOamAttr* sprite = banner->sprites;
    do {
        drawSpriteOn(sprite, banner->position.x, banner->position.y, banner->side, banner->priority, &matrix);
    } while ((sprite++)->attr3 != PICTURE_END);
}

void Banner::drawShrinkRock2()
{
    drawShrinkingAndRocking(this);
}

void Banner::drawShrinkRock()
{
    drawShrinkingAndRocking(this);
}

void Banner::updateShrinkRock()
{
    if (Math::stepFx(time, endTime, FX32(1)))
        time = SHRINK_FRAMES;
}

void Banner::startShrinkRock()
{
    time = 0;
    endTime = FX32(39);
}

// ---------------------------------------------------------------- GROW, GROW_SPARKLE

// peak: the largest size; growth and shrinkage: for each frame.
static inline void drawGrowing(Banner* banner, fx32 peak, fx32 growth, fx32 shrinkage)
{
    fx32 time = banner->time;
    if (time == 0)
        return;
    if (time >= GROWN_FRAMES) {
        drawLetterWave(banner, time - GROWN_FRAMES, peak - FX32(1));
        return;
    }
    fx32 scale;
    fx32 spread;
    if (time < GROW_FRAMES) {
        scale = FX_Mul(time, growth);
        spread = FX_Mul(FX_Div(scale, peak), FX32(1.25));
    } else {
        scale = peak - FX_Mul(time - GROW_FRAMES, shrinkage);
        fx32 rest = FX_Div(scale - FX32(1), peak - FX32(1));
        spread = FX32(1) - rest + FX_Mul(rest, FX32(1.25));
    }
    drawScaled(banner, scale, spread);
}

void Banner::startGrow()
{
    time = 0;
    endTime = GROWN_FRAMES + FX32((spriteCount + 1) * 4);
}

void Banner::drawGrow2()
{
    drawGrowing(this, FX32(1.25), FX32(1.25 / 20), FX32(0.25 / 10));
}

void Banner::drawGrowLarge()
{
    drawGrowing(this, FX32(1.5), FX32(1.5 / 20), FX32(0.5 / 10));
}

void Banner::drawGrow()
{
    drawGrowing(this, FX32(1.25), FX32(1.25 / 20), FX32(0.25 / 10));
}

void Banner::updateGrow()
{
    if (Math::stepFx(time, endTime, FX32(1)))
        time = GROWN_FRAMES;
}

void Banner::startGrowSparkle()
{
    time = 0;
    endTime = GROWN_FRAMES + FX32((spriteCount + 1) * 4);
    if (!isActionObject(Scene::currentScene->id))
        return;
    static Vec2 gravity(0, FX32(0.046875));
    throwSparks(this, &gravity);
}

// ---------------------------------------------------------------- from the sides

void Banner::updateFromRight()
{
    if (Math::step<s16>(position.x, target.x, bannerSpeed))
        arrived = true;
}

void Banner::startFromRight()
{
    position.x = GX_LCD_WIDTH + 64;
}

void Banner::updateFromLeft()
{
    if (Math::step<s16>(position.x, target.x, bannerSpeed))
        arrived = true;
}

void Banner::startFromLeft()
{
    position.x = -64;
}

void Banner::updateFromBelow()
{
    Math::step<s16>(position.y, target.y, 4);
}

void Banner::startFromBelow()
{
    position.y = GX_LCD_HEIGHT + 8;
}

void Banner::updateFromAbove()
{
    Math::step<s16>(position.y, target.y, 4);
}

void Banner::startFromAbove()
{
    position.y = -8;
}

}
