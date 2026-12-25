#pragma once

#include "Game/StageLayout.hpp"
#include "Nitro/Gx.hpp"

class StageEntity;

enum ChallengeMode {                // the camera rules of a world's secret challenge courses
    CHALLENGE_NONE,
    CHALLENGE_NO_LEFT_SCROLL,
    CHALLENGE_NO_DOWN_SCROLL,
    CHALLENGE_ARROW_ICON_ONLY,
    CHALLENGE_DISABLED = 0x80       // the area has one, but it isn't being played
};

// Overlays with the code of a stage's objects are loaded into slots; an area's file says which one goes into each.
enum ObjectBankSlots {
    OBJECT_BANK_SLOTS = 16,
    OBJECT_BANK_CHOICES = 10        // overlays that fit in one slot
};

// The stage being played.
class Actor;

namespace Stage {

enum ExitFlag {                     // how the player left it, bits
    EXIT_NONE = 0,
    EXIT_LEVEL_BEATEN = 1,
    EXIT_MUSHROOM_HOUSE = 2,
    EXIT_RETURN_TO_MAP = 4,
    EXIT_WARP_CANNON = 8
};

enum Group {                        // the numbers of a stage's first part
    GROUP_WORLD_1,                  // and so on to world 8
    GROUP_WORLD_8 = 7,
    GROUP_TOAD_HOUSE,
    GROUP_VS,
    GROUP_COUNT = 11
};

enum Request {                      // what the stage's scene does before its next frame, bits
    REQUEST_LOCK_PLAYER_0 = 1,      // everything stands still while the player changes
    REQUEST_LOCK_PLAYER_1 = 2,
    REQUEST_UNLOCK_PLAYER_0 = 4,
    REQUEST_UNLOCK_PLAYER_1 = 8,
    REQUEST_MEGA_GROUND_POUND_0 = 0x10,
    REQUEST_MEGA_GROUND_POUND_1 = 0x20,
    REQUEST_MEGA_WALK = 0x40,
    REQUEST_MEGA_POUND = 0x80,
    REQUEST_LOCK_ALL = 0x100,       // while the picture moves to another part
    REQUEST_UNLOCK_ALL = 0x200,
    REQUEST_RELOAD_AREA = 0x400,
    STAGE_WRAPS_AT_FULL_WIDTH = 0x1000,     // too far for anything to show at both ends
    REQUEST_UNLOCK_AFTER_ENTRANCE = 0x2000, // everything moves again once the player has come in
    STAGE_PLAYER_CAME_IN = 0x4000,
    STAGE_HIDES_HUD = 0x8000
};

enum Status {                       // bits
    STATUS_STARTED = 1,
    STATUS_LEAVING = 2              // for the map: what was kept for the stage's areas can go
};

enum MegaInteraction {              // what a mega player does to everything in megaInteractionViews, bits
    MEGA_WALK = 1,
    MEGA_POUND = 2
};

// A stage's number: the group, the stage in it, the act.
extern u8 stageGroup;               // Group
extern u8 stageID;
extern u8 actID;                    // which area the stage starts in
extern u8 loadedArea;               // the area the player is in, counted within the stage
extern s32 loadedAreaID;            // its number among all areas; -1 before the first one
extern bool levelStarting;          // from loadLevel() until the first area runs; an area entered later isn't a start

extern u8 status;                   // Status

extern u8 challengeMode;            // ChallengeMode
extern u8 challengeModeEnabled;     // 0 or 1; the stage select screen also sets 2

extern u8 starCoins;                // the ones found in this run, bits
extern u8 checkpointStarCoins;      // the ones that count when it starts from the checkpoint
extern u8 newStarCoins;             // found in this frame

// The area's file and what it holds.
extern StageBlocks stageBlocks;
extern u32 stageBlocksSize[StageBlocks::BLOCK_COUNT];
extern u32 stageBlocksElements[StageBlocks::BLOCK_COUNT];
extern const u32 stageBlockUnitSize[StageBlocks::BLOCK_COUNT];
extern const char* const stageGroupNames[];
extern StageLayout* stageLayout;

// Each view's objects stand together in the file, in order of x.
enum { VIEW_COUNT = 32, NO_VIEW = 0xFF };
extern StageObject* viewObjects[VIEW_COUNT];        // the first one of each view
extern s32 viewObjectCounts[VIEW_COUNT];
extern s32 viewObjectIndices[VIEW_COUNT];           // where the first one is in the file

extern u8 areaMusic[4];             // the music of each of the stage's areas, by its first view

extern u64 events;                  // a bit for each, on or off
enum EventTimerFlag {
    EVENT_TURNS_ON = 1,             // when the time is up; else off
    EVENT_TICKS = 2                 // with a sound
};
extern u8 eventTimerFlags[64];      // EventTimerFlag
extern s32 eventTimers[64];         // frames
void endEventTimers();              // all at once, as if their time were up
// For a new area: 8 to 15 and those from 40 on start again, the others stay on. The stage's start sets the first 8 too.
void restartEvents(bool stageStarting);

// Which actors stand still or aren't drawn: bits of their category.
extern u8 actorFreezeFlag;
extern u8 actorHideFlag;

extern Actor* anonymousActor;       // the owner of colliders and platforms that only have a position
extern bool freezeFlag;             // every entity stands still
extern bool fenceFreezeFlag;        // while a player turns with a fence
extern u8 exclusiveFlag;            // set while something runs that there is only one of: an eruption, a Skeeter's attack
extern bool paused;
extern u8 spawningDisabled;         // no more objects of the area's file appear

extern u32 requests;                // Request

enum EndFlag {                      // how far the stage's end has got, bits
    END_PLAYER_0 = 1,               // this player has won
    END_PLAYER_1 = 2,
    END_ANY_PLAYER = END_PLAYER_0 | END_PLAYER_1,
    END_WALKS_PLAYER_0 = 4,         // the player has left the pole
    END_WALKS_PLAYER_1 = 8,
    END_OVER = 0x10,                // the scene leaves the stage
    END_BEGINS_ZOOM = 0x20,         // to the player that has won
    END_CAMERA_TURNS = 0x200,       // the camera's close-up
    END_SHOWS_CLEAR = 0x400,        // the message, to the player that has won
    END_CAMERA_STOPS = 0x2000,
    END_MESSAGE_LEAVES = 0x4000,    // that of StageFX
    END_ZOOMS = 0x8000,
    END_SHOWS_LOSE = 0x10000,       // the message to the other player
    END_COUNTS_TIME = 0x20000,      // until the seconds left are points

