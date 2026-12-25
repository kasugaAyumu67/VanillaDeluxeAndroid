#pragma once

#include "Graphics/OAM.hpp"

// The layout files of the lower screen and the menus: BNBL (areas to touch), BNCL (where things are) and BNCD (what
// they look like).

// Areas to touch.
class BNBL {
public:
    struct Header {
        char magic[4];                              // JNBL
        u16 unk4;
        u16 boxCount;
    };

    struct Box {
        enum Alignment { BEGIN, CENTER, END };      // what of the box is at the coordinate

        struct AlignedCoordinate {
            s16 position : 12;                      // pixels
            u16 alignment : 2;                      // Alignment
            u16 : 2;
        };

        AlignedCoordinate x;
        AlignedCoordinate y;
        u8 width;
        u8 height;

        // The left and upper edge.
        static s32 getAlignedX(AlignedCoordinate x, u32 width);
        static s32 getAlignedY(AlignedCoordinate y, u32 height);
        s32 getAlignedX() const { return getAlignedX(x, width); }
        s32 getAlignedY() const { return getAlignedY(y, height); }

        bool contains(s32 px, s32 py) const
        {
            s32 left = getAlignedX();
            s32 top = getAlignedY();
            return left <= px && px <= left + width && top <= py && py <= top + height;
        }
    };
    CHECK_SIZEOF(Box, 6);

    Header header;

    Box* getBoxes() { return (Box*)(this + 1); }
    u16 getBoxCount();
    s16 getBox(s32 x, s32 y);                       // the first one around the point, -1 for none
};
CHECK_SIZEOF(BNBL, 8);

// Pictures, each made of sprites.
class BNCD {
public:
    struct Header {
        char magic[4];                              // JNCD
        u16 version;                                // 0x100 or 0x101
        u16 objectCount;
        u32 objectDataOffset;                       // from the start of the file
        u32 oamAttrDataOffset;
        u32 bitmapDataOffset;
        u32 bitmapDataSize;
        u32 tileMapping;                            // since version 0x101: the display register's two bits
    };

    struct Object {
        u8 width;
        u8 height;
        u16 attrStartIndex;
        u16 attrCount;
    };
    CHECK_SIZEOF(Object, 6);

    struct OamAttr {
        GXOamAttr oamAttr;
        u16 tileNumber;
        u16 tileCount;
    };
    CHECK_SIZEOF(OamAttr, 0xC);

    Header header;

    u32 getDisplayFlags();                          // GX_OBJVRAMMODE_CHAR_1D_...
    Object* getObject(u32 objectID);
    u32 getBitmapDataSize();
    void* getBitmapData();                          // the tiles
    OamAttr* getOamAttr(u32 objectID);
    u32 getOamAttrCount(u32 objectID);
};
CHECK_SIZEOF(BNCD, 0x1C);

// Where pictures go.
class BNCL {
public:
    struct Header {
        char magic[4];                              // JNCL
        u16 unk4;
        u16 objectCount;
    };

    struct Object {
        BNBL::Box::AlignedCoordinate x;
        BNBL::Box::AlignedCoordinate y;
        u32 bncdObjectID;
    };
    CHECK_SIZEOF(Object, 8);

    Header header;

    Object* getObjects() { return (Object*)(this + 1); }
    Object* getObject(u32 id) { return &getObjects()[id]; }
};
CHECK_SIZEOF(BNCL, 8);

// Draws things where the current layout has them.
namespace UI {

extern BNBL* bnbl;                  // of the lower screen
extern BNCL* bncl;
extern BNCL* bnclSub;               // Sub: of the lower screen
extern BNCD* bncdSub;

void initSub(BNCD* bncd, BNCL* bncl, BNBL* bnbl);
void getObjectPosition(s16* position, s32 bnclObjectID);        // x and y, main screen

// Any picture at the place of a layout's object, moved by the offset. The rest as in OAM::draw.
bool draw(s32 bnclObjectID, const GXOamAttr* oamAttrs, OAM::Flags flags, u8 palette, u8 layer, const Vec2* scale, s16 angle,
          const s16* pivot, OAM::Settings settings, s32 xOffset, s32 yOffset);
bool drawSub(s32 bnclObjectID, const GXOamAttr* oamAttrs, OAM::Flags flags, u8 palette, u8 layer, const Vec2* scale, s16 angle,
             const s16* pivot, OAM::Settings settings, s32 xOffset, s32 yOffset);
// Most of the time a picture is drawn as it is.
inline bool draw(s32 bnclObjectID, const GXOamAttr* oamAttrs, u8 palette, s32 xOffset, s32 yOffset)
{
    return draw(bnclObjectID, oamAttrs, OAM::FLAGS_NONE, palette, 0, NULL, 0, NULL, OAM::SETTINGS_NONE, xOffset, yOffset);
}
inline bool drawSub(s32 bnclObjectID, const GXOamAttr* oamAttrs, u8 palette, s32 xOffset, s32 yOffset)
{
    return drawSub(bnclObjectID, oamAttrs, OAM::FLAGS_NONE, palette, 0, NULL, 0, NULL, OAM::SETTINGS_NONE, xOffset, yOffset);
}
// The object with its own picture from bncdSub. tilesOf: another object to take the tiles of, or NULL.
void drawObject(BNCL::Object* object, BNCL::Object* tilesOf, bool subScreen, const Vec2* scale, s16 angle, s32 xOffset,
                s32 yOffset, u8 palette, OAM::Flags flags);

}
