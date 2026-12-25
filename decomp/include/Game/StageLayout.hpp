#pragma once

#include "Entity/Object.hpp"
#include "Game/StageView.hpp"
#include "Graphics/TileGrid.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"

struct ObjectProfile;

// A stage's areas are files of 14 blocks. Places in them are in pixels, y downward.

enum StageSettings {                // bits of StageHeader::settings
    STAGE_START_AS_MINI = 1,        // the player comes in as mini Mario
    STAGE_MINI_PHYSICS = 2,
    STAGE_SHORT_PIPE_CANNONS = 8,   // the way out of a pipe cannon is shorter
    STAGE_WRAP_AROUND = 0x20        // the left and the right end are joined
};

enum StageMegaDropChance {          // how often a block has a mega mushroom in Mario vs. Luigi
    MEGA_DROP_ONE_IN_THREE,
    MEGA_DROP_ONE_IN_TWO,
    MEGA_DROP_NONE
};

struct StageHeader {
    u8 entrances[2];                // each player's, when the stage starts
    u16 settings;                   // StageSettings
    u16 timer;                      // in seconds
    u16 backgroundTheme[3];         // which graphics are loaded
    u16 tilesetTheme[3];
    u16 foregroundTheme[3];
    u16 events;                     // on from the start, a bit for each of the first 16
    u16 soundGroup;
    u16 spritePriority;
    u16 megaDropChance;             // StageMegaDropChance
};
CHECK_SIZEOF(StageHeader, 0x20);

// How far from the player the camera looks, up and down.
struct StageCameraInfo {
    s32 topOffset;
    s32 bottomOffset;
    s32 topOffsetSpecial;           // on something that lifts the player
    s32 bottomOffsetSpecial;
    u16 id;
    u16 scrollHeight;
    u32 unk14;
};
CHECK_SIZEOF(StageCameraInfo, 0x18);

// A background or a foreground.
struct StageScreen {
    enum { IS_LOWER = 0x10 };       // the picture is moved down by 32 pixels, not up

    u16 id;
    u16 screenID;
    u16 paletteID;
    u16 parallaxInfoX;
    u16 parallaxInfoY;
    u16 scrollSpeedX;
    u16 scrollSpeedY;               // and IS_LOWER
    u16 verticalOffset;             // in 8 pixels
    u16 unk10;
    u16 unk12;
};
CHECK_SIZEOF(StageScreen, 0x14);

enum EntranceType {
    ENTRANCE_NORMAL,
    ENTRANCE_OVERRIDDEN_NORMAL,     // made up when it is needed: not in the file
    ENTRANCE_DOOR,
    ENTRANCE_PIPE_UP,
    ENTRANCE_PIPE_DOWN,
    ENTRANCE_PIPE_LEFT,
    ENTRANCE_PIPE_RIGHT,
    ENTRANCE_FALLING,
    ENTRANCE_GROUND_POUNDING,
    ENTRANCE_SLIDING,
    ENTRANCE_SWIMMING,
    ENTRANCE_TRANSIT_NORMAL,
    ENTRANCE_TRANSIT_DOOR,
    ENTRANCE_VS_LUIGI_PIPE,         // where Luigi comes in in Mario vs. Luigi
    ENTRANCE_SILENT_INVISIBLE_DOOR,
    ENTRANCE_INVISIBLE_DOOR,
    ENTRANCE_MINI_PIPE_UP,
    ENTRANCE_MINI_PIPE_DOWN,
    ENTRANCE_MINI_PIPE_LEFT,
    ENTRANCE_MINI_PIPE_RIGHT,
    ENTRANCE_JUMPING,
    ENTRANCE_VINE,
    ENTRANCE_TYPE_COUNT
};

enum EntranceFlags {                // bits
    ENTRANCE_SUB_SCREEN = 1,        // the stage goes on on the bottom screen
    ENTRANCE_LOCKED_PLAYER_1 = 2,
    ENTRANCE_LOCKED_PLAYER_0 = 4,
    ENTRANCE_CONNECTED_PIPE = 8,    // one can see the player go through the pipe
    ENTRANCE_WIPE_FADE = 0x10,
    ENTRANCE_ALIGNED_X = 0x40,      // half a tile to the right
    ENTRANCE_EXIT_ONLY = 0x80       // players come out, not in
};

// Where a player comes into an area, or leaves it.
struct StageEntrance {
    u16 x;
    u16 y;
    u16 cameraX;
    u16 cameraY;
    u8 id;
    u8 targetStageArea;             // from 1; 0: in the same area. ENTRANCE_CONNECTED_PIPE: whether it follows the path backward
    u8 targetStageIndex;            // from 1; 0: the same. ENTRANCE_CONNECTED_PIPE: the path it follows
    u8 targetStageGroup;            // from 1; 0: the same
    u8 targetEntrance;
    u8 cameraZoom;
    u8 type;                        // EntranceType
    u8 flags;                       // EntranceFlags
    u8 unk10;
    u8 unk11;
    u8 viewID;
    u8 targetWorldmapNode;
};
CHECK_SIZEOF(StageEntrance, 0x14);

// An enemy, an item or whatever there is. The list ends with id 0xFFFF.
struct StageObject {
    u16 id;
    u16 x;
    u16 y;
    u8 events[2];                   // the ones that start and stop it, from 1; 0 for none
    u32 settings;                   // each kind of object has its own
};
CHECK_SIZEOF(StageObject, 0xC);

// A way through the area: for platforms, or for the progress bar.
struct StagePath {
    u8 id;
    u16 nodeOffset;                 // its first node, in StageBlocks::pathNodes once the file is loaded
    u16 nodeCount;
    u16 unk6;
};
CHECK_SIZEOF(StagePath, 8);

struct StagePathNode {
    s16 x;
    s16 y;
    fx32 speed;
    fx32 accel;
    u16 delay;
    u16 flags;
};
CHECK_SIZEOF(StagePathNode, 0x10);

// An area's file: where each of its blocks is.
struct StageBlocks {
    enum Block {
        HEADER,
        CAMERA,
        BACKGROUND,
        TILESET,
        FOREGROUND,
        ENTRANCES,
        OBJECTS,
        VIEWS,
        ZONES,
        PROGRESS_PATHS,
        PATHS,
        PROGRESS_PATH_NODES,
        PATH_NODES,
        OBJECT_BANKS,
        BLOCK_COUNT
    };

