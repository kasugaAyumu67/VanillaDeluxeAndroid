#include "Graphics/Font.hpp"
#include "Nitro/Gx.hpp"

#define TILE_SIZE 0x20              // bytes of 8x8 pixels in 16 colors

void FontRenderer::setColorSelector(EscapeSequence* sequence)
{
    colorSelector = sequence->getParameter();
}

void FontRenderer::linkGenericCache3(EscapeSequence* sequence)
{
    FontCache* cache = &genericCache[3];
    addLink(cache->getCachePtr());
}

void FontRenderer::linkGenericCache2(EscapeSequence* sequence)
{
    FontCache* cache = &genericCache[2];
    addLink(cache->getCachePtr());
}

void FontRenderer::linkGenericCache1(EscapeSequence* sequence)
{
    FontCache* cache = &genericCache[1];
    addLink(cache->getCachePtr());
}

void FontRenderer::linkGenericCache0(EscapeSequence* sequence)
{
    FontCache* cache = &genericCache[0];
    addLink(cache->getCachePtr());
}

void FontRenderer::linkNumberCache(EscapeSequence* sequence)
{
    FontCache* cache = &numberCache;
    addLink(cache->getCachePtr());
}

void FontRenderer::linkNicknameCache(EscapeSequence* sequence)
{
    FontCache* cache = &nicknameCache;
    addLink(cache->getCachePtr());
}

void FontRenderer::renderFontString(FontString* string)
{
    currentString = string;
    currentString->clearBuffers();
    FontCache* cache = &string->stringCache;
    u16* text = cache->getCachePtr();

    if (string->shadow) {
        renderPass(text, 0, 1, 2);
        renderPass(text, 1, 1, 2);
    }
    renderPass(text, 0, 0, 3);
    currentString = NULL;
}

void FontRenderer::calculateAlignment()
{
    u32 align = currentString->align;
    if (align == FontString::LEFT) {
        currentX = 0;
    } else {
        u32 width = bounds.getNextLineWidth(this, currentString->font, currentString->xMargin);
        u32 room = currentString->xTiles * 8;
        if (width >= room)
            currentX = 0;
        else if (align == FontString::CENTERED)
            currentX = (room - width + 1) / 2;
        else
            currentX = room - width;
    }
    currentX += startX;
}

void FontTile::decode(u32* width, u32* height, u32 tileShape)
{
    u32 w = 0;
    u32 h = 0;
    switch (tileShape) {
    case FONT_TILE_8x8:   w = 1; h = 1; break;
    case FONT_TILE_16x16: w = 2; h = 2; break;
    case FONT_TILE_32x32: w = 4; h = 4; break;
    case FONT_TILE_64x64: w = 8; h = 8; break;
    case FONT_TILE_16x8:  w = 2; h = 1; break;
    case FONT_TILE_32x8:  w = 4; h = 1; break;
    case FONT_TILE_32x16: w = 4; h = 2; break;
    case FONT_TILE_64x32: w = 8; h = 4; break;
    case FONT_TILE_8x16:  w = 1; h = 2; break;
    case FONT_TILE_8x32:  w = 1; h = 4; break;
    case FONT_TILE_16x32: w = 2; h = 4; break;
    case FONT_TILE_32x64: w = 4; h = 8; break;
    }
    *width = w;
    *height = h;
}

void FontRenderer::convertBuffer(FontTile* tile)
{
    u32 rowSize = currentString->xTiles * 4;
    u32 width, height;
    FontTile::decode(&width, &height, tile->tileShape);
    u8* to = currentString->tileBufferPtr + tile->tileOffset * TILE_SIZE;

    for (u32 tileY = tile->yPosition; tileY < tile->yPosition + height; tileY++) {
        for (u32 tileX = tile->xPosition; tileX < tile->xPosition + width; tileX++) {
            for (u32 row = 0; row < 8; row++) {
                u32 from = (tileY * 8 + row) * rowSize + tileX * 4;
                for (u32 i = 0; i < 4; i++)
                    *to++ = currentString->bmpBufferPtr[from + i];
            }
        }
    }
}

void FontRenderer::renderGlyph(NNSG2dGlyph* glyph)
{
    const NNSG2dFontGlyph* cell = currentString->font->pRes->glyphs;
    s32 left = glyph->widths->left;
    u32 charWidth = glyph->widths->charWidth;
    u32 pictureWidth = currentString->xTiles * 8;
    u32 pictureHeight = currentString->yTiles * 8;
    s32 color = currentString->paletteIndices[colorSelector];
    bool shadow = currentString->shadow;

    // The font has two bits a pixel, the first one uppermost.
    const u8* image = glyph->image;
    u32 shift = 6;
    for (u32 row = 0; row < cell->cellHeight; row++) {
        u32 y = currentY + row;
        for (u32 column = 0; column < cell->cellWidth; column++) {
            u32 pixel = *image >> shift & 3;
            u32 x = left + currentX + column;
            if (pixel != 0 && column < charWidth && x < pictureWidth && y < pictureHeight) {
                if (shadow)
                    pixel = shadowIndexOffset;
                u32 at = y * pictureWidth + x;
                u8* pair = &currentString->bmpBufferPtr[at / 2];
                u32 value = color + pixel - 1;
                *pair = at & 1 ? (*pair & 0xF) | value << 4 : (*pair & 0xF0) | value;
            }
            shift = (shift - 2) & 7;
            if (shift == 6)
                image++;
        }
    }
}

