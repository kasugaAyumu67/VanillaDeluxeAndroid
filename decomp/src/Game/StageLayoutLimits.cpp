// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"

#define LIMIT_SPEED FX32(4)             // and as much as the camera scrolls
#define LIMIT_SPEED_Y_MAX FX32(6)

#define MAX_ZOOM FX32(1.5)

#define FOREGROUND_SHORT_LEFT 0x1D      // with it the camera stops a pixel earlier

// How far the camera can go from where the player is. The limits don't jump: they move until they are at the edge that
// was found.
void StageLayout::updateScrollLimits(s16 x, s16 y, s32 playerID, bool atOnce)
{
    ScrollProbe probe;
    if (Stage::cameraFrozen[playerID])
        return;

    probe.position.y = FX32(y);
    probe.top = -Stage::viewEnds[playerID].top >> 12;
    probe.bottom = -Stage::viewEnds[playerID].bottom >> 12;
    probe.left = Stage::viewSides[playerID].left >> 12;
    probe.right = Stage::viewSides[playerID].right >> 12;

    fx32 speed = Stage::cameraSpeed[playerID].y;
    fx32 step = (speed < 0 ? -speed : speed) + LIMIT_SPEED;
    if (step >= LIMIT_SPEED_Y_MAX)
        step = LIMIT_SPEED_Y_MAX;

    s32 feet = y - 1;
    probe.x = x;
    probe.y = feet & ~0xF;
    probe.edges = SCROLL_TILE_TOP;
    readScrollProbe(probe);
    updateTopLimit(probe, step, playerID, atOnce);
    probe.y = feet | 0xF;
    probe.edges = SCROLL_TILE_BOTTOM;
    readScrollProbe(probe);
    updateBottomLimit(probe, step, playerID, atOnce);

    speed = Stage::cameraSpeed[playerID].x;
    step = (speed < 0 ? -speed : speed) + LIMIT_SPEED;

    fx32 limit;
    probe.x = x & ~0xF;
    probe.y = y;
    probe.edges = SCROLL_TILE_LEFT;
    if (autoScrollNodes[playerID] > AUTO_SCROLL_READY) {
        limit = Stage::viewSides[playerID].left;
    } else {
        limit = cameraStops[playerID].left;
        if (limit == 0) {
            if (checkScrollProbe(probe)) {
                limit = probe.tile != 0 ? Stage::scrollLimitLeft[playerID] : Stage::viewSides[playerID].left;
            } else {
                moveScrollProbe(probe, -16, 1, 0, 0);
                limit = FX32(probe.x);
            }
        }
    }
    if (limit != scrollTargetLeft[playerID]) {
        if (scrollTargetLeft[playerID] < limit)
            Stage::scrollLimitLeft[playerID] = Stage::cameraX[playerID];
        scrollTargetLeft[playerID] = limit;
    }
    fx32 current = Stage::scrollLimitLeft[playerID];
    do {
        current = stepToward(current, limit, step);
    } while (atOnce && current != limit);
    Stage::scrollLimitLeft[playerID] = current;
    if (!Stage::hasSetting(STAGE_WRAP_AROUND) && Stage::scrollLocks[playerID] != Stage::SCROLL_LOCK_LEFT)
        Stage::playerLimitLeft[playerID] = limit;

    probe.x = x | 0xF;
    probe.edges = SCROLL_TILE_RIGHT;
    if (autoScrollNodes[playerID] > AUTO_SCROLL_READY) {
        limit = Stage::viewSides[playerID].right;
    } else {
        if (!checkScrollProbe(probe)) {
            moveScrollProbe(probe, 16, -1, 0, 0);
            probe.x++;
            limit = FX32(probe.x);
        } else if (probe.tile != 0 || probe.chunk == SCROLL_CHUNK_CLOSED) {
            limit = Stage::scrollLimitRight[playerID];
            scrollTargetRight[playerID] = limit;
        } else {
            limit = Stage::viewSides[playerID].right;
        }
        fx32 stop = cameraStops[playerID].right;
        if (stop != 0 && limit > stop)
            limit = stop;
    }
    if (limit != scrollTargetRight[playerID]) {
        if (scrollTargetRight[playerID] > limit)
            Stage::scrollLimitRight[playerID] = Stage::cameraX[playerID] + Stage::cameraWidth[playerID];
        scrollTargetRight[playerID] = limit;
    }
    current = Stage::scrollLimitRight[playerID];
    do {
        current = stepToward(current, limit, step);
    } while ((atOnce || goalSet) && current != limit);
    Stage::scrollLimitRight[playerID] = current;
    if (!Stage::hasSetting(STAGE_WRAP_AROUND))
        Stage::playerLimitRight[playerID] = limit - FX32(1);

    fx32 left = Stage::scrollLimitLeft[playerID];
    fx32 right = Stage::scrollLimitRight[playerID];
    if (right - left == FX32(257)) {
        left += FX32(1);
        Stage::scrollLimitLeft[playerID] = left;
    }
    if (!Game::vsMode && foregrounds[playerID].screenID == FOREGROUND_SHORT_LEFT)
        Stage::scrollLimitLeft[playerID] = left + FX32(1);

    if (Stage::zoomMode == 0) {
        Stage::maxCameraZoom[playerID] = FX32(1);
        if (!(Stage::actorFreezeFlag & 1 << ACTOR_STAGE_ENTITY)
            && right - Stage::scrollLimitLeft[playerID] >= Stage::cameraWidth[playerID]
            && scrollLimitBottom[playerID] - Stage::scrollLimitTop[playerID] >= Stage::cameraHeight[playerID])
            Stage::maxCameraZoom[playerID] = MAX_ZOOM;
    }
    Player* player = Game::getPlayer(playerID);
    if (player != NULL && player->transitioningFlag != 0)
        Stage::maxCameraZoom[playerID] = MAX_ZOOM;

    updateSlopeLift(x, y, playerID);
}

