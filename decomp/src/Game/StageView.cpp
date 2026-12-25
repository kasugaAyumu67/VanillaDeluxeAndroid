#include "Game/Game.hpp"
#include "Game/StageData.hpp"

#define VIEW_MARGIN FX32(128)           // how far out of a view something still counts as in it

bool StageView::Rect::overlaps(const Rect& a, const Rect& b)
{
    s16 distanceX = (s16)(a.x + a.width / 2) - (s16)(b.x + b.width / 2);
    s16 distanceY = (s16)(a.y + a.height / 2) - (s16)(b.y + b.height / 2);
    if (distanceX < 0)
        distanceX = -distanceX;
    if (distanceY < 0)
        distanceY = -distanceY;
    s16 rangeX = (a.width + b.width) / 2;
    s16 rangeY = (a.height + b.height) / 2;
    return distanceX - rangeX < 0 && distanceY - rangeY < 0;
}

bool StageView::Rect::contains(const Vec3& position, const Rect& rect)
{
    fx32 x = position.x & Game::wrapX;
    fx32 y = -position.y;
    fx32 left = rect.x << 12;
    fx32 top = rect.y << 12;
    return x >= left - VIEW_MARGIN && y >= top - VIEW_MARGIN
        && x < left + VIEW_MARGIN + (rect.width << 12) && y < top + VIEW_MARGIN + (rect.height << 12);
}

// A view or a zone by its id, and its place as positions count.
template <class T>
static inline T* findRect(T* list, u32 count, u8 id, Rectangle<fx32>* outRect)
{
    for (u32 i = 0; i < count; i++, list++) {
        if (list->id != id)
            continue;
        const StageView::Rect& rect = *(const StageView::Rect*)list;
        if (outRect != NULL) {
            outRect->x = rect.x << 12;
            outRect->y = -rect.y << 12;
            outRect->width = rect.width << 12;
            outRect->height = rect.height << 12;
        }
        return list;
    }
    return NULL;
}

StageZone* StageZone::get(u8 id, Rectangle<fx32>* outRect)
{
    return findRect(Stage::stageBlocks.zones, Stage::stageBlocksElements[StageBlocks::ZONES], id, outRect);
}

u8 StageView::getAt(const Rect& rect)
{
    const StageView* view = Stage::stageBlocks.views;
    for (u32 i = 0; i < Stage::stageBlocksElements[StageBlocks::VIEWS]; i++, view++) {
        if (Rect::overlaps(rect, view->rect))
            return view->id;
    }
    return 0;
}

u8 StageView::getAt(const Vec3& position)
{
    const StageView* view = Stage::stageBlocks.views;
    for (u32 i = 0; i < Stage::stageBlocksElements[StageBlocks::VIEWS]; i++, view++) {
        if (Rect::contains(position, view->rect))
            return view->id;
    }
    return Stage::NO_VIEW;
}

u16 StageView::getHeight(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->rect.height : 0;
}

u16 StageView::getWidth(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->rect.width : 0;
}

u8 StageView::getProgressPathID(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->progressPathID : 0;
}

u8 StageView::getLightType(u8 viewID)
{
    return get(viewID, NULL)->lightType;
}

u8 StageView::getForegroundID(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->foregroundID : 0;
}

u8 StageView::getTilesetID(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->tilesetID : 0;
}

u8 StageView::getBackgroundID(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->backgroundID : 0;
}

u8 StageView::getCameraSettingsID(u8 viewID)
{
    const StageView* view = get(viewID, NULL);
    return view != NULL ? view->cameraSettingsID : 0;
}

StageView* StageView::get(u8 id, Rectangle<fx32>* outRect)
{
    return findRect(Stage::stageBlocks.views, Stage::stageBlocksElements[StageBlocks::VIEWS], id, outRect);
}

static inline StageScreen* findScreen(StageScreen* screens, u32 count, s32 id)
{
    for (u32 i = 0; i < count; i++) {
        if (screens[i].id == id)
            return &screens[i];
    }
    return screens;
}

StageScreen* Stage::getForeground(s32 id)
{
    return findScreen(stageBlocks.foregrounds, stageBlocksElements[StageBlocks::FOREGROUND], id);
}

StageScreen* Stage::getTileset(s32 id)
{
    return findScreen(stageBlocks.tilesets, stageBlocksElements[StageBlocks::TILESET], id);
}

StageScreen* Stage::getBackground(s32 id)
{
    return findScreen(stageBlocks.backgrounds, stageBlocksElements[StageBlocks::BACKGROUND], id);
}

StageCameraInfo* Stage::getCameraInfo(s32 id)
{
    StageCameraInfo* cameras = stageBlocks.cameras;
    u32 count = stageBlocksElements[StageBlocks::CAMERA];
    for (u32 i = 0; i < count; i++) {
        if ((u8)cameras[i].id == id)
            return &cameras[i];
    }
    return cameras;
}
