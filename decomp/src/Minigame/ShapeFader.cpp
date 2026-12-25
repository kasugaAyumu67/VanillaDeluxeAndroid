// ov130
#include "Minigame/ShapeFader.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

namespace Minigame {

#define ALL_PLANES (GX_PLANE_ALL | GX_PLANE_BACKDROP)

#define HALF_WIDTH (GX_LCD_WIDTH / 2)
#define HALF_HEIGHT (GX_LCD_HEIGHT / 2)

#define SIZE_OPEN FX32(512)
#define STAR_FRAMES 45
#define CIRCLE_FRAMES 60

ShapeFader shapeFader;
bool shapeFadeStarted;
bool noSubScreenWindows;

LineWindows lineWindows[2][GX_LCD_HEIGHT];
s32 shownLineWindows;
s32 readyLineWindows;
bool lineWindowsSwapped;                // in this vertical blank

// The first color of the palettes is all that shows outside of the shape.
u16 starOutBackdrop = GX_COLOR_WHITE;
u16 starInBackdrop = GX_COLOR_WHITE;
u16 circleInBackdrop;
u16 circleOutBackdrop;

bool ShapeFader::setShape(s32 shape)
{
    if (shape == this->shape) {
        shapePending = false;
        return false;
    }
    if (isFading()) {
        nextShape = shape;
        shapePending = true;
        return true;
    }
    this->shape = shape;
    shapePending = false;
    return false;
}

void ShapeFader::setFadedIn()
{
    BlackFader::setFadedIn();
}

void ShapeFader::setFadedOut()
{
    BlackFader::setFadedOut();
}

void ShapeFader::reset()
{
    interruptsOn = false;
    unkE = true;
    state = IDLE;
    size = 0;
    speed = 0;
    acceleration = 0;
    shape = STAR;
    nextShape = shape;
    shapePending = false;
}

void ShapeFader::resetInstance()
{
    if (shapeFader.interruptsOn)
        shapeFader.stop();
    shapeFader.reset();
}

bool ShapeFader::isFading()
{
    if (shape == PLAIN)
        return BlackFader::isFading();
    return !isFadedIn() && !isFadedOut();
}

bool ShapeFader::isFadedOut()
{
    if (shape == PLAIN)
        return BlackFader::isFadedOut();
    return state == IDLE || size <= 0;
}

bool ShapeFader::isFadedIn()
{
    if (shape == PLAIN)
        return BlackFader::isFadedIn();
    return state == IDLE || size >= SIZE_OPEN;
}

void ShapeFader::drawCircle()
{
    s32 buffer = shownLineWindows == 0;
    LineWindows* lines = lineWindows[buffer];
    MIi_CpuClear32(LINE_WINDOWS_CLOSED, lines, sizeof(lineWindows[0]));
    s32 radius = size >> 12;
    for (s32 i = 0; i < HALF_HEIGHT; i++) {
        if (i >= HALF_HEIGHT - radius) {
            s32 fromTop = i - HALF_HEIGHT + radius;
            s32 halfWidth = Math::sqrt64(fromTop * (radius * 2 - fromTop));
            s32 left = HALF_WIDTH - halfWidth;
            s32 right = HALF_WIDTH + halfWidth;
            if (left < 0)
                left = 0;
            if (right > GX_LCD_WIDTH - 1)
                right = 0;                      // the same as 256
            lines[i].left1 = left;
            lines[i].right0 = right;
        }
    }
    for (s32 i = 0; i < HALF_HEIGHT; i++) {
        lines[HALF_HEIGHT + i].right0 = lines[HALF_HEIGHT - 1 - i].right0;
        lines[HALF_HEIGHT + i].left1 = lines[HALF_HEIGHT - 1 - i].left1;
    }
    Game::flushDataCache(lineWindows, sizeof(lineWindows));
    readyLineWindows = buffer;
}

// Lines of the star as parts of its size, from the upper tip on, with 20 binary places.
#define STAR_LINE(x) (FX32(x) << 8)
#define STAR_ARMS STAR_LINE(0.691)              // the tips at the sides
#define STAR_WAIST STAR_LINE(1.1177)
#define STAR_CROTCH STAR_LINE(1.382)
#define STAR_FEET STAR_LINE(1.80908)

// What a side moves outwards in one line, in 256ths of a pixel.
#define TAN_18 0x53
#define TAN_54 0x160

static inline s32 clampLeft(s32 left)
{
    if (left < 0)
        left = 0;
    if (left > HALF_WIDTH - 1)
        left = HALF_WIDTH - 1;
    return left;
}

static inline s32 leftBorder(s32 halfWidth)
{
    return (HALF_WIDTH * 0x100 - halfWidth) / 0x100;
}

static inline void openLine(LineWindows& line, s32 halfWidth)
{
    line.left1 = clampLeft(leftBorder(halfWidth));
    line.right0 = GX_LCD_WIDTH - line.left1;
}

void ShapeFader::drawStar()
{
    s32 buffer = shownLineWindows == 0;
    LineWindows* lines = lineWindows[buffer];
    s32 i = 0;
    MIi_CpuClear32(LINE_WINDOWS_CLOSED, lines, sizeof(lineWindows[0]));
    if (size > 0) {
        s32 y = (s32)(((s64)-HALF_HEIGHT << 32) / size) + STAR_LINE(1);
        s32 step = (1LL << 32) / size;
        while (y < 0 && i < GX_LCD_HEIGHT) {
            y += step;
            i++;
        }

        s32 halfWidth = (s64)size * ((s64)y * 0x532D) / (1LL << 40);            // tan(18 degrees), 16 binary places
        for (; y < STAR_ARMS && i < GX_LCD_HEIGHT; i++) {
            halfWidth += TAN_18;
            openLine(lines[i], halfWidth);
            y += step;
        }

        halfWidth = (s64)size * 0xF37292C / (1LL << 32);                        // sin(72 degrees), 28 places
        for (; y < STAR_WAIST && i < GX_LCD_HEIGHT; i++) {
            halfWidth -= TAN_54;
            openLine(lines[i], halfWidth);
            y += step;
        }
        for (; y < STAR_CROTCH && i < GX_LCD_HEIGHT; i++) {
            halfWidth += TAN_18;
            openLine(lines[i], halfWidth);
            y += step;
        }

        s32 gap = 0;                                                            // half of what is between the legs
        for (; y < STAR_FEET && i < GX_LCD_HEIGHT; i++) {
            halfWidth += TAN_18;
            gap += TAN_54;
            s32 outer = clampLeft(leftBorder(halfWidth));
            s32 inner = leftBorder(gap);
            if (inner < outer)
                inner = outer;
            if (inner > HALF_WIDTH - 1)
                inner = HALF_WIDTH - 1;
            lines[i].left1 = outer;
            lines[i].right1 = inner;
            lines[i].left0 = GX_LCD_WIDTH - lines[i].right1;
            lines[i].right0 = GX_LCD_WIDTH - lines[i].left1;
            y += step;
        }
    }
    Game::flushDataCache(lineWindows, sizeof(lineWindows));
    readyLineWindows = buffer;
}

void ShapeFader::draw()
{
    if (shape == CIRCLE)
        drawCircle();
    else
        drawStar();
}

static inline void setLineWindows(const LineWindows* line)
{
    MIi_CpuCopy32(line, (void*)&REG_WIN0H, sizeof(LineWindows));
    MIi_CpuCopy32(line, (void*)&REG_DB_WIN0H, sizeof(LineWindows));
}

void swapLineWindows()
{
    shownLineWindows = readyLineWindows;
    setLineWindows(&lineWindows[shownLineWindows][0]);
    lineWindowsSwapped = true;
}

// Prepares the next line.
void onLineInterrupt()
{
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
    s32 line = REG_VCOUNT + 1;
    if (line >= GX_LCD_HEIGHT) {
        if (!lineWindowsSwapped)
            swapLineWindows();
    } else if (REG_DISPSTAT & 2) {              // it is the horizontal blank
        setLineWindows(&lineWindows[shownLineWindows][line]);
        lineWindowsSwapped = false;
    }
}

void ShapeFader::update()
{
    if (shape == PLAIN) {
        ColorFader::update();
        return;
    }
    switch (state) {
    case OPENING:
        if (canFade()) {
            size += speed;
            speed += acceleration;
            if (size >= SIZE_OPEN) {
                size = SIZE_OPEN;
                interruptsOn = false;
                stop();
                state = OPEN;
                Net::unused828 = false;
            }
        }
        draw();
        break;
    case CLOSING:
        if (canFade()) {
            size += speed;
            speed += acceleration;
            if (size <= 0) {
                size = 0;
                interruptsOn = false;
                s32 brightness = shape == STAR ? 16 : -16;
                G2_SetBlendBrightness(ALL_PLANES, brightness);
                G2S_SetBlendBrightness(ALL_PLANES, brightness);
                stop();
                state = CLOSED;
                Net::unused828 = false;
            }
        }
        draw();
        break;
    }
}

void ShapeFader::startWindows()
{
    unkE = true;
    G2_SetWnd0InsidePlane(GX_PLANE_ALL, true);
    G2S_SetWnd0InsidePlane(GX_PLANE_ALL, true);
    G2_SetWnd1InsidePlane(GX_PLANE_ALL, true);
    G2S_SetWnd1InsidePlane(GX_PLANE_ALL, true);
    G2_SetWndOutsidePlane(GX_PLANE_NONE, false);
    G2S_SetWndOutsidePlane(GX_PLANE_NONE, false);
    GX_SetVisibleWnd(GX_WND_W0 | GX_WND_W1);
    GXS_SetVisibleWnd(noSubScreenWindows ? 0 : GX_WND_W0 | GX_WND_W1);

    shownLineWindows = 0;
    readyLineWindows = 0;
    draw();
    shownLineWindows = 1;
    readyLineWindows = 1;
    lineWindowsSwapped = false;
    draw();

    // The end of a fade to black or white
    if ((GX_REG16(REG_BLDCNT) & 0x80) == 0x80)
        G2_BlendNone();
    if ((GX_REG16(REG_DB_BLDCNT) & 0x80) == 0x80)
        G2S_BlendNone();
}

static inline s32 getFrames(s32 shape)
{
    return shape == ShapeFader::STAR ? STAR_FRAMES : CIRCLE_FRAMES;
}

static inline void loadBackdrop(const u16* color)
{
    Game::flushDataCache(color, sizeof(u16));
    GX_LoadBGPltt(color, 0, sizeof(u16));
    GXS_LoadBGPltt(color, 0, sizeof(u16));
}

static inline void startLineInterrupts()
{
    BOOL enabled = REG_IME;
    REG_IME = 0;
    OS_SetIrqFunction(OS_IE_H_BLANK, onLineInterrupt);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(true);
    if (enabled)
        REG_IME = 1;
}

bool ShapeFader::fadeOut(s32 frames, s32 unused)
{
    if (state == IDLE || state == OPEN) {
        if (shape == PLAIN)
            return BlackFader::fadeOut(frames, unused);
        if (frames == 0) {
            speed = -SIZE_OPEN;
            acceleration = 0;
        } else {                                // from twice the speed down to nothing
            s32 length = getFrames(shape);
            speed = -SIZE_OPEN / length;
            acceleration = -speed * 2 / length;
            speed *= 2;
        }
        loadBackdrop(shape == CIRCLE ? &circleOutBackdrop : &starOutBackdrop);
        size = SIZE_OPEN;
        G2_SetWnd0Position(0, 0, HALF_WIDTH - 1, GX_LCD_HEIGHT);
        G2S_SetWnd0Position(0, 0, HALF_WIDTH - 1, GX_LCD_HEIGHT);
        G2_SetWnd1Position(HALF_WIDTH, 0, GX_LCD_WIDTH - 1, GX_LCD_HEIGHT);
        G2S_SetWnd1Position(HALF_WIDTH, 0, GX_LCD_WIDTH - 1, GX_LCD_HEIGHT);
        state = CLOSING;
        startWindows();
        startLineInterrupts();
        interruptsOn = true;
        Net::unused828 = true;
        return false;
    }
    if (state == CLOSED)
        return true;
    state = CLOSING;
    Net::unused828 = true;
    return false;
}

bool ShapeFader::fadeIn(s32 frames, s32 unused)
{
    if (shape == PLAIN)
        return BlackFader::fadeIn(frames, unused);
    if (state == IDLE || state == CLOSED) {
        if (frames == 0) {
            speed = SIZE_OPEN;
            acceleration = 0;
        } else {                                // from nothing to twice the speed
            s32 length = getFrames(shape);
            speed = SIZE_OPEN / length;
            acceleration = speed * 2 / length;
            speed = 0;
        }
        loadBackdrop(shape == CIRCLE ? &circleInBackdrop : &starInBackdrop);
        size = 0;
        G2_SetWnd0Position(HALF_WIDTH - 1, 0, HALF_WIDTH - 1, GX_LCD_HEIGHT);
        G2S_SetWnd0Position(HALF_WIDTH - 1, 0, HALF_WIDTH - 1, GX_LCD_HEIGHT);
        G2_SetWnd1Position(HALF_WIDTH, 0, HALF_WIDTH, GX_LCD_HEIGHT);
        G2S_SetWnd1Position(HALF_WIDTH, 0, HALF_WIDTH, GX_LCD_HEIGHT);
        state = OPENING;
        startWindows();
        startLineInterrupts();
        interruptsOn = true;
        Net::unused828 = true;
        return false;
    }
    if (state == OPEN)
        return true;
    state = OPENING;
    Net::unused828 = true;
    return false;
}

void ShapeFader::stop()
{
    BOOL enabled = REG_IME;
    REG_IME = 0;
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(false);
    OS_SetIrqFunction(OS_IE_H_BLANK, NULL);
    if (enabled)
        REG_IME = 1;
    GX_SetVisibleWnd(0);
    GXS_SetVisibleWnd(0);
    if (shapePending) {
        shape = nextShape;
        shapePending = false;
    }
}

ShapeFader::~ShapeFader()
{
    if (interruptsOn)
        stop();
}

ShapeFader::ShapeFader()
{
    darkness = 0;
    reset();
}

}
