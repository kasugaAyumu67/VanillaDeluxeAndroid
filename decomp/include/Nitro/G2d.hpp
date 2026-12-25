#pragma once

// The parts of the NITRO-System's 2D library the game's code uses.
#include "Nitro/Fnd.hpp"

#define NNS_G2D_GLYPH_INDEX_NOT_FOUND 0xFFFF

struct NNSG2dCharWidths {           // pixels
    s8 left;                        // empty space on the left
    u8 glyphWidth;
    s8 charWidth;                   // to the next character
};

struct NNSG2dFontGlyph {
    u8 cellWidth;
    u8 cellHeight;
    u16 cellSize;                   // bytes
    s8 baselinePos;
    u8 maxCharWidth;
    u8 bpp;
    u8 flags;
    u8 glyphTable[1];               // the pictures of the glyphs
};

struct NNSG2dFontWidths {               // for the glyphs first to last
    u16 first;
    u16 last;
    NNSG2dFontWidths* next;
    u8 widths[1];                       // 2 or 3 bytes for each
};

enum NNSG2dFontMapType {
    NNS_G2D_MAPTYPE_DIRECT,             // the glyphs are in the order of the characters
    NNS_G2D_MAPTYPE_TABLE,              // a glyph for every character
    NNS_G2D_MAPTYPE_SCAN                // pairs of a character and its glyph, in the characters' order
};

struct NNSG2dFontCodeMap {              // for the characters first to last
    u16 first;
    u16 last;
    u16 type;                           // NNSG2dFontMapType
    u16 reserved;
    NNSG2dFontCodeMap* next;
    u16 data[1];
};

struct NNSG2dFontInformation {
    u8 fontType;
    s8 linefeed;
    u16 alterCharIndex;             // the glyph for characters that aren't there
    NNSG2dCharWidths defaultWidth;
    u8 encoding;
    NNSG2dFontGlyph* glyphs;
    NNSG2dFontWidths* widths;
    NNSG2dFontCodeMap* codeMap;
};

struct NNSG2dFont {
    NNSG2dFontInformation* pRes;
    u16 (*splitChar)(const u16** string);       // reads a character of a string
    u16 isOldVersion;
    u16 widthsSize;                 // bytes of a glyph's widths: 2 or 3
};
CHECK_SIZEOF(NNSG2dFont, 0xC);

struct NNSG2dGlyph {
    const NNSG2dCharWidths* widths;
    const u8* image;
};

extern "C" {
NNSBinaryBlock* NNS_G2dFindBinaryBlock(NNSBinaryFile* file, u32 kind);         // NULL: none
void NNS_G2dFontInitAuto(NNSG2dFont* font, void* file);
u16 NNS_G2dFontFindGlyphIndex(const NNSG2dFont* font, u16 character);
const NNSG2dCharWidths* NNS_G2dFontGetCharWidthsFromIndex(const NNSG2dFont* font, u16 index);
}
