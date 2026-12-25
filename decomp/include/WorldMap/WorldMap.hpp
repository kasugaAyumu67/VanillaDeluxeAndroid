#pragma once

#include "Math/Vec.hpp"
#include "System/Save.hpp"

class FontString;
class WorldmapActor;

// The world map: what the files of the eight worlds say (nodes, the paths between them, what stands where), and what its
// scene, its camera and its objects share while it is there.

#define WORLDMAP_NO_STAGE 0xB9          // as WorldmapNode::stage
#define WORLDMAP_STAR_COIN_SIGN_COST 5

enum WorldmapNodeType {
    NODE_ARROW,                         // where the world begins
    NODE_LEVEL_1,
    NODE_LEVEL_2,
    NODE_LEVEL_3,
    NODE_LEVEL_4,
    NODE_LEVEL_5,
    NODE_LEVEL_6,
    NODE_LEVEL_7,
    NODE_LEVEL_8,
    NODE_LEVEL_A,
    NODE_LEVEL_B,
    NODE_LEVEL_C,
    NODE_GHOST_HOUSE,
    NODE_TOWER,
    NODE_CASTLE,
    NODE_PIPE,
    NODE_CANNON,
    NODE_RED_TOAD_HOUSE,
    NODE_GREEN_TOAD_HOUSE,
    NODE_YELLOW_TOAD_HOUSE,
    NODE_FORK,                          // no stage, only paths
    NODE_TOWER_2,
    NODE_FINAL_CASTLE,
    NODE_BLUE_TOAD_HOUSE
};

enum WorldmapDirection {
    DIRECTION_DOWN,
    DIRECTION_RIGHT,
    DIRECTION_UP,
    DIRECTION_LEFT
};

inline bool isToadHouse(u8 nodeType)            // one of the three that come and go
{
    return nodeType >= NODE_RED_TOAD_HOUSE && nodeType <= NODE_YELLOW_TOAD_HOUSE;
}

// A way out of a node.
struct WorldmapLink {
    enum { END = 0xFF };                // as node: the list is over
    enum Flag {
        DIRECTION_MASK = 3,             // WorldmapDirection: the key to press
        LINK_A_BUTTON = 0x10,           // the A button takes it as well: a pipe
        LINK_BACKWARDS = 0x40           // the path begins at the other end
    };

    u8 node;                            // where it goes
    u8 path;
    u16 flags;                          // Flag
};

struct WorldmapNode {
    enum Flag {
        NODE_HAS_STAR_COINS = 1,
        NODE_IS_TOWER = 2,
        NODE_IS_CASTLE = 4,
        NODE_SHOWN = 8,
        NODE_NEXT_WORLD = 0x10,         // the way to the next world begins here
        NODE_IS_TOWER_2 = 0x20,
        NODE_IS_FINAL_CASTLE = 0x40,
        NODE_RAISES_BRIDGE = 0x80,      // done, the bridge to the last castle comes up
        NODE_WALK_THROUGH = 0x100       // the player doesn't stop here
    };

    const WorldmapLink* links;
    u16 stage;                          // which stage: see Save::getStage...; WORLDMAP_NO_STAGE
    u8 cameraNode;                      // the camera looks at the middle between it and this one; 0: at this one
    u8 type;                            // WorldmapNodeType
    u16 flags;                          // Flag
    u16 unkA;
};
CHECK_SIZEOF(WorldmapNode, 0xC);

struct WorldmapPath {
    enum Flag {
        PATH_SECRET = 1,                // opened by the stage's other exit
        PATH_HAS_SIGN = 2,              // star coins open it
        PATH_IS_PIPE = 4,
        PATH_BOWSER_JR = 0x40,          // only Bowser Jr. walks here
        PATH_DOUBLE = 0x80              // part of another path
    };

    u8 animation;                       // in the world's file of movements
    u8 cost;                            // star coins
    u8 flags;                           // Flag
    u8 unk3;
};
CHECK_SIZEOF(WorldmapPath, 4);

struct WorldmapPoint {                  // of a node
    u8 paths[2][4];                     // that open when the stage is done, by exit; 0 ends
    u16 nextNodes[2];                   // where the player then goes
    s32 x;                              // pixels
    s32 y;
    s32 z;
};
CHECK_SIZEOF(WorldmapPoint, 0x18);

struct WorldmapSpawn {                  // a map actor of a world nobody has been to
    u8 node;
    u8 type;                            // MainSave::WorldmapActor::Type
};

