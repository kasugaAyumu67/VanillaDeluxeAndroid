// ov128
#include "Minigame/Games/SnowballSlalom.hpp"
#include "Minigame/Program.hpp"
#include "Nitro/Gx.hpp"

// Snowball Slalom's course: what is where, drawing and building it.
namespace Minigame {

// The four tiles of a block; they are next to each other in the picture of 32 tiles.
#define TILE(number) (0xF000 | (number))
#define BLOCK(tile) { TILE(tile), TILE((tile) + 1), TILE((tile) + 32), TILE((tile) + 33) }

static const u16 blockTiles[SnowballSlalom::BLOCK_COUNT][4] = {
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

// Whether a point of a block with an edge is in the wall, or whatever is there. x, y: from the block's top left corner.
static inline bool isBehindEdge(s32 block, s32 x, s32 y)
{
    switch (block) {
    case SnowballSlalom::LEFT_EDGE:
        return x < 8;
    case SnowballSlalom::LEFT_EDGE_IN_1:
        return x + y < 24;
    case SnowballSlalom::LEFT_EDGE_IN_2:
        return x + y < 8;
    case SnowballSlalom::LEFT_EDGE_OUT_1:
        return x - y < 8;
    case SnowballSlalom::LEFT_EDGE_OUT_2:
        return x - y < -8;
    case SnowballSlalom::RIGHT_EDGE:
        return x >= 8;
    case SnowballSlalom::RIGHT_EDGE_IN_1:
        return x - y >= 8;
    case SnowballSlalom::RIGHT_EDGE_IN_2:
        return x - y >= -8;
    case SnowballSlalom::RIGHT_EDGE_OUT_1:
        return x + y >= 24;
    case SnowballSlalom::RIGHT_EDGE_OUT_2:
        return x + y >= 8;
    default:
        return false;
    }
}

bool SnowballSlalom::isHole(Vec2 point)
{
    if (point.x < 0 || point.x >= FX32(COURSE_WIDTH * BLOCK_SIZE))
        return true;
    if (point.y < 0 || point.y >= length * FX32(BLOCK_SIZE) || point.y >= scroll.y + FX32(VIEW_HEIGHT))
        return false;

    s32 x = point.x >> 12;
    s32 y = point.y >> 12;
    s32 block = getBlock(x / BLOCK_SIZE, y / BLOCK_SIZE);
    switch (block) {
    case HOLE:
        return true;
    case GOAL_LINE_LEFT_HOLE_EDGE:
        block = LEFT_HOLE_EDGE;
        break;
    case GOAL_LINE_RIGHT_HOLE_EDGE:
        block = RIGHT_HOLE_EDGE;
        break;
    }
    return isBehindEdge(block - LEFT_HOLE_EDGE + LEFT_EDGE, x % BLOCK_SIZE, y % BLOCK_SIZE);
}

bool SnowballSlalom::hitsObstacle(Vec2 point)
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (obstacleActive[i] != true)
            continue;
        if (point.x >= obstacles[i].x + FX32(16) || point.x < obstacles[i].x - FX32(16)
            || point.y >= obstacles[i].y + FX32(8) || point.y < obstacles[i].y - FX32(8))
            continue;
        fx32 x = obstacles[i].x - point.x;
        fx32 y = obstacles[i].y - point.y;
        if (FX_Mul(x, x) + FX_Mul(y, y) / 4 <= FX32(16 * 16)) {
            obstacleHit[i] = true;
            if (obstacleKinds[i] == PENGUIN) {
                hitPenguin = true;
                penguinPosition.x = obstacles[i].x;
                penguinPosition.y = obstacles[i].y;
            }
            return true;
        }
    }
    return false;
}

bool SnowballSlalom::isWall(Vec2 point)
{
    if (point.y < -FX32(32) || point.y >= length * FX32(BLOCK_SIZE) || point.y >= scroll.y + FX32(VIEW_HEIGHT))
        return true;
    if (point.x < 0 || point.x >= FX32(COURSE_WIDTH * BLOCK_SIZE))
        return true;

    s32 x = point.x >> 12;
    s32 y = point.y >> 12;
    s32 block = getBlock(x / BLOCK_SIZE, point.y < 0 ? 0 : y / BLOCK_SIZE);
    switch (block) {
    case WALL:
        return true;
    case GOAL_LINE_LEFT_EDGE:
        block = LEFT_EDGE;
        break;
    case GOAL_LINE_RIGHT_EDGE:
        block = RIGHT_EDGE;
        break;
    }
    return isBehindEdge(block, x % BLOCK_SIZE, y & (BLOCK_SIZE - 1));
}

void SnowballSlalom::drawCourse()
{
    s32 row = (scroll.y >> 12) / BLOCK_SIZE - 2;
    if (row < 0)
        row = 0;
    for (s32 i = 0; i < 16; i++)
        drawRow(row++, true);

    row = ((scroll.y >> 12) + LOWER_SCREEN_Y) / BLOCK_SIZE - 2;
    for (s32 i = 0; i < 16; i++) {
        if (row >= length)
            return;
        drawRow(row++, false);
    }
}

// Where one of a block's four tiles is in the map, from the first one.
static inline s32 getTilePlace(s32 tile)
{
    return tile / 2 * 32 + tile % 2;
}

