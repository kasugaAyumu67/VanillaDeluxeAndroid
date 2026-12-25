// ov129
#include "Minigame/Games/VersusSnowballSlalom.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Games/SnowballSlam.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"

// The course of Snowball Slalom: made like the one for one player, but a block wider.
namespace Minigame {

#define LOWER_SCREEN_Y 272                      // from the top of the upper screen

// The four tiles of a block; they are next to each other in the picture of 32 tiles.
#define TILE(number) (0xF000 | (number))
#define BLOCK(tile) { TILE(tile), TILE((tile) + 1), TILE((tile) + 32), TILE((tile) + 33) }

static const u16 versusBlockTiles[VersusSnowballSlalom::BLOCK_COUNT][4] = {
    { TILE(0x200), TILE(0x200), TILE(0x200), TILE(0x200) },
    BLOCK(0x3C0),
    BLOCK(0x3C3), BLOCK(0x363), BLOCK(0x366), BLOCK(0x303), BLOCK(0x306),
    BLOCK(0x3CC), BLOCK(0x369), BLOCK(0x36C), BLOCK(0x309), BLOCK(0x30C),
    BLOCK(0x3C6),
    BLOCK(0x38E), BLOCK(0x30F), BLOCK(0x312),
    BLOCK(0x3D2),
    BLOCK(0x3D5), BLOCK(0x375), BLOCK(0x378), BLOCK(0x315), BLOCK(0x318),
    BLOCK(0x3DE), BLOCK(0x37B), BLOCK(0x37E), BLOCK(0x31B), BLOCK(0x31E),
    { TILE(0x3D5), TILE(0x38F), TILE(0x3F5), TILE(0x3AF) },
    { TILE(0x38E), TILE(0x3DF), TILE(0x3AE), TILE(0x3FF) },
    BLOCK(0x240), BLOCK(0x243), BLOCK(0x2A0), BLOCK(0x2A3)
};

void VersusSnowballSlalom::copyMap()
{
    MIi_CpuCopy16(map, G2_GetBG2ScrPtr(), 32 * 32 * 2 * sizeof(u16));
}

void VersusSnowballSlalom::drawCourse()
{
    s32 row = (getScroll().y >> 12) / BLOCK_SIZE - 2;
    if (row < 0)
        row = 0;
    for (s32 i = 0; i < 16; i++)
        drawRow(row++, true);

    row = ((getScroll().y >> 12) + LOWER_SCREEN_Y) / BLOCK_SIZE - 2;
    for (s32 i = 0; i < 16; i++) {
        if (row >= length)
            return;
        drawRow(row++, false);
    }
}

void VersusSnowballSlalom::drawRow(s32 row, s32 upper)
{
    s32 offset = upper == true ? 0 : 32 * 32;           // the map's second screen
    offset += (row & 15) * 2 * 32;
    for (s32 x = 0; x < COURSE_WIDTH; x++) {
        const u16* tiles = versusBlockTiles[blocks[x][row]];
        u16* place = &map[offset + x * 2];
        MIi_CpuClear16(tiles[0], &place[0], sizeof(u16));
        MIi_CpuClear16(tiles[1], &place[1], sizeof(u16));
        MIi_CpuClear16(tiles[2], &place[32], sizeof(u16));
        MIi_CpuClear16(tiles[3], &place[33], sizeof(u16));
    }
}

inline void VersusSnowballSlalom::placeObstacle(s32 x, s32 row)
{
    blocks[x][row] = OBSTACLE;
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacleActive[i]) {
            obstacles[i].x = FX32(x * BLOCK_SIZE + BLOCK_SIZE / 2);
            obstacles[i].y = FX32(row * BLOCK_SIZE + BLOCK_SIZE / 2);
            obstacleActive[i] = true;
            break;
        }
    }
}