    StageHeader* header;
    StageCameraInfo* cameras;
    StageScreen* backgrounds;
    StageScreen* tilesets;
    StageScreen* foregrounds;
    StageEntrance* entrances;
    StageObject* objects;
    StageView* views;
    StageZone* zones;
    StagePath* progressPaths;
    StagePath* paths;
    StagePathNode* pathNodes;       // the progress paths'; the other paths' stand right behind them
    StagePathNode* pathNodes2;      // the other paths'; the game reaches them through pathNodes
    u8* objectBanks;                // the overlay each of the ObjectBank slots holds in this area
};
CHECK_SIZEOF(StageBlocks, StageBlocks::BLOCK_COUNT * sizeof(void*));

// ---------------------------------------------------------------- where the camera may go

// A second map of the area, of the same size as the tiles', says how far the camera scrolls. ScrollTile:
enum ScrollTile {
    SCROLL_TILE_SHAPE_MASK = 0x7F,      // which of its pixels count, a ScrollTileShape
    SCROLL_TILE_CONDITIONAL = 0x80,     // only counts while StageLayout::conditionalEdges has the edge
    SCROLL_TILE_ROOM = 0x800,           // the inside of a ScrollRoom
    SCROLL_TILE_RIGHT = 0x1000,         // the camera's edge that stops at it
    SCROLL_TILE_LEFT = 0x2000,
    SCROLL_TILE_BOTTOM = 0x4000,
    SCROLL_TILE_TOP = 0x8000,
    SCROLL_TILE_EDGES = 0xF000
};

enum ScrollTileShape {
    SCROLL_SHAPE_UPPER_ROWS = 0,        // and how many
    SCROLL_SHAPE_LOWER_ROWS = 0x10,     // and how many of the upper ones are left out
    SCROLL_SHAPE_RIGHT_COLUMNS = 0x20,
    SCROLL_SHAPE_LEFT_COLUMNS = 0x30,   // 0: all
    SCROLL_SHAPE_DIAGONALS = 0x40,
    SCROLL_SHAPE_COUNT = 0x44
};

// The map's chunks; those from SCROLL_CHUNK_COMMON_COUNT on are the area's own.
enum ScrollChunk {
    SCROLL_CHUNK_FREE,
    SCROLL_CHUNK_CLOSED,                // the camera doesn't go there
    SCROLL_CHUNK_LEFT_UP,
    SCROLL_CHUNK_LEFT_DOWN,
    SCROLL_CHUNK_RIGHT_UP,
    SCROLL_CHUNK_RIGHT_DOWN,
    SCROLL_CHUNK_COMMON_COUNT
};

// Walks over the map to find out where one of the camera's edges has to stop. In pixels.
struct ScrollProbe {
    Vec2 position;
    s16 top;                            // the view's
    s16 bottom;
    s16 left;
    s16 right;
    s16 x;
    s16 y;
    u16 edges;                          // the ScrollTile bits it looks for
    u16 tile;                           // what was there
    u16 chunk;
};
CHECK_SIZEOF(ScrollProbe, 0x20);

// A part of the level that the camera doesn't leave while the player is in it. Two objects of the area's file make it: the
// one at its left and the one at its right end. In pixels.
struct ScrollRoom {
    enum Flag {
        HAS_RIGHT = 1,
        HAS_LEFT = 2,
        IS_COMPLETE = HAS_RIGHT | HAS_LEFT,
        IS_CONDITIONAL = 8,             // SCROLL_TILE_CONDITIONAL
        STOPS_AT_TOP = 0x10,
        STOPS_AT_BOTTOM = 0x20,
        STOPS_AT_LEFT = 0x40,
        STOPS_AT_RIGHT = 0x80,
        CLOSED_ABOVE = 0x100,           // up to outerTop
        CLOSED_BELOW = 0x200
    };

    s16 left;
    s16 right;
    s16 top;
    s16 bottom;
    s16 insideTop;                      // where the player counts as being in it
    s16 insideBottom;
    s16 outerTop;
    s16 outerBottom;
    s16 outerLeft;
    s16 outerRight;
    u16 flags;                          // Flag

    void clear() { left = right = top = bottom = insideTop = insideBottom = flags = 0; }
};
CHECK_SIZEOF(ScrollRoom, 0x16);

// ---------------------------------------------------------------- the stage's pictures

// What a view has as one of its three backgrounds.
struct StageLayer {
    u16 screenID;
    u16 scrollSpeedX;
    u16 scrollSpeedY;
    u16 unk6;
    fx32 verticalOffset;
};
CHECK_SIZEOF(StageLayer, 0xC);

struct AffineLayer {
    u16 unk0;
    u16 unk2;
    s16 centerX;                        // the point that the matrix leaves in place, in the background's pixels
    s16 centerY;
    MtxFx22 matrix;
};
CHECK_SIZEOF(AffineLayer, 0x18);

// A tile whose cells are copied to the background in the next vertical blank.
struct ChangedTile {
    u16* upperCells;                    // where to
    u16* lowerCells;
    u16 cells;                          // the first one in StageLayout::tileCells
};
CHECK_SIZEOF(ChangedTile, 0xC);

// A coin or a block that appears where its outline was touched.
struct OutlinedTile {
    u16 x;
    u16 y;
    u16 timer;                          // 0: none
    u16 tileID;
};
CHECK_SIZEOF(OutlinedTile, 8);

// Tiles whose picture changes: where it is.
struct TileAnimation {
    u16 frame;
    u16 timer;                          // counts up

    bool advance(u32 duration, u32 frameCount)      // true: with a new picture
    {
        timer++;
        if (timer < duration)
            return false;
        timer = 0;
        frame++;
        if (frame >= frameCount)
            frame = 0;
        return true;
    }
};
CHECK_SIZEOF(TileAnimation, 4);

struct ConveyorAnimation {
    fx32 position;                      // since the last picture
    u16 frame;
    u16 unk6;
};
CHECK_SIZEOF(ConveyorAnimation, 8);

