#include "Graphics/OAM.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Fader.hpp"
#include "Nitro/Mi.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

Vec2 OAM::zoomSets[4];

namespace OAM {

#define OBJ_VRAM_SIZE 0x20000
#define TILE_SHIFT 7                            // 128 bytes to a tile number

struct Size {
    u8 width;
    u8 height;
};

struct EmptyObj {
    u32 attr01;
    u32 attr23;
};

// Each screen's part of the variables.
struct Screen {
    GXOamAttr* matrices;                        // four sprites' attr3 for each
    s32* affineSetSlot;
    GXOamAttr* objs;
    Layer* layers;
    u16* slotsLeft;
    u16* fromHead;
    u16* fromTail;
};

static const Screen mainScreen = {
    objBuffer1, &affineSetSlot, objBuffer2, layers, &objSlotsLeft, &objsFromHead, &objsFromTail
};
static const Screen subScreen = {
    objBuffer1Sub, &affineSetSlotSub, objBuffer2Sub, layersSub, &objSlotsLeftSub, &objsFromHeadSub, &objsFromTailSub
};

u16 objsFromTailSub;
u16 objSlotsLeft;
u16 objsFromTail;
u16 objSlotsLeftSub;
u16 objsFromHeadSub;
u16 objsFromHead;
s32 affineSetSlotSub;
fx32 zoomScaleY;
u32 curTileOffset;
s32 affineSetSlot;
s32 lastAffineSetSlot;
fx32 zoomScaleX;
u32 prevTileOffset;
Layer layers[OAM_LAYER_COUNT];
Layer layersSub[OAM_LAYER_COUNT];
GXOamAttr objBuffer1[OAM_OBJ_COUNT];
GXOamAttr objBuffer2[OAM_OBJ_COUNT];
GXOamAttr objBuffer1Sub[OAM_OBJ_COUNT];
GXOamAttr objBuffer2Sub[OAM_OBJ_COUNT];

extern const EmptyObj emptyObj = { GX_LCD_HEIGHT | GX_OAM_EFFECT_NODISPLAY << 8, 0 };

extern const Size objSizes[12] = {              // the four sizes of each shape
    { 8, 8 }, { 16, 16 }, { 32, 32 }, { 64, 64 },
    { 16, 8 }, { 32, 8 }, { 32, 16 }, { 64, 32 },
    { 8, 16 }, { 8, 32 }, { 16, 32 }, { 32, 64 }
};

const u8 zoomSetFlips[OAM_ZOOM_SET_COUNT] = { 0, FLIP_X, FLIP_Y, FLIP_X | FLIP_Y };

void fillData(u32 attr01, u32 attr23, GXOamAttr* oamAttrs, u32 size)
{
    GXOamAttr* end = (GXOamAttr*)((u8*)oamAttrs + size);
    GXOamAttr* blockEnd = (GXOamAttr*)((u8*)oamAttrs + size / 32 * 32);
    for (; (s32)oamAttrs < (s32)blockEnd; oamAttrs += 4) {
        for (s32 i = 0; i < 4; i++) {
            oamAttrs[i].attr01 = attr01;
            oamAttrs[i].attr23 = attr23;
        }
    }
    for (; (s32)oamAttrs < (s32)end; oamAttrs++) {
        oamAttrs->attr01 = attr01;
        oamAttrs->attr23 = attr23;
    }
}

bool Anim::drawSub(s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle, const s16* pivot,
                   Settings settings)
{
    return OAM::drawSub(frames[curFrameID].oamAttrs, x, y, flags, palette, layer, scale, angle, pivot, settings);
}

bool Anim::drawSprite(fx32 x, fx32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle, const s16* pivot,
                      Settings settings)
{
    return OAM::drawSprite(frames[curFrameID].oamAttrs, x, y, flags, palette, layer, scale, angle, pivot, settings);
}

bool Anim::update()
{
    bool finished = false;
    curFrameDur -= updateSpeed;
    if (curFrameDur <= 0) {
        if (flags & BACKWARDS) {
            curFrameID--;
            if (curFrameID == 0xFFFF) {
                if (flags & ONCE) {
                    curFrameID = 0;
                    finished = true;
                } else {
                    curFrameID = frameCount - 1;
                }
            }
        } else {
            curFrameID++;
            if (curFrameID >= frameCount) {
                if (flags & ONCE) {
                    curFrameID = frameCount - 1;
                    finished = true;
                } else {
                    curFrameID = 0;
                }
            }
        }
        curFrameDur = frames[curFrameID].duration << 12;
    }
    return finished;
}

void Anim::init(const FrameEntry* frameTable, u32 id, u8 flags_, fx32 speed, u16 frame)
{
    frames = frameTable[id].frames;
    if (speed < 0) {
        flags_ |= BACKWARDS;
        speed = -speed;
    }
    flags = flags_;
    updateSpeed = speed;
    frameTableID = id;
    frameCount = frameTable[id].frameCount;
    if (frame >= frameCount)
        frame = frameCount - 1;
    curFrameID = frame;
    curFrameDur = frames->duration << 12;
}

static inline void hideDigit(GXOamAttr& obj)
{
    obj.attr3 &= 0xFF00;
    obj.attr3 |= SKIPPED;
}

static inline void showDigit(GXOamAttr& obj, u16 attr2)
{
    obj.attr3 &= 0xFF00;
    obj.attr2 = attr2;
}

void updateCounter(GXOamAttr* oamAttrs, GXOamAttr** digits, s32 value, s32 digitCount, CounterFlags flags)
{
    s32 unit = 1;
    s32 max = 9;
    bool leading = (flags & NO_LEADING_ZEROS) != 0;
    for (s32 i = 1; i < digitCount; i++) {
        unit *= 10;
        max = max * 10 + 9;
    }
    if (value > max)
        value = max;
    for (s32 i = digitCount - 1; i >= 0; i--) {
        s32 digit = value / unit;
        if (digit != 0)
            leading = false;
        if (i == 0)
            leading = false;
        if (leading) {
            hideDigit(oamAttrs[i]);
            if (flags & UPDATE_SHADOW)
                hideDigit(oamAttrs[i + digitCount]);
        } else {
            u16 attr2 = (digits[digit]->attr2 & 0x3FF) | (oamAttrs[i].attr2 & ~0x3FF);
            showDigit(oamAttrs[i], attr2);
            if (flags & UPDATE_SHADOW)
                showDigit(oamAttrs[i + digitCount], attr2);
        }
        value -= digit * unit;
        unit /= 10;
    }
}

void loadFiles(File* files)
{
    for (; files->fileID != OAM_NO_FILE; files++)
        FS::Cache::loadFile(files->fileID, true);
}

void loadFiles(u32 entryID)
{
    loadFiles(fileEntries[entryID].files);
}

void setupFile(File* file, u32 firstTile)
{
    GXOamAttr* const* pictures = file->pictures;
    u32 count = file->pictureCount;
    u32 offset = firstTile - file->firstTile;
    for (u32 i = 0; i < count; i++) {
        GXOamAttr* obj = pictures[i];
        for (;;) {
            obj->tile += offset;
            if (obj->attr3 & END_OF_LIST)
                break;
            obj++;
        }
    }
    file->firstTile = firstTile;
}

void loadFilesToVRAM(File* files)
{
    u32 offset = curTileOffset;
    u32 size;                                   // a file that finds no room counts as much as the last one that did
    for (; files->fileID != OAM_NO_FILE; files++) {
        if (offset < OBJ_VRAM_SIZE) {
            size = FS::loadFileLZ77(files->fileID, (void*)(GX_VRAM_OBJ + offset));
            setupFile(files, offset >> TILE_SHIFT);
        }
        offset += size;
    }
    curTileOffset = offset;
}

void loadFilesToVRAM(u32 entryID)
{
    if (fileEntries[entryID].loaded)
        return;
    loadFilesToVRAM(fileEntries[entryID].files);
    fileEntries[entryID].loaded = true;
}

void setFilesUnloaded()
{
    for (s32 i = 0; i < OAM_FILE_ENTRY_COUNT; i++)
        fileEntries[i].loaded = false;
}

void copyMtx(const MtxFx22* from, MtxFx22* to)
{
    to->m[0][0] = from->m[0][0];
    to->m[0][1] = from->m[0][1];
    to->m[1][0] = from->m[1][0];
    to->m[1][1] = from->m[1][1];
}

static inline fx32 absolute(fx32 value)
{
    return value < 0 ? -value : value;
}

static inline s32 getX(const GXOamAttr& obj)
{
    s32 x = obj.x;
    return x & 0x100 ? x - 0x200 : x;
}

static inline s32 getY(const GXOamAttr& obj)
{
    return (s8)obj.attr0;
}

static inline const Size& getSize(const GXOamAttr& obj)
{
    return objSizes[obj.size + obj.shape * 4];
}

#ifdef NSMB_PC
static PCSprite spriteOwners[2][OAM_OBJ_COUNT];         // of objBuffer2 and objBuffer2Sub
static PCSprite drawnPicture;

static inline void beginPicture(s32 x, s32 y)
{
    drawnPicture.owner = PC_owner;
    drawnPicture.x = x;
    drawnPicture.y = y;
    drawnPicture.picture = PC_picture++;
}
#define BEGIN_PICTURE(x, y) beginPicture(x, y)
#else
#define BEGIN_PICTURE(x, y) (void)0
#endif

// attr3 of what a picture and all it is drawn with come to.
static inline void addObj(const Screen& screen, GXOamAttr obj, s32 flags, u8 layerID)
{
    Layer& layer = screen.layers[layerID];
#ifdef NSMB_PC
    spriteOwners[screen.objs == objBuffer2Sub][flags & BEHIND ? *screen.fromTail : *screen.fromHead] = drawnPicture;
#endif
    if (flags & BEHIND) {
        u16 id = *screen.fromTail;
        obj.attr3 = layer.lastBehind;
        screen.objs[id] = obj;
        layer.lastBehind = id;
        layer.countBehind++;
        --*screen.fromTail;
    } else {
        u16 id = *screen.fromHead;
        obj.attr3 = layer.last;
        screen.objs[id] = obj;
        layer.last = id;
        layer.count++;
        ++*screen.fromHead;
    }
    --*screen.slotsLeft;
}

static inline void placeObj(GXOamAttr& obj, const GXOamAttr& from, s32 x, s32 y, s32 flags, u8 palette)
{
    obj.attr01 = from.attr01;
    obj.x = x;
    obj.y = y;
    obj.attr23 = from.attr2;
    obj.palette = from.palette + palette;
    obj.priority = (flags & PRIORITY_MASK) >> 4;
}

static inline void setMatrix(const Screen& screen, s32 slot, fx32 m00, fx32 m01, fx32 m10, fx32 m11)
{
    GXOamAttr* objs = &screen.matrices[slot];
    objs[0].attr3 = m00 >> 4;
    objs[1].attr3 = m01 >> 4;
    objs[2].attr3 = m10 >> 4;
    objs[3].attr3 = m11 >> 4;
}

// Uses up one of the hardware's 32 matrices and returns its number.
static inline u16 allocMatrix(const Screen& screen, fx32 m00, fx32 m01, fx32 m10, fx32 m11)
{
    s32 slot = *screen.affineSetSlot;
    setMatrix(screen, slot, m00, m01, m10, m11);
    *screen.affineSetSlot += 4;
    return slot / 4;
}

static inline u16 allocTurnedMatrix(const Screen& screen, const MtxFx22* matrix, u16 angle)
{
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    return allocMatrix(screen, FX_Mul(cos, matrix->m[0][0]), FX_Mul(sin, matrix->m[0][0]),
                       FX_Mul(-sin, matrix->m[1][1]), FX_Mul(cos, matrix->m[1][1]));
}

// How a picture is drawn with a matrix: its number, and how much larger or smaller it makes things.
struct Transform {
    u16 matrixID;
    fx32 scaleX;
    fx32 scaleY;
};

#ifdef NSMB_PC
#define SCREEN_LEFT(screen) PC_value(screen.objs == subScreen.objs ? PC_SPRITE_LEFT_SUB : PC_SPRITE_LEFT)
#define SCREEN_RIGHT(screen) PC_value(screen.objs == subScreen.objs ? PC_SPRITE_RIGHT_SUB : PC_SPRITE_RIGHT)
#else
#define SCREEN_LEFT(screen) 0
#define SCREEN_RIGHT(screen) GX_LCD_WIDTH
#endif

static inline bool drawPlain(const Screen& screen, const GXOamAttr* oamAttrs, s32 x, s32 y, s32 flags, u8 palette, u8 layer,
                             s32 settings)
{
    BEGIN_PICTURE(x, y);
    for (;; oamAttrs++) {
        if (*screen.slotsLeft == 0)
            return false;
        if ((u8)oamAttrs->attr3 != SKIPPED) {
            const Size& size = getSize(*oamAttrs);
            s32 left = flags & FLIP_X ? x - getX(*oamAttrs) - size.width : x + getX(*oamAttrs);
            if (left >= SCREEN_LEFT(screen) - size.width && left < SCREEN_RIGHT(screen)) {
                s32 top = flags & FLIP_Y ? y - getY(*oamAttrs) - size.height : y + getY(*oamAttrs);
                if (top >= -size.height && top < GX_LCD_HEIGHT) {
                    GXOamAttr obj;
                    placeObj(obj, *oamAttrs, left, top, flags, palette);
                    obj.effect = GX_OAM_EFFECT_NONE;
                    obj.matrix = (oamAttrs->matrix & 0x18) ^ (flags & (FLIP_X | FLIP_Y)) << 3;
                    obj.mode = (flags & MODE_MASK) >> 6;
                    addObj(screen, obj, flags, layer);
                }
            }
        }
        if ((oamAttrs->attr3 & END_OF_LIST) || (settings & SINGLE))
            return true;
    }
}

// Without an angle, and no larger than the picture is: each sprite fits its own box.
static inline bool drawScaled(const Screen& screen, const GXOamAttr* oamAttrs, s32 x, s32 y, s32 flags, u8 palette, u8 layer,
                              const Transform& transform, bool setMode, s32 settings)
{
    BEGIN_PICTURE(x, y);
    for (;; oamAttrs++) {
        if (*screen.slotsLeft == 0)
            return false;
        if ((u8)oamAttrs->attr3 != SKIPPED) {
            const Size& size = getSize(*oamAttrs);
            s32 centerX = FX_Mul(transform.scaleX, getX(*oamAttrs) + size.width / 2);
            s32 left = (flags & FLIP_X ? x - centerX : x + centerX) - size.width / 2;
            if (left >= SCREEN_LEFT(screen) - size.width && left < SCREEN_RIGHT(screen)) {
                s32 centerY = FX_Mul(transform.scaleY, getY(*oamAttrs) + size.height / 2);
                s32 top = (flags & FLIP_Y ? y - centerY : y + centerY) - size.height / 2;
                if (top >= -size.height && top < GX_LCD_HEIGHT) {
                    GXOamAttr obj;
                    placeObj(obj, *oamAttrs, left, top, flags, palette);
                    obj.effect = GX_OAM_EFFECT_AFFINE;
                    obj.matrix = transform.matrixID;
                    if (setMode)
                        obj.mode = (flags & MODE_MASK) >> 6;
                    addObj(screen, obj, flags, layer);
                }
            }
        }
        if ((oamAttrs->attr3 & END_OF_LIST) || (settings & SINGLE))
            return true;
    }
}

static inline bool drawTurned(const Screen& screen, const GXOamAttr* oamAttrs, s32 x, s32 y, s32 flags, u8 palette, u8 layer,
                              const Transform& transform, u16 angle, const s16* pivot, bool setMode, s32 settings)
{
    BEGIN_PICTURE(x, y);
    fx32 sin = FX_Sin(angle);
    fx32 cos = FX_Cos(angle);
    for (;; oamAttrs++) {
        if (*screen.slotsLeft == 0)
            return false;
        if ((u8)oamAttrs->attr3 != SKIPPED) {
            const Size& size = getSize(*oamAttrs);
            s32 centerX = FX_Mul(transform.scaleX, getX(*oamAttrs) + size.width / 2);
            if (flags & FLIP_X)
                centerX = -centerX;
            s32 centerY = FX_Mul(transform.scaleY, getY(*oamAttrs) + size.height / 2);
            if (flags & FLIP_Y)
                centerY = -centerY;
            if (angle != 0) {
                s32 fromPivotX = centerX - pivot[0];
                s32 fromPivotY = centerY - pivot[1];
                centerX = FX_Mul(fromPivotX, cos) - FX_Mul(fromPivotY, sin) + pivot[0];
                centerY = FX_Mul(fromPivotX, sin) + FX_Mul(fromPivotY, cos) + pivot[1];
            }
            s32 left = centerX - size.width + x;            // of a box twice as large
            s32 top = centerY - size.height + y;
            if (left >= SCREEN_LEFT(screen) - size.width * 2 && left < SCREEN_RIGHT(screen) && top >= -size.height * 2 && top < GX_LCD_HEIGHT) {
                GXOamAttr obj;
                placeObj(obj, *oamAttrs, left, top, flags, palette);
                obj.effect = GX_OAM_EFFECT_AFFINE_DOUBLE;
                obj.matrix = transform.matrixID;
                if (setMode)
                    obj.mode = (flags & MODE_MASK) >> 6;
                addObj(screen, obj, flags, layer);
            }
        }
        if ((oamAttrs->attr3 & END_OF_LIST) || (settings & SINGLE))
            return true;
    }
}

static inline void useZoomSet(s32 zoomSet, Transform& transform)
{
    transform.matrixID = zoomSet;
    transform.scaleX = zoomSets[zoomSet].x;
    transform.scaleY = zoomSets[zoomSet].y;
}

bool drawMtxSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix, u16 angle,
                const s16* pivot, Settings settings)
{
    if (affineSetSlotSub >= OAM_OBJ_COUNT)
        return false;
    Transform transform;
    transform.scaleY = absolute(FX_Div(FX32(1), matrix->m[1][1]));
    transform.scaleX = absolute(FX_Div(FX32(1), matrix->m[0][0]));
    transform.matrixID = allocTurnedMatrix(subScreen, matrix, angle);
    return drawTurned(subScreen, oamAttrs, x, y, flags, palette, layer, transform, angle, pivot, false, settings);
}

