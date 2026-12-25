// ov128
#include "Minigame/Games/MariosSlides.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FIRST_SLIDE_X 32
#define LAST_SLIDE_X 224
#define SLIDE_DISTANCE 64
#define START_Y -212                            // where the Marios come from
#define BOTTOM_Y 152

#define MAX_POINTS 9999
#define MAX_SPEED 100
#define SPEED_UP 5
#define END_FRAMES 60

#define ARROW_WIDTH 16                          // the arrows at the edges of the lower screen
#define ARROW_TOP 64
#define ARROW_BOTTOM 128
#define ARROW_DELAY 5

static inline bool isSlide(s32 x)
{
    return x == 32 || x == 96 || x == 160 || x == 224;
}

static inline s32 getRow(s32 y)
{
    return y - MariosSlides::TOP;
}

bool MariosSlides::isUnk2Set()
{
    return (u8)settings == 1;
}

void MariosSlides::onDisplaySetup()
{
}

void MariosSlides::placeGoals(s32 stars)
{
    if (stars > SLIDE_COUNT)
        stars = SLIDE_COUNT;
    for (s32 i = 0; i < stars; i++)
        goals[i] = STAR;
    for (s32 i = stars; i < SLIDE_COUNT; i++)
        goals[i] = PLANT;
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        s32 other = getRandomBelow(SLIDE_COUNT);
        s32 goal = goals[i];
        goals[i] = goals[other];
        goals[other] = goal;
    }
}

void MariosSlides::clearDraft()
{
    for (s32 x = 0; x < WIDTH; x++) {
        for (s32 row = 0; row < HEIGHT; row++) {
            if (draft[x][row] != NO_LINE)
                draft[x][row] = NO_LINE;
        }
    }
    restoreScreens();
    startFound = false;
}

inline bool MariosSlides::isOccupied(s32 x, s32 y) const
{
    return lines[x][getRow(y)] >= LOWER_LINE;
}

void MariosSlides::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    if (checksLine == true) {
        if (isOccupied(x, y))
            blocked = true;
        // A slanting step mustn't slip through a slanting line.
        if ((x == lastDot.x - 1 || x == lastDot.x + 1) && (y == lastDot.y - 1 || y == lastDot.y + 1)) {
            if (isOccupied(lastDot.x, y) || isOccupied(x, lastDot.y))
                blocked = true;
        }
        lastDot.x = x;
        lastDot.y = y;
        return;
    }
    if (drawsLine == true) {
        GameScene::drawDot(x, y, color, 4);
        if (x >= 0 && x < WIDTH && y >= TOP && y < TOP + HEIGHT)
            lines[x][getRow(y)] = lineNumber;
        return;
    }
    if (endFound == true) {
        GameScene::drawDot(x, y, color, 2);
        return;
    }

    s32 row = getRow(y);
    bool inside = x >= 0 && x < WIDTH && row >= 0 && row < HEIGHT;
    if (drawsBoard) {
        GameScene::drawDot(x, y, color, 4);
        if (inside)
            lines[x][row] = lineNumber;
    } else if (!inside) {
        GameScene::drawDot(x, y, color, 4);
        return;
    } else if (isSlide(x)) {
        if (!startFound) {
            startFound = true;
            lineStart.x = x;
            lineStart.y = y;
            lineEnd.x = x;
            lineEnd.y = y;
        } else if (!endFound) {
            if (x == lineStart.x) {
                lineEnd.y = y;
            } else {
                endFound = true;
                lineEnd.x = x;
                lineEnd.y = y;
            }
        }
        return;
    } else if (!startFound) {
        GameScene::drawDot(x, y, color, 2);
        return;
    } else if ((draft[x][row] != NO_LINE && draft[x][row] != lineNumber) ||
               (lines[x][row] != NO_LINE && lines[x][row] != lineNumber)) {
        startFound = false;                     // there is another line: this one gets rejected
        endFound = true;
        return;
    }
    // The slides begin above the first row: then this writes before it. The draft is cleared after that.
    GameScene::drawDot(x, y, color, 2);
    draft[x][row] = lineNumber;
}