// A background that waves line by line, between two lines of the screen.
struct RasterWave {
    u16 speed;                          // of the phase, in a frame
    u16 phase;
    fx32 amplitude;                     // pixels
    u16 step;                           // of the phase, from line to line
    u16 top;
    u16 bottom;
};
CHECK_SIZEOF(RasterWave, 0x10);

// Shakes the backgrounds without the objects. The strength goes toward the target.
struct BackgroundShake {
    fx32 target;
    fx32 strength;                      // pixels
    fx32 factor;
    fx32 maxStep;
    fx32 minStep;
};
CHECK_SIZEOF(BackgroundShake, 0x14);

// Scrolling back to the player from where the camera was held during a transition.
struct CameraReturn {
    enum State {
        DONE,
        BEGINS,
        MOVES
    };

    fx32 x;                             // where it was
    fx32 y;
    fx32 distanceX;                     // still to go
    fx32 distanceY;
    u8 stateX;                          // State
    u8 stateY;
    u16 unk12;
};
CHECK_SIZEOF(CameraReturn, 0x14);

enum CameraSide {
    CAMERA_RIGHT,
    CAMERA_LEFT,
    CAMERA_BOTTOM,
    CAMERA_TOP
};

// How far from the player the camera looks, as in StageCameraInfo.
struct CameraRange {
    fx32 highestTop;                    // the camera's upper edge doesn't go above this; downward
    fx32 waitingTop;                    // the same, put aside until the camera is below it again
    fx32 topOffset;
    fx32 bottomOffset;
    fx32 topOffsetSpecial;
    fx32 bottomOffsetSpecial;
    fx32 currentTopOffset;
    fx32 currentBottomOffset;
    fx32 topLine;                       // the camera follows a player who gets above this; downward
    fx32 bottomLine;                    // or below this
};
CHECK_SIZEOF(CameraRange, 0x28);

// Places where the camera's left and right edges stop one after the other while it scrolls by itself. By number and player.
struct ScrollStops {
    enum { COUNT = 4, NO_LEFT = FX32(0x2000), NO_RIGHT = 0 };

    fx32 lefts[COUNT][2];               // from left to right
    fx32 rights[COUNT][2];              // from right to left
    u8 leftCounts[2];
    u8 rightCounts[2];
};
CHECK_SIZEOF(ScrollStops, 0x44);

// A part of the stage where the camera goes up or down more than the player: from left to right.
struct CameraSlope {
    s16 top;                            // the part, in pixels, y downward
    s16 bottom;
    s16 left;
    s16 right;
    fx32 height;                        // at the right end
    fx32 slope;
    fx32 lift;                          // where the player is
};
CHECK_SIZEOF(CameraSlope, 0x14);

// The camera goes along a path of the area by itself.
struct AutoScroll {
    enum End {                          // what happens at the last node
        STOP,
        LOOP,                           // to loopNode
        HOLD,
        STOP_CLOSED_LEFT,               // it stops, and the camera doesn't go back to the left
        STOP_CLOSED_RIGHT
    };
    enum Axis { BOTH, ONLY_X, ONLY_Y }; // in the other direction the camera follows the player

    StagePathNode* nodes;
    StagePathNode* node;                // the one it goes to
    fx32 targetX;                       // its place
    fx32 targetY;
    fx32 speedX;
    fx32 speedY;
    fx32 targetSpeedX;
    fx32 targetSpeedY;
    fx32 accelX;
    fx32 accelY;
    s32 unk28[2];
    fx32 startSpeed;                    // what is left of the camera's own when the path began
    u16 nodeCount;
    u16 viewID;
    u8 unk38;                           // from the settings
    u8 loopNode;                        // 0: autoScrollNodes becomes AUTO_SCROLL_OFF at the end
    u8 end;                             // End
    u8 axis;                            // Axis
};
CHECK_SIZEOF(AutoScroll, 0x3C);

// Where objects stop the camera; 0: they don't. y is downward.
struct CameraStops {
    fx32 top;
    fx32 bottom;
    fx32 left;
    fx32 right;
    fx32 goalSpeed;                     // the camera's, toward cameraGoalX
};
CHECK_SIZEOF(CameraStops, 0x14);

// y is downward.
struct StageBox {
    fx32 top;
    fx32 bottom;
    fx32 left;
    fx32 right;

    bool contains(fx32 x, fx32 y) const { return top < y && bottom > y && left < x && right > x; }
};
CHECK_SIZEOF(StageBox, 0x10);

// A stage can repeat itself until the player finds the right way: who passes a trap comes back to the part's start.
struct LoopTrap {
    StageBox box;
    bool passed;                        // above or below it
};
CHECK_SIZEOF(LoopTrap, 0x14);

struct LoopPart {
    enum { TRAP_COUNT = 8 };

    fx32 startX;
    u16 shiftX;                         // from the edge of BG2 to startX, in pixels
    u16 shiftY;
    StageBox box;
    s32 cameBack;                       // the DS's game doesn't use it. PC: the player was sent back, and what is left of startX is still in view
    LoopTrap traps[TRAP_COUNT];
    u8 goesLeft;                        // the way through it
    u8 trapCount;
};
CHECK_SIZEOF(LoopPart, 0xC0);

struct LoopView {
    enum { PART_COUNT = 4 };

    LoopPart parts[PART_COUNT];
    u8 partCount;
};
CHECK_SIZEOF(LoopView, 0x304);

// The area's file of tiles is a list of these; the tileset says how each kind is made of tiles. It ends with id 0xFFFF.
struct PlacedTileObject {
    u16 id;                             // 0x1000 and up: of the stage's own tileset, 0x2000 and up: of the third one
    u16 x;                              // in tiles
    u16 y;
    u16 width;
    u16 height;
};
CHECK_SIZEOF(PlacedTileObject, 0xA);

// One that is being put into the level.
struct TileObject {
    enum { PART_COUNT = 3, MAX_ROWS = 0x100, NO_CHUNK = 0xFFFF };

