// ov129
#include "Minigame/Games/VersusMariosSlides.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define SPRITE_TILE_FILE 0xE200
#define SPRITE_PALETTE_FILE 0xE201
#define BG_SCREEN_FILE_SUB 0xE202
#define BG_TILE_FILE 0xE203
#define BG_PALETTE_FILE 0xE204
#define BG_SCREEN_FILE 0xE205

#define FIRST_SLIDE_X 32
#define LAST_SLIDE_X 224
#define SLIDE_DISTANCE 64
#define SLIDES_BOTTOM (SLIDES_TOP + SLIDES_HEIGHT)
#define MIDDLE_Y (SLIDES_TOP + SLIDES_HEIGHT / 2)

#define START_ABOVE (SLIDES_TOP - 28)           // where the Marios come from
#define START_BELOW (SLIDES_BOTTOM + 28)

#define PROGRESS_PER_PIXEL 32
#define HURRY_SPEED 200                         // also the most that a Mario gets by himself
#define SPEED_UP 3                              // for each star

#define ARROW_WIDTH 16                          // the arrows at the edges of the lower screen
#define ARROW_TOP 64
#define ARROW_BOTTOM 128
#define ARROW_DELAY 5

#define DOTS_SIZE (SLIDES_WIDTH * SLIDES_HEIGHT)        // of the drawing on both screens, one byte each
#define DRAWING_SIZE 0x6000                     // the tiles of one screen's
#define SAVED_DRAWING 0xC000                    // where the copies without the drafts are
#define SAVED_DRAWING_SUB 0x6000

#define END_FRAMES 60
#define PLANT_LAST_FRAME 12

const u32 VersusMariosSlides::archives[] = { 0x22, 0x2F };
const u32 VersusMariosSlides::archives2[] = { 0x22, 0x2F };
GameProfile versusMariosSlides2Profile = {
    VersusMariosSlides::create, SCENE_VS_MARIOS_SLIDES_2, SCENE_VS_MARIOS_SLIDES_2, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_CASINOM3, VersusMariosSlides::archives
};
GameProfile versusMariosSlidesProfile = {
    VersusMariosSlides::create2, SCENE_VS_MARIOS_SLIDES, SCENE_VS_MARIOS_SLIDES, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_CASINOM3, VersusMariosSlides::archives2
};

static GXOamAttr uprightPlant0[] = {
    SPRITE(-17, -32, SPRITE_32X32, 0, 3),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 90, 2)
};

static GXOamAttr uprightPlant1[] = {
    SPRITE(-21, -32, SPRITE_32X32, 4, 3),
    SPRITE(11, -32, SPRITE_8X32, 8, 3),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 90, 2)
};

static GXOamAttr uprightPlant2[] = {
    SPRITE(-21, -32, SPRITE_32X32, 9, 3),
    SPRITE(11, -32, SPRITE_8X32, 13, 3),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 90, 2)
};

static GXOamAttr uprightPlant3[] = {
    SPRITE(-20, -32, SPRITE_32X32, 14, 3),
    SPRITE(12, -32, SPRITE_8X32, 18, 3),
    LAST_SPRITE(-16, 0, SPRITE_32X16, 90, 2)
};

// A Piranha Plant that opens and closes its mouth, at the lower end of a slide.
static GXOamAttr* uprightPlantPictures[4] = { uprightPlant0, uprightPlant1, uprightPlant2, uprightPlant3 };

static GXOamAttr hangingPlant0[] = {
    SPRITE(-17, -16, SPRITE_32X32 | SPRITE_FLIP_V, 0, 3),
    LAST_SPRITE(-16, -32, SPRITE_32X16 | SPRITE_FLIP_V, 90, 2)
};

static GXOamAttr hangingPlant1[] = {
    SPRITE(-21, -16, SPRITE_32X32 | SPRITE_FLIP_V, 4, 3),
    SPRITE(11, -16, SPRITE_8X32 | SPRITE_FLIP_V, 8, 3),
    LAST_SPRITE(-16, -32, SPRITE_32X16 | SPRITE_FLIP_V, 90, 2)
};

static GXOamAttr hangingPlant2[] = {
    SPRITE(-21, -16, SPRITE_32X32 | SPRITE_FLIP_V, 9, 3),
    SPRITE(11, -16, SPRITE_8X32 | SPRITE_FLIP_V, 13, 3),
    LAST_SPRITE(-16, -32, SPRITE_32X16 | SPRITE_FLIP_V, 90, 2)
};

static GXOamAttr hangingPlant3[] = {
    SPRITE(-20, -16, SPRITE_32X32 | SPRITE_FLIP_V, 14, 3),
    SPRITE(12, -16, SPRITE_8X32 | SPRITE_FLIP_V, 18, 3),
    LAST_SPRITE(-16, -32, SPRITE_32X16 | SPRITE_FLIP_V, 90, 2)
};

