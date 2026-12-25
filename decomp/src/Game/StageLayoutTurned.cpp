// ov000
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"

// What a stage that is there upright and turned does to its tiles and objects.

#define TILE_PIXELS 16
#define TO_TILE(pixels) ((pixels) & 0xFFF0)
#define TO_PIXEL(value) ((u16)((value) >> 12))

void StageLayout::destroyObjects(u16 objectID)
{
    Base* object = ProcessManager::getNextObjectByObjectID(objectID, NULL);
    while (object != NULL) {
        object->destroy();
        object = ProcessManager::getNextObjectByObjectID(objectID, object);
    }
}

u32 StageLayout::changeTurnedTile(u32 x, u32 y, u16 newTile, s32 playerID)
{
    u16 right = TO_PIXEL(Stage::viewSides[playerID].right);
    u16 bottom = TO_PIXEL(-Stage::viewEnds[playerID].bottom);
    if (turnOffset != 0) {
        x = (u16)((u16)((u16)(right - TILE_PIXELS) - (u16)TO_TILE(x)) + TO_PIXEL(Stage::viewSides[playerID].left));
        y = (u16)((u16)((u16)(bottom - TILE_PIXELS) - (u16)TO_TILE(y)) + TO_PIXEL(-Stage::viewEnds[playerID].top));
    }
    u16& tile = getTile(x, y);
    if (!Game::isVS() && isLastingTile(tile))
        setTileCleared(x, y);
    u32 oldTile = tile;
    tile = newTile;

    u16 last = right - TILE_PIXELS;
    u16 turnedX = (u16)(last - (u16)TO_TILE(x)) + (u16)(last + TILE_PIXELS);
    u16 turnedY = (u16)((u16)(bottom - TILE_PIXELS) - (u16)TO_TILE(y)) + TO_PIXEL(-Stage::viewEnds[playerID].top);
    getTile(turnedX, turnedY) = newTile;
    return oldTile;
}

void StageLayout::moveObjectsToTurned(s32 playerID)
{
    Actor* actor = (Actor*)ProcessManager::getNextObjectByType(OBJECT_ACTOR, NULL);
    while (actor != NULL) {
        actor->position.x = actor->position.x - Stage::scrollX[playerID][Stage::BG_TILES] + turnedCameraX;
        actor->position.y = -(-actor->position.y - Stage::scrollY[playerID][Stage::BG_TILES] + turnedCameraY);
        actor = (Actor*)ProcessManager::getNextObjectByType(OBJECT_ACTOR, actor);
    }
}
