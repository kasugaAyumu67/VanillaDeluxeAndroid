// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"

#define CHALLENGE_PATIENCE 40           // seconds
#define NO_BACKGROUND TILESET_COUNT

#define TILESET_NOT_WATCHED 0x2F        // no course with it ends for standing still

#define TO_PIXEL(value) ((s16)((value) >> 12))

bool StageLayout::isChallengeStuck()
{
    u8 still = 0;
    u32 playerID = Game::localPlayerID;
    if (tileset == TILESET_NOT_WATCHED)
        return false;
    if (Stage::challengeMode == CHALLENGE_NO_LEFT_SCROLL) {
        fx32 left = Stage::lockedLeft[playerID];
        if (left == challengeLeft[playerID]) {
            still++;
        } else {
            challengeLeft[playerID] = left;
            challengeTime[playerID] = Stage::getSecondsLeft();
        }
    }
    if (Stage::challengeMode == CHALLENGE_NO_DOWN_SCROLL) {
        fx32 bottom = Stage::lockedBottom[playerID];
        if (bottom == challengeBottom[playerID]) {
            still++;
        } else {
            challengeBottom[playerID] = bottom;
            challengeTime[playerID] = Stage::getSecondsLeft();
        }
    }
    if (still != 0 && challengeTime[playerID] - Stage::getSecondsLeft() >= CHALLENGE_PATIENCE) {
        challengeLeft[playerID] = 0;
        challengeBottom[playerID] = 0;
        challengeTime[playerID] = Stage::getSecondsLeft();
        return true;
    }
    return false;
}

// Only the left and the right side are used. For the other two the place, downward, is compared with an upward one.
void StageLayout::stopCamera(s32 position, u32 side)
{
    fx32 place = position << 12;
    u32 playerID = Game::localPlayerID;
    switch (side) {
    case CAMERA_RIGHT:
        if (place > Stage::viewSides[playerID].right)
            place = Stage::viewSides[playerID].right;
        cameraStops[playerID].right = place;
        break;
    case CAMERA_LEFT:
        if (place < Stage::viewSides[playerID].left)
            place = Stage::viewSides[playerID].left;
        cameraStops[playerID].left = place;
        break;
    case CAMERA_BOTTOM:
        if (place > Stage::viewEnds[playerID].bottom)
            place = Stage::viewEnds[playerID].bottom;
        cameraStops[playerID].bottom = place;
        break;
    case CAMERA_TOP:
        if (place < Stage::viewEnds[playerID].top)
            place = Stage::viewEnds[playerID].top;
        cameraStops[playerID].top = place;
        break;
    }
}

bool StageLayout::isBossBackground(u32 screenID)
{
    for (u16 i = 0; bossBackgrounds[i] != NO_BACKGROUND; i++) {
        if (screenID == bossBackgrounds[i])
            return true;
    }
    return false;
}

void StageLayout::resetScroll()
{
    for (u8 viewID = 0; viewID < 16; viewID++) {
        for (s8 kind = SCROLL_ROOM_KINDS - 1; kind >= 0; kind--) {
            for (u8 i = 0; i < SCROLL_ROOM_COUNT; i++) {
                ScrollRoom& room = scrollRooms[viewID][kind][i];
                if ((room.flags & ScrollRoom::IS_COMPLETE) == ScrollRoom::IS_COMPLETE) {
                    addScrollRoom(room);
                    room.clear();
                }
            }
        }
    }

    Vec3 focus;
    for (u8 playerID = 0; playerID < Wifi::getCommunicatingConsoleCount(); playerID++) {
        if (Game::getPlayer(playerID) != NULL) {
            focus = Stage::cameraFocus[playerID];
            updateScrollLimits(TO_PIXEL(focus.x), -(focus.y >> 12), playerID, false);
            updateAffineCenters(focus, playerID);
            updateAffineMatrices(playerID);
            updateCameraSize(playerID);
            updateScroll(focus, Stage::cameraSpeed[playerID], playerID);
        }
        if (playerID == (u8)Game::localPlayerID) {
            if (rasterPage != RASTER_OFF) {
                buildRaster(playerID);          // both pages
                buildRaster(playerID);
            }
            updateBackgrounds(playerID);
        }
    }
}