void SnowballSlalom::drawRow(s32 row, s32 upper)
{
    s32 offset = upper == true ? 0 : 32 * 32;           // the map's second screen
    offset += (row & 15) * 2 * 32;
    for (s32 x = 0; x < COURSE_WIDTH; x++) {
        s32 place = offset + x * 2;
        for (s32 i = 0; i < 4; i++)
            MIi_CpuClear16(blockTiles[getBlock(x, row)][i], (u16*)G2_GetBG2ScrPtr() + place + getTilePlace(i), sizeof(u16));
        for (s32 i = 0; i < 4; i++)
            MIi_CpuClear16(blockTiles[getBlock(x, row)][i], (u16*)G2S_GetBG2ScrPtr() + place + getTilePlace(i), sizeof(u16));
    }
}

inline void SnowballSlalom::placeObstacle(s32 x, s32 row)
{
    getBlock(x, row) = OBSTACLE;
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (!obstacleActive[i]) {
            obstacles[i].x = FX32(x * BLOCK_SIZE + BLOCK_SIZE / 2);
            obstacles[i].y = FX32(row * BLOCK_SIZE + BLOCK_SIZE / 2);
            obstacleActive[i] = true;
            if (row < length / 2)
                obstacleKinds[i] = PENGUIN;
            break;
        }
    }
}

// From the start up. The snow is between the blocks left and right, which have the edges.
void SnowballSlalom::buildCourse()
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        obstacleActive[i] = false;
        obstacleKinds[i] = ROCK;
        obstacleHit[i] = false;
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
        leftTurn = getRandomBelow(3);
        rightTurn = getRandomBelow(3);
        if (row >= length - 8 || row <= goalY / BLOCK_SIZE) {
            leftTurn = STRAIGHT;
            rightTurn = STRAIGHT;
        } else {
            s32 width = right - left;
            if (width <= 10) {
                if (leftTurn == IN)
                    leftTurn = STRAIGHT;
                if (rightTurn == IN)
                    rightTurn = STRAIGHT;
            } else if (width == 11 && leftTurn == IN && rightTurn == IN) {
                leftTurn = STRAIGHT;
                rightTurn = STRAIGHT;
            } else if (width >= 13) {
                if (leftTurn == OUT)
                    leftTurn = STRAIGHT;
                if (rightTurn == OUT)
                    rightTurn = STRAIGHT;
            } else if (width == 12 && leftTurn == OUT && rightTurn == OUT) {
                leftTurn = STRAIGHT;
                rightTurn = STRAIGHT;
            }
        }

        // No side goes in and out without a straight row in between, nor too far.
        if (leftTurn == IN) {
            if (lastLeftTurn == OUT)
                leftTurn = STRAIGHT;
            else if (left >= 7) {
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
            else if (right <= 9) {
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
            getBlock(x, row) = WALL;
        switch (leftTurn) {
        case STRAIGHT:
            getBlock(left, row) = LEFT_EDGE;
            getBlock(left + 1, row) = SNOW;
            break;
        case IN:
            getBlock(left, row) = LEFT_EDGE_IN_1;
            getBlock(left + 1, row) = LEFT_EDGE_IN_2;
            break;
        case OUT:
            getBlock(left, row) = LEFT_EDGE_OUT_1;
            getBlock(left + 1, row) = LEFT_EDGE_OUT_2;
            break;
        }
        for (s32 x = left + 2; x < right - 1; x++)
            getBlock(x, row) = SNOW;
        switch (rightTurn) {
        case STRAIGHT:
            getBlock(right - 1, row) = SNOW;
            getBlock(right, row) = RIGHT_EDGE;
            break;
        case IN:
            getBlock(right - 1, row) = RIGHT_EDGE_IN_1;
            getBlock(right, row) = RIGHT_EDGE_IN_2;
            break;
        case OUT:
            getBlock(right - 1, row) = RIGHT_EDGE_OUT_1;
            getBlock(right, row) = RIGHT_EDGE_OUT_2;
            break;
        }
        for (s32 x = right + 1; x < COURSE_WIDTH; x++)
            getBlock(x, row) = WALL;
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
                    if (getRandomBelow(16) == 0) {
                        obstacleTimer = 16;
                        placeObstacle(left + 2 + getRandomBelow(width - 3), row);
                    }
                } else if (width >= 10) {               // so narrow that it stands at a side
                    if (getRandomBelow(16) == 0) {
                        obstacleTimer = 16;
                        placeObstacle(getRandomBelow(2) == 0 ? left + 2 : right - 2, row);
                    }
                }
            }
        }
    }

    for (s32 row = goalY / BLOCK_SIZE - 1; row <= goalY / BLOCK_SIZE; row++) {
        for (s32 x = 0; x < COURSE_WIDTH; x++) {
            u16& block = getBlock(x, row);
            switch (block) {
            case SNOW:
                block = GOAL_LINE;
                break;
            case LEFT_EDGE:
                block = GOAL_LINE_LEFT_EDGE;
                break;
            case RIGHT_EDGE:
                block = GOAL_LINE_RIGHT_EDGE;
                break;
            }
        }
    }

    s32 decorationCount = 0;
    for (s32 row = length - 1; row >= 0; row--) {
        for (s32 x = 0; x < COURSE_WIDTH; x++) {
            if (getBlock(x, row) != WALL)
                continue;
            s32 choice = getRandomBelow(16);
            if (choice < 4)
                getBlock(x, row) = WALL_PATTERN + choice;
            else if (choice == 4 && decorationCount < MAX_DECORATIONS) {
                decorations[decorationCount].x = FX32(x * BLOCK_SIZE + BLOCK_SIZE / 2);
                decorations[decorationCount].y = FX32(row * BLOCK_SIZE + BLOCK_SIZE / 2);
                decorationActive[decorationCount] = true;
                decorationKinds[decorationCount] = getRandomBelow(DECORATION_KIND_COUNT);
                decorationCount++;
            }
        }
    }
}

}