struct WorldmapObject {                 // a building or a sign
    s32 id;                             // its node, for a sign its path; -1 (sign: 0) ends the list
    VecFx32 position;
};
CHECK_SIZEOF(WorldmapObject, 0x10);

struct WorldmapStep {                   // of Bowser Jr.'s way and of the player's after him
    enum { END = 0xFF };                // as path
    enum Flag {
        TOWER_MASK = 3,                 // which tower or castle
        STEP_ENTERS = 4,                // it goes into the building
        STEP_LEAVES = 8,                // it comes out of the building
        STEP_BACKWARDS = 0x10,
        STEP_SOUND = 0x20
    };

    u8 path;
    u8 flags;                           // Flag
};

enum { WORLDMAP_ACTORS = 2, WORLDMAP_SIGNS = 5, WORLDMAP_TOWERS = 4, WORLDMAP_HOUSES = 8 };

struct WorldInfo {
    enum Flag {
        WORLD_FOG = 2,
        WORLD_CAMERA_UP_FIXED = 4,
        WORLD_ACTORS_MOVE = 0x80000000  // not in the files: the map actors walk on
    };

    const WorldmapNode* nodes;
    const WorldmapPath* paths;
    const WorldmapSpawn* spawns;        // WORLDMAP_ACTORS
    const WorldmapPoint* points;        // of the nodes
    const WorldmapObject* signs;        // up to WORLDMAP_SIGNS
    const WorldmapObject* towers;       // and castles, up to WORLDMAP_TOWERS
    const WorldmapObject* houses;       // up to WORLDMAP_HOUSES
    const WorldmapStep* const* routes;  // Bowser Jr.'s, by scene
    u16 nodeCount;
    u16 pathCount;
    u16 flags;                          // Flag
};
CHECK_SIZEOF(WorldInfo, 0x28);

