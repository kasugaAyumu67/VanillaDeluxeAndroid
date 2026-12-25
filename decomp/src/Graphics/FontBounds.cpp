#include "Graphics/FontRenderer.hpp"

void FontBounds::linkGenericCache3(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->genericCache[3];
    addLink(cache->getCachePtr());
}

void FontBounds::linkGenericCache2(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->genericCache[2];
    addLink(cache->getCachePtr());
}

void FontBounds::linkGenericCache1(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->genericCache[1];
    addLink(cache->getCachePtr());
}

void FontBounds::linkGenericCache0(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->genericCache[0];
    addLink(cache->getCachePtr());
}

void FontBounds::linkNumberCache(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->numberCache;
    addLink(cache->getCachePtr());
}

void FontBounds::linkNicknameCache(EscapeSequence* sequence)
{
    FontCache* cache = &renderer->nicknameCache;
    addLink(cache->getCachePtr());
}

void FontBounds::parseEscapeSequence(EscapeSequence* sequence)
{
    // Colors don't change the size.
    static const struct Entry {
        u32 group;
        u32 tag;
        void (FontBounds::*handler)(EscapeSequence* sequence);
    } table[] = {
        { 1, 0, &FontBounds::linkNicknameCache },
        { 1, 1, &FontBounds::linkNumberCache },
        { 1, 2, &FontBounds::linkGenericCache0 },
        { 1, 3, &FontBounds::linkGenericCache1 },
        { 1, 4, &FontBounds::linkGenericCache2 },
        { 1, 5, &FontBounds::linkGenericCache3 }
    };
    for (u32 i = 0; i < 6; i++) {
        if (table[i].group == sequence->group && table[i].tag == sequence->tag) {
            (this->*table[i].handler)(sequence);
            return;
        }
    }
}

void FontBounds::processChar(UTF16Character* c)
{
    u32 character = c->utf16Char;
    switch (mode) {
    case NEXT_LINE_WIDTH:
        count += getCharacterWidth(character);
        break;
    case INDEXED_LINE_WIDTH:
        if (character == '\n')
            newlineCount++;
        else if (lineIndex == newlineCount)
            count += getCharacterWidth(character);
        break;
    case LINE_COUNT:
        if (character == '\n')
            count++;
        break;
    }
}

s32 FontBounds::getCharacterWidth(u32 character)
{
    u32 index = NNS_G2dFontFindGlyphIndex(font, character);
    if (index == NNS_G2D_GLYPH_INDEX_NOT_FOUND)
        index = font->pRes->alterCharIndex;
    return NNS_G2dFontGetCharWidthsFromIndex(font, index)->charWidth + xMargin;
}

u32 FontBounds::getLineCount(u16* string)
{
    mode = LINE_COUNT;
    count = 1;
    reset();
    setCharPtr(string);
    while (processNextChar(false))
        ;
    mode = DONE;
    return count;
}

s32 FontBounds::getIndexedLineWidth(u16* string, NNSG2dFont* font, u8 margin, u32 line)
{
    mode = INDEXED_LINE_WIDTH;
    count = 0;
    this->font = font;
    xMargin = margin;
    lineIndex = line;
    newlineCount = 0;
    reset();
    setCharPtr(string);
    while (processNextChar(false))
        ;
    mode = DONE;
    return newlineCount < lineIndex ? -1 : count;
}

u32 FontBounds::getNextLineWidth(FontBase* text, NNSG2dFont* font, u8 margin)
{
    mode = NEXT_LINE_WIDTH;
    count = 0;
    this->font = font;
    xMargin = margin;
    reset();
    copy(text);
    while (processNextChar(true))
        ;
    mode = DONE;
    return count;
}

FontBounds::~FontBounds()
{
}

FontBounds::FontBounds(FontRenderer* renderer)
{
    this->renderer = renderer;
    count = 0;
    font = NULL;
    xMargin = 0;
    mode = DONE;
}