    s32 slopeRows[PART_COUNT][MAX_ROWS];    // where a slope's rows begin in the data
    const u8* data;
    u8 dataWidth;
    u8 dataHeight;
    u16 unkC06[2];
    u16 chunk;                          // where the tile goes: the chunk
    u16 x;                              // the place in the level, in tiles
    u16 y;
    u16 tile;
    u16 dataOffset;
    u16 id;                             // as in PlacedTileObject
    u16 startX;
    u16 startY;
    u16 width;
    u16 height;
    u16 place;                          // and which of the chunk's
    u16 area;                           // Stage::loadedArea
};
CHECK_SIZEOF(TileObject, 0xC24);

// A slope object has up to three parts, each with its own rows.
struct SlopePart {
    enum { STEP, BEHIND, AHEAD };       // the slope itself; what is where it comes from, and where it goes

    s32* rows;                          // NULL: it doesn't have the part
    s32 width;                          // in tiles
    s32 rowCount;
};

// A stage's tiles, and all that shows them: the backgrounds, the camera and how it scrolls.
class StageLayout : public Object {
public:
    enum {
        TILESET_COUNT = 76,
        CHUNK_COLUMNS = 32,
        CHUNK_ROWS = 16,
        CHUNK_COUNT = 128,              // different ones
        CHUNK_TILES = 256,
        CHUNK_SIZE = CHUNK_TILES * sizeof(u16),
        WIDTH = CHUNK_COLUMNS * 256,    // pixels
        HEIGHT = CHUNK_ROWS * 256,
        SCREEN_TURNS = 0xFF00,          // the tileset's screenID: the stage turns upside down
        SCROLL_ROOM_COUNT = 16,         // in each view, of each kind
        SCROLL_ROOM_KINDS = 4,
        CAMERA_SLOPE_COUNT = 16
    };

    // Everything with two elements is of the two players.
    fx32 lastZoom[2];                   // in the frame before
    u8 chunkMap[CHUNK_ROWS * CHUNK_COLUMNS];            // indices of chunks
    u8 scrollChunkMap[CHUNK_ROWS * CHUNK_COLUMNS];      // indices of scrollChunks
    u16 chunkCount;
    u16 scrollChunkCount;
    u16 loadedLeft;                     // the part of the level that BG2 has: its edges, in pixels
    u16 loadedRight;
    u16 loadedTop;
    u16 loadedBottom;
    u16 wrapMask;                       // for the pixels of an area that goes around
    u16 loopColumnLeft;                 // what comes into BG2 at this side are the tiles from here on; 0: the place's own
    u16 loopColumnRight;
    u16 unk476;
    u8 viewIDs[2];
    u16 unk47A;
    StageLayer backgrounds[2];
    StageLayer tilesets[2];
    StageLayer foregrounds[2];
    u16 coinFrame;                      // AnimatedTiles's that are drawn now
    u16 questionBlockFrame;
    u8 coinPlaces;                      // CoinPlace
    u16 brickFrame;
    u16 unk4CC;
    TileAnimation commonAnimation;
    TileAnimation screenAnimation;      // of the background or the foreground
    TileAnimation castleAnimation;
    TileAnimation unk4DA;
    TileAnimation quicksand;            // StageTileRenderer draws it
    u16 volcanoStep;                    // the frame, and from bit 8 on the VolcanoPhase; 0x8000: it doesn't go on
    u16 volcanoTimer;
    TileAnimation cliffAnimation;
    TileAnimation backgroundGlow;       // the palettes'
    TileAnimation foregroundGlow;
    TileAnimation glitter[4];           // timer: until the next frame
    TileAnimation ghostTiles[3];        // tiles that events show
    TileAnimation ghostForeground;
    u16 unk512;
    ConveyorAnimation slowConveyor;
    ConveyorAnimation fastConveyor;
    fx32 conveyorSpeed;
    u16 unk528;
    u8 ghostTilesShown;                 // a bit for each
    u8 ghostTilesChanging;
    bool switchTileShown;
    bool switchCoinShown;
    u32 tileBehavior;                   // readTileBehavior's result
    s32 unk534[2];
    s32 unk53C[2];
    s32 unk544[2][2];
    s32 unk554[2][2];
    fx32 lookOffset[2];                 // scrolled with L and R
    fx32 lookSpeed[2];
    s32 unk574[2];
    fx32 scrollLimitBottom[2];          // with those in Stage: how far the camera can go now. y is downward
    fx32 scrollTargetTop[2];            // what the limits move toward
    fx32 scrollTargetBottom[2];
    fx32 scrollTargetLeft[2];
    fx32 scrollTargetRight[2];
    s32 unk5A4[2];
    fx32 lookAhead[2];                  // the way the player runs; at the stage's opening also what keeps it inside
    fx32 lastFocusX[2];                 // in the frame before
    s16 lookAheadPixels[2];
    AutoScroll autoScrolls[2];
    RasterWave backgroundWaves[2];
    RasterWave foregroundWaves[2];
    fx32 backgroundDrift[2][4];         // how far the parts have come that move by themselves
    fx32 foregroundDrift[2][4];
    OutlinedTile outlinedTiles[64];
    u16 lastOutlinedTile;
    u16 unk8BA;
    ChangedTile changedTiles[64];
    StageTileRenderer tileRenderer;
    ScrollRoom scrollRooms[16][SCROLL_ROOM_KINDS][SCROLL_ROOM_COUNT];       // by view
    fx32 backgroundScrollWidth[2];
    fx32 foregroundScrollWidth[2];
    fx32 challengeLeft[2];              // where the camera's one-way edge was when it moved last
    CameraReturn cameraReturns[2];
    s32 backgroundMapBase[2];           // where the BGs' maps are, in 0x800 bytes
    s32 foregroundMapBase[2];
    u16 lookShifts[2];                  // lookOffset in pixels, in steps of a tile
    u16 conditionalEdges[2];            // SCROLL_TILE_TOP and SCROLL_TILE_BOTTOM
    fx32 challengeBottom[2];
    s32 challengeTime[2];               // and when that was: Stage::getSecondsLeft()
    bool lookSoundPlays[2];
    bool stoppedX[2];                   // the camera is at its left or right limit
    CameraRange cameraRanges[2];
    ScrollStops scrollStops[16];        // by view
    u8 unk76D4[2];
    u8 unk76D6[2];
    CameraSlope cameraSlopes[CAMERA_SLOPE_COUNT];
    u16 cameraSlopeCount;
    fx32 slopeLift[2];
    LoopView loops[16];                 // by view
    AffineLayer affineLayers[2][2];     // of each player: BG2 and BG3
    fx32 openingLift[2];                // how much higher the player is than the middle of the opening picture
    u16* turnedCells;                   // the picture for BG2 after a turn
    fx32 turnCenterX;
    fx32 turnCenterY;
    fx32 turnedCameraX;                 // the camera after the turn
    fx32 turnedCameraY;
    fx32 turningCameraX;                // and until then; 0 when the stage doesn't turn
    fx32 turningCameraY;
    u16 turnOffset;                     // in pixels: the turned stage is in the area next to the upright one
    u16 turnAngle;
    u8 turnEvents;
    u8 unkA8ED[3];
    bool tallHalfSwapped[2];            // the BG has the other half of tallScreens in place of one of its own
    u8 unkA8F2[2];
    CameraStops cameraStops[2];
    fx32 backgroundStreamSpeed[2];
    fx32 unkA924[2];
    fx32 backgroundStream[2];           // how far the background has streamed by itself
    fx32 unkA934[2];
    BackgroundShake shake;

