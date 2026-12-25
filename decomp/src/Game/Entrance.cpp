#include "Game/Entrance.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Game/StageData.hpp"
#include "Graphics/Fader.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define VS_MUSIC 0x1E
#define FADE_MUSIC_FRAMES 30
#define ZOOM_NONE 0xFF
#define ZOOM_NORMAL 16

namespace Entrance {

u8 targetEntranceID;
u8 connectedPipeReversePath[2];
bool subScreenSpawn[2];
u8 connectedPipePath[2];
u8 spawnEntranceID[2];
u8 transitionFlags[2];
s32 targetAreaID;
StageEntrance* spawnEntrance[2];
Vec2 overriddenSpawnPosition[2];
StageEntrance overriddenEntrance[2];

u8 lockedEntranceFlags[2] = { ENTRANCE_LOCKED_PLAYER_0, ENTRANCE_LOCKED_PLAYER_1 };
u32 vsMusicID = VS_MUSIC;

u8 playerSpawnTypes[ENTRANCE_TYPE_COUNT] = {
    SPAWN_NORMAL,
    SPAWN_NORMAL,
    SPAWN_DOOR,
    SPAWN_PIPE_UP,
    SPAWN_PIPE_DOWN,
    SPAWN_PIPE_LEFT,
    SPAWN_PIPE_RIGHT,
    SPAWN_FALLING,
    SPAWN_GROUND_POUNDING,
    SPAWN_SLIDING,
    SPAWN_SWIMMING,
    SPAWN_TRANSIT_NORMAL,
    SPAWN_TRANSIT_DOOR,
    SPAWN_VS_LUIGI_PIPE,
    SPAWN_SILENT_INVISIBLE_DOOR,
    SPAWN_INVISIBLE_DOOR,
    SPAWN_MINI_PIPE_UP,
    SPAWN_MINI_PIPE_DOWN,
    SPAWN_MINI_PIPE_LEFT,
    SPAWN_MINI_PIPE_RIGHT,
    SPAWN_JUMPING,
    SPAWN_VINE
};

EntranceInfo entranceInfoTable[ENTRANCE_TYPE_COUNT] = {
    { 0, FX32(-16), FX32(8), false },
    { 0, 0, FX32(8), false },
    { FX32(16), FX32(-16), 0, false },
    { FX32(16), FX32(-32), 0, false },
    { FX32(16), FX32(-16), 0, false },
    { FX32(16), FX32(-32), 0, false },
    { 0, FX32(-32), 0, false },
    { 0, 0, FX32(8), false },
    { 0, 0, FX32(8), false },
    { 0, 0, FX32(8), false },
    { 0, 0, 0, false },
    { 0, 0, 0, false },
    { 0, 0, FX32(8), false },
    { 0, 0, 0, false },
    { FX32(8), FX32(-16), 0, true },
    { FX32(8), FX32(-16), 0, false },
    { FX32(8), FX32(-16), 0, true },
    { FX32(8), FX32(-16), 0, true },
    { FX32(8), FX32(-16), 0, true },
    { FX32(8), FX32(-16), 0, true },
    { 0, 0, FX32(8), false },
    { 0, 0, FX32(8), false }
};

void overrideSpawnPosition(s32 playerID, fx32 x, fx32 y)
{
    overriddenSpawnPosition[playerID].x = x;
    overriddenSpawnPosition[playerID].y = y;
    subScreenSpawn[playerID] = (transitionFlags[playerID] & TRANSITION_SUB_SCREEN) != 0;
}

void switchVSMusic()
{
    vsMusicID = vsMusicID == 0 ? VS_MUSIC : 0;
}

void resetVSMusic()
{
    vsMusicID = 0;
}

static inline StageView* getSpawnView(s32 playerID)
{
    u8 viewID = spawnEntrance[playerID]->viewID;
    return viewID == Stage::NO_VIEW ? NULL : StageView::get(viewID, NULL);
}

u32 getSpawnMusic(s32 playerID)
{
    if (Game::isVS())
        return vsMusicID;
    StageView* view = getSpawnView(playerID);
    return view == NULL ? 0 : view->bgmID;
}

u16 getViewRightBoundary(s32 playerID)
{
    StageView* view = getSpawnView(playerID);
    return view == NULL ? NO_BOUNDARY : view->rect.x + view->rect.width;
}

u16 getViewLeftBoundary(s32 playerID)
{
    StageView* view = getSpawnView(playerID);
    return view == NULL ? NO_BOUNDARY : view->rect.x;
}

u16 getViewBottomBoundary(s32 playerID)
{
    StageView* view = getSpawnView(playerID);
    return view == NULL ? NO_BOUNDARY : view->rect.y + view->rect.height;
}

u16 getViewTopBoundary(s32 playerID)
{
    StageView* view = getSpawnView(playerID);
    return view == NULL ? NO_BOUNDARY : view->rect.y;
}

void overrideEntrance(fx32 x, fx32 y, u8 playerID, EntranceType type, EntranceFlags flags, u8 viewID)
{
    u8 entranceFlags = flags | ENTRANCE_EXIT_ONLY | ENTRANCE_ALIGNED_X;
    if (x & FX32(8))
        entranceFlags &= ~ENTRANCE_ALIGNED_X;
    if (viewID == Stage::NO_VIEW)
        viewID = StageView::getAt(Vec3(x, y, 0));

    StageEntrance& entrance = overriddenEntrance[playerID];
    entrance.id = playerID;
    entrance.x = x >> 16;
    entrance.y = -y >> 16;
    entrance.cameraX = 0;
    entrance.cameraY = 0;
    entrance.targetStageArea = 0;
    entrance.targetStageIndex = 0;
    entrance.targetStageGroup = 0;
    entrance.targetEntrance = 0;
    entrance.cameraZoom = ZOOM_NORMAL;
    entrance.type = type;
    entrance.flags = entranceFlags;
    entrance.unk10 = 0;
    entrance.unk11 = 0;
    entrance.viewID = viewID;
    entrance.targetWorldmapNode = 0;

    spawnEntrance[playerID] = &entrance;
    spawnEntranceID[playerID] = -(playerID + 1);
    targetAreaID = Stage::loadedAreaID;
}

void setSpawnEntrance(u8 entranceID, s32 playerID)
{
    spawnEntranceID[playerID] = entranceID;
    StageEntrance* entrances = getEntranceBlock();
    spawnEntrance[playerID] = &entrances[getEntranceIndex(entranceID)];
#ifdef NSMB_PC
    if (PC_value(PC_TEST_PLACE) != 0) {
        StageEntrance& place = *spawnEntrance[playerID];
        place.x = (u32)PC_value(PC_TEST_PLACE) >> 16;
        place.y = PC_value(PC_TEST_PLACE);
        place.cameraX = 0;
        place.cameraY = 0;
        place.type = ENTRANCE_NORMAL;
        place.flags = 0;
        place.viewID = StageView::getAt(Vec3(place.x << 12, -(place.y << 12), 0));
    }
#endif
}

u32 getEntranceIndex(u8 entranceID)
{
    StageEntrance* entrance = getEntranceBlock();
    s32 count = getEntranceCount();
    for (s32 i = 0; i < count; i++, entrance++) {
        if (entrance->id == entranceID)
            return i;
    }
    return 0;
}

u32 getEntranceCount()
{
    return Stage::stageBlocksElements[StageBlocks::ENTRANCES];
}

StageEntrance* getEntrance(u8 entranceID)
{
    s8 id = entranceID;
    if (id < 0)
        return spawnEntrance[-1 - id];
    StageEntrance* entrances = getEntranceBlock();
    return &entrances[getEntranceIndex(entranceID)];
}

StageEntrance* getEntranceBlock()
{
    return Stage::stageBlocks.entrances;
}

fx32 getEntranceZoom(u8 entranceID)
{
    s32 zoom = getEntrance(entranceID)->cameraZoom;
    if (zoom == ZOOM_NONE)
        return 0;
    if (zoom == 0)
        zoom = ZOOM_NORMAL;
    if (zoom < ZOOM_NORMAL / 2)
        zoom = ZOOM_NORMAL / 2;
    if (zoom > ZOOM_NORMAL * 3 / 2)
        zoom = ZOOM_NORMAL * 3 / 2;
    return StageLayout::clampZoom(zoom * (FX32(1) / ZOOM_NORMAL));
}

PlayerSpawnType getEntranceSpawnType(u8 entranceID)
{
    u8 type = getEntrance(entranceID)->type;
    if (type >= ENTRANCE_TYPE_COUNT)
        return SPAWN_NORMAL;
    return (PlayerSpawnType)playerSpawnTypes[type];
}

Vec3 accessSpawnEntrance(u8 playerID)
{
    if (Game::isVS()) {
        u8 entranceID = Stage::stageBlocks.header->entrances[Game::getPlayerCharacter(playerID) == MARIO ? 0 : 1];
        setSpawnEntrance(entranceID, playerID);
        return accessEntrance(entranceID, playerID);
    }
    if (overriddenSpawnPosition[playerID].x == 0 && overriddenSpawnPosition[playerID].y == 0) {
        u8 entranceID = Stage::getStartEntranceID(playerID);
        setSpawnEntrance(entranceID, playerID);
        return accessEntrance(entranceID, playerID);
    }
    Vec3 position(overriddenSpawnPosition[playerID].x, overriddenSpawnPosition[playerID].y, 0);
    overrideEntrance(position.x, position.y, playerID, ENTRANCE_OVERRIDDEN_NORMAL,
                     subScreenSpawn[playerID] ? ENTRANCE_SUB_SCREEN : (EntranceFlags)0, Stage::NO_VIEW);
    return position;
}

Vec3 accessEntrance(u8 entranceID, s8 playerID)
{
    const StageEntrance* entrance = getEntrance(entranceID);
    Vec3 position(entrance->x << 12, -entrance->y << 12, 0);
    const EntranceInfo& info = entranceInfoTable[entrance->type];
    position.x += info.x;
    position.y += info.y;
    if (!(entrance->flags & ENTRANCE_ALIGNED_X))
        position.x += info.shiftX;
    if (info.markUsedFlag)
        Stage::closedEntrances |= 1 << playerID;
    else
        Stage::closedEntrances &= ~(1 << playerID);
    return position;
}

bool switchArea()
{
    // The music goes on when the next area has the same.
    s32 area;
    if (Stage::getSecondsLeft() != 0 && Stage::splitAreaID(targetAreaID, NULL, NULL, &area)) {
        u8 music = Stage::areaMusic[area];
        if (music == 0xFF || (music < Stage::NO_AREA_MUSIC && music != SND::bgmSeqID))
            SND::stopStageBGM(FADE_MUSIC_FRAMES);
    }
    Stage::switchScene(SCENE_STAGE, Stage::makeSceneSettings(targetEntranceID, targetAreaID));
    return false;
}

void reloadArea(u8 arg)
{
    targetAreaID = Stage::loadedAreaID;
    inPlaceChange[Game::localPlayerID] = IN_PLACE_REQUESTED;
    inPlaceChangeArg[Game::localPlayerID] = arg;
    Stage::requests |= Stage::REQUEST_RELOAD_AREA;
}

void setTargetArea(u8 entranceID, u8 stageArea)
{
    if (stageArea == 0)
        targetAreaID = Stage::loadedAreaID;
    else
        targetAreaID = Stage::getAreaID(Stage::stageGroup, Stage::stageID, stageArea - 1);
    targetEntranceID = entranceID;
}

void setTargetEntrance(const StageEntrance& entrance)
{
    if (entrance.targetStageArea == 0)
        targetAreaID = Stage::loadedAreaID;
    else {
        u8 stage = entrance.targetStageIndex == 0 ? Stage::stageID : entrance.targetStageIndex - 1;
        u8 group = entrance.targetStageGroup == 0 ? Stage::stageGroup : entrance.targetStageGroup - 1;
        targetAreaID = Stage::getAreaID(group, stage, entrance.targetStageArea - 1);
    }
    targetEntranceID = entrance.targetEntrance;
}

// The box in which an entrance can be used.
static inline void getEntranceSize(u8 type, fx32& width, fx32& height)
{
    switch (type) {
    default:
        width = FX32(32);
        height = FX32(16);
        break;
    case ENTRANCE_SILENT_INVISIBLE_DOOR:
    case ENTRANCE_MINI_PIPE_UP:
    case ENTRANCE_MINI_PIPE_DOWN:
    case ENTRANCE_MINI_PIPE_LEFT:
    case ENTRANCE_MINI_PIPE_RIGHT:
        width = FX32(16);
        height = FX32(16);
        break;
    case ENTRANCE_INVISIBLE_DOOR:
        width = FX32(48);
        height = FX32(16);
        break;
    case ENTRANCE_PIPE_LEFT:
    case ENTRANCE_PIPE_RIGHT:
        width = FX32(16);
        height = FX32(32);
        break;
    }
}

// Chooses how the picture closes on the way to the target.
static inline void setTransition(u8 flags, s32 playerID)
{
    u8& transition = transitionFlags[playerID];
    transition &= ~(TRANSITION_FROM_MAIN_SCREEN | TRANSITION_FROM_SUB_SCREEN);
    u8& shape = Game::fader.fadeMaskShape[playerID];
    shape = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(playerID));
    if (flags & ENTRANCE_WIPE_FADE) {
        if (!(transition & TRANSITION_SUB_SCREEN)) {
            shape = FadeMask::SLIDE_DOWN;
            transition |= TRANSITION_FROM_MAIN_SCREEN | TRANSITION_SUB_SCREEN;
        } else {
            shape = FadeMask::SLIDE_UP;
            transition |= TRANSITION_FROM_SUB_SCREEN | TRANSITION_SUB_SCREEN;
        }
    } else if (getEntrance(targetEntranceID)->flags & ENTRANCE_SUB_SCREEN) {
        if (!(transition & TRANSITION_SUB_SCREEN))
            transition |= TRANSITION_FROM_MAIN_SCREEN;
    } else {
        if (transition & TRANSITION_SUB_SCREEN)
            transition |= TRANSITION_FROM_SUB_SCREEN;
    }
}