bool drawMtxSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix,
                Settings settings)
{
    if (affineSetSlotSub >= OAM_OBJ_COUNT)
        return false;
    MtxFx22 copy;
    copyMtx(matrix, &copy);
    Transform transform;
    transform.scaleY = absolute(FX_Div(FX32(1), matrix->m[1][1]));
    transform.scaleX = absolute(FX_Div(FX32(1), matrix->m[0][0]));
    transform.matrixID = allocMatrix(subScreen, copy.m[0][0], copy.m[0][1], copy.m[1][0], copy.m[1][1]);
    return drawScaled(subScreen, oamAttrs, x, y, flags, palette, layer, transform, false, settings);
}

bool drawSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, Settings settings)
{
    return drawPlain(subScreen, oamAttrs, x, y, flags, palette, layer, settings);
}

// The matrix for a scale. It isn't needed for a picture as it is.
static inline bool needsMatrix(const MtxFx22& matrix, s32 flags, u16 angle)
{
    return !(flags & NO_TRANSFORM) && (matrix.m[0][0] != FX32(1) || matrix.m[1][1] != FX32(1) || angle != 0);
}

static inline void divideByScale(MtxFx22& matrix, const Vec2* scale)
{
    if (scale != NULL) {
        matrix.m[0][0] = FX_Div(matrix.m[0][0], scale->x);
        matrix.m[1][1] = FX_Div(matrix.m[1][1], scale->y);
    }
}