void MariosSlides::updateArrows()
{
    if (Touch::isPressed(Touch::consoles[Touch::localConsoleID])) {
        touchesArrow = false;
        arrowFrames = 0;
    }
    const Touch::State& stylus = Touch::consoles[Touch::localConsoleID];
    if (!stylus.down) {
        hurries = false;
        arrowFrames = 0;
        return;
    }
    if ((stylus.x < ARROW_WIDTH || stylus.x >= WIDTH - ARROW_WIDTH) && stylus.y >= ARROW_TOP && stylus.y < ARROW_BOTTOM) {
        if (arrowFrames < ARROW_DELAY) {
            arrowFrames++;
            hurries = false;
        } else {
            hurries = true;
        }
        touchesArrow = true;
        return;
    }
    hurries = false;
    touchesArrow = false;
    arrowFrames = 0;
}

inline void MariosSlides::rejectLine()
{
    if (!touchesArrow && !unk36E1)
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
    clearDraft();
    lineStart.x = -1;
    lineStart.y = -1;
    lineEnd.x = -1;
    lineEnd.y = -1;
}

// 0 <= from < to, both not included.
static inline bool isWithin(s32 x, s32 from, s32 to)
{
    return x > from && x < to;
}

// The stylus is off the screen: a line that nearly goes from one slide to the next is good enough.
inline void MariosSlides::findLine(s32 lastX, s32 lastY)
{
    if (touchStart.x == -1 || touchStart.y == -1 || lastX == -1 || lastY == -1)
        return;
    if (!startFound) {
        if (MATH_ABS(lastX - touchStart.x) < 16 && MATH_ABS(lastY - touchStart.y) < 16)
            return;
        for (s32 left = FIRST_SLIDE_X; left < LAST_SLIDE_X; left += SLIDE_DISTANCE) {
            s32 middle = left + SLIDE_DISTANCE / 2;
            s32 right = left + SLIDE_DISTANCE;
            if (isWithin(lastX, left, middle) && isWithin(touchStart.x, middle, right)) {
                lineStart.x = right;
                lineStart.y = touchStart.y;
                lineEnd.x = left;
                lineEnd.y = touch.y;
            } else if (isWithin(lastX, middle, right) && isWithin(touchStart.x, left, middle)) {
                lineStart.x = left;
                lineStart.y = touchStart.y;
                lineEnd.x = right;
                lineEnd.y = touch.y;
            }
        }
        if (lineStart.x >= 0 && lineEnd.x >= 0 && !isBlocked(Vec2(lineStart.x, lineStart.y), Vec2(lineEnd.x, lineEnd.y))) {
            startFound = true;
            endFound = true;
        }
    } else if (!endFound) {
        s32 fromLast = lastX - lineStart.x;
        s32 fromFirst = touchStart.x - lineStart.x;
        if (MATH_ABS(fromLast) >= MATH_ABS(fromFirst)) {
            if (MATH_ABS(fromLast) >= SLIDE_DISTANCE / 2) {
                lineEnd.x = lastX < lineStart.x ? lineStart.x - SLIDE_DISTANCE : lineStart.x + SLIDE_DISTANCE;
                lineStart.y = lineEnd.y;
                lineEnd.y = touch.y;
            }
        } else if (MATH_ABS(fromFirst) >= SLIDE_DISTANCE / 2) {
            lineEnd.x = touchStart.x < lineStart.x ? lineStart.x - SLIDE_DISTANCE : lineStart.x + SLIDE_DISTANCE;
            lineEnd.y = touchStart.y;
        }
        if (lineStart.x >= 0 && lineEnd.x >= 0 && !isBlocked(Vec2(lineStart.x, lineStart.y), Vec2(lineEnd.x, lineEnd.y)))
            endFound = true;
    }
}

// Draws the new line for good; false when it is rejected.
inline bool MariosSlides::addLine()
{
    if (!startFound || !endFound) {
        rejectLine();
        return false;
    }
    if (lineEnd.x == lineStart.x) {             // back to the same slide
        restoreScreens();
        clearDots(draft);
        return true;
    }

    Vec2 from(lineStart.x, lineStart.y);
    Vec2 to(lineEnd.x, lineEnd.y);
    s32 way = from.x < to.x ? 1 : -1;
    from.x += 2 * way;                          // not on the slides
    to.x -= 2 * way;
    if (isBlocked(Vec2(from.x, from.y), Vec2(to.x, to.y)) == true) {
        rejectLine();
        return false;
    }
    // Another line mustn't begin at the same place on the other side of a slide.
    if (lines[lineEnd.x + way][getRow(lineEnd.y)] != NO_LINE || lines[lineStart.x - way][getRow(lineStart.y)] != NO_LINE) {
        rejectLine();
        return false;
    }
    clearDraft();
    drawsLine = true;
    drawLine(from.x, from.y, to.x, to.y, lineColor, 1);
    drawLine(from.x - way, from.y, from.x - way, from.y, lineColor, 1);
    drawLine(to.x + way, to.y, to.x + way, to.y, lineColor, 1);
    drawsLine = false;
    saveScreens();
    lineNumber++;
    Sound::playGameSFX(Sound::SFX_MGT_AMIDA_LINE);
    return true;
}