    StageLayout();
    virtual ~StageLayout() {}
    virtual bool preUpdate();
    virtual bool preRender();

    bool turns(s32 playerID) const { return tilesets[playerID].screenID == SCREEN_TURNS; }

    // Places are in pixels.
    void changeTile(u32 x, u32 y, u32 id);                  // Replacement
    bool isTileCleared(u32 x, u32 y);                       // clearedTiles
    void setTileCleared(u32 x, u32 y);
    u32 getTileBehavior(u32 x, u32 y, s32 playerNo);        // TileType
    void readTileBehavior(u16 tile);                        // to tileBehavior
    u32 getEventTileBehavior(u32 behavior, u16 index);
    u32 getReversedConveyor(u32 behavior);
    u32 getSwitchedBehavior(u32 behavior, u16 tile);
    static void loadTilesetBehaviors();
    static void setTileset(u16 id);
    u32 getChunkID(u32 x, u32 y);
    u16& getTile(u32 x, u32 y) { return chunks[getChunkID(x, y)][((x & 0xF0) >> 4) + (y & 0xF0)]; }
    void loadTiles();                                       // of the area, and what goes with them
    void loadTileObjects(s32 areaID);                       // builds the chunks
    void drawTileObject(TileObject& object);
    void drawSlope(TileObject& object);
    void drawSlopeStep(TileObject& object, s32 x, s32 y, const SlopePart* parts);
    void drawObjectRow(TileObject& object, s32& offset, s32 width);     // width < 0: from right to left
    void putTile(TileObject& object);
    void readObjectTile(TileObject& object, s32 offset);
    void clearTakenTile(TileObject& object, s32 lastingTile);       // when clearedTiles has it
    void findObjectChunk(TileObject& object);                       // or makes it
    // Tilesets whose ground tiles are chosen at random.
    void randomizeUpperFour(TileObject& object);
    void randomizeFour(TileObject& object);
    void randomizeThree(TileObject& object);
    void randomizeSixA(TileObject& object);
    void randomizeSixB(TileObject& object);
    void randomizeTwoRows(TileObject& object);
    void randomizeSixC(TileObject& object);
    void setupScrollChunks();
    void repeatChunks();                                    // of a stage that goes around, up to the end of the map
    static fx32 clampZoom(fx32 zoom);
    void fillCoinOutline(u32 tileType, u16 x, u16 y);       // the coin appears
    void updateOutlinedTiles();

    // The part of the level that BG2 has follows the camera: one row or column at a time.
    void scrollTiles(s32 playerID);
    void loadTopRow(u16 y);                                 // of what the camera shows
    void loadBottomRow(u16 y);
    void loadLeftColumn(s32 playerID, u16 x);
    void loadRightColumn(s32 playerID, u16 x);
    void loadLeftColumnWrapped(s32 playerID, u16 x);        // STAGE_WRAP_AROUND
    void loadRightColumnWrapped(s32 playerID, u16 x);

    // The files of the area's pictures, by the themes of its header.
    void loadGraphics();
    void loadPalettes();
    void loadScreens();
    void loadBackgroundPalettes(u16 id);                    // those that change, if it has any
    void loadTilesetPalettes(u16 id);
    void loadForegroundPalettes(u16 id);
    static const u32 tilesetGraphicsFileIDs[TILESET_COUNT];
    static const u32 tilesetPaletteFileIDs[TILESET_COUNT];
    static const u32 tilesetCellFileIDs[TILESET_COUNT];     // tileCells
    static const u32 backgroundGraphicsFileIDs[TILESET_COUNT];
    static const u32 backgroundPaletteFileIDs[TILESET_COUNT];
    static const u32 backgroundScreenFileIDs[TILESET_COUNT];
    static const u32 foregroundGraphicsFileIDs[TILESET_COUNT];
    static const u32 foregroundPaletteFileIDs[TILESET_COUNT];
    static const u32 foregroundScreenFileIDs[TILESET_COUNT];
    static const u8 objectPalettes[TILESET_COUNT];
    static u8 getObjectPalette(u8 viewID);                  // which of four goes with the view's background

    typedef void (StageLayout::*ForegroundSetup)(s32 foregroundID);
    static ForegroundSetup foregroundSetups[TILESET_COUNT];
    void setupVolcano(s32 foregroundID);
    void showForeground(s32 foregroundID);
    static u32 visiblePlanes;                               // GXPlaneMask