// The same at the upper end.
static GXOamAttr* hangingPlantPictures[4] = { hangingPlant0, hangingPlant1, hangingPlant2, hangingPlant3 };

static inline bool isSlide(s32 x)
{
    return x == 32 || x == 96 || x == 160 || x == 224;
}

static inline s32 getRow(s32 y)
{
    return y - SLIDES_TOP;
}

void VersusMariosSlides::unkFunction80()
{
}

bool VersusMariosSlides::isSetting1()
{
    return (u8)settings == 1;
}

void VersusMariosSlides::shuffleGoals(s32 side, s32 column)
{
    if (marioCount == 2) {
        // This star and one of the two plants change places.
        s32 plants = 0;
        s32 number = getSharedRandomBelow(2) + 1;
        s32 other;
        for (other = 0; other < SLIDE_COUNT; other++) {
            if (goals[other][side] == PLANT && ++plants >= number)
                break;
        }
        s32 goal = goals[column][side];
        goals[column][side] = goals[other][side];
        goals[other][side] = goal;
        return;
    }
    s32 oldGoals[SLIDE_COUNT];
    for (s32 i = 0; i < SLIDE_COUNT; i++)
        oldGoals[i] = goals[i][side];
    bool changed = false;
    while (!changed) {
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            s32 other = getSharedRandomBelow(SLIDE_COUNT);
            s32 goal = goals[i][side];
            goals[i][side] = goals[other][side];
            goals[other][side] = goal;
        }
        for (s32 i = 0; i < SLIDE_COUNT && !changed; i++)
            changed = oldGoals[i] != goals[i][side];
    }
}

s32 VersusMariosSlides::findColumn(s32 x)
{
    switch (x) {
    case 32:
        return 0;
    case 96:
        return 1;
    case 160:
        return 2;
    case 224:
        return 3;
    default:
        return -1;
    }
}

void VersusMariosSlides::placeGoals(s32 stars)
{
    s32 side = 0;
    while (side < 2) {
        if (stars > SLIDE_COUNT)
            stars = SLIDE_COUNT;
        for (s32 i = 0; i < stars; i++)
            goals[i][side] = STAR;
        for (s32 i = stars; i < SLIDE_COUNT; i++)
            goals[i][side] = PLANT;
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            s32 other = getSharedRandomBelow(SLIDE_COUNT);
            s32 goal = goals[i][side];
            goals[i][side] = goals[other][side];
            goals[other][side] = goal;
        }
        if (side == LOWER) {
            side++;
            continue;
        }
        // Not the same as on the other side.
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            if (goals[i][LOWER] != goals[i][UPPER]) {
                side++;
                break;
            }
        }
    }
}

void VersusMariosSlides::clearDraft()
{
    s32 firstRow = sides[player] == UPPER ? 0 : SLIDES_HEIGHT / 2;
    for (s32 x = 0; x < SLIDES_WIDTH; x++) {
        for (s32 row = firstRow; row < firstRow + SLIDES_HEIGHT / 2; row++) {
            if (drafts[x][row] != NO_LINE)
                drafts[x][row] = NO_LINE;
        }
    }
    restoreScreen();
    startFound[player] = false;
}

inline void VersusMariosSlides::drawShownDot(s32 x, s32 y, s32 color, s32 size)
{
    if (sides[Net::localAid] == UPPER)
        GameScene::drawDot(SLIDES_WIDTH - 1 - x, 2 * MIDDLE_Y - y, color, size);
    else
        GameScene::drawDot(x, y, color, size);
}

inline void VersusMariosSlides::blockAt(s32 x, s32 row)
{
    if (lines[x][row] >= FIRST_LINE)
        blocked = true;
}