    // After a boss: what the boss's scene and the player tell each other. Those with Peach are for the castles.
    END_PLAYER_WALKS = 0x40000,     // on to where the boss came from
    END_PLAYER_POSED = 0x80000,     // its victory pose is over
    END_BOWSER_JR_IS_GONE = 0x100000,       // off the screen with Peach: the stage can end
    END_PEACH_IS_SEEN = 0x200000,
    END_PLAYER_JUMPS = 0x400000,    // after Peach
    END_PEACH_IS_TAKEN = 0x800000,  // Bowser Jr. runs off with her
    END_PEACH_COMES = 0x1000000,    // the last time: she floats down to the player
    END_PEACH_HAS_KISSED = 0x2000000,
    END_PLAYER_TURNS = 0x4000000,
    END_PEACH_KISSES = 0x8000000,
    END_LOOK_DISABLED = 0x80000000  // L and R don't move the first player's camera
};
extern u32 endFlags;                // EndFlag
extern fx32 megaGoalX;              // how far a mega player goes on after it broke the pole
extern fx32 timeLeft;               // in the stage's seconds
extern u8 closedEntrances;          // a bit for each player that has come in and not left the entrance's place yet
extern s8 stageClearerID;           // the player that ended it

extern u16 respawnTimers[0x100];    // of each object of the area's file: frames until it can appear again
extern u8 spawnFlags[0x100];        // bit 0: it is there, or it doesn't come again

// What reaches every entity of a view.
extern u32 globalCollisionTrigger;  // CollisionType
extern u32 megaGroundPoundViews[2]; // of each player, a bit for each view
extern u32 megaInteractionViews;
extern u8 megaInteractionFlags;     // MegaInteraction

extern u8 currentBooStackIndex;
extern u8 eventData[2];             // the events of the object that is being made
struct BattleStarPoint {            // where a star can be in Mario vs. Luigi
    fx32 x;
    fx32 y;
    u16 number;                     // from the object's settings; 0 when there is none
};
extern BattleStarPoint battleStarPoints[32];
void clearBattleStarPoints();        // the same, when an area opens
void resetBattleStarPoints();

extern u8 redCoinCounts[8];         // how many of each ring's red coins were taken

extern u8 bulletBillCount;          // that fly now
extern fx32 flagpoleX;              // of the stage's goal, a little to its right; 0 without one
extern const u8 fogTable[32];

extern BOOL muteGroundPound;        // no sound when the player lands; nothing sets it
extern u16 clearedWithObjects;      // by setupObjects(); nobody looks at these two
extern u16 clearedWithObjectsArray[24];

// Where phantom hands reach for.
extern bool phantomHandsTargetEnabled;
extern u16 phantomHandsDisableMask;
extern Vec3 phantomHandsTarget;

// What each player's screen shows. cameraY counts downward, actors' positions upward.
extern fx32 cameraX[2];             // the left edge
extern fx32 cameraY[2];             // the top edge
extern fx32 cameraWidth[2];
extern fx32 cameraHeight[2];
extern fx32 cameraZoom[2];
extern fx32 lastCameraZoom[2];      // in the frame before

// Things that ask for a wider picture, by player: counts. The first one that isn't 0 decides how wide.
enum ZoomRequest {
    ZOOM_REQUEST_COUNT = 4,
    ZOOM_FOR_MEGA = 1,
    ZOOM_FOR_SPIN_JUMP = 2,
    ZOOM_FOR_CANNON = 3
};
extern u8 zoomRequests[2][ZOOM_REQUEST_COUNT];

extern MtxFx22 zoomMatrices[2];     // the same, for backgrounds and sprites
extern fx32 maxCameraZoom[2];       // where the limits leave room for it
extern fx32 inverseZoom[2];
extern fx32 inverseSquareZoom[2];
extern fx32 steadyCameraX[2];       // without shaking
extern fx32 steadyCameraY[2];
extern Vec3 cameraFocus[2];         // what the camera follows; upward, as in positions
extern Vec3 cameraSpeed[2];         // the velocity of the player it follows
extern u8 cameraActorsFrozen[2];    // whether entities stood still then; nothing reads it
extern u8 playerGrounded[2];        // since the camera moved up or down last
extern u8 cameraOffsetSpecial[2];   // it shows the special part of what is above and below the player
extern bool cameraHeld[2];          // it stays while the player goes through a pipe or a door
extern bool cameraFrozen[2];        // and when the player has died
extern bool lookDisabled[2];        // L and R don't move it

// How far the backgrounds are scrolled: the corner of the screen when the zoom is 1. y is downward.
enum StageBG {
    BG_MODELS,                      // the 3D picture
    BG_BACKGROUND,
    BG_TILES,
    BG_FOREGROUND,
    BG_COUNT
};
extern fx32 scrollX[2][BG_COUNT];   // of each player
extern fx32 scrollY[2][BG_COUNT];

// What the zoom leaves in place.
enum ZoomCenter {
    ZOOM_AROUND_FOCUS,
    ZOOM_AROUND_ROOM,               // the middle between the scroll limits
    ZOOM_AROUND_POINT
};
extern u8 zoomCenter;               // ZoomCenter
extern fx32 zoomCenterX;            // the point
extern fx32 zoomCenterY;
extern s32 zoomMode;                // who changes the zoom; 0: nobody

// The edges of the view that each player is in. They go upward, as positions do.
struct ViewSides {
    fx32 left;
    fx32 right;
};
struct ViewEnds {
    fx32 top;
    fx32 bottom;
};
extern ViewSides viewSides[2];
extern ViewEnds viewEnds[2];

// How far the camera can scroll now, with StageLayout::scrollLimitBottom. scrollLimitTop is downward.
extern fx32 scrollLimitLeft[2];
extern fx32 scrollLimitRight[2];
extern fx32 scrollLimitTop[2];

// How far a player can walk.
extern fx32 playerLimitLeft[2];
extern fx32 playerLimitRight[2];

// Scrolling that only goes one way, in secret challenge courses or where an object says so: behind the camera the stage ends.
enum ScrollLock {                   // bits
    SCROLL_LOCK_RIGHT = 1,          // the camera doesn't go to the right again
    SCROLL_LOCK_LEFT = 2,
    SCROLL_LOCK_DOWN = 4
};
extern u8 scrollLocks[2];           // ScrollLock
extern fx32 scrollLockStartX[2];    // the edge has to be beyond this before it counts
extern fx32 scrollLockStartY[2];    // downward, as the next ones
extern fx32 lockedLeft[2];          // how far the camera has come; 0: not yet
extern fx32 lockedRight[2];
extern fx32 lockedBottom[2];

// While any of these is set the game can't be paused.
enum BusyFlag {
    BUSY_BOSS_SCENE = 1,
    BUSY_TIME_UP = 4,
    BUSY_OPENING = 8,               // the stage has just begun: the camera is close to the player
    BUSY_TRANSITION = 0x10          // of a player
};
extern u8 busyFlags;                // BusyFlag

extern fx32 liquidPosition[2];      // the surface of the water, lava or poison
extern fx32 lastLiquidPosition[2];
extern u8 liquidType[2];            // LiquidType
extern s32 waterAlpha;                  // set by the water, 0 to 31; nothing reads it

extern u16 foregroundScreenIDs[16];           // by the place in the file of a foreground: its screenID
enum { SCREEN_ANY_WIDTH = 0x27 };           // of this one things stay active however far to the side they are

extern const u16 objectIDTable[326];        // from an object's number in the area's file to that of its class
extern const u16 starToonTable[32];

fx32 getCameraCenterY(s8 playerID);         // upward, as in positions
fx32 getCameraCenterX(s8 playerID);

// Whether a box around a position is out of what a player's screen shows.
bool isOutsideCameraWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID);
bool isOutsideCameraNoWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID);
bool isOutsideCamera(const Vec3& position, const FxRect& boundingBox, s8 playerID);