EntranceUseResult tryUseEntrance(fx32 x, fx32 y, s32 playerID)
{
    x &= Game::wrapX;
    y = -y;
    const StageEntrance* entrance = getEntranceBlock();
    s32 count = getEntranceCount();
    for (s32 i = 0; i < count; i++, entrance++) {
        u8 flags = entrance->flags;
        if (flags & ENTRANCE_EXIT_ONLY || flags & lockedEntranceFlags[playerID])
            continue;
        fx32 left = entrance->x << 12;
        fx32 top = entrance->y << 12;
        fx32 width, height;
        getEntranceSize(entrance->type, width, height);
        if (x < left || x >= left + width || y < top || y >= top + height)
            continue;

        if (flags & ENTRANCE_CONNECTED_PIPE) {
            if (Stage::getPath(entrance->targetStageIndex) == NULL)
                return USE_NOTHING;
            connectedPipePath[playerID] = entrance->targetStageIndex;
            connectedPipeReversePath[playerID] = entrance->targetStageArea;
            return USE_CONNECTED_PIPE;
        }
        if (entrance->unk11 != 0) {
            targetEntranceID = i;
            targetAreaID = -1;
            inPlaceChange[playerID] = IN_PLACE_REQUESTED;
            u8 arg = entrance->unk11 - 1;
            inPlaceChangeArg[playerID] = arg < 8 ? arg : 0;
        } else {
            setTargetEntrance(*entrance);
            setTransition(flags, playerID);
        }
        return USE_REGULAR;
    }
    return USE_NOTHING;
}

bool setTargetEntrance(u8 entranceID)
{
    StageEntrance* entrances = getEntranceBlock();
    setTargetEntrance(entrances[getEntranceIndex(entranceID)]);
    return true;
}

}