static inline bool isInRoom(const ScrollProbe& probe)
{
    return (probe.tile & SCROLL_TILE_ROOM) || (probe.tile & (SCROLL_TILE_TOP | SCROLL_TILE_BOTTOM));
}

// An edge that is conditional doesn't count before the player has stood on the ground.
static inline void checkCondition(ScrollProbe& probe, u16& conditionalEdges, u32 edge, bool grounded)
{
    if (probe.tile & SCROLL_TILE_CONDITIONAL) {
        probe.edges |= SCROLL_TILE_CONDITIONAL;
        if (grounded)
            conditionalEdges |= edge;
    } else if (conditionalEdges & edge) {
        conditionalEdges &= ~edge;
    }
}

static inline fx32 findBottom(StageLayout& layout, ScrollProbe& probe)
{
    layout.moveScrollProbe(probe, 0, 0, 16, -1);
    probe.y++;
    return FX32(probe.y);
}

void StageLayout::updateBottomLimit(ScrollProbe& probe, fx32 step, s32 playerID, u8 atOnce)
{
    fx32 limit;
    if (!isInRoom(probe)) {
        if (conditionalEdges[playerID] & SCROLL_TILE_BOTTOM)
            conditionalEdges[playerID] &= ~SCROLL_TILE_BOTTOM;
        limit = 0;
        if (probe.chunk == SCROLL_CHUNK_FREE)
            limit = cameraStops[playerID].bottom;
        else if (probe.chunk == SCROLL_CHUNK_CLOSED)
            limit = scrollLimitBottom[playerID];
        if (probe.chunk != SCROLL_CHUNK_CLOSED && limit == 0) {
            probe.edges = SCROLL_TILE_BOTTOM;
            limit = findBottom(*this, probe);
        }
    } else if (autoScrollNodes[playerID] > AUTO_SCROLL_READY) {
        limit = -Stage::viewEnds[playerID].bottom;
    } else {
        limit = cameraStops[playerID].bottom;
        if (limit == 0) {
            checkCondition(probe, conditionalEdges[playerID], SCROLL_TILE_BOTTOM, Stage::playerGrounded[playerID] != 0);
            if (checkScrollProbe(probe))
                limit = scrollLimitBottom[playerID];
            else
                limit = findBottom(*this, probe);
        }
    }

    if (limit != scrollTargetBottom[playerID]) {
        if (scrollTargetBottom[playerID] > limit)
            scrollLimitBottom[playerID] = Stage::cameraY[playerID] + Stage::cameraHeight[playerID];
        scrollTargetBottom[playerID] = limit;
    }
    fx32 current = scrollLimitBottom[playerID];
    do {
        current = stepToward(current, limit, step);
    } while (atOnce && current != limit);
    scrollLimitBottom[playerID] = current;
}