// Sprites with a matrix have no flips of their own. Returns which there are, by the picture's first sprite.
static inline s32 flipMatrix(MtxFx22& matrix, const GXOamAttr* oamAttrs, s32 flags)
{
    s32 attr1 = oamAttrs->attr1 ^ (flags & (FLIP_X | FLIP_Y)) << 12;
    s32 flips = 0;
    if (attr1 & GX_OAM_ATTR1_FLIP_H) {
        matrix.m[0][0] = -matrix.m[0][0];
        flips |= FLIP_X;
    }
    if (attr1 & GX_OAM_ATTR1_FLIP_V) {
        matrix.m[1][1] = -matrix.m[1][1];
        flips |= FLIP_Y;
    }
    return flips;
}

static inline bool fitsOwnBox(const MtxFx22& matrix, u16 angle)
{
    return absolute(matrix.m[0][0]) >= FX32(1) && absolute(matrix.m[1][1]) >= FX32(1) && angle == 0;
}

static inline void copyPivot(s16* to, const s16* pivot)
{
    to[0] = pivot != NULL ? pivot[0] : 0;
    to[1] = pivot != NULL ? pivot[1] : 0;
}

bool drawSub(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
             const s16* pivot, Settings settings)
{
    MtxFx22 matrix;
    MTX_Identity22_(&matrix);
    divideByScale(matrix, scale);
    if (!needsMatrix(matrix, flags, angle))
        return drawSub(oamAttrs, x, y, flags, palette, layer, settings);
    flipMatrix(matrix, oamAttrs, flags);
    if (fitsOwnBox(matrix, angle))
        return drawMtxSub(oamAttrs, x, y, flags, palette, layer, &matrix, settings);
    s16 center[2];
    copyPivot(center, pivot);
    return drawMtxSub(oamAttrs, x, y, flags, palette, layer, &matrix, angle, center, settings);
}