    // The tiles' pictures that change. Those of the common tiles come from animatedTiles, those of the area's own tiles,
    // of its background and of its foreground from themeAnimationTiles.
    static void copyCells(void* chars, u32 cell, const u8* from, u32 fromCell, u32 count)
    {
        MIi_CpuCopy16(from + fromCell * 64, (u8*)chars + cell * 64, count * 64);
    }
    static void clearCells(void* chars, u32 cell, u32 count) { MIi_CpuClear16(0, (u8*)chars + cell * 64, count * 64); }
    enum CoinPlace {                    // which tiles show a turning coin
        COIN_FOR_COINS = 1,
        COIN_FOR_BRICKS = 2,            // while SWITCH_COINS is on
        NO_COIN_FOR_HIDDEN = 4,
        COIN_FOR_SWITCH_2 = 8
    };
    enum VolcanoPhase { VOLCANO_RESTS, VOLCANO_RUMBLES, VOLCANO_ERUPTS, VOLCANO_PHASE_COUNT, VOLCANO_STAYS = 0x8000 };
    typedef void (StageLayout::*ThemeAnimation)();
    static ThemeAnimation backgroundAnimations[TILESET_COUNT];      // by StageHeader's theme
    static ThemeAnimation tilesetAnimations[TILESET_COUNT];
    static ThemeAnimation foregroundAnimations[TILESET_COUNT];
    static const u32 themeAnimationFileIDs[TILESET_COUNT];
    static u8* themeAnimationTiles;
    void loadThemeAnimation(u16 theme);                     // the first one that has any
    void animateTiles();                                    // all of them
    void animateSwitchedCoins();
    void animateQuestionBlocks();
    void animateBrickBlocks();
    void animateCoins(u8 frame);
    void animateCommonTile();
    void animateSwitchTile();
    void animateSwitchCoin();
    void animateSnowPalettes();
    void animateLavaPalettes();
    void animateCastle();
    void animateCastleBackground();
    void animateCastleBossBackground();
    void animateTowerBackground();
    void animateTowerBossBackground();
    void animateBowserBossBackground();
    void animateBowserCastleForeground();
    void animateCliffBackground();
    void animateGrasslandForeground();
    void animateDesertBossForeground();
    void animateVolcanoForeground();
    void animateQuicksand();
    void animateGhostHouse();
    void animateConveyors();

    enum ConveyorSwitch {               // an event turns them around, once
        CONVEYORS_RUN,
        CONVEYORS_STOP,
        CONVEYORS_TURN,
        CONVEYORS_START,
        CONVEYORS_TURNED
    };
    static u8 conveyorSwitch;

    // The stage's pictures.
    static void loadCommonTiles();
    static void setupDisplay();
    static void clearScreens();
    bool isBossBackground(u32 screenID);                    // a boss is fought in front of it
    void setupForeground(s32 playerID);                     // of the view that the player comes into
    void setupTileset(s32 playerID);
    void setupBackground(s32 playerID);
    void setupForegroundRaster(s32 playerID, u16 screenID);
    void setupBackgroundRaster(s32 playerID, u16 screenID);
    void startWaves(s32 playerID);
    void buildRaster(s32 playerID);                         // for the next frame
    static void startRaster();                              // in the vertical blank
    void drawTileRow(u16 x, u16 y);                         // of BG2
    void drawTileColumn(u16 x, u16 y, u16 fromX);           // of BG2, with the level's tiles at fromX or, when that's 0, x
    u16 showModelTile(u16 tile, u16 x, u16 y);              // its part in modelTileMap; returns the one to draw in BG2
    u16* getCells(u16 x, u16 y);                            // the place's in BG2
    void commitTiles();                                     // in the vertical blank
    void setupTileRenderer();
    void updateModelTiles(s32 playerID);
    void renderModelTiles(s32 playerID);
    void updateBackgrounds(s32 playerID);                   // hands them to GFX
    void updateAffineMatrices(s32 playerID);
    void updateAffineCenters(Vec3& focus, s32 playerID);    // moves the focus into the limits while the stage opens
    void getShake(Vec2& offset);
    void startShake();

    void enterView(Vec3& focus, u8 playerID, bool areaStarts);          // where the player comes in
    void applyEntranceCamera(s32 playerID);                 // when the entrance says where the camera is

    // The camera. x and y are in pixels.
    void resetScroll();                                     // where the players are now
    void stopCamera(s32 position, u32 side);                // CameraSide; 0 takes a right stop away
    void releaseCamera(s32 playerID);                       // after a transition
    void updateCameraSize(s32 playerID);
    void updateCamera(s32 playerID);
    void updateScroll(Vec3& focus, const Vec3& speed, s32 playerID);
    void updateScrollX(AffineLayer& layer, const Vec3& speed, const Vec3& focus, s32 playerID);
    void updateScrollY(AffineLayer& layer, const Vec3& focus, s32 playerID);
    void scrollToGoal(const Vec3& focus, s32 playerID);
    fx32 followY(AffineLayer& layer, fx32 y, s32 playerID); // where the camera has to be; y is downward
    void updateCameraRange(s32 playerID);                   // how far up and down it looks
    fx32 returnX(fx32 x, fx32 focusX, s32 playerID);        // cameraReturns
    fx32 returnY(fx32 y, s32 playerID);
    fx32 clampScrollX(AffineLayer& layer, fx32 x, s32 playerID);
    fx32 clampScrollY(AffineLayer& layer, fx32 y, s32 playerID);
    void updateLookAhead(fx32 focusX, const Vec3& speed, s32 playerID);
    void updateLook(s32 playerID);                          // with L and R
    static u32 lookLocked;                                  // bit 0: objects keep the camera in the middle
    static fx32 cameraPushX;                                // while objects change the zoom
    static fx32 scrolledY[2];                               // upward; nothing reads it

    // The backgrounds' part of it.
    typedef void (StageLayout::*ScreenScroll)(s32 playerID);
    enum {                                                  // StageLayer's speeds
        SCREEN_SCROLL_SPEED_MASK = 0xF,
        SCREEN_SCROLL_FUNCTION_SHIFT = 4,                   // the y speed's
        SCREEN_STREAMS = 0x100,                             // the x speed's: streamBackgroundX
        SCREEN_STANDS = 0xFFFF
    };
    static const fx32 screenScrollSpeeds[16];
    static ScreenScroll backgroundScrollsY[6];
    static ScreenScroll foregroundScrollsY[6];
    fx32 getOpeningLift(s32 playerID);                      // how much the zoom at the opening moves the backgrounds
    fx32 getDistanceFromTop(s32 playerID);                  // of the view
    fx32 getDistanceFromBottom(s32 playerID);
    void zoomAround(fx32 x, fx32 y, Vec2& corner, const AffineLayer& layer);        // the corner of what the zoom shows
    void scrollForegroundX(s32 playerID);
    void scrollForegroundTallFromTop(s32 playerID);
    void scrollForegroundTallFromBottom(s32 playerID);
    void scrollForegroundFromTop(s32 playerID);
    void scrollForegroundFromBottom(s32 playerID);
    void scrollForegroundFromTop2(s32 playerID);            // the same
    void scrollForegroundFromBottom2(s32 playerID);
    void scrollBackgroundX(s32 playerID);
    void streamBackgroundX(s32 playerID);
    static bool backgroundStreams[2];
    void scrollBackgroundTallFromTop(s32 playerID);
    void scrollBackgroundTallFromBottom(s32 playerID);
    void scrollBackgroundFromTop(s32 playerID);
    void scrollBackgroundFromBottom(s32 playerID);
    void scrollBackgroundFromTop2(s32 playerID);
    void scrollBackgroundFromBottom2(s32 playerID);

