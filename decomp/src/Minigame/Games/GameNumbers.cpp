// ov128
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

#define SMALL_DIGIT_COUNT 6
#define MAX_SMALL_NUMBER 999999
#define MAX_LARGE_NUMBER 9999
#define SMALL_DIGIT_WIDTH 8
#define DIGIT_WIDTH 16
#define LARGE_DIGIT_WIDTH 32

const s32 smallDigitValues[SMALL_DIGIT_COUNT] = { 1, 10, 100, 1000, 10000, 100000 };

void OnePlayerGame::drawSmallNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits)
{
    if (number > MAX_SMALL_NUMBER)
        number = MAX_SMALL_NUMBER;

    s32 values[SMALL_DIGIT_COUNT];
    values[0] = number;
    for (s32 i = SMALL_DIGIT_COUNT - 1; i > 0; i--) {
        values[i] = 0;
        while (values[0] >= smallDigitValues[i]) {
            values[0] -= smallDigitValues[i];
            values[i]++;
        }
    }

    switch (digits) {
    case YELLOW_DIGITS:
        digits = WHITE_SMALL_DIGITS;
        break;
    case RED_DIGITS:
        digits = RED_SMALL_DIGITS;
        break;
    }

    s32 last = SMALL_DIGIT_COUNT - 1;
    while (last > 0 && values[last] == 0)
        last--;
    if (align == CENTERED)
        x -= last * (SMALL_DIGIT_WIDTH / 2);
    else if (align == RIGHT_ALIGNED)
        x -= last * SMALL_DIGIT_WIDTH;
    for (s32 i = last; i >= 0; i--) {
        drawSpriteOn(digitPictures[digits + values[i]], x, y, side, priority);
        x += SMALL_DIGIT_WIDTH;
    }
}

void OnePlayerGame::drawLargeNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, fx32 scale, u16 angle)
{
    if (number > MAX_LARGE_NUMBER)
        number = MAX_LARGE_NUMBER;
    s32 thousands = 0;
    s32 hundreds = 0;
    s32 tens = 0;
    while (number >= 1000) {
        number -= 1000;
        thousands++;
    }
    while (number >= 100) {
        number -= 100;
        hundreds++;
    }
    while (number >= 10) {
        number -= 10;
        tens++;
    }

    fx16 cos = FX_Cos(angle);
    fx16 sin = FX_Sin(angle);
    MtxFx22 matrix;
    matrix.m[0][1] = FX_Mul(sin, scale);
    matrix.m[0][0] = FX_Mul(cos, scale);
    matrix.m[1][0] = -matrix.m[0][1];
    matrix.m[1][1] = matrix.m[0][0];

    if (thousands != 0) {
        drawSpriteOn(digitPictures[thousands], x - 3 * LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[hundreds], x - LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[tens], x + LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        x += 3 * LARGE_DIGIT_WIDTH / 2;
    } else if (hundreds != 0) {
        drawSpriteOn(digitPictures[hundreds], x - LARGE_DIGIT_WIDTH, y, side, priority, &matrix);
        drawSpriteOn(digitPictures[tens], x, y, side, priority, &matrix);
        x += LARGE_DIGIT_WIDTH;
    } else if (tens != 0) {
        drawSpriteOn(digitPictures[tens], x - LARGE_DIGIT_WIDTH / 2, y, side, priority, &matrix);
        x += LARGE_DIGIT_WIDTH / 2;
    }
    drawSpriteOn(digitPictures[number], x, y, side, priority, &matrix);
}

void OnePlayerGame::drawNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits)
{
    s32 count = 0;
    for (u32 rest = number; rest != 0; rest /= 10)
        count++;

    s32 offset = 0;                     // of the last digit
    switch (align) {
    case CENTERED:
        offset = count * (DIGIT_WIDTH / 2) - DIGIT_WIDTH / 2;
        break;
    case RIGHT_ALIGNED:
        break;
    case LEFT_ALIGNED:
        offset = count * DIGIT_WIDTH - DIGIT_WIDTH;
        break;
    }
    if (number == 0) {
        drawSpriteOn(digitPictures[digits], x, y, side, priority);
        return;
    }
    for (; number > 0; number /= 10) {
        drawSpriteOn(digitPictures[digits + number % 10], x + offset, y, side, priority);
        offset -= DIGIT_WIDTH;
    }
}

void OnePlayerGame::drawTouchHint(s32 x, s32 y)
{
    drawPictureOnLower(pictures[frame < 20 ? TOUCH : TOUCH_PRESSED], x, y, OWN_PALETTE, OWN_PRIORITY);
}

void OnePlayerGame::drawTime(s32 seconds)
{
    drawNumber(128, 12, seconds, ON_UPPER, OWN_PRIORITY, CENTERED, YELLOW_DIGITS);
    drawSpriteOnUpper(pictures[TIME], 96, 12, NULL);
}

void OnePlayerGame::drawCoin(s32 x, s32 y, s32 side, s32 priority)
{
    drawSpriteOn(pictures[COIN], x, y, side, priority);
}

}
