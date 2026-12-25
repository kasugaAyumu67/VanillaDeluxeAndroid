#pragma once

#include "Graphics/FontCache.hpp"
#include "Nitro/G2d.hpp"

class FontRenderer;

#define FONT_LINE_HEIGHT 16         // pixels

// One sprite of a text.
struct FontTile {
    u16 xPosition;                  // in tiles of 8x8 pixels
    u16 yPosition;
    u16 tileOffset;                 // its first tile, from the text's
    u32 tileShape;                  // the shape and size bits of a sprite: FONT_TILE_...

    static void decode(u32* width, u32* height, u32 tileShape);     // in tiles
};
CHECK_SIZEOF(FontTile, 0xC);

#define FONT_TILE_8x8 0x00000000
#define FONT_TILE_16x16 0x40000000
#define FONT_TILE_32x32 0x80000000
#define FONT_TILE_64x64 0xC0000000
#define FONT_TILE_16x8 0x00004000
#define FONT_TILE_32x8 0x40004000
#define FONT_TILE_32x16 0x80004000
#define FONT_TILE_64x32 0xC0004000
#define FONT_TILE_8x16 0x00008000
#define FONT_TILE_8x32 0x40008000
#define FONT_TILE_16x32 0x80008000
#define FONT_TILE_32x64 0xC0008000

// Measures text.
class FontBounds : public FontBase {
public:
    enum CountMode { NEXT_LINE_WIDTH, INDEXED_LINE_WIDTH, LINE_COUNT, DONE };

    FontRenderer* renderer;
    u32 count;                      // what is counted: pixels or lines
    NNSG2dFont* font;
    u8 xMargin;                     // between the characters
    u32 lineIndex;                  // the line to measure
    u32 newlineCount;
    u32 mode;                       // CountMode

    FontBounds(FontRenderer* renderer);
    virtual ~FontBounds();
    virtual void processChar(UTF16Character* c);
    virtual void parseEscapeSequence(EscapeSequence* sequence);

    u32 getNextLineWidth(FontBase* text, NNSG2dFont* font, u8 margin);      // of what comes next in text
    s32 getIndexedLineWidth(u16* string, NNSG2dFont* font, u8 margin, u32 line);    // -1: there is no such line
    u32 getLineCount(u16* string);
    s32 getCharacterWidth(u32 character);

    void linkNicknameCache(EscapeSequence* sequence);
    void linkNumberCache(EscapeSequence* sequence);
    void linkGenericCache0(EscapeSequence* sequence);
    void linkGenericCache1(EscapeSequence* sequence);
    void linkGenericCache2(EscapeSequence* sequence);
    void linkGenericCache3(EscapeSequence* sequence);
};
CHECK_SIZEOF(FontBounds, 0x34);

// A text on its way to video memory: drawn into a picture first, then cut into the tiles of its sprites.
class FontString {
public:
    enum Alignment { LEFT, CENTERED, RIGHT };

    FontBounds* bounds;
    u8* bmpBufferPtr;               // the picture, 16 colors
    u8* tileBufferPtr;
    u32 bufferSize;                 // of each
    u8* vramTarget;                 // NULL: not in use
    u32 xTiles;                     // the picture's size in tiles
    u32 yTiles;
    StringCache stringCache;
    NNSG2dFont* font;
    u32 align;                      // Alignment
    u8 paletteIndices[3];           // the first of a color's three palette entries: the letter, its shadow, both
    u8 bufferFill;                  // the color behind it
    u8 xMargin;                     // pixels between the characters
    u8 yMargin;                     // between the lines
    u8 yOffset;                     // above the first line
    bool shadow;
    FontTile* tileList;             // the sprites
    u32 tileCount;

    FontString();
    virtual ~FontString();

    void setup(u8* vramTarget, u32 xTiles, u32 yTiles, NNSG2dFont* font);
    void deleteTarget();            // makes it free again
    bool allocateBuffers();
    void freeBuffers();
    void clearBuffers();
    void setFontTileList(FontTile* tiles, u32 count);
    u32 getLineCount();
    s32 getIndexedLineWidth(u32 line);      // pixels; -1: there is no such line
};
CHECK_SIZEOF(FontString, 0x15C);

// Draws texts. setupAndRender takes one, renderFontStrings draws it later and uploadBuffer copies it to video memory.
class FontRenderer : public FontBase {
public:
    FontString fontStrings[16];
    FontString* currentString;      // the one that is drawn now
    u32 currentX;
    u32 currentY;
    u8 startX;                      // of this pass: the shadow is drawn first, next to the letters
    u8 startY;
    u8 shadowIndexOffset;           // the color of this pass, for strings with a shadow
    u32 colorSelector;              // of FontString::paletteIndices
    NicknameCache nicknameCache;    // what escape sequences can put into a text
    NumberCache numberCache;
    GenericCache genericCache[4];
    FontBounds bounds;

    FontRenderer();
    virtual ~FontRenderer();
    virtual void prepare();
    virtual void onStringDispatched();
    virtual void processChar(UTF16Character* c);
    virtual void parseEscapeSequence(EscapeSequence* sequence);

    // A text that is drawn later: message stringIndex of a file, or what is in a cache. NULL: no room, or no such message.
    FontString* setupAndRender(u8* vramTarget, u32 xTiles, u32 yTiles, void* bmg, const u32& stringIndex);
    FontString* setupAndRender(u8* vramTarget, u32 xTiles, u32 yTiles, FontCache* text, NNSG2dFont* font);

    void loadAndRenderGenericCache(u32 index, void* bmg, const u32& stringIndex);
    void renderGenericCache(u32 index, FontCache* text);
    void clearGenericCache(u32 index);      // 4: all
    void resetSpecialCaches();

    void renderFontStrings();
    void uploadBuffer();
    FontString* getNextFreeFontString();
    void renderFontString(FontString* string);
    void renderPass(u16* text, u8 x, u8 y, u8 color)
    {
        startX = x;
        startY = y;
        shadowIndexOffset = color;
        reset();
        setCharPtr(text);
        while (processNextChar(false))
            ;
    }
    void renderChar(UTF16Character* c);
    void renderGlyph(NNSG2dGlyph* glyph);
    void convertBuffer(FontTile* tile);     // from the picture to the tiles of one sprite
    void calculateAlignment();              // where the next line starts

    void linkNicknameCache(EscapeSequence* sequence);
    void linkNumberCache(EscapeSequence* sequence);
    void linkGenericCache0(EscapeSequence* sequence);
    void linkGenericCache1(EscapeSequence* sequence);
    void linkGenericCache2(EscapeSequence* sequence);
    void linkGenericCache3(EscapeSequence* sequence);
    void setColorSelector(EscapeSequence* sequence);
};
CHECK_SIZEOF(FontRenderer, 0x1828);