bool drawMtx(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix, s32 zoomSet,
             u16 angle, const s16* pivot, Settings settings)
{
    Transform transform;
    if (zoomSet < 0) {
        if (affineSetSlot >= OAM_OBJ_COUNT)
            return false;
        transform.matrixID = allocTurnedMatrix(mainScreen, matrix, angle);
        transform.scaleX = absolute(FX_Div(FX32(1), matrix->m[0][0]));
        transform.scaleY = absolute(FX_Div(FX32(1), matrix->m[1][1]));
    } else {
        useZoomSet(zoomSet, transform);
    }
    return drawTurned(mainScreen, oamAttrs, x, y, flags, palette, layer, transform, angle, pivot, true, settings);
}

bool drawMtx(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const MtxFx22* matrix, s32 zoomSet,
             Settings settings)
{
    Transform transform;
    if (zoomSet < 0) {
        if (affineSetSlot >= OAM_OBJ_COUNT)
            return false;
        MtxFx22 copy;
        copyMtx(matrix, &copy);
        transform.matrixID = allocMatrix(mainScreen, copy.m[0][0], copy.m[0][1], copy.m[1][0], copy.m[1][1]);
        transform.scaleX = absolute(FX_Div(FX32(1), matrix->m[0][0]));
        transform.scaleY = absolute(FX_Div(FX32(1), matrix->m[1][1]));
    } else {
        useZoomSet(zoomSet, transform);
    }
    return drawScaled(mainScreen, oamAttrs, x, y, flags, palette, layer, transform, true, settings);
}

