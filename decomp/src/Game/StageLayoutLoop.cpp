// ov000
#include "Entity/Process.hpp"
#include "Entity/Actor.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

// Parts of a stage that begin again when the player takes the wrong way.

#define SFX_TRAP_PASSED 0x13C
#define SFX_TRAPPED 0x13D

#define TO_TILE(pixels) ((pixels) & 0xFFF0)
#define TO_PIXEL(value) ((u16)((value) >> 12))
#define SCREEN_COLUMN FX32(16)

#define BG2_WIDTH 464                       // of the level's tiles in it

// The new columns begin so far out of the screen.
#define COLUMNS_LEFT 0x70
#define COLUMNS_RIGHT 0x60

#define OBJECT_0x41 0x41
#define OBJECT_0x41_PLACE FX32(0x878)

void StageLayout::addLoopPart(const StageBox& box, fx32 startX, u8 viewID, u8 goesLeft, u8 index)
{
    LoopPart& part = loops[viewID].parts[index];
    if (part.box.top != 0)
        return;
    part.startX = startX;
    part.box = box;
    part.goesLeft = goesLeft;
    loops[viewID].partCount++;
    Stage::lookDisabled[Game::localPlayerID] = true;
}

void StageLayout::addLoopTrap(const StageBox& box, u8 viewID, u8 index)
{
    LoopPart& part = loops[viewID].parts[index];
    LoopTrap& trap = part.traps[part.trapCount];
    trap.box = box;
    trap.passed = false;
    part.trapCount++;
}

void StageLayout::enterLoop(const Vec3& position, s32 playerID)
{
    LoopView& view = loops[viewIDs[playerID]];
    if (view.partCount == 0 || currentLoops[playerID] != 0)
        return;
    fx32 y = -position.y;
    for (u8 i = 0; i < view.partCount; i++) {
        if (view.parts[i].box.contains(position.x, y)) {
            currentLoops[playerID] = i + 1;
            loopRepeats[playerID] = 0;
            loopTrapsPassed[playerID] = 0;
#ifdef NSMB_PC
            view.parts[i].cameBack = false;
#endif
            return;
        }
    }
}

void StageLayout::updateLoop(const Vec3& position, s32 playerID)
{
    u8 found = 0;
    loopExits[playerID] = false;
    if (currentLoops[playerID] == 0)
        return;
    u8 viewID = viewIDs[playerID];
    LoopPart& part = loops[viewID].parts[(u8)(currentLoops[playerID] - 1)];
    fx32 y = -position.y;
    if (part.box.contains(position.x, y))
        found++;

    if (found == 0) {
        if (loopRepeats[playerID] != 0) {
            if (part.goesLeft) {
                if (part.box.left >= position.x)
                    found++;
            } else if (part.box.right <= position.x) {
                found++;
            }
        }
        if (found != 0) {
            loopExits[playerID] = true;
        } else {
            loopColumnLeft = 0;
            loopColumnRight = 0;
            loopRepeats[playerID] = 0;
            currentLoops[playerID] = 0;
        }
        for (u8 i = 0; i < part.trapCount; i++)
            part.traps[i].passed = false;
        return;
    }

#ifdef NSMB_PC
    if (part.cameBack && Stage::cameraX[playerID] > part.startX + SCREEN_COLUMN)
        part.cameBack = false;
#endif
    if (loopRepeats[playerID] != 0)
        return;
    for (u8 i = 0; i < part.trapCount; i++) {
        LoopTrap& trap = part.traps[i];
        if (trap.box.left <= position.x && trap.box.right > position.x) {
            if (trap.box.top < y && trap.box.bottom > y) {
                if (trap.passed)
                    continue;
                // What comes into the picture now is the start.
                part.shiftY = TO_TILE(TO_PIXEL(y)) - loadedTop;
                u16 start = TO_TILE(TO_PIXEL(part.startX));
                part.shiftX = start - loadedLeft;
                if (part.goesLeft) {
                    loopColumnLeft = start;
                    loadedLeft += COLUMNS_LEFT;
                } else {
                    loopColumnRight = start;
                    loadedRight -= COLUMNS_RIGHT;
                }
                loopRepeats[playerID] = viewID + 1;
                loopTrapsPassed[playerID] = 0;
                SND::playSFX(SFX_TRAPPED);
                return;
            }
            if (!trap.passed) {
                loopTrapsPassed[playerID]++;
                SND::playSFX(SFX_TRAP_PASSED);
                (*(u8*)&trap.passed)++;
            }
        }
    }
}

void StageLayout::leaveLoop(s32 playerID)
{
    loopColumnLeft = 0;
    loopColumnRight = 0;
    Player* player = Game::getPlayer(playerID);
#ifdef NSMB_PC
    // pc/screen/level.cpp draws the part's end in front of its start until that is out of the picture.
    loops[(u8)(loopRepeats[playerID] - 1)].parts[(u8)(currentLoops[playerID] - 1)].cameBack = true;
#endif
    const LoopPart& part = loops[(u8)(loopRepeats[playerID] - 1)].parts[(u8)(currentLoops[playerID] - 1)];
    fx32 oldX = player->position.x;
    player->position.x = oldX & (SCREEN_COLUMN - 1);
    player->position.x += part.startX;
    u16 left = TO_TILE(part.startX >> 12);
    loadedLeft = left;
    loadedRight = left + BG2_WIDTH;

    fx32 distance = oldX - player->position.x;
    Actor* object = (Actor*)ProcessManager::getNextObjectByObjectID(OBJECT_0x41, NULL);
    if (object != NULL && object->position.x == OBJECT_0x41_PLACE)
        object->position.x -= distance & ~(SCREEN_COLUMN - 1);
    Stage::cameraX[playerID] -= distance & ~(SCREEN_COLUMN - 1);
    loopRepeats[playerID] = 0;
}