void VersusMariosSlides::drawDot(s32 x, s32 y, s32 color, s32 size)
{
    s32 row = getRow(y);
    if (checksLine) {
        blockAt(x, row);
        // A slanting step mustn't slip through a slanting line.
        if (x == lastDot.x - 1 && y == lastDot.y - 1) {
            if (lines[x + 1][row] >= FIRST_LINE || lines[x][row + 1] >= FIRST_LINE)
                blocked = true;
        } else if (x == lastDot.x + 1 && y == lastDot.y - 1) {
            if (lines[x - 1][row] >= FIRST_LINE || lines[x][row + 1] >= FIRST_LINE)
                blocked = true;
        } else if (x == lastDot.x - 1 && y == lastDot.y + 1) {
            if (lines[x + 1][row] >= FIRST_LINE || lines[x][row - 1] >= FIRST_LINE)
                blocked = true;
        } else if (x == lastDot.x + 1 && y == lastDot.y + 1) {
            if (lines[x - 1][row] >= FIRST_LINE || lines[x][row - 1] >= FIRST_LINE)
                blocked = true;
        }
        lastDot.x = x;
        lastDot.y = y;
        return;
    }
    if (drawsLine) {
        drawShownDot(x, y, color, 4);
        if (x >= 0 && x < SLIDES_WIDTH && y >= SLIDES_TOP && y < SLIDES_BOTTOM)
            lines[x][row] = lineNumber;
        return;
    }
    if (endFound[player]) {
        drawShownDot(x, y, color, 2);
        return;
    }

    bool inside = x >= 0 && x < SLIDES_WIDTH && row >= 0 && row < SLIDES_HEIGHT;
    if (drawsBoard) {
        drawShownDot(x, y, color, 4);
        if (inside)
            lines[x][row] = lineNumber;
    } else if (!inside) {
        drawShownDot(x, y, color, 4);
        return;
    } else if (isSlide(x)) {
        if (!startFound[player]) {
            startFound[player] = true;
            lineStarts[player].x = x;
            lineStarts[player].y = y;
            lineEnds[player].x = x;
            lineEnds[player].y = y;
        } else if (!endFound[player]) {
            if (x == lineStarts[player].x) {
                lineEnds[player].y = y;
            } else {
                endFound[player] = true;
                lineEnds[player].x = x;
                lineEnds[player].y = y;
            }
        }
        return;
    } else if (!startFound[player]) {
        drawShownDot(x, y, color, 2);
        return;
    } else if ((drafts[x][row] != NO_LINE && drafts[x][row] != lineNumber) ||
               (lines[x][row] != NO_LINE && lines[x][row] != lineNumber)) {
        startFound[player] = false;             // there is another line: this one gets rejected
        endFound[player] = true;
        return;
    }
    drawShownDot(x, y, color, 2);
    drafts[x][row] = lineNumber;
}

void VersusMariosSlides::updateArrows()
{
    for (s32 i = 0; i < SLIDE_COUNT; i++)
        hurries[i] = false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        const Touch::State& touch = Touch::consoles[i];
        if (Touch::isPressed(touch)) {
            touchesArrow[i] = false;
            arrowFrames[i] = 0;
        }
        if (!touch.down) {
            arrowFrames[i] = 0;
            continue;
        }
        bool onArrow = (touch.x < ARROW_WIDTH || touch.x >= SLIDES_WIDTH - ARROW_WIDTH) && touch.y >= ARROW_TOP &&
                       touch.y < ARROW_BOTTOM;
        if (!onArrow) {
            touchesArrow[i] = false;
            arrowFrames[i] = 0;
            continue;
        }
        if (arrowFrames[i] < ARROW_DELAY) {
            arrowFrames[i]++;
        } else {
            for (s32 mario = 0; mario < SLIDE_COUNT; mario++) {
                if (sides[i] == (marios[mario].y < MIDDLE_Y ? UPPER : LOWER))
                    hurries[mario] = true;
            }
        }
        touchesArrow[i] = true;
    }
}

inline void VersusMariosSlides::rejectLine()
{
    if (!touchesArrow[player])
        Sound::playSFX(Sound::SFX_SYS_BUZZER);
    clearDraft();
    lineStarts[player].x = -1;
    lineStarts[player].y = -1;
    lineEnds[player].x = -1;
    lineEnds[player].y = -1;
}

// Between the two, neither of them included.
static inline bool isWithin(s32 x, s32 from, s32 to)
{
    return x > from && x < to;
}

