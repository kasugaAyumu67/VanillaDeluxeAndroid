#include "Graphics/FontRenderer.hpp"
#include "System/Heap.hpp"

#define TILE_SIZE 0x20              // bytes of 8x8 pixels in 16 colors
#define DEFAULT_COLOR 13

void FontString::clearBuffers()
{
    u8 twoPixels = bufferFill | bufferFill << 4;
    MI_CpuFill8(bmpBufferPtr, twoPixels, bufferSize);
    MI_CpuFill8(tileBufferPtr, twoPixels, bufferSize);
}

void FontString::freeBuffers()
{
    if (bmpBufferPtr) {
        Memory::deallocate(bmpBufferPtr);
        bmpBufferPtr = NULL;
    }
    if (tileBufferPtr) {
        Memory::deallocate(tileBufferPtr);
        tileBufferPtr = NULL;
    }
    bufferSize = 0;
}

bool FontString::allocateBuffers()
{
    u32 size = xTiles * yTiles * TILE_SIZE;
    u8* bmpBuffer = (u8*)Memory::allocate(size, -4);
    u8* tileBuffer = (u8*)Memory::allocate(size, -4);
    bmpBufferPtr = bmpBuffer;
    tileBufferPtr = tileBuffer;
    bufferSize = size;
    return bmpBuffer && tileBuffer;
}

void FontString::deleteTarget()
{
    freeBuffers();
    vramTarget = NULL;
}

void FontString::setup(u8* vramTarget, u32 xTiles, u32 yTiles, NNSG2dFont* font)
{
    bmpBufferPtr = NULL;
    tileBufferPtr = NULL;
    bufferSize = 0;
    this->vramTarget = vramTarget;
    this->xTiles = xTiles;
    this->yTiles = yTiles;
    stringCache.clear();
    this->font = font;
    align = LEFT;
    for (u32 i = 0; i < 3; i++)
        paletteIndices[i] = DEFAULT_COLOR;
    bufferFill = 0;
    xMargin = 1;
    yMargin = 0;
    yOffset = 0;
    shadow = true;
    tileList = NULL;
    tileCount = 0;
}

FontString::~FontString()
{
    deleteTarget();
}

FontString::FontString()
    : bounds(NULL), bmpBufferPtr(NULL), tileBufferPtr(NULL), bufferSize(0), vramTarget(NULL), xTiles(0), yTiles(0), font(NULL),
      align(LEFT), xMargin(0), yMargin(0), yOffset(0), shadow(true), tileList(NULL), tileCount(0)
{
}

s32 FontString::getIndexedLineWidth(u32 line)
{
    FontCache* cache = &stringCache;
    return bounds->getIndexedLineWidth(cache->getCachePtr(), font, xMargin, line);
}

u32 FontString::getLineCount()
{
    FontCache* cache = &stringCache;
    return bounds->getLineCount(cache->getCachePtr());
}

void FontString::setFontTileList(FontTile* tiles, u32 count)
{
    tileList = tiles;
    tileCount = count;
}