// The same with a wide margin: far enough from every player that it can go.
bool isOutsidePlayerRange(const Vec3& position, const FxRect& boundingBox, u8 viewID);
bool isOutsidePlayerRangeNoWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID, u8 viewID);
bool isOutsidePlayerRangeWrap(const Vec3& position, const FxRect& boundingBox, s8 playerID, u8 viewID);

StagePath* getPath(u32 pathID);             // NULL when the area has none with the number

u32 getForegroundScreenID(u32 foregroundID);

u32 getAreaID(s32 group, s32 stage, s32 act);

// Makes an object as if the area's file had it: the settings and events are the object's own.
StageEntity* spawnStageObject(u32 objectID, u32 settings, const Vec3* position);

void switchScene(u16 sceneID, u32 settings);
void exitLevel(ExitFlag flag);
void updateEventTimers();                   // every frame
void resetEvents();
void setZoom(fx32 zoom, u32 delay, u8 playerID, u8 unk);

// What the stage's scene is told: the area, and the entrance (0xFF for the area's own).
inline u32 makeSceneSettings(u8 entrance, u16 areaID) { return entrance << 8 | areaID << 16; }

// What the clock shows.
inline s32 getSecondsLeft() { return (timeLeft + FX32(1) - 1) >> 12; }

inline bool hasSetting(StageSettings setting) { return (stageBlocks.header->settings & setting) != 0; }

}