// The stylus is off the screen; it was last at lastX and lastY. False: there is no new line.
inline bool VersusMariosSlides::finishLine(s32 lastX, s32 lastY)
{
    const Vec2& first = touchStarts[player];
    const Vec2& last = touches[player];
    Vec2& start = lineStarts[player];
    Vec2& end = lineEnds[player];

    // A line that nearly goes from one slide to the next is good enough.
    if (first.x != -1 && first.y != -1 && lastX != -1 && lastY != -1) {
        if (!startFound[player]) {
            if (MATH_ABS(lastX - first.x) >= 16 || MATH_ABS(lastY - first.y) >= 16) {
                for (s32 left = FIRST_SLIDE_X; left < LAST_SLIDE_X; left += SLIDE_DISTANCE) {
                    s32 middle = left + SLIDE_DISTANCE / 2;
                    s32 right = left + SLIDE_DISTANCE;
                    if (isWithin(lastX, left, middle) && isWithin(first.x, middle, right)) {
                        start.x = right;
                        start.y = first.y;
                        end.x = left;
                        end.y = last.y;
                    } else if (isWithin(lastX, middle, right) && isWithin(first.x, left, middle)) {
                        start.x = left;
                        start.y = first.y;
                        end.x = right;
                        end.y = last.y;
                    }
                }
                if (start.x >= 0 && end.x >= 0) {
                    Vec2 from(start.x, start.y);
                    Vec2 to(end.x, end.y);
                    if (!isBlocked(from, to)) {
                        startFound[player] = true;
                        endFound[player] = true;
                    }
                }
            }
        } else if (!endFound[player]) {
            s32 fromLast = lastX - start.x;
            s32 fromFirst = first.x - start.x;
            if (MATH_ABS(fromLast) >= MATH_ABS(fromFirst)) {
                if (MATH_ABS(fromLast) >= SLIDE_DISTANCE / 2) {
                    end.x = lastX < start.x ? start.x - SLIDE_DISTANCE : start.x + SLIDE_DISTANCE;
                    start.y = end.y;
                    end.y = last.y;
                }
            } else if (MATH_ABS(fromFirst) >= SLIDE_DISTANCE / 2) {
                end.x = first.x < start.x ? start.x - SLIDE_DISTANCE : start.x + SLIDE_DISTANCE;
                end.y = first.y;
            }
            if (start.x >= 0 && end.x >= 0) {
                Vec2 from(start.x, start.y);
                Vec2 to(end.x, end.y);
                if (!isBlocked(from, to))
                    endFound[player] = true;
            }
        }
    }

    if (!startFound[player] || !endFound[player]) {
        rejectLine();
        return false;
    }
    if (end.x == start.x) {                     // back to the same slide
        restoreScreen();
        for (s32 x = 0; x < SLIDES_WIDTH; x++) {
            for (s32 row = 0; row < SLIDES_HEIGHT; row++)
                drafts[x][row] = NO_LINE;
        }
        return true;
    }

    Vec2 from(start.x, start.y);
    Vec2 to(end.x, end.y);
    s32 way = from.x < to.x ? 1 : -1;
    from.x += 2 * way;                          // not on the slides
    to.x -= 2 * way;
    if (isBlocked(from, to)) {
        rejectLine();
        return false;
    }
    // Another line mustn't begin at the same place on the other side of a slide.
    if (lines[end.x + way][getRow(end.y)] != NO_LINE || lines[start.x - way][getRow(start.y)] != NO_LINE) {
        rejectLine();
        return false;
    }
    clearDraft();
    drawsLine = true;
    drawLine(from.x, from.y, to.x, to.y, lineColor, 1);
    drawLine(from.x - way, from.y, from.x - way, from.y, lineColor, 1);
    drawLine(to.x + way, to.y, to.x + way, to.y, lineColor, 1);
    drawsLine = false;
    saveScreen();
    lineNumber++;
    Sound::playGameSFX(Sound::SFX_MGT_AMIDA_LINE);
    return true;
}

void VersusMariosSlides::updateLines()
{
    if (lineNumber >= LAST_LINE)
        return;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        player = i;
        s32 lastX = touches[i].x;
        s32 lastY = touches[i].y;
        if (!Touch::consoles[i].down) {
            if (Touch::consoles[i].changed && !finishLine(lastX, lastY))
                return;
            touches[i].x = -1;
            touches[i].y = -1;
            touchStarts[i].x = -1;
            touchStarts[i].y = -1;
            startFound[i] = false;
            endFound[i] = false;
            rests[i] = false;
            continue;
        }
        s32 x = Touch::consoles[i].x;
        s32 y = Touch::consoles[i].y;
        if (sides[i] == UPPER) {
            x = SLIDES_WIDTH - 1 - x;
            y = 2 * MIDDLE_Y - y;
        }
        if (x < 0 || x >= SLIDES_WIDTH || y <= SLIDES_TOP || y >= SLIDES_BOTTOM || touchesArrow[i])
            continue;
        touches[i].x = x;
        touches[i].y = y;
        if (touchStarts[i].x == -1 || touchStarts[i].y == -1) {
            touchStarts[i].x = x;
            touchStarts[i].y = y;
            Sound::playSFXAt(Sound::SFX_MGT_AMIDA_DRAW, touchStarts[i].x << 12);
        }
        if (lastX == -1 && lastY == -1)
            continue;
        if (lastX == touches[i].x && lastY == touches[i].y) {
            rests[i] = true;
            continue;
        }
        drawLine(lastX, lastY, touches[i].x, touches[i].y, lineColor, 1);
        s32 sound = rests[i] ? Sound::SFX_MGT_AMIDA_DRAW_LV_1 : Sound::SFX_MGT_AMIDA_DRAW_LV;
        drawSound = Sound::runSound(drawSound, Sound::SFX_ARCHIVE, sound, Sound::SET_PAN, 0, 0,
                                    Sound::getPan(touches[i].x << 12), 0);
    }
}

bool VersusMariosSlides::isBlocked(const Vec2& from, const Vec2& to)
{
    blocked = false;
    checksLine = true;
    lastDot.x = from.x;
    lastDot.y = from.y;
    drawLine(from.x, from.y, to.x, to.y, lineColor, 1);
    checksLine = false;
    return blocked;
}