bool draw(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, Settings settings)
{
    return drawPlain(mainScreen, oamAttrs, x, y, flags, palette, layer, settings);
}

bool drawSprite(const GXOamAttr* oamAttrs, fx32 x, fx32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
                const s16* pivot, Settings settings)
{
    u32 localID = Game::localPlayerID;
    if ((Fader::activeFadeMasks & 1 << localID) && (flags & PRIORITY_MASK) < PRIORITY_1)
        flags = (Flags)((flags & (0xFF & ~PRIORITY_MASK)) | PRIORITY_1);        // the fader's mask stays in front

    y = -y - Stage::cameraY[localID];
    x -= Game::localCameraX;
    if (!(settings & NO_WRAP))
        x &= Game::wrapX;
    if (Game::wrapType == Game::WRAP_SCROLLING && x > Game::wrapX + 1 - FX32(128))
        x -= Game::wrapX + 1;
    s32 screenX = FX_Mul(x, zoomScaleX) >> 12;
    s32 screenY = FX_Mul(y, zoomScaleY) >> 12;

    MtxFx22 matrix;
    copyMtx(&Stage::zoomMatrices[localID], &matrix);
    divideByScale(matrix, scale);
    if (!needsMatrix(matrix, flags, angle))
        return draw(oamAttrs, screenX, screenY, flags, palette, layer, settings);
    s32 zoomSet = flipMatrix(matrix, oamAttrs, flags);
    if (angle != 0 || (scale != NULL && (scale->x != FX32(1) || scale->y != FX32(1))))
        zoomSet = -1;
    if (fitsOwnBox(matrix, angle))
        return drawMtx(oamAttrs, screenX, screenY, flags, palette, layer, &matrix, zoomSet, settings);
    s16 center[2];
    copyPivot(center, pivot);
    return drawMtx(oamAttrs, screenX, screenY, flags, palette, layer, &matrix, zoomSet, angle, center, settings);
}

