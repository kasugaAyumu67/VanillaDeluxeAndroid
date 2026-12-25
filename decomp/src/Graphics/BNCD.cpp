#include "Graphics/UI.hpp"

u32 BNCD::getDisplayFlags()
{
    if (header.version < 0x101)
        return GX_OBJVRAMMODE_CHAR_1D_32K;
    return GX_OBJVRAMMODE_CHAR_1D_32K | (header.tileMapping & 7) << 20;
}

BNCD::Object* BNCD::getObject(u32 objectID)
{
    return (Object*)((u8*)this + header.objectDataOffset) + objectID;
}

u32 BNCD::getBitmapDataSize()
{
    return header.bitmapDataSize;
}

void* BNCD::getBitmapData()
{
    return (u8*)this + header.bitmapDataOffset;
}

BNCD::OamAttr* BNCD::getOamAttr(u32 objectID)
{
    const Object* object = (Object*)((u8*)this + header.objectDataOffset) + objectID;
    return (OamAttr*)((u8*)this + header.oamAttrDataOffset) + object->attrStartIndex;
}

u32 BNCD::getOamAttrCount(u32 objectID)
{
    const Object* object = (Object*)((u8*)this + header.objectDataOffset) + objectID;
    return object->attrCount;
}