// The lower, the higher it sounds.
inline s32 VersusMariosSlides::getPitch(s32 mario) const
{
    return (marios[mario].y - START_ABOVE) * 500 / (bottom - START_ABOVE);
}

bool VersusMariosSlides::step(s32 mario, s32 direction)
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
    if (marioLines[mario] >= FIRST_LINE - 1) {
        if (lines[x][row] != marioLines[mario])
            return false;
        directions[mario] = direction;
        marios[mario].x = x;
        marios[mario].y = row + SLIDES_TOP;
        return true;
    }
    if (lines[x][row] < FIRST_LINE - 1)
        return false;
    directions[mario] = direction;              // off a slide
    marioLines[mario] = lines[x][row];
    marios[mario].x = x;
    marios[mario].y = row + SLIDES_TOP;
    Sound::playSFX(Sound::SFX_MGS_TURN1, Sound::SET_PITCH | Sound::SET_PAN, 0, getPitch(mario),
                   Sound::getPan(marios[mario].x << 12));
    return true;
}

inline void VersusMariosSlides::arrive(s32 mario, s32 side)
{
    bool star = false;
    s32 x = marios[mario].x;
    if (x % SLIDE_DISTANCE == FIRST_SLIDE_X) {
        s32 column = x / SLIDE_DISTANCE;
        if (goals[column][side] == STAR)
            star = true;
        else
            eaten[column][side] = true;
    }
    if (star) {
        Sound::playSFXAt(Sound::SFX_MGT_AMIDA_OK, marios[mario].x << 12);
        Sound::playSFXAt(Sound::SFX_MGS_MVJOY6, marios[mario].x << 12);
        goesUp[mario] = side == LOWER;
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            speeds[i] += SPEED_UP;
            if (speeds[i] > HURRY_SPEED)
                speeds[i] = HURRY_SPEED;
        }
        shuffleGoals(side, findColumn(marios[mario].x));
        return;
    }
    Sound::lowerMusic();
    Sound::playSFXAt(Sound::SFX_MGT_AMIDA_NG, marios[mario].x << 12);
    timer = END_FRAMES;
    state = ENDING;
    over = true;
    won = side == LOWER ? sides[Net::localAid] == UPPER : sides[Net::localAid] != UPPER;
}

inline void VersusMariosSlides::move(s32 mario)
{
    marios[mario].y += goesUp[mario] ? -1 : 1;
}

inline void VersusMariosSlides::enterSlide(s32 mario, s32 way, s32 direction, s32 pitch)
{
    marios[mario].x += way;
    directions[mario] = direction;
    marioLines[mario] = SLIDE;
    Sound::playSFX(Sound::SFX_MGS_TURN2, Sound::SET_PITCH | Sound::SET_PAN, 0, pitch,
                   Sound::getPan(marios[mario].x << 12));
}

inline void VersusMariosSlides::follow(s32 mario, s32 way1, s32 way2, s32 way3, s32 way4, s32 way5, s32 back)
{
    if (!step(mario, way1) && !step(mario, way2) && !step(mario, way3) && !step(mario, way4) && !step(mario, way5))
        directions[mario] = back;
}

void VersusMariosSlides::moveMario(s32 mario)
{
    if (delays[mario] > 0)
        delays[mario]--;
    if (delays[mario] > 0)
        return;
    if (!goesUp[mario] && marios[mario].y > bottom) {
        arrive(mario, LOWER);
        return;
    }
    if (goesUp[mario] && marios[mario].y < top) {
        arrive(mario, UPPER);
        return;
    }
    if (marios[mario].y < SLIDES_TOP || marios[mario].y >= SLIDES_BOTTOM) {
        move(mario);
        return;
    }
    if (marioLines[mario] <= SLIDE) {
        move(mario);
        if (!step(mario, LEFT))
            step(mario, RIGHT);
        return;
    }

    s32 pitch = getPitch(mario);
    s32 onward = goesUp[mario] ? UP : DOWN;
    switch (directions[mario]) {
    case UP_LEFT:
        if (isSlide(marios[mario].x - 1))
            enterSlide(mario, -1, onward, pitch);
        else
            follow(mario, UP_LEFT, UP, LEFT, DOWN_LEFT, UP_RIGHT, DOWN_RIGHT);
        break;
    case UP:
        follow(mario, UP, UP_LEFT, UP_RIGHT, LEFT, RIGHT, DOWN);
        break;
    case UP_RIGHT:
        if (isSlide(marios[mario].x + 1))
            enterSlide(mario, 1, onward, pitch);
        else
            follow(mario, UP_RIGHT, UP, RIGHT, UP_LEFT, DOWN_RIGHT, DOWN_LEFT);
        break;
    case LEFT:
        if (isSlide(marios[mario].x - 1))
            enterSlide(mario, -1, DOWN, pitch);         // no difference: the direction doesn't count on a slide
        else
            follow(mario, LEFT, UP_LEFT, DOWN_LEFT, UP, DOWN, RIGHT);
        break;
    case RIGHT:
        if (isSlide(marios[mario].x + 1))
            enterSlide(mario, 1, onward, pitch);
        else
            follow(mario, RIGHT, UP_RIGHT, DOWN_RIGHT, UP, DOWN, LEFT);
        break;
    case DOWN_LEFT:
        if (isSlide(marios[mario].x - 1))
            enterSlide(mario, -1, onward, pitch);
        else
            follow(mario, DOWN_LEFT, DOWN, LEFT, UP_LEFT, DOWN_RIGHT, UP_RIGHT);
        break;
    case DOWN:
        follow(mario, DOWN, DOWN_LEFT, DOWN_RIGHT, LEFT, RIGHT, UP);
        break;
    case DOWN_RIGHT:
        if (isSlide(marios[mario].x + 1))
            enterSlide(mario, 1, onward, pitch);
        else
            follow(mario, DOWN_RIGHT, DOWN, RIGHT, DOWN_LEFT, UP_RIGHT, UP_LEFT);
        break;
    }
}