namespace WorldMap {

extern const WorldInfo worlds[8];
extern const s32 music[];               // by world; the list ends with BGM_COUNT

// ---------------------------------------------------------------- the world the player is in

extern const WorldmapNode* nodes;
extern const WorldmapPath* paths;
extern const WorldmapSpawn* spawns;
extern const WorldmapPoint* points;
extern const WorldmapObject* signs;
extern const WorldmapObject* towers;
extern const WorldmapObject* houses;
extern const WorldmapStep* const* routes;
extern s32 nodeCount;
extern s32 pathCount;
extern u32 worldFlags;                  // WorldInfo::Flag
extern u32 world;

// ---------------------------------------------------------------- what goes on

enum EventFlag {
    EVENT_BOWSER_JR = 1,                // his scene runs
    EVENT_BOWSER_JR_OVER = 4,
    EVENT_UNLOCK_PATHS = 8,             // when his scene is over
    EVENT_BOWSER_JR_INSIDE = 0x10,      // he is in the tower or castle
    EVENT_PLAYER_WALKS = 0x20,
    EVENT_ACTORS_WALK = 0x40,
    EVENT_FROM_STAGE = 0x80,
    EVENT_STAGE_COMPLETED = 0x100,
    EVENT_TOWER_DESTROYED = 0x200,
    EVENT_NEXT_WORLD = 0x400            // the player leaves for it
};

enum SceneState {
    SCENE_ENTER,
    SCENE_MAP,
    SCENE_PAUSE,
    SCENE_SAVE_DIALOG,
    SCENE_NEXT_WORLD
};

enum Dialog {                           // what stands under the text
    DIALOG_NONE,
    DIALOG_PAUSE_MENU,
    DIALOG_YES_NO,
    DIALOG_SAVING,
    DIALOG_A_BUTTON
};

enum StarCoinCounter { COUNTER_HIDDEN, COUNTER_SHOWN, COUNTER_SCALED };

extern s32 sceneState;                  // SceneState
extern u32 events;                      // EventFlag
extern bool paused;
extern BOOL playerCanAct;
extern BOOL playerIdle;                 // he stands on a node, or the player looks around
extern bool playerVisible;
extern bool entersStage;                // the scene is to go to the stage
extern s8 nextWorld;                    // chosen on the bottom screen; -1: none

// The player's last step in reverse, for when he leaves a stage without finishing it.
extern u8 wayBackNode;
extern u8 wayBackBackwards;             // bool
extern u8 wayBackPath;

extern u8 actorAtPlayer;                // the type of the map actor on his node; 0xFF: none
extern u8 bowserJrTower;                // the one Bowser Jr. enters
extern WorldmapActor* mapActor;

extern void* textFile;
extern s32 currentText;                 // -1: none
extern u8 dialog;                       // Dialog
extern u8 dialogSelection;              // 0: yes
extern fx32 textScale;                  // of the box while it opens
extern u8 starCoinCounter;              // StarCoinCounter
extern fx32 starCoinCounterScale;
extern bool starCoinCounterShakes;      // while a sign asks for them

extern Vec3 cameraFocus;                // where the player is
extern fx32 cameraX;                    // what the camera looks at
extern fx32 cameraTargetX;              // the same, before the world's borders stop it
extern fx32 cameraZoom;                 // 1: the usual distance
extern fx32 cameraShake;
extern bool cameraScrolls;              // makes a sound
extern bool cameraHeld;                 // it stays at cameraTargetX

// ---------------------------------------------------------------- about a world, by its number

enum ModelFile {                        // of a world, for getModelFile
    FILE_MAP,
    FILE_MAP_MOVES,                     // how the ways from node to node go: Mario's model follows them
    FILE_UNUSED,
    FILE_MAP_TEXTURES,
    FILE_MAP_PATTERNS,
    FILE_TREES,
    FILE_TREES_ANIMATION,
    FILE_TREES_PATTERNS,
    FILE_TOWER,
    FILE_TOWER_ANIMATION,
    FILE_CASTLE,
    FILE_CASTLE_ANIMATION,
    FILE_YELLOW_HOUSE,
    FILE_GREEN_HOUSE,
    FILE_HOUSE_BASE,                    // under every house
    FILE_RED_HOUSE
};

u8 getPathFlags(u32 world, u32 path, u32 mask);         // WorldmapPath::Flag
u16 getNodeFlags(u32 world, u32 node, u32 mask);        // WorldmapNode::Flag
u16 getNodeCount(u32 world);
const WorldmapLink* getLinks(u32 world, u32 node);
s32 getMusic(u32 world);
fx32 getLightX(u32 world);
fx32 getLightY(u32 world);
fx32 getLightZ(u32 world);
fx32 getLeftLimit(u32 world);           // of what the camera looks at
fx32 getRightLimit(u32 world);
fx32 getCameraFov(u32 world, u32 zoomedOut);            // half of it, in degrees
fx32 getCameraTilt(u32 world, u32 zoomedOut);
fx32 getCameraDistance(u32 world, u32 zoomedOut);
fx32 getCameraHeight(u32 world, u32 zoomedOut);
u32 getModelFile(u32 world, u32 file);                  // ModelFile; 0: the world has none
u32 getNextWorld(u32 world);
bool isNextWorldOpen(u32 world);        // a stage where the way to another world begins is done

// ---------------------------------------------------------------- the save file

// These count over all worlds and note in Save::mainSave.completion what is complete.
u32 countStarCoins();
u32 countStarCoinsSpent();
u32 countLevels();
u32 countUnlockedPaths();
void updateCompletion();                // all four
void finishWorldsUntil(u32 world);      // all of Bowser Jr.'s scenes in them count as seen

extern u8 starCoinWorlds;               // bits: the worlds of which all star coins are found

// Of the world the player is in.
inline bool isNodeDone(u32 node)
{
    return (Save::mainSave.nodeFlags[Save::mainSave.currentWorld][node] & MainSave::NODE_COMPLETED) != 0;
}

inline bool isPathOpen(u32 path)
{
    return (Save::mainSave.pathFlags[Save::mainSave.currentWorld][path] & MainSave::PATH_ACTIVATED) != 0;
}

inline fx32 getNodeX(u32 node)
{
    return FX32(points[node].x);
}

inline Vec3 getNodePosition(u32 node)
{
    return Vec3(FX32(points[node].x), FX32(points[node].y), FX32(points[node].z));
}

// ---------------------------------------------------------------- the scene

FontString* loadText(s32 index, bool choices, void* file);      // NULL when it is there already
void changeScene(u16 scene, u32 settings);                      // the music fades out
void showPauseMenu();
void showSaveDialog();
void goToNextWorld();

// By MainSave::WorldmapActor::Type.
fx32 getActorOrbit(u32 type);           // how wide a circle a map actor flies while it waits; 0: it stands
Vec3 getActorOffset(u32 type);          // from its node

}