// From the start up. The snow is between the blocks left and right, which have the edges.
void VersusSnowballSlalom::buildCourse()
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        obstacleActive[i] = false;
        snowmanBroken[i] = false;
        obstacleKinds[i] = ROCK;
        obstacleHit[i] = false;
        snowmen[i].start(&snowmanAnimation, SpriteAnimation::BOTH_SCREENS, 1, true, true);
        snowmen[i].playing = false;
        snowmen[i].screenGap = getScreenGap();
        snowmen[i].setFrame(0);
    }
    for (s32 i = 0; i < MAX_DECORATIONS; i++)
        decorationActive[i] = false;
    goalX = 0;

    s32 left = 2;
    s32 right = 13;
    s32 leftTurn = STRAIGHT;
    s32 rightTurn = STRAIGHT;
    s32 obstacleTimer = 18;                             // rows without one
    for (s32 row = length - 1; row >= 0; row--) {
        s32 lastLeftTurn = leftTurn;
        s32 lastRightTurn = rightTurn;
        leftTurn = getSharedRandomBelow(3);
        rightTurn = getSharedRandomBelow(3);
        if (row >= length - 8 || row <= goalY / BLOCK_SIZE) {
            leftTurn = STRAIGHT;
            rightTurn = STRAIGHT;
        } else {
            s32 width = right - left;
            if (width <= 11) {
                if (leftTurn == IN)
                    leftTurn = STRAIGHT;
                if (rightTurn == IN)
                    rightTurn = STRAIGHT;
            } else if (width == 12 && leftTurn == IN && rightTurn == IN) {
                leftTurn = STRAIGHT;
                rightTurn = STRAIGHT;
            } else if (width >= 14) {
                if (leftTurn == OUT)
                    leftTurn = STRAIGHT;
                if (rightTurn == OUT)
                    rightTurn = STRAIGHT;
            } else if (width == 13 && leftTurn == OUT && rightTurn == OUT) {
                leftTurn = STRAIGHT;
                rightTurn = STRAIGHT;
            }
        }

        // No side goes in and out without a straight row in between, nor too far.
        if (leftTurn == IN) {
            if (lastLeftTurn == OUT)
                leftTurn = STRAIGHT;
            else if (left >= 6) {
                if (lastLeftTurn == STRAIGHT) {
                    leftTurn = OUT;
                    left--;
                } else
                    leftTurn = STRAIGHT;
            }
        } else if (leftTurn == OUT) {
            if (lastLeftTurn == IN)
                leftTurn = STRAIGHT;
            else if (left < 1)
                leftTurn = lastLeftTurn == STRAIGHT ? IN : STRAIGHT;
            else
                left--;
        }
        if (rightTurn == IN) {
            if (lastRightTurn == OUT)
                rightTurn = STRAIGHT;
            else if (right <= 10) {
                if (lastRightTurn == STRAIGHT) {
                    rightTurn = OUT;
                    right++;
                } else
                    rightTurn = STRAIGHT;
            }
        } else if (rightTurn == OUT) {
            if (lastRightTurn == IN)
                rightTurn = STRAIGHT;
            else if (right >= 15)
                rightTurn = lastRightTurn == STRAIGHT ? IN : STRAIGHT;
            else
                right++;
        }

        for (s32 x = 0; x < left; x++)
            blocks[x][row] = WALL;
        switch (leftTurn) {
        case STRAIGHT:
            blocks[left][row] = LEFT_EDGE;
            blocks[left + 1][row] = SNOW;
            break;
        case IN:
            blocks[left][row] = LEFT_EDGE_IN_1;
            blocks[left + 1][row] = LEFT_EDGE_IN_2;
            break;
        case OUT:
            blocks[left][row] = LEFT_EDGE_OUT_1;
            blocks[left + 1][row] = LEFT_EDGE_OUT_2;
            break;
        }
        for (s32 x = left + 2; x < right - 1; x++)
            blocks[x][row] = SNOW;
        switch (rightTurn) {
        case STRAIGHT:
            blocks[right - 1][row] = SNOW;
            blocks[right][row] = RIGHT_EDGE;
            break;
        case IN:
            blocks[right - 1][row] = RIGHT_EDGE_IN_1;
            blocks[right][row] = RIGHT_EDGE_IN_2;
            break;
        case OUT:
            blocks[right - 1][row] = RIGHT_EDGE_OUT_1;
            blocks[right][row] = RIGHT_EDGE_OUT_2;
            break;
        }
        for (s32 x = right + 1; x < COURSE_WIDTH; x++)
            blocks[x][row] = WALL;
        if (leftTurn == IN)
            left++;
        if (rightTurn == IN)
            right--;

        if (row == goalY / BLOCK_SIZE - 1)
            goalX = FX32((left + right + 1) * BLOCK_SIZE / 2);

        if (row > goalY / BLOCK_SIZE + 17) {
            if (obstacleTimer > 0)
                obstacleTimer--;
            else {
                s32 width = right - left;
                if (width >= 13) {
                    if (getSharedRandomBelow(16) == 0) {
                        obstacleTimer = 16;
                        placeObstacle(left + 2 + getSharedRandomBelow(width - 3), row);
                    }
                } else if (width >= 10) {               // so narrow that it stands at a side
                    if (getSharedRandomBelow(16) == 0) {
                        obstacleTimer = 16;
                        placeObstacle(getSharedRandomBelow(2) == 0 ? left + 2 : right - 2, row);
                    }
                }
            }
        }
    }

    // More snowmen in the second half.
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacleActive[i] != true)
            continue;
        if (obstacles[i].y < length * FX32(BLOCK_SIZE) / 2) {
            if ((s32)getSharedRandomBelow(3) <= 1)
                obstacleKinds[i] = SNOWMAN;
        } else if (getSharedRandomBelow(2) == 0)
            obstacleKinds[i] = SNOWMAN;
    }

    for (s32 row = goalY / BLOCK_SIZE - 1; row <= goalY / BLOCK_SIZE; row++) {
        for (s32 x = 0; x < COURSE_WIDTH; x++) {
            switch (blocks[x][row]) {
            case SNOW:
                blocks[x][row] = GOAL_LINE;
                break;
            case LEFT_EDGE:
                blocks[x][row] = GOAL_LINE_LEFT_EDGE;
                break;
            case RIGHT_EDGE:
                blocks[x][row] = GOAL_LINE_RIGHT_EDGE;
                break;
            }
        }
    }

    s32 decorationCount = 0;
    for (s32 row = length - 1; row >= 0; row--) {
        for (s32 x = 0; x < COURSE_WIDTH; x++) {
            if (blocks[x][row] != WALL)
                continue;
            s32 choice = getSharedRandomBelow(16);
            if (choice < 4)
                blocks[x][row] = WALL_PATTERN + choice;
            else if (choice == 4 && decorationCount < MAX_DECORATIONS) {
                decorations[decorationCount].x = FX32(x * BLOCK_SIZE + BLOCK_SIZE / 2);
                decorations[decorationCount].y = FX32(row * BLOCK_SIZE + BLOCK_SIZE / 2);
                decorationActive[decorationCount] = true;
                decorationKinds[decorationCount] = getSharedRandomBelow(DECORATION_KIND_COUNT);
                decorationCount++;
            }
        }
    }
}

}
