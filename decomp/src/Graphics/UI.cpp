#include "Graphics/UI.hpp"

#ifdef NSMB_PC
#include "PC/View.hpp"
#define LAYOUT_X(object) PC_hudX(object->x.position)
#else
#define LAYOUT_X(object) object->x.position
#endif

BNBL* UI::bnbl;
BNCL* UI::bncl;
BNCL* UI::bnclSub;
BNCD* UI::bncdSub;

namespace UI {

bool drawSub(s32 bnclObjectID, const GXOamAttr* oamAttrs, OAM::Flags flags, u8 palette, u8 layer, const Vec2* scale, s16 angle,
             const s16* pivot, OAM::Settings settings, s32 xOffset, s32 yOffset)
{
    const BNCL::Object* object = bnclSub->getObject(bnclObjectID);
    return OAM::drawSub(oamAttrs, object->x.position + xOffset, object->y.position + yOffset, flags, palette, layer, scale,
                        angle, pivot, settings);
}

bool draw(s32 bnclObjectID, const GXOamAttr* oamAttrs, OAM::Flags flags, u8 palette, u8 layer, const Vec2* scale, s16 angle,
          const s16* pivot, OAM::Settings settings, s32 xOffset, s32 yOffset)
{
    const BNCL::Object* object = bncl->getObject(bnclObjectID);
    return OAM::draw(oamAttrs, LAYOUT_X(object) + xOffset, object->y.position + yOffset, flags, palette, layer, scale,
                     angle, pivot, settings);
}

void getObjectPosition(s16* position, s32 bnclObjectID)
{
    const BNCL::Object* object = bncl->getObject(bnclObjectID);
    position[0] = LAYOUT_X(object);
    position[1] = object->y.position;
}

// The left or upper edge of a picture. It turns around the coordinate, wherever in the picture that is.
static inline s32 getEdge(const BNBL::Box::AlignedCoordinate& coordinate, const u8& size, s32 offset, s16& pivot)
{
    s32 position = coordinate.position;
    switch (coordinate.alignment) {
    case BNBL::Box::BEGIN:
        return position + offset;
    case BNBL::Box::CENTER:
        pivot = (size + 1) / 2;
        return position - pivot + offset;
    case BNBL::Box::END:
        pivot = size;
        return position - pivot + offset;
    }
    return position;
}

void drawObject(BNCL::Object* object, BNCL::Object* tilesOf, bool subScreen, const Vec2* scale, s16 angle, s32 xOffset,
                s32 yOffset, u8 palette, OAM::Flags flags)
{
    BNCD* bncd = bncdSub;
    const BNCD::Object* picture = bncd->getObject(object->bncdObjectID);

    s16 pivot[2] = { 0, 0 };
    s32 x = getEdge(object->x, picture->width, xOffset, pivot[0]);
    s32 y = getEdge(object->y, picture->height, yOffset, pivot[1]);

    s32 count = bncd->getOamAttrCount(object->bncdObjectID);
    const BNCD::OamAttr* attr = bncd->getOamAttr(object->bncdObjectID);
    const BNCD::OamAttr* tiles = tilesOf ? bncd->getOamAttr(tilesOf->bncdObjectID) : attr;

    for (s32 i = 0; i < count; i++, attr++, tiles++) {
        GXOamAttr sprite = attr->oamAttr;
        sprite.tile = tiles->tileNumber;
        if (subScreen)
            OAM::drawSub(&sprite, x, y, flags, palette, 0, scale, angle, pivot, OAM::SINGLE);
        else
            OAM::draw(&sprite, x, y, flags, palette, 0, scale, angle, pivot, OAM::SINGLE);
    }
}

void initSub(BNCD* bncd, BNCL* bncl, BNBL* bnbl)
{
    bncdSub = bncd;
    bnclSub = bncl;
    UI::bnbl = bnbl;
}

}