    // The camera's own way.
    void startAutoScroll(u32 settings, u16 viewID);
    void updateAutoScroll(AffineLayer& layer, const Vec3& focus, const Vec3& speed, s32 playerID);
    void continueAutoScroll(const Vec3& focus, s32 playerID);           // while the camera still follows the player
    void nextAutoScrollNode(const Vec3& focus, s32 playerID);
    void endAutoScroll(s32 playerID);
    bool hasAutoScrolledX(s32 playerID);                    // up to the node
    bool hasAutoScrolledY(s32 playerID);
    void autoScrollX(s32 playerID);
    void autoScrollY(s32 playerID);
    fx32 getAutoScrollSpeedX(s32 playerID);
    static bool autoScrollStops[2];                         // an event ends it

    void addCameraSlope(const CameraSlope& slope, u8 viewID);           // right and bottom same as left and top: the view's
    void addScrollStop(fx32 x, u16 isLeft, u8 viewID, s32 playerID);
    void updateScrollLimits(s16 x, s16 y, s32 playerID, bool atOnce);
    void updateBottomLimit(ScrollProbe& probe, fx32 step, s32 playerID, u8 atOnce);
    void updateTopLimit(ScrollProbe& probe, fx32 step, s32 playerID, u8 atOnce);
    void updateHighestTop(s32 playerID);
    void updateSlopeLift(s32 x, s32 y, s32 playerID);
    enum { NO_CAMERA_SLOPE = 0xFFFF };
    u32 findCameraSlope(s32 x, s32 y);
    fx32 stepToward(fx32 value, fx32 target, fx32 step);    // the same as approach()
    void readScrollProbe(ScrollProbe& probe);

    enum ScrollRoomPart { ROOM_WHOLE, ROOM_LEFT_END, ROOM_RIGHT_END, ROOM_WHOLE_3 };
    void clearScrollRooms();
    void placeScrollRoom(const ScrollRoom& room, u8 viewID, s32 part, u8 kind);
    u8 insertScrollRoom(const ScrollRoom& room, u8 kind, u8 viewID);        // they are sorted by their insideBottom
    void addScrollRoom(ScrollRoom& room);                   // writes it into the map
    void addRoomBottom(const ScrollRoom& room);
    void addRoomTop(const ScrollRoom& room);
    void addRoomSide(u16 tile, u16 top, u16 bottom, u16 x);
    u8 getOwnScrollChunk(u16 x, u16 y);                     // one that isn't common, if need be a new one
    void copyTiles(u16 x, u16 y, u16 fromX, u16 fromY);     // as many as a screen of 512 pixels has
    u32 getScrollChunkID(s32 x, s32 y);
    bool checkScrollProbe(ScrollProbe& probe);              // whether it is in a place that is closed for its edge
    // Out until it is, then back until it isn't.
    void moveScrollProbe(ScrollProbe& probe, s16 outX, s16 backX, s16 outY, s16 backY);
    fx32 approach(fx32 value, fx32 target, fx32 step);
    fx32 approachZero(fx32 value, fx32 step);

    // Parts that repeat themselves, for the objects of the area's file that say where they are.
    void addLoopPart(const StageBox& box, fx32 startX, u8 viewID, u8 goesLeft, u8 index);
    void addLoopTrap(const StageBox& box, u8 viewID, u8 index);
    void enterLoop(const Vec3& position, s32 playerID);
    void updateLoop(const Vec3& position, s32 playerID);

    // The stage turns, step by step.
    void updateTurn(s32 playerID);
    void startTurn(s32 playerID);                           // when an event says so
    void centerCamera(s32 playerID);
    void stopWaiting(s32 playerID);
    void rotate(s32 playerID);
    void drawTurned(s32 playerID);
    void destroyObjects(u16 objectID);
    u32 changeTurnedTile(u32 x, u32 y, u16 tile, s32 playerID);        // in both pictures; returns what was there
    bool isChallengeStuck();                                // the camera of a challenge stood still for 40 seconds
    void leaveLoop(s32 playerID);                           // moves the player back or on in a stage that repeats itself
    void moveObjectsToTurned(s32 playerID);

    void resetTiles();                                      // of a Mario vs. Luigi stage: what was collected is there again
    static bool syncStart();                                // whether both consoles are ready

    static bool updateEnabled;              // set by the stage's scene
    static bool renderEnabled;
    static bool doLayoutReset;
    static u16* chunks[CHUNK_COUNT];        // tiles; in Mario vs. Luigi the second half keeps them as they were
    static u16* scrollChunks[CHUNK_COUNT];  // ScrollTile
    static u16 tileset;                     // the area's
    static u32* tilesetBehaviors;           // TileType, of the tiles from TILESET_FIRST on
    enum { TILESET_FIRST = 0x100, TILE_COUNT = 0x600 };
    static const u32 tilesetBehaviorFileIDs[TILESET_COUNT];
    static u16* clearedTiles[4];            // of each of the stage's areas a bit for every tile that doesn't come back
    static const u16 clearedTileBits[16];   // by column
    static const u32 tilesetObjectFileIDs[TILESET_COUNT];           // where each object's data is
    static const u32 tilesetObjectDataFileIDs[TILESET_COUNT];
    static const u8 scrollChunkMarks[6];                            // what the first tiles stand for
    typedef void (StageLayout::*TileRandomizer)(TileObject& object);
    static TileRandomizer tileRandomizers[TILESET_COUNT];
    static const u16 bossBackgrounds[];
    static const u32 scrollChunkFileIDs[SCROLL_CHUNK_COMMON_COUNT];
    static const u16 scrollTileShapes[SCROLL_SHAPE_COUNT][16];      // a line for each row, the left pixel is the highest bit
    static const u16 scrollTileColumns[16];
    static void* const bgVram;

