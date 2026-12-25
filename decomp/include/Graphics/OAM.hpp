#pragma once

#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

// The sprites of both screens. A picture is a list of GXOamAttr, placed around a point; its last one has END_OF_LIST.
// What the frame draws is sorted into eight layers, layer 0 in front, before it goes to the hardware.
namespace OAM {

enum Flags {
    FLAGS_NONE = 0,
    FLIP_X = 1,                     // the whole picture
    FLIP_Y = 2,
    NO_TRANSFORM = 4,               // whatever scale, rotation and zoom say
    BEHIND = 8,                     // behind the others of its layer, the last one drawn first
    PRIORITY_0 = 0,                 // against the backgrounds: 0 is in front of all
    PRIORITY_1 = 0x10,
    PRIORITY_2 = 0x20,
    PRIORITY_3 = 0x30,
    PRIORITY_MASK = 0x30,
    MODE_TRANSLUCENT = 0x40,        // GXOamMode
    MODE_WINDOW = 0x80,
    MODE_BITMAP = 0xC0,
    MODE_MASK = 0xC0
};

enum Settings {
    SETTINGS_NONE = 0,
    SINGLE = 1,                     // only the first sprite of the list
    NO_WRAP = 2                     // drawSprite: also in a level that wraps around x is x
};

enum CounterFlags {
    COUNTER_NONE = 0,
    UPDATE_SHADOW = 1,              // the digits come twice, the shadow's after the others
    NO_LEADING_ZEROS = 2
};

enum {                              // attr3 of the sprites of a picture
    SKIPPED = 1,                    // in the lower byte
    END_OF_LIST = 0x8000
};

#define OAM_NO_FILE 0x7A5           // the end of a list of files

struct File {                       // tiles, and the pictures made of them
    u32 fileID;
    GXOamAttr* const* pictures;
    u32 pictureCount;
    u32 firstTile;                  // where the pictures expect the tiles: where they are, once loaded
};
CHECK_SIZEOF(File, 0x10);

struct FileEntry {
    File* files;
    u32 loaded;
};
CHECK_SIZEOF(FileEntry, 8);

// Changes the picture over time.
class Anim {
public:
    struct Frame {
        GXOamAttr* oamAttrs;
        s32 duration;               // frames
        u32 unk8;
    };
    struct FrameEntry {             // one animation
        Frame* frames;
        u32 frameCount;
    };
    enum Flag {
        LOOP = 1,                   // nothing looks at it
        ONCE = 2,                   // stays at the last frame
        BACKWARDS = 4
    };

    Frame* frames;
    u32 frameTableID;
    fx32 curFrameDur;               // left
    fx32 updateSpeed;
    u16 curFrameID;
    u16 frameCount;
    u8 flags;

    void init(const FrameEntry* frameTable, u32 frameTableID, u8 flags, fx32 updateSpeed, u16 frame);   // negative: backwards
    bool update();                  // true when it is over
    bool drawSprite(fx32 x, fx32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle, const s16* pivot,
                    Settings settings);
    bool drawSub(s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle, const s16* pivot,
                 Settings settings);
};
CHECK_SIZEOF(Anim, 0x18);

void reset();                       // forgets the frame's sprites
void loadAffineSets();              // the camera's zoom, for drawSprite
void load();                        // the frame's sprites into the hardware

// Draw a picture around a point of the main screen, or (Sub) of the other one, x to the right and y down in pixels.
// palette is added to the picture's own. scale may be NULL; pivot is what it turns around, from the point, NULL for the
// point itself. False when there was no room for all of it.
bool draw(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
          const s16* pivot, Settings settings);
bool draw(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, Settings settings);
bool drawSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
             const s16* pivot, Settings settings);
bool drawSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, Settings settings);
// The same at a position in the level, as the camera shows it.
bool drawSprite(const GXOamAttr* oamAttrs, fx32 x, fx32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
                const s16* pivot, Settings settings);

// With a matrix for the picture's pixels (it scales by 1/m). zoomSet is one of loadAffineSets' matrices, the same as
// matrix, or -1 to use up one of the 32 there are.
bool drawMtx(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix, s32 zoomSet,
             Settings settings);
bool drawMtx(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix, s32 zoomSet,
             u16 angle, const s16* pivot, Settings settings);
bool drawMtxSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix,
                Settings settings);
bool drawMtxSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix,
                u16 angle, const s16* pivot, Settings settings);
void copyMtx(const MtxFx22* from, MtxFx22* to);

// Tiles for the sprites. Without a number of tiles in front these go to the video memory from curTileOffset on.
void setFilesUnloaded();
void loadFilesToVRAM(u32 entryID);
void loadFilesToVRAM(File* files);
void setupFile(File* file, u32 firstTile);          // makes its pictures use the tiles from firstTile on
void loadFiles(u32 entryID);                        // into the cache
void loadFiles(File* files);

// Changes the sprites of a counter to show a number, at most 99..9; the first one is the last digit. digits has the
// pictures 0 to 9.
void updateCounter(GXOamAttr* oamAttrs, GXOamAttr** digits, s32 value, s32 digitCount, CounterFlags flags);

void fillData(u32 attr01, u32 attr23, GXOamAttr* oamAttrs, u32 size);

extern u32 curTileOffset;           // bytes: where the next file's tiles go
extern u32 prevTileOffset;
extern fx32 zoomScaleX;             // screen pixels to a pixel of the level
extern fx32 zoomScaleY;

// The frame's sprites in the order they were drawn, linked by attr3. Those that go BEHIND fill the buffer from its end.
#define OAM_OBJ_COUNT 128
#define OAM_LAYER_COUNT 8
#define OAM_ZOOM_SET_COUNT 4

struct Layer {
    u16 last;                       // the number of the one drawn last
    u16 lastBehind;
    u16 count;
    u16 countBehind;
};
CHECK_SIZEOF(Layer, 8);

extern GXOamAttr objBuffer1[OAM_OBJ_COUNT];         // what the hardware gets; attr3 of four are a matrix
extern GXOamAttr objBuffer2[OAM_OBJ_COUNT];         // as drawn
extern GXOamAttr objBuffer1Sub[OAM_OBJ_COUNT];
extern GXOamAttr objBuffer2Sub[OAM_OBJ_COUNT];
extern Layer layers[OAM_LAYER_COUNT];
extern Layer layersSub[OAM_LAYER_COUNT];
extern u16 objSlotsLeft;
extern u16 objsFromHead;            // the next one's number
extern u16 objsFromTail;            // the next one's that goes BEHIND
extern u16 objSlotsLeftSub;
extern u16 objsFromHeadSub;
extern u16 objsFromTailSub;
extern s32 affineSetSlot;           // the sprite where the next matrix begins
extern s32 affineSetSlotSub;
extern s32 lastAffineSetSlot;       // of the frame before
extern Vec2 zoomSets[OAM_ZOOM_SET_COUNT];           // how loadAffineSets' matrices scale
extern const u8 zoomSetFlips[OAM_ZOOM_SET_COUNT];   // and flip

#define OAM_FILE_ENTRY_COUNT 28
extern FileEntry fileEntries[OAM_FILE_ENTRY_COUNT];

}