void MariosSlides::updateLine()
{
    if (lineNumber >= LAST_LINE || unk36E1 == true)
        return;
    const Touch::State& stylus = Touch::consoles[Touch::localConsoleID];
    s32 lastX = touch.x;
    s32 lastY = touch.y;
    if (stylus.down) {
        s32 x = stylus.x;
        s32 y = stylus.y;
        if (x < 0 || x >= WIDTH || y < 0 || y >= bottom || touchesArrow)
            return;
        touch.x = x;
        touch.y = y;
        if (touchStart.x == -1 || touchStart.y == -1) {
            touchStart.x = x;
            touchStart.y = y;
            Sound::playSFXAt(Sound::SFX_MGT_AMIDA_DRAW, touchStart.x << 12);
        }
        if (lastX == -1 && lastY == -1)
            return;
        if (lastX == touch.x && lastY == touch.y) {
            rests = true;
            return;
        }
        drawLine(lastX, lastY, touch.x, touch.y, lineColor, 1);
        s32 sound = rests == true ? Sound::SFX_MGT_AMIDA_DRAW_LV_1 : Sound::SFX_MGT_AMIDA_DRAW_LV;
        drawSound = Sound::runSound(drawSound, Sound::SFX_ARCHIVE, sound, Sound::SET_PAN, 0, 0,
                                    Sound::getPan(touch.x << 12), 0);
        return;
    }
    if (stylus.changed) {
        findLine(lastX, lastY);
        if (!addLine())
            return;
    }
    touch.x = -1;
    touch.y = -1;
    touchStart.x = -1;
    touchStart.y = -1;
    startFound = false;
    endFound = false;
    rests = false;
}

u8 MariosSlides::isBlocked(Vec2 from, Vec2 to)
{
    blocked = false;
    checksLine = true;
    lastDot.x = from.x;
    lastDot.y = from.y;
    drawLine(from.x, from.y, to.x, to.y, lineColor, 1);
    checksLine = false;
    return blocked;
}

// ---------------------------------------------------------------- the Marios' ways

// The lower, the higher it sounds.
inline s32 MariosSlides::getPitch(s32 mario) const
{
    return (marios[mario].y - START_Y) * 500 / (bottom - START_Y);
}

bool MariosSlides::step(s32 mario, s32 direction)
{
    s32 x = marios[mario].x;
    s32 row = getRow(marios[mario].y);
    switch (direction) {
    case UP_LEFT:
        x--;
        row--;
        break;
    case UP:
        row--;
        break;
    case UP_RIGHT:
        x++;
        row--;
        break;
    case LEFT:
        x--;
        break;
    case RIGHT:
        x++;
        break;
    case DOWN_LEFT:
        x--;
        row++;
        break;
    case DOWN:
        row++;
        break;
    case DOWN_RIGHT:
        x++;
        row++;
        break;
    default:
        return false;
    }
    if (marioLines[mario] >= FIRST_LINE) {
        if (lines[x][row] != marioLines[mario])
            return false;
        directions[mario] = direction;
        marios[mario].x = x;
        marios[mario].y = row + TOP;
        return true;
    }
    if (lines[x][row] < FIRST_LINE)
        return false;
    directions[mario] = direction;              // off a slide
    marioLines[mario] = lines[x][row];
    marios[mario].x = x;
    marios[mario].y = row + TOP;
    Sound::playSFX(Sound::SFX_MGS_TURN1, Sound::SET_PITCH | Sound::SET_PAN, 0, getPitch(mario),
                   Sound::getPan(marios[mario].x << 12));
    return true;
}

// Back onto a slide.
inline void MariosSlides::leaveLine(s32 mario, s32 way, s32 pitch)
{
    marios[mario].x += way;
    directions[mario] = DOWN;
    marioLines[mario] = SLIDE;
    Sound::playSFX(Sound::SFX_MGS_TURN2, Sound::SET_PITCH | Sound::SET_PAN, 0, pitch,
                   Sound::getPan(marios[mario].x << 12));
}

