// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// The camera's middle follows the path.
#ifdef NSMB_PC
#define SCREEN_WIDTH PC_playerViewWidth(playerID)
#define CENTER_X (FX32(128) + PC_viewSide(playerID))
#else
#define SCREEN_WIDTH FX32(256)
#define CENTER_X FX32(128)
#endif
#define CENTER_Y FX32(96)

#define START_SPEED_DECAY FX32(1 / 16.0)

fx32 StageLayout::getAutoScrollSpeedX(s32 playerID)
{
    return autoScrolls[playerID].speedX;
}

static inline void stopAutoScroll(StageLayout& layout, s32 playerID)
{
    StageLayout::autoScrollNodes[playerID] = StageLayout::AUTO_SCROLL_OFF;
    Stage::playerLimitLeft[playerID] = 0;
    Stage::lockedLeft[playerID] = 0;
    Stage::playerLimitRight[playerID] = 0;
    Stage::lockedRight[playerID] = 0;
    layout.endAutoScroll(playerID);
}

void StageLayout::updateAutoScroll(AffineLayer& layer, const Vec3& focus, const Vec3& speed, s32 playerID)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER) {
        stopAutoScroll(*this, playerID);
        return;
    }
    if (Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
        return;

    switch (autoScrolls[playerID].axis) {
    default:
        autoScrollX(playerID);
        autoScrollY(playerID);
        if (hasAutoScrolledX(playerID) && hasAutoScrolledY(playerID))
            nextAutoScrollNode(focus, playerID);
        break;
    case AutoScroll::ONLY_X:
        autoScrollX(playerID);
        if (hasAutoScrolledX(playerID))
            nextAutoScrollNode(focus, playerID);
        updateScrollY(layer, focus, playerID);
        break;
    case AutoScroll::ONLY_Y:
        updateScrollX(layer, speed, focus, playerID);
        autoScrollY(playerID);
        if (hasAutoScrolledY(playerID))
            nextAutoScrollNode(focus, playerID);
        break;
    }

    if (autoScrollStops[playerID])
        stopAutoScroll(*this, playerID);
}

void StageLayout::continueAutoScroll(const Vec3& focus, s32 playerID)
{
    switch (autoScrolls[playerID].axis) {
    default:
        if (hasAutoScrolledX(playerID) && hasAutoScrolledY(playerID))
            nextAutoScrollNode(focus, playerID);
        break;
    case AutoScroll::ONLY_X:
        if (hasAutoScrolledX(playerID))
            nextAutoScrollNode(focus, playerID);
        break;
    case AutoScroll::ONLY_Y:
        if (hasAutoScrolledY(playerID))
            nextAutoScrollNode(focus, playerID);
        break;
    }
}

// Settings: the path's number; from bit 8 on the node a loop goes back to; from 16 the end; from 20 the axis; from 24
// the first node.
void StageLayout::startAutoScroll(u32 settings, u16 viewID)
{
    StagePath* path = Stage::getPath((u8)settings);
    AutoScroll& first = autoScrolls[0];
    AutoScroll& second = autoScrolls[1];
    first.nodeCount = path->nodeCount;
    second.nodeCount = path->nodeCount;
    StagePathNode* node = &Stage::stageBlocks.pathNodes[path->nodeOffset];
    first.nodes = node;
    first.node = node;
    second.node = node;
    autoScrollNodes[0] = AUTO_SCROLL_READY;
    autoScrollNodes[1] = AUTO_SCROLL_READY;
    unk5A4[0] = 0;
    unk5A4[1] = 0;
    first.viewID = viewID;
    second.viewID = viewID;
    first.unk38 = settings >> 4 & 0xF;
    second.unk38 = settings >> 4 & 0xF;
    first.loopNode = settings >> 8;
    second.loopNode = settings >> 8;
    first.end = settings >> 16 & 0xF;
    second.end = settings >> 16 & 0xF;
    first.axis = settings >> 20 & 0xF;
    second.axis = settings >> 20 & 0xF;

    u32 start = settings >> 24;
    if (start != 0) {
        first.nodeCount = path->nodeCount - start;
        second.nodeCount = path->nodeCount - start;
        node += start;
        first.node = node;
        second.node = node;
    }
}