bool draw(const GXOamAttr* oamAttrs, s32 x, s32 y, Flags flags, u8 palette, u8 layer, const Vec2* scale, u16 angle,
          const s16* pivot, Settings settings)
{
    MtxFx22 matrix;
    MTX_Identity22_(&matrix);
    divideByScale(matrix, scale);
    if (!needsMatrix(matrix, flags, angle))
        return draw(oamAttrs, x, y, flags, palette, layer, settings);
    flipMatrix(matrix, oamAttrs, flags);
    if (fitsOwnBox(matrix, angle))
        return drawMtx(oamAttrs, x, y, flags, palette, layer, &matrix, -1, settings);
    s16 center[2];
    copyPivot(center, pivot);
    return drawMtx(oamAttrs, x, y, flags, palette, layer, &matrix, -1, angle, center, settings);
}

static inline void copyObj(GXOamAttr& to, const GXOamAttr& from)
{
    to.attr01 = from.attr01;
    to.attr2 = from.attr2;                      // attr3 is a matrix' part there
}

// The lists begin with the last one drawn, so those that go in front are filled in from the back.
#ifdef NSMB_PC
static inline void sortObjs(GXOamAttr* to, const GXOamAttr* from, const Layer* layers, PCSprite* toOwners,
                            const PCSprite* fromOwners)
