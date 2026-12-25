// ov010
#include "Game/StageProgress.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Game/StagePath.hpp"
#include "Game/StageView.hpp"
#include "Math/Math.hpp"

#define TO_FX32(x) ((x) << 12)

bool ProgressBarObject::hasStar;
fx32 ProgressBarObject::totalLength;
fx32 ProgressBarObject::starProgress;
s32 ProgressBarObject::lostStarCount;
fx32 ProgressBarObject::playerProgress[2];
fx32 ProgressBarObject::lostStarProgress[LOST_STAR_COUNT];
ProgressBarObject::Path ProgressBarObject::paths[PATH_COUNT];

void ProgressBarObject::updateNode()
{
    nodeStart = pathStart + Stage::getPathLengthTo(path, node);
    nodeLength = Stage::getPathLengthAt(path, node);
    const StagePathNode* nodes = &Stage::stageBlocks.pathNodes[path->nodeOffset] + node;
    angle = -Math::atan2(TO_FX32(-(nodes[1].y - nodes[0].y)), TO_FX32(nodes[1].x - nodes[0].x));
}

fx32 ProgressBarObject::getProgress(u8 newViewID)
{
    if (totalLength == 0)
        return 0;
    fx32 result = -1;
    Vec2 place;
    if (viewID != newViewID && newViewID != NO_VIEW) {
        viewID = newViewID;
        u32 pathID = StageView::getProgressPathID(newViewID);
        path = pathID == 0 ? NULL : Stage::getProgressPath(pathID);
        if (path != NULL) {
            pathStart = paths[pathID - 1].start;
            node = Stage::getNearestPathNode(path, owner->position);
            nodeCount = path->nodeCount;
            if (nodeCount != 0)
                result = FX_Div(pathStart + Stage::getPathLengthTo(path, node), totalLength);
            if (nodeCount < 2) {
                path = NULL;
            } else {
                if (node >= nodeCount - 1)
                    node--;
                updateNode();
            }
        }
    }
    if (path != NULL) {
        // How far it is along the way to the next node, which can be one farther than before.
        bool first = true;
        while (true) {
            const StagePathNode* nodes = &Stage::stageBlocks.pathNodes[path->nodeOffset];
            place.x = (owner->position.x & Game::wrapX) - TO_FX32(nodes[node].x);
            place.y = owner->position.y + TO_FX32(nodes[node].y);
            Vec2 turned = rotate(place.x, place.y, angle);
            place.x = turned.x;
            place.y = turned.y;
            if (place.x < 0) {
                place.x = 0;
                if (node == 0 || !first)
                    break;
                node--;
            } else {
                if (place.x <= nodeLength)
                    break;
                place.x = nodeLength;
                if (node >= nodeCount - 2 || !first)
                    break;
                node++;
            }
            updateNode();
            first = false;
        }
        result = FX_Div(nodeStart + place.x, totalLength);
    }
    return result;
}

void ProgressBarObject::updateCheckpoint()
{
    progress = getProgress(StageView::getAt(owner->position));
    Game::progressBarPosition = progress;
}

void ProgressBarObject::removeStar()
{
    starProgress = 0;
    hasStar = false;
}

void ProgressBarObject::updateStar(bool moved)
{
    if (moved)
        progress = getProgress(StageView::getAt(owner->position));
    starProgress = progress;
    hasStar = true;
}

void ProgressBarObject::addLostStar(bool moved)
{
    if (moved)
        progress = getProgress(StageView::getAt(owner->position));
    if (lostStarCount < LOST_STAR_COUNT) {
        lostStarProgress[lostStarCount] = progress;
        lostStarCount++;
    }
}

void ProgressBarObject::update()
{
    progress = getProgress(owner->viewID);
    playerProgress[owner->linkedPlayerID] = progress;
}

void ProgressBarObject::init(StageActor* owner_)
{
    owner = owner_;
    viewID = NO_VIEW;
    progress = 0;
    if (owner->linkedPlayerID >= 0)
        update();
}

void ProgressBarObject::joinPaths()
{
    fx32 length = 0;
    for (s32 i = 0; i < PATH_COUNT; i++) {
        paths[i].start = length;
        length += paths[i].length;
    }
    totalLength = length;
}

void ProgressBarObject::measurePaths()
{
    const StagePath* path = Stage::stageBlocks.progressPaths;
    for (u32 i = 0; i < Stage::stageBlocksElements[StageBlocks::PROGRESS_PATHS]; i++) {
        u8 id = path->id;
        if (id != 0 && id <= PATH_COUNT)
            paths[(u8)(id - 1)].length = Stage::getPathLength(path);
        path++;
    }
}

void ProgressBarObject::resetPaths()
{
    totalLength = 0;
    playerProgress[0] = -1;
    playerProgress[1] = -1;
    for (s32 i = 0; i < PATH_COUNT; i++) {
        paths[i].length = 0;
        paths[i].start = 0;
    }
    for (s32 i = 0; i < LOST_STAR_COUNT; i++)
        lostStarProgress[i] = 0;
    lostStarCount = 0;
    starProgress = 0;
    hasStar = false;
}