void VersusMariosSlides::restoreUpperScreen()
{
    void* drawing = G2_GetBG0CharPtr();
    MIi_CpuCopy16((u8*)G2_GetBG0CharPtr() + SAVED_DRAWING, drawing, DRAWING_SIZE);
}

void VersusMariosSlides::restoreLowerScreen()
{
    void* drawing = G2S_GetBG0CharPtr();
    MIi_CpuCopy16((u8*)G2S_GetBG0CharPtr() + SAVED_DRAWING_SUB, drawing, DRAWING_SIZE);
}

void VersusMariosSlides::restoreScreen()
{
    if (sides[player] == UPPER) {
        if (sides[Net::localAid] == UPPER)
            restoreLowerScreen();
        else
            restoreUpperScreen();
    } else {
        if (sides[Net::localAid] == UPPER)
            restoreUpperScreen();
        else
            restoreLowerScreen();
    }
}

void VersusMariosSlides::saveUpperScreen()
{
    void* copy = (u8*)G2_GetBG0CharPtr() + SAVED_DRAWING;
    MIi_CpuCopy16(G2_GetBG0CharPtr(), copy, DRAWING_SIZE);
}

void VersusMariosSlides::saveLowerScreen()
{
    void* copy = (u8*)G2S_GetBG0CharPtr() + SAVED_DRAWING_SUB;
    MIi_CpuCopy16(G2S_GetBG0CharPtr(), copy, DRAWING_SIZE);
}

void VersusMariosSlides::saveScreen()
{
    if (sides[player] == UPPER) {
        if (sides[Net::localAid] == UPPER)
            saveLowerScreen();
        else
            saveUpperScreen();
    } else {
        if (sides[Net::localAid] == UPPER)
            saveUpperScreen();
        else
            saveLowerScreen();
    }
}

void VersusMariosSlides::placeMarios()
{
    if (marioCount == 1) {
        s32 other = getSharedRandomBelow(SLIDE_COUNT);
        s32 column = columns[0];
        columns[0] = columns[other];
        columns[other] = column;
    } else {
        for (s32 i = 0; i < SLIDE_COUNT; i++)
            columns[i] = i;
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            s32 other = getSharedRandomBelow(SLIDE_COUNT);
            s32 column = columns[i];
            columns[i] = columns[other];
            columns[other] = column;
        }
    }
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        delays[i] = 0;
        marios[i].x = columns[i] * SLIDE_DISTANCE + FIRST_SLIDE_X;
        if (i % 2 == 0) {
            marios[i].y = START_ABOVE;
            goesUp[i] = false;
        } else {
            marios[i].y = START_BELOW;
            goesUp[i] = true;
        }
        directions[i] = NOWHERE;
        marioLines[i] = NO_LINE;
    }
    unk350 = 0;
}