#define COPY_OBJ(slot, id) (copyObj(to[slot], from[id]), (void)(toOwners[slot] = fromOwners[id]))
#else
static inline void sortObjs(GXOamAttr* to, const GXOamAttr* from, const Layer* layers)
#define COPY_OBJ(slot, id) copyObj(to[slot], from[id])
#endif
{
    s32 slot = 0;
    for (u32 i = 0; i < OAM_LAYER_COUNT; i++) {
        const Layer& layer = layers[i];
        u16 id = layer.last;
        for (u32 j = 0; j < layer.count; j++) {
            COPY_OBJ(slot + layer.count - 1 - j, id);
            id = from[id].attr3;
        }
        slot += layer.count;
        id = layer.lastBehind;
        for (u32 j = 0; j < layer.countBehind; j++) {
            COPY_OBJ(slot + j, id);
            id = from[id].attr3;
        }
        slot += layer.countBehind;
    }
}

void load()
{
#ifdef NSMB_PC
    MI_CpuFill8(PC_shared.sprites, 0, sizeof(PC_shared.sprites));
    sortObjs(objBuffer1, objBuffer2, layers, PC_shared.sprites[0], spriteOwners[0]);
    sortObjs(objBuffer1Sub, objBuffer2Sub, layersSub, PC_shared.sprites[1], spriteOwners[1]);
    PC_shared.values[PC_OUT_HUD_DRAWN] = PC_hudDrawn;
    PC_hudDrawn = 0;
#else
    sortObjs(objBuffer1, objBuffer2, layers);
    sortObjs(objBuffer1Sub, objBuffer2Sub, layersSub);
#endif
    Game::flushDataCache(objBuffer1, sizeof(objBuffer1));
    GX_LoadOAM(objBuffer1, 0, sizeof(objBuffer1));
    Game::flushDataCache(objBuffer1Sub, sizeof(objBuffer1Sub));
    GXS_LoadOAM(objBuffer1Sub, 0, sizeof(objBuffer1Sub));
}