void FontRenderer::renderChar(UTF16Character* c)
{
    NNSG2dFont* font = currentString->font;
    if (c->utf16Char == '\n') {
        currentY += FONT_LINE_HEIGHT + currentString->yMargin;
        calculateAlignment();
        return;
    }

    u32 index = NNS_G2dFontFindGlyphIndex(font, c->utf16Char);
    if (index == NNS_G2D_GLYPH_INDEX_NOT_FOUND)
        index = font->pRes->alterCharIndex;
    NNSG2dGlyph glyph;
    glyph.widths = NNS_G2dFontGetCharWidthsFromIndex(font, index);
    const NNSG2dFontGlyph* glyphs = font->pRes->glyphs;
    glyph.image = glyphs->glyphTable + index * glyphs->cellSize;
    renderGlyph(&glyph);
    currentX += glyph.widths->charWidth + currentString->xMargin;
}

FontString* FontRenderer::getNextFreeFontString()
{
    for (u32 i = 0; i < 16; i++) {
        if (fontStrings[i].vramTarget == NULL)
            return &fontStrings[i];
    }
    return NULL;
}

void FontRenderer::parseEscapeSequence(EscapeSequence* sequence)
{
    static const struct Entry {
        u32 group;
        u32 tag;
        void (FontRenderer::*handler)(EscapeSequence* sequence);
    } table[] = {
        { 1, 0, &FontRenderer::linkNicknameCache },
        { 1, 1, &FontRenderer::linkNumberCache },
        { 1, 2, &FontRenderer::linkGenericCache0 },
        { 1, 3, &FontRenderer::linkGenericCache1 },
        { 1, 4, &FontRenderer::linkGenericCache2 },
        { 1, 5, &FontRenderer::linkGenericCache3 },
        { 0xFF, 0, &FontRenderer::setColorSelector }
    };
    for (u32 i = 0; i < 7; i++) {
        if (table[i].group == sequence->group && table[i].tag == sequence->tag) {
            (this->*table[i].handler)(sequence);
            return;
        }
    }
}

void FontRenderer::processChar(UTF16Character* c)
{
    renderChar(c);
}

void FontRenderer::onStringDispatched()
{
    FontTile* tile = currentString->tileList;
    if (tile == NULL)
        return;
    for (FontTile* end = tile + currentString->tileCount; tile < end; tile++)
        convertBuffer(tile);
}

void FontRenderer::prepare()
{
    currentX = startX;
    currentY = currentString->yOffset + startY;
    colorSelector = 0;
    calculateAlignment();
}

void FontRenderer::uploadBuffer()
{
    for (u32 i = 0; i < 16; i++) {
        FontString* string = &fontStrings[i];
        if (string->vramTarget == NULL)
            continue;
        DC_FlushRange(string->tileBufferPtr, string->bufferSize);
        MIi_CpuCopyFast(string->tileBufferPtr, string->vramTarget, string->bufferSize);
        string->deleteTarget();
    }
}

void FontRenderer::renderFontStrings()
{
    for (u32 i = 0; i < 16; i++) {
        if (fontStrings[i].vramTarget != NULL)
            renderFontString(&fontStrings[i]);
    }
}

void FontRenderer::resetSpecialCaches()
{
    nicknameCache.stringifyNickname();
    numberCache.clear();
    clearGenericCache(4);
}

FontRenderer::~FontRenderer()
{
}

FontRenderer::FontRenderer()
    : currentString(NULL), currentX(0), currentY(0), startX(0), startY(0), shadowIndexOffset(0), colorSelector(0), bounds(this)
{
    for (u32 i = 0; i < 16; i++)
        fontStrings[i].bounds = &bounds;
}

void FontRenderer::clearGenericCache(u32 index)
{
    if ((s32)index < 4) {
        genericCache[index].clear();
        return;
    }
    for (u32 i = 0; i < 4; i++)
        genericCache[i].clear();
}

void FontRenderer::renderGenericCache(u32 index, FontCache* text)
{
    genericCache[index].processString(text);
}

void FontRenderer::loadAndRenderGenericCache(u32 index, void* bmg, const u32& stringIndex)
{
    Font::getBMGReader()->renderCleared(&genericCache[index], bmg, stringIndex);
}

FontString* FontRenderer::setupAndRender(u8* vramTarget, u32 xTiles, u32 yTiles, FontCache* text, NNSG2dFont* font)
{
    FontString* string = getNextFreeFontString();
    if (string) {
        string->setup(vramTarget, xTiles, yTiles, font);
        if (!string->allocateBuffers() || !string->stringCache.processString(text)) {
            string->deleteTarget();
            string = NULL;
        }
    }
    return string;
}

FontString* FontRenderer::setupAndRender(u8* vramTarget, u32 xTiles, u32 yTiles, void* bmg, const u32& stringIndex)
{
    FontString* string = getNextFreeFontString();
    if (string) {
        string->setup(vramTarget, xTiles, yTiles, Font::getMainFont());
        if (!string->allocateBuffers() || !Font::getBMGReader()->renderCleared(&string->stringCache, bmg, stringIndex)) {
            string->deleteTarget();
            string = NULL;
        }
    }
    return string;
}
