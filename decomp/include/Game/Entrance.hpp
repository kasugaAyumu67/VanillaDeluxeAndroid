#pragma once

#include "Game/StageLayout.hpp"

enum PlayerSpawnType {              // how the player comes in
    SPAWN_NORMAL,
    SPAWN_PIPE_UP,
    SPAWN_PIPE_DOWN,
    SPAWN_PIPE_LEFT,
    SPAWN_PIPE_RIGHT,
    SPAWN_DOOR,
    SPAWN_FALLING,
    SPAWN_GROUND_POUNDING,
    SPAWN_SLIDING,
    SPAWN_SWIMMING,
    SPAWN_TRANSIT_NORMAL,
    SPAWN_TRANSIT_DOOR,
    SPAWN_VS_LUIGI_PIPE,
    SPAWN_JUMPING,
    SPAWN_SILENT_INVISIBLE_DOOR,
    SPAWN_INVISIBLE_DOOR,
    SPAWN_VINE,
    SPAWN_MINI_PIPE_UP,
    SPAWN_MINI_PIPE_DOWN,
    SPAWN_MINI_PIPE_LEFT,
    SPAWN_MINI_PIPE_RIGHT
};

enum EntranceTransitionFlags {      // how the picture changes, bits
    TRANSITION_SUB_SCREEN = 1,      // the player is on the bottom screen
    TRANSITION_FROM_MAIN_SCREEN = 2,
    TRANSITION_FROM_SUB_SCREEN = 4,
    TRANSITION_CIRCLE_FADE = 8
};

enum EntranceUseResult {            // what tryUseEntrance() found
    USE_NOTHING,
    USE_REGULAR,
    USE_CONNECTED_PIPE,
    USE_TYPE_MASK = 0xF,
    USE_MINI_PIPE = 0x10
};

// Where the player stands, from the entrance's own place.
struct EntranceInfo {
    fx32 x;
    fx32 y;
    fx32 shiftX;                    // added without ENTRANCE_ALIGNED_X
    s32 markUsedFlag;               // the entrance stays closed until the player has left it
};
CHECK_SIZEOF(EntranceInfo, 0x10);

// Going from one place of a stage to another: pipes, doors and what else leads somewhere.
namespace Entrance {

extern u8 lockedEntranceFlags[2];           // EntranceFlags a player can't use
extern u32 vsMusicID;                       // SND::Internal::Music
extern u8 playerSpawnTypes[ENTRANCE_TYPE_COUNT];    // PlayerSpawnType
extern EntranceInfo entranceInfoTable[ENTRANCE_TYPE_COUNT];

// Where the player goes next.
extern u8 targetEntranceID;
extern s32 targetAreaID;

// Of each player: the way in that was taken last.
extern u8 spawnEntranceID[2];
extern StageEntrance* spawnEntrance[2];
extern u8 transitionFlags[2];               // EntranceTransitionFlags
extern u8 connectedPipePath[2];             // the id of the path the pipe follows
extern u8 connectedPipeReversePath[2];      // it goes from the path's end to its start

// A place that isn't in the area's file, for getting back to where the player was.
extern Vec2 overriddenSpawnPosition[2];
extern bool subScreenSpawn[2];
extern StageEntrance overriddenEntrance[2];

// Changing the place without another scene.
enum InPlaceChange {
    IN_PLACE_NONE,
    IN_PLACE_DONE,
    IN_PLACE_REQUESTED
};
extern u8 inPlaceChange[2];                 // InPlaceChange
extern u8 inPlaceChangeArg[2];              // the entrance's unk11, less one

void overrideSpawnPosition(s32 playerID, fx32 x, fx32 y);
void overrideEntrance(fx32 x, fx32 y, u8 playerID, EntranceType type, EntranceFlags flags, u8 viewID);

void switchVSMusic();
void resetVSMusic();
u32 getSpawnMusic(s32 playerID);

// The edges of the view the player comes into, in pixels, or NO_BOUNDARY.
enum { NO_BOUNDARY = 0xFFFF };
u16 getViewRightBoundary(s32 playerID);
u16 getViewLeftBoundary(s32 playerID);
u16 getViewBottomBoundary(s32 playerID);
u16 getViewTopBoundary(s32 playerID);

// Entrances have ids from 0. -1 and -2 are the ones the two players came in through.
void setSpawnEntrance(u8 entranceID, s32 playerID);
u32 getEntranceIndex(u8 entranceID);
u32 getEntranceCount();
StageEntrance* getEntrance(u8 entranceID);
StageEntrance* getEntranceBlock();
fx32 getEntranceZoom(u8 entranceID);
PlayerSpawnType getEntranceSpawnType(u8 entranceID);

// Where a player appears.
Vec3 accessSpawnEntrance(u8 playerID);
Vec3 accessEntrance(u8 entranceID, s8 playerID);

bool switchArea();                          // to the target, through the fader
void reloadArea(u8 unk);
void setTargetArea(u8 entranceID, u8 stageArea);    // stageArea from 1; 0 for the same one
void setTargetEntrance(const StageEntrance& entrance);
bool setTargetEntrance(u8 entranceID);

// Whether an entrance is at a position; makes its other end the target.
EntranceUseResult tryUseEntrance(fx32 x, fx32 y, s32 playerID);

}