void StageLayout::nextAutoScrollNode(const Vec3& focus, s32 playerID)
{
    AutoScroll& scroll = autoScrolls[playerID];
    u8& state = autoScrollNodes[playerID];
    u32 number = state;
    if (number == AUTO_SCROLL_ENDED)
        return;

    StagePathNode* from = scroll.node;
    StagePathNode* to = from + 1;
    if (number >= scroll.nodeCount) {
        switch (scroll.end) {
        case AutoScroll::STOP:
            state = scroll.loopNode != 0 ? AUTO_SCROLL_ENDED : AUTO_SCROLL_OFF;
            Stage::playerLimitLeft[playerID] = 0;
            Stage::playerLimitRight[playerID] = 0;
            endAutoScroll(playerID);
            return;
        case AutoScroll::LOOP:
            to = scroll.nodes + scroll.loopNode;
            number = scroll.loopNode;
            state = number;
            break;
        case AutoScroll::HOLD:
            state = AUTO_SCROLL_ENDED;
            scroll.targetSpeedX = 0;
            scroll.targetSpeedY = 0;
            return;
        case AutoScroll::STOP_CLOSED_LEFT:
            state = AUTO_SCROLL_OFF;
            endAutoScroll(playerID);
            addScrollStop(Stage::scrollX[playerID][Stage::BG_TILES], true, viewIDs[playerID], playerID);
            return;
        case AutoScroll::STOP_CLOSED_RIGHT:
            state = AUTO_SCROLL_OFF;
            endAutoScroll(playerID);
            addScrollStop(Stage::scrollX[playerID][Stage::BG_TILES] + SCREEN_WIDTH, false, viewIDs[playerID], playerID);
            return;
        }
    }

    if (number == AUTO_SCROLL_READY)
        scroll.startSpeed = Stage::cameraSpeed[playerID].x;
    scroll.targetX = FX32(to->x);
    scroll.targetY = FX32(to->y);
    s16 angle = FX_Atan2Idx(FX32(to->y - from->y), FX32(to->x - from->x));
    scroll.targetSpeedX = FX_Mul(FX_Cos(angle), from->speed);
    if (scroll.targetSpeedX != 0)
        scroll.accelX = FX_Mul(FX_Cos(angle), from->accel);
    scroll.targetSpeedY = FX_Mul(FX_Sin(angle), from->speed);
    if (scroll.targetSpeedY != 0)
        scroll.accelY = FX_Mul(FX_Sin(angle), from->accel);
    scroll.node = to;
    state++;
}

void StageLayout::endAutoScroll(s32 playerID)
{
    Stage::cameraHeld[playerID] = true;
    releaseCamera(playerID);
    lookAhead[playerID] = 0;
    lookOffset[playerID] = 0;
}

// The first node is behind the camera or in front of it as the second one is.
bool StageLayout::hasAutoScrolledY(s32 playerID)
{
    if (Game::getPlayer(playerID) == NULL)
        return false;
    const AutoScroll& scroll = autoScrolls[playerID];
    if (Game::getPlayer(playerID)->viewID != (u8)scroll.viewID)
        return false;

    const StagePathNode* node = scroll.node;
    fx32 center = Stage::scrollY[playerID][Stage::BG_TILES] + CENTER_Y;
    fx32 target = FX32(node->y);
    if (node == scroll.nodes)
        return node[0].y <= node[1].y ? center >= target : center <= target;
    if (scroll.accelY == 0)
        return true;
    return scroll.accelY > 0 ? center >= target : center <= target;
}

bool StageLayout::hasAutoScrolledX(s32 playerID)
{
    if (Game::getPlayer(playerID) == NULL)
        return false;
    const AutoScroll& scroll = autoScrolls[playerID];
    if (Game::getPlayer(playerID)->viewID != (u8)scroll.viewID)
        return false;

    const StagePathNode* node = scroll.node;
    fx32 center = Stage::scrollX[playerID][Stage::BG_TILES] + CENTER_X;
    fx32 target = FX32(node->x);
#ifdef NSMB_PC
    // The middle of a wide view stays further away from the area's ends than the path goes. There it has arrived.
    if (PC_viewSide(playerID) != 0) {
        const Stage::ViewSides& sides = Stage::viewSides[playerID];
        if (node == scroll.nodes ? node[0].x <= node[1].x : scroll.accelX > 0)
            target = MATH_MIN(target, sides.right - SCREEN_WIDTH + CENTER_X - FX32(2));
        else
            target = MATH_MAX(target, sides.left + CENTER_X + FX32(2));
    }
#endif
    if (node == scroll.nodes)
        return node[0].x <= node[1].x ? center >= target : center <= target;
    if (scroll.accelX == 0)
        return true;
    return scroll.accelX > 0 ? center >= target : center <= target;
}

static inline fx32 accelerate(fx32 speed, fx32 target, fx32 accel)
{
    if (target == 0) {
        speed -= accel;
        return accel > 0 ? (speed < 0 ? 0 : speed) : (speed > 0 ? 0 : speed);
    }
    speed += accel;
    return target > 0 ? (speed >= target ? target : speed) : (speed <= target ? target : speed);
}

void StageLayout::autoScrollY(s32 playerID)
{
    AutoScroll& scroll = autoScrolls[playerID];
    scroll.speedY = accelerate(scroll.speedY, scroll.targetSpeedY, scroll.accelY);
    Stage::scrollY[playerID][Stage::BG_TILES] = clampScrollY(affineLayers[playerID][0],
        Stage::scrollY[playerID][Stage::BG_TILES] + scroll.speedY, playerID);
}

void StageLayout::autoScrollX(s32 playerID)
{
    AutoScroll& scroll = autoScrolls[playerID];
    scroll.speedX = accelerate(scroll.speedX, scroll.targetSpeedX, scroll.accelX);
    fx32 x = clampScrollX(affineLayers[playerID][0],
        scroll.speedX + Stage::scrollX[playerID][Stage::BG_TILES] + scroll.startSpeed, playerID);
    Stage::scrollX[playerID][Stage::BG_TILES] = x;
    Stage::playerLimitLeft[playerID] = x;
    Stage::playerLimitRight[playerID] = x + SCREEN_WIDTH;
    scroll.startSpeed = approachZero(scroll.startSpeed, START_SPEED_DECAY);
}