    // Of each tile the four cells it has in BG2, two above two.
    static u16* tileCells;
    static u8 changedTileCount;
    // The tiles that code puts into the level: what changeTile's id stands for.
    enum Replacement {
        REPLACE_WITH_NOTHING = 0,
        REPLACE_WITH_BRICK = 2,             // while SWITCH_COINS is on: with a coin
        REPLACE_WITH_COIN = 5,
        REPLACE_WITH_WATER_COIN = 6,
        REPLACE_WITH_MODEL_FIRST = 0x15,    // those that StageTileRenderer draws
        REPLACE_WITH_MODEL_LAST = 0x80,
        REPLACEMENT_COUNT = 140
    };
    static const u16 replacements[REPLACEMENT_COUNT];
    static const u16 lastingTiles[];        // clearedTiles: without them the place stays as it is when the player comes back
    static u16 findLastingTile(u16 tile)    // its place in the list; 0 when it isn't there. The first one is never found
    {
        u16 i = 0;
        while (lastingTiles[i] != 0xFFFF) {
            if (tile == lastingTiles[++i])
                return i;
        }
        return 0;
    }
    static bool isLastingTile(u16 tile) { return findLastingTile(tile) != 0; }
    static const u16 lastingTileReplacements[16];       // Replacement

    // Coins and blocks that are something else for some time.
    enum Switch {                           // bits
        SWITCH_COINS = 1,                   // bricks are coins and coins are bricks
        SWITCH_2 = 2,
        SWITCH_4 = 4
    };
    static u8 switches;
    static u16 switchTimer;                 // until they are off again
    static u16 switchBlinkTimer;            // counts the seconds' frames; 0xFFFF: it doesn't. Nothing reads it
    static void updateSwitches();
    static bool conveyorsReversed;

    static u8* animatedTiles;               // the pictures of tiles that change
    static u16* tallScreens[2];             // the background's and the foreground's map when it is higher than a BG

    static u8* modelTileMap;                // StageTileRenderer's textures, for each tile of BG2: four pages of 256
    static u32 getModelTileIndex(u16 x, u16 y)
    {
        return (u16)((u16)((y & 0xF0) + (u16)((x & 0x100) + ((y & 0x100) << 1))) + ((x & 0xF0) >> 4));
    }
    enum { MODEL_TILE_FIRST = 0x70 };       // pipes and the like; 0 is the texture of those that aren't
    static const u8 modelTileTextures[TILESET_FIRST - MODEL_TILE_FIRST];
    enum ModelTileKind { MODEL_TILE_QUICKSAND = 1, MODEL_TILE_WATER = 2 };
    static u8 modelTileKinds[2];            // on each player's screen

    static u16 backgroundScreenIDs[2];
    static u16 getBackgroundScreenID(s32 playerID);
    static u16* backgroundPalettes;         // those of the palette animations
    static u16* tilesetPalettes;
    static u16* foregroundPalettes;
    static u8* unk020CAD48;
    static fx32 unk020CAD58;                // 1; nothing reads it
    static u8 unk020CAC9C;                  // objects of the overlay 99 set bits; nothing reads them
    typedef void (StageLayout::*PaletteAnimation)();
    static u8 tilesetPaletteAnimation;      // from 1; 0 for none
    static PaletteAnimation tilesetPaletteAnimations[3];

    // Backgrounds that are moved line by line: heat, or water that waves. One picture's lines are written while the other
    // one's are shown.
    enum RasterPage { RASTER_OFF, RASTER_WRITES_A, RASTER_WRITES_B, RASTER_PAGE_END };
    enum RasterDma { DMA_FOREGROUND = 1, DMA_BACKGROUND };     // the channels that move them
    static u8 rasterPage;
    static u16 backgroundRasters[2];        // which movement; 0 for none
    static u16 foregroundRasters[2];
    static u16* backgroundRasterA;          // BG1's x for every line
    static u16* backgroundRasterB;
    static u32* foregroundRasterA;          // BG3's
    static u32* foregroundRasterB;

    // The stage turns upside down.
    enum Turn { TURN_NONE, TURN_BEGINS, TURN_WAITS, TURN_TURNS, TURN_DRAWS, TURN_READY };
    static u8 turn;
    typedef void (StageLayout::*TurnFunction)(s32 playerID);
    static TurnFunction turnFunctions[TURN_READY];

    static fx32 goalX;                      // where the tiles have the flagpole; upward
    static fx32 goalY;

    static u8 currentLoops[2];              // the part that the player is in, from 1
    static u8 loopRepeats[2];               // since the player went into a trap: the view, from 1
    static u8 loopTrapsPassed[2];
    static u8 autoScrollNodes[2];           // AutoScrollNode, or the number that the camera goes to
    enum AutoScrollNode { AUTO_SCROLL_OFF, AUTO_SCROLL_READY, AUTO_SCROLL_FIRST, AUTO_SCROLL_ENDED = 0x7F };

    static bool goalSet;                    // the camera goes to a place of its own
    static fx32 cameraGoalX;                // Stage::ZOOM_AROUND_POINT: how far the camera is pushed instead

    static u8 loopExits[2];                 // the player has to go back to the part's start
    static Net::PacketByte startByte;
    static const VecFx32Pair shakeDirections[8];        // whole numbers
};
CHECK_SIZEOF(StageLayout, 0xA950);

// Whether one is set, as the game tests it.
inline bool isSet(const StageLayout::TileRandomizer& function) { return *(const u32*)&function != 0; }
inline bool isSet(const StageLayout::ThemeAnimation& function) { return *(const u32*)&function != 0; }
inline bool isSet(const StageLayout::ForegroundSetup& function) { return *(const u32*)&function != 0; }

// The one that a stage has. Object 0x12F.
class StageLayoutObject : public StageLayout {
public:
    StageLayoutObject() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~StageLayoutObject();

    static Object* construct();
    static const ObjectProfile profile;
};
CHECK_SIZEOF(StageLayoutObject, 0xA950);