void VersusMariosSlides::startGame()
{
    player = 0;
    over = false;
    if (points > 9999)
        points = 9999;
    unk330 = 0;
    s32 level = gameLevel;
    marioCount = level == 0 || level == 1 ? 1 : 2;
    for (s32 i = 0; i < SLIDE_COUNT; i++)
        speeds[i] = level == 0 ? 27 : level == 1 ? 32 : 42;
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), DRAWING_SIZE);
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), DRAWING_SIZE);
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        lineStarts[i].x = -1;
        lineStarts[i].y = -1;
        lineEnds[i].x = -1;
        lineEnds[i].y = -1;
        touches[i].x = -1;
        touches[i].y = -1;
        touchStarts[i].x = -1;
        touchStarts[i].y = -1;
        startFound[i] = false;
        endFound[i] = false;
        rests[i] = false;
    }
    checksLine = false;
    blocked = false;
    drawSound = 0;
    for (s32 i = 0; i < SLIDE_COUNT; i++)
        columns[i] = i;
    placeMarios();
    placeGoals(marioCount);
    setScreenGap(32);

    // The slides, and one or three lines on each side.
    drawsBoard = true;
    lineNumber = SLIDE;
    for (s32 x = 0; x < SLIDES_WIDTH; x++) {
        for (s32 row = 0; row < SLIDES_HEIGHT; row++) {
            drafts[x][row] = NO_LINE;
            lines[x][row] = NO_LINE;
        }
    }
    drawLine(32, top, 32, bottom, lineColor, 1);
    drawLine(96, top, 96, bottom, lineColor, 1);
    drawLine(160, top, 160, bottom, lineColor, 1);
    drawLine(224, top, 224, bottom, lineColor, 1);
    lineNumber = FIRST_LINE;
    drawLine(96, 45, 160, 45, lineColor, 1);
    if (level == 2) {
        drawLine(32, 90, 96, 90, lineColor, 1);
        drawLine(160, 90, 224, 90, lineColor, 1);
    }
    lineNumber++;
    drawLine(96, -77, 160, -77, lineColor, 1);
    if (level == 2) {
        drawLine(32, -122, 96, -122, lineColor, 1);
        drawLine(160, -122, 224, -122, lineColor, 1);
    }
    drawsBoard = false;
    lineNumber++;
    for (s32 x = 0; x < SLIDES_WIDTH; x++) {
        for (s32 row = 0; row < SLIDES_HEIGHT; row++)
            drafts[x][row] = NO_LINE;
    }
    saveLowerScreen();
    saveUpperScreen();

    unk2C4 = 1;
    G2_BlendNone();
    G2S_BlendNone();
    startTimer = 60;
    state = PLAYING;
    for (s32 side = 0; side < 2; side++) {
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            plantTimers[i][side] = 0;
            plantFrames[i][side] = 0;
            eaten[i][side] = false;
        }
    }
    starTimer = 0;
    starFrame = 0;
    unk318 = 0;
    unk32C = 0;
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        arrowFrames[i] = 0;
        touchesArrow[i] = false;
    }
    for (s32 i = 0; i < SLIDE_COUNT; i++)
        hurries[i] = false;
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        goalPositions[i][LOWER].x = FX32(FIRST_SLIDE_X + i * SLIDE_DISTANCE);
        goalPositions[i][LOWER].y = FX32(176);
        goalPositions[i][UPPER].x = FX32(FIRST_SLIDE_X + i * SLIDE_DISTANCE);
        goalPositions[i][UPPER].y = FX32(-208);
    }
    cursors.enable(ALL_PLAYERS);
}

inline bool VersusMariosSlides::isShownAbove(s32 side) const
{
    return (sides[Net::localAid] == UPPER && side == LOWER) || (sides[Net::localAid] == LOWER && side == UPPER);
}

void VersusMariosSlides::draw()
{
    static const s32 plantPictures[PLANT_LAST_FRAME + 1] = { 0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0 };

    if (++starTimer >= 6) {
        starTimer = 0;
        if (++starFrame >= 14)
            starFrame = 0;
    }
    for (s32 side = 0; side < 2; side++) {
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            if (goals[i][side] != PLANT)
                continue;
            bool isLast = plantFrames[i][side] >= PLANT_LAST_FRAME;
            s32 duration = eaten[i][side] ? (isLast ? 5 : 2) : (isLast ? 6 : 4);
            if (++plantTimers[i][side] >= duration) {
                plantTimers[i][side] = 0;
                plantFrames[i][side] = isLast ? 0 : plantFrames[i][side] + 1;
            }
        }
    }

    for (s32 side = 0; side < 2; side++) {
        for (s32 i = 0; i < SLIDE_COUNT; i++) {
            s32 x = goalPositions[i][side].x >> 12;
            if (sides[Net::localAid] == UPPER)
                x = SLIDES_WIDTH - 1 - x;
            if (goals[i][side] != PLANT) {
                s32 y = isShownAbove(side) ? (goalPositions[i][UPPER].y >> 12) + 4 : (goalPositions[i][LOWER].y >> 12) - 4;
                drawPictureOnBoth(spinningStarPictures[starFrame], x, y, -1, 0);
            } else {
                s32 picture = plantPictures[plantFrames[i][side]];
                if (isShownAbove(side))
                    drawPictureOnBoth(hangingPlantPictures[picture], x, -200, -1, 0);
                else
                    drawPictureOnBoth(uprightPlantPictures[picture], x, 184, -1, 0);
            }
        }
    }
    for (s32 i = 0; i < marioCount; i++) {
        s32 x = marios[i].x;
        s32 y = marios[i].y;
        if (sides[Net::localAid] == UPPER) {
            x = SLIDES_WIDTH - 1 - x;
            y = 2 * MIDDLE_Y - y;
        }
        drawPictureOnBoth(marioHeadPicture, x, y, -1, 0);
    }
    drawPictureOnBoth(downArrowsPicture, 8, 96, -1, 0);
    drawPictureOnBoth(downArrowsPicture, 248, 96, -1, 0);
}