inline void MariosSlides::follow(s32 mario, s32 way1, s32 way2, s32 way3, s32 way4, s32 way5, s32 back)
{
    if (!step(mario, way1) && !step(mario, way2) && !step(mario, way3) && !step(mario, way4) && !step(mario, way5))
        directions[mario] = back;
}

// All Marios have come to a star.
inline void MariosSlides::finishRound()
{
    rounds++;
    points++;
    if (points > MAX_POINTS)
        points = MAX_POINTS;
    switch (levels[level].speedUp) {
    case 1:
        if (rounds % 2 == 0)
            speed += SPEED_UP;
        break;
    case 2:
        speed += SPEED_UP;
        break;
    }
    if (speed > MAX_SPEED)
        speed = MAX_SPEED;
    if (rounds >= ROUNDS_PER_LEVEL) {
        endTimer = END_FRAMES;
        state = ENDING;
        won = true;
    } else {
        state = NEXT_ROUND;
    }
}

void MariosSlides::moveMarios()
{
    for (s32 i = 0; i < marioCount; i++) {
        if (delays[i] > 0)
            delays[i]--;
    }
    for (s32 i = 0; i < marioCount; i++) {
        if (delays[i] > 0)
            continue;
        if (marios[i].y > bottom) {
            if (arrived[i] == true)
                continue;
            bool star = false;
            for (s32 column = 0; column < SLIDE_COUNT; column++) {
                if (marios[i].x != column * SLIDE_DISTANCE + FIRST_SLIDE_X)
                    continue;
                if (goals[column] == STAR)
                    star = true;
                else
                    eaten[column] = true;
            }
            if (!star) {
                Sound::playSFXAt(Sound::SFX_MGT_AMIDA_NG, marios[i].x << 12);
                endTimer = END_FRAMES;
                state = ENDING;
                lost = true;
                return;
            }
            Sound::playSFXAt(Sound::SFX_MGT_AMIDA_OK, marios[i].x << 12);
            Sound::playSFXAt(Sound::SFX_MGS_MVJOY6, marios[i].x << 12);
            arrived[i] = true;
            if (++arrivedCount < marioCount)
                continue;
            finishRound();
            return;
        }
        if (marios[i].y < TOP || marios[i].y >= BOTTOM_Y) {
            marios[i].y++;
            continue;
        }
        if (marioLines[i] <= SLIDE) {
            marios[i].y++;
            if (!step(i, LEFT))
                step(i, RIGHT);
            continue;
        }

        s32 pitch = getPitch(i);
        switch (directions[i]) {
        case UP_LEFT:
            if (isSlide(marios[i].x - 1))
                leaveLine(i, -1, pitch);
            else
                follow(i, UP_LEFT, UP, LEFT, DOWN_LEFT, UP_RIGHT, DOWN_RIGHT);
            break;
        case UP:
            follow(i, UP, UP_LEFT, UP_RIGHT, LEFT, RIGHT, DOWN);
            break;
        case UP_RIGHT:
            if (isSlide(marios[i].x + 1))
                leaveLine(i, 1, pitch);
            else
                follow(i, UP_RIGHT, UP, RIGHT, UP_LEFT, DOWN_RIGHT, DOWN_LEFT);
            break;
        case LEFT:
            if (isSlide(marios[i].x - 1))
                leaveLine(i, -1, pitch);
            else
                follow(i, LEFT, UP_LEFT, DOWN_LEFT, UP, DOWN, RIGHT);
            break;
        case RIGHT:
            if (isSlide(marios[i].x + 1))
                leaveLine(i, 1, pitch);
            else
                follow(i, RIGHT, UP_RIGHT, DOWN_RIGHT, UP, DOWN, LEFT);
            break;
        case DOWN_LEFT:
            if (isSlide(marios[i].x - 1))
                leaveLine(i, -1, pitch);
            else
                follow(i, DOWN_LEFT, DOWN, LEFT, UP_LEFT, DOWN_RIGHT, UP_RIGHT);
            break;
        case DOWN:
            follow(i, DOWN, DOWN_LEFT, DOWN_RIGHT, LEFT, RIGHT, UP);
            break;
        case DOWN_RIGHT:
            if (isSlide(marios[i].x + 1))
                leaveLine(i, 1, pitch);
            else
                follow(i, DOWN_RIGHT, DOWN, RIGHT, DOWN_LEFT, UP_RIGHT, UP_LEFT);
            break;
        }
    }
}

}