void StageLayout::updateTopLimit(ScrollProbe& probe, fx32 step, s32 playerID, u8 atOnce)
{
    fx32 limit;
    if (!isInRoom(probe) || autoScrollNodes[playerID] > AUTO_SCROLL_READY) {
        if (conditionalEdges[playerID] & SCROLL_TILE_TOP)
            conditionalEdges[playerID] &= ~SCROLL_TILE_TOP;
        limit = cameraStops[playerID].top;
        if (limit == 0) {
            if (probe.chunk == SCROLL_CHUNK_FREE) {
                probe.edges = SCROLL_TILE_TOP;
                moveScrollProbe(probe, 0, 0, -16, 1);
                limit = FX32(probe.y);
            } else if (probe.chunk == SCROLL_CHUNK_CLOSED) {
                limit = Stage::scrollLimitTop[playerID];
            } else {
                limit = -Stage::viewEnds[playerID].top;
            }
        }
    } else {
        limit = cameraStops[playerID].top;
        if (limit == 0) {
            checkCondition(probe, conditionalEdges[playerID], SCROLL_TILE_TOP, Stage::playerGrounded[playerID] != 0);
            if (atOnce) {
                while (checkScrollProbe(probe))
                    probe.y++;
                limit = FX32(probe.y);
            } else if (checkScrollProbe(probe)) {
                limit = Stage::scrollLimitTop[playerID];
            } else {
                moveScrollProbe(probe, 0, 0, -16, 1);
                limit = FX32(probe.y);
            }
        }
    }

    CameraRange& range = cameraRanges[playerID];
    if (range.bottomLine >= probe.position.y || Stage::cameraZoom[playerID] != FX32(1)) {
        fx32 waitingTop = range.waitingTop;
        updateHighestTop(playerID);
        if (range.waitingTop == 0 && waitingTop != 0 && Stage::cameraZoom[playerID] == FX32(1))
            atOnce++;
    }
    if (limit < range.highestTop)
        limit = range.highestTop;
    if (range.waitingTop == 0 && limit != scrollTargetTop[playerID]) {
        if (scrollTargetTop[playerID] < limit)
            Stage::scrollLimitTop[playerID] = Stage::cameraY[playerID];
        scrollTargetTop[playerID] = limit;
    }
    fx32 current = Stage::scrollLimitTop[playerID];
    do {
        current = stepToward(current, limit, step);
    } while (atOnce && current != limit);
    Stage::scrollLimitTop[playerID] = current;
}

void StageLayout::readScrollProbe(ScrollProbe& probe)
{
    if (probe.x < probe.left || probe.x >= probe.right || probe.y < probe.top || probe.y >= probe.bottom) {
        probe.tile = 0;
        probe.chunk = SCROLL_CHUNK_CLOSED;
        return;
    }
    u32 chunk = getScrollChunkID((u16)probe.x, (u16)probe.y);
    probe.chunk = chunk;
    probe.tile = scrollChunks[chunk][(u16)((probe.x >> 4 & 0xF) + (probe.y & 0xF0))];
}

void StageLayout::updateHighestTop(s32 playerID)
{
    CameraRange& range = cameraRanges[playerID];
    if (Stage::cameraOffsetSpecial[playerID] != 0) {
        if (range.highestTop != 0) {
            range.waitingTop = range.highestTop;
            range.highestTop = 0;
        }
    } else if (range.waitingTop != 0 && range.waitingTop <= Stage::scrollY[playerID][Stage::BG_TILES]) {
        range.highestTop = range.waitingTop;
        range.waitingTop = 0;
    }
}