s32 VersusMariosSlides::onRender()
{
    cursors.draw();
    visiblePlanes |= GX_PLANE_BG0;
    visiblePlanesSub |= GX_PLANE_BG0;
    draw();
    return 1;
}

s32 VersusMariosSlides::onUpdate()
{
    switch (state) {
    case STARTING:
        startGame();
        state = PLAYING;
        // fall through
    case PLAYING:
        updateArrows();
        updateLines();
        if (over) {
            timer = END_FRAMES;
            state = ENDING;
        }
        for (s32 i = 0; i < marioCount; i++) {
            progress[i] += hurries[i] ? HURRY_SPEED : speeds[i];
            s32 pixels = progress[i] / PROGRESS_PER_PIXEL;
            progress[i] &= PROGRESS_PER_PIXEL - 1;
            for (s32 j = 0; j < pixels && state == PLAYING; j++)
                moveMario(i);
        }
        if (startTimer > 0)
            startTimer--;
        break;
    case ENDING:
        for (s32 i = 0; i < SLIDE_COUNT; i++)
            hurries[i] = false;
        if (timer > 0)
            timer--;
        if (timer == 0) {
            if (won)
                startEndSequence(VersusEndSequence::WIN);
            else
                startEndSequence(VersusEndSequence::LOSE_2);
            state = OVER;
        }
        break;
    case OVER:
        if (unk32C > 0)
            unk32C--;
        break;
    }
    cursors.update();
    return 1;
}

void VersusMariosSlides::restart(s32 step)
{
    points = 0;
    setScore(0);
    cursors.reset();
    startGame();
}

s32 VersusMariosSlides::onCreate()
{
    drafts = (u8 (*)[SLIDES_HEIGHT])Memory::allocate(DOTS_SIZE);
    lines = (u8 (*)[SLIDES_HEIGHT])Memory::allocate(DOTS_SIZE);
    bottom = SLIDES_BOTTOM;
    top = SLIDES_TOP;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (i % 2 == 0)
            sides[i] = LOWER;
        else
            sides[i] = UPPER;
    }
    player = 0;
    lineColor = 2;
    Game::setFrameLength(1);

    G2_SetBG0Control(GX_BGCNT(0, 0, 12, 6, 1));
    G2_BG0Mosaic(false);
    G2_SetBG0Offset(0, 0);
    G2_SetBG0Priority(1);
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), DRAWING_SIZE);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 12, 6, 1));
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(1);
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), DRAWING_SIZE);
    setupDrawing(true, 0, 2);

    G2_SetBG3Control(GX_BGCNT(0, 0, 14, 2, 0));
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(3);
    FS::loadFileLZ77(BG_TILE_FILE, G2_GetBG3CharPtr());
    loadPaletteFlushed(BG_PALETTE_FILE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    FS::loadFileLZ77(BG_SCREEN_FILE, G2_GetBG3ScrPtr());
    G2S_SetBG3Control(GX_BGCNT(0, 0, 14, 2, 0));
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(3);
    FS::loadFileLZ77(BG_TILE_FILE, G2S_GetBG3CharPtr());
    loadPalette(BG_PALETTE_FILE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    FS::loadFileLZ77(BG_SCREEN_FILE_SUB, G2S_GetBG3ScrPtr());
    G2_BlendNone();
    G2S_BlendNone();
    visiblePlanes |= GX_PLANE_BG0 | GX_PLANE_BG3;
    visiblePlanesSub |= GX_PLANE_BG0 | GX_PLANE_BG3;

    FS::loadFileLZ77(SPRITE_TILE_FILE, (void*)GX_VRAM_OBJ);
    FS::loadFileLZ77(SPRITE_TILE_FILE, (void*)GXS_VRAM_OBJ);
    void* palette = FS::loadExtFile(SPRITE_PALETTE_FILE);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(palette);

    points = score * 5;
    cursors.init();
    for (s32 i = 0; i < Net::connectedConsoleCount; i++) {
        if (i % 2 == Net::localAid % 2)
            cursors.followTouch(i);
        else
            cursors.followTouchAcross(i);
    }
    startGame();
    return 1;
}

void VersusMariosSlides::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        Memory::deallocate(drafts);
        Memory::deallocate(lines);
    }
    VersusGame::postDestroy(state);
}

Object* VersusMariosSlides::create()
{
    return new VersusMariosSlides;
}

Object* VersusMariosSlides::create2()
{
    return new VersusMariosSlides;
}

}