void loadAffineSets()
{
    u32 localID = Game::localPlayerID;
    zoomScaleX = FX_Div(FX32(1), Stage::cameraZoom[localID]);
    zoomScaleY = FX_Div(FX32(1), Stage::cameraZoom[localID]);
    for (s32 i = 0; i < OAM_ZOOM_SET_COUNT; i++) {
        MtxFx22 matrix;
        copyMtx(&Stage::zoomMatrices[localID], &matrix);
        if (zoomSetFlips[i] & FLIP_X)
            matrix.m[0][0] = -matrix.m[0][0];
        if (zoomSetFlips[i] & FLIP_Y)
            matrix.m[1][1] = -matrix.m[1][1];
        setMatrix(mainScreen, i * 4, matrix.m[0][0], matrix.m[0][1], matrix.m[1][0], matrix.m[1][1]);
        zoomSets[i].x = absolute(FX_Div(FX32(1), matrix.m[0][0]));
        zoomSets[i].y = absolute(FX_Div(FX32(1), matrix.m[1][1]));
    }
}

void reset()
{
    fillData(emptyObj.attr01, emptyObj.attr23, objBuffer1, sizeof(objBuffer1));
    fillData(emptyObj.attr01, emptyObj.attr23, objBuffer2, sizeof(objBuffer2));
    fillData(emptyObj.attr01, emptyObj.attr23, objBuffer1Sub, sizeof(objBuffer1Sub));
    fillData(emptyObj.attr01, emptyObj.attr23, objBuffer2Sub, sizeof(objBuffer2Sub));
    MIi_CpuClearFast(0, layers, sizeof(layers));
    MIi_CpuClearFast(0, layersSub, sizeof(layersSub));

    objSlotsLeft = OAM_OBJ_COUNT;
    objsFromHead = 0;
    objsFromTail = OAM_OBJ_COUNT - 1;
    lastAffineSetSlot = affineSetSlot;
    affineSetSlot = OAM_ZOOM_SET_COUNT * 4;

    objSlotsLeftSub = OAM_OBJ_COUNT;
    objsFromHeadSub = 0;
    objsFromTailSub = OAM_OBJ_COUNT - 1;
    affineSetSlotSub = 0;
}

}
