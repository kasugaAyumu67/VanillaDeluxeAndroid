#include "Nitro/G2d.hpp"
#include "Nitro/Os.hpp"

#define FONT_SIGNATURE NNS_BINARY_KIND('N', 'F', 'T', 'R')
#define FONT_BLOCK_INFORMATION NNS_BINARY_KIND('F', 'I', 'N', 'F')
#define FONT_BLOCK_WIDTHS NNS_BINARY_KIND('C', 'W', 'D', 'H')
#define FONT_BLOCK_CODE_MAP NNS_BINARY_KIND('C', 'M', 'A', 'P')
#define FONT_VERSION_1 0x100
#define FONT_VERSION_0 0x001

extern "C" {
u16 NNSi_G2dSplitCharUTF16(const u16** string);
s32 NNSi_G2dGetUnpackedFont(NNSBinaryFile* file, NNSG2dFontInformation** information);
void NNSi_G2dUnpackNFT(NNSBinaryFile* file);
u16 NNSi_G2dFindInCodeMap(const NNSG2dFontCodeMap* map, u16 character);

NNSBinaryBlock* NNS_G2dFindBinaryBlock(NNSBinaryFile* file, u32 kind)
{
    NNSBinaryBlock* block = NNS_GetFirstBinaryBlock(file);
    for (u16 i = 0; i < file->blockCount; i++) {
        if (block->kind == kind)
            return block;
        block = NNS_GetNextBinaryBlock(block);
    }
    return NULL;
}

const NNSG2dCharWidths* NNS_G2dFontGetCharWidthsFromIndex(const NNSG2dFont* font, u16 index)
{
    for (const NNSG2dFontWidths* part = font->pRes->widths; part != NULL; part = part->next) {
        if (part->first <= index && index <= part->last)
            return (const NNSG2dCharWidths*)(part->widths + font->widthsSize * (index - part->first));
    }
    return &font->pRes->defaultWidth;
}

u16 NNS_G2dFontFindGlyphIndex(const NNSG2dFont* font, u16 character)
{
    for (const NNSG2dFontCodeMap* map = font->pRes->codeMap; map != NULL; map = map->next) {
        if (map->first <= character && character <= map->last)
            return NNSi_G2dFindInCodeMap(map, character);
    }
    return NNS_G2D_GLYPH_INDEX_NOT_FOUND;
}

void NNS_G2dFontInitAuto(NNSG2dFont* font, void* file)
{
    font->isOldVersion = NNSi_G2dGetUnpackedFont((NNSBinaryFile*)file, &font->pRes) - 1;
    font->widthsSize = font->isOldVersion ? 2 : 3;
    font->splitChar = NNSi_G2dSplitCharUTF16;
}

u16 NNSi_G2dFindInCodeMap(const NNSG2dFontCodeMap* map, u16 character)
{
    struct Pair {
        u16 character;
        u16 glyph;
    };
    switch (map->type) {
    case NNS_G2D_MAPTYPE_DIRECT:
        return map->data[0] + (character - map->first);
    case NNS_G2D_MAPTYPE_TABLE:
        return map->data[character - map->first];
    case NNS_G2D_MAPTYPE_SCAN: {
        const Pair* first = (const Pair*)&map->data[1];
        const Pair* last = first + (map->data[0] - 1);
        while (first <= last) {
            const Pair* middle = first + (last - first) / 2;
            if (middle->character < character)
                first = middle + 1;
            else if (character < middle->character)
                last = middle - 1;
            else
                return middle->glyph;
        }
        break;
    }
    }
    return NNS_G2D_GLYPH_INDEX_NOT_FOUND;
}

// Makes addresses of the places in the file.
void NNSi_G2dUnpackNFT(NNSBinaryFile* file)
{
    NNSBinaryBlock* block = NNS_GetFirstBinaryBlock(file);
    for (s32 i = 0; i < file->blockCount; i++) {
        switch (block->kind) {
        case FONT_BLOCK_INFORMATION: {
            NNSG2dFontInformation* information = (NNSG2dFontInformation*)(block + 1);
            information->glyphs = (NNSG2dFontGlyph*)((u8*)file + (u32)information->glyphs);
            if (information->widths != NULL)
                information->widths = (NNSG2dFontWidths*)((u8*)file + (u32)information->widths);
            if (information->codeMap != NULL)
                information->codeMap = (NNSG2dFontCodeMap*)((u8*)file + (u32)information->codeMap);
            break;
        }
        case FONT_BLOCK_WIDTHS: {
            NNSG2dFontWidths* widths = (NNSG2dFontWidths*)(block + 1);
            if (widths->next != NULL)
                widths->next = (NNSG2dFontWidths*)((u8*)file + (u32)widths->next);
            break;
        }
        case FONT_BLOCK_CODE_MAP: {
            NNSG2dFontCodeMap* map = (NNSG2dFontCodeMap*)(block + 1);
            if (map->next != NULL)
                map->next = (NNSG2dFontCodeMap*)((u8*)file + (u32)map->next);
            break;
        }
        }
        block = NNS_GetNextBinaryBlock(block);
    }
}

static inline bool isFont(const NNSBinaryFile* file, u16 version)
{
    return file != NULL && file->signature == FONT_SIGNATURE && file->version >= version;
}

// Returns 1, or 2 for a file of the old version.
s32 NNSi_G2dGetUnpackedFont(NNSBinaryFile* file, NNSG2dFontInformation** information)
{
    bool old;
    if (isFont(file, FONT_VERSION_1))
        old = false;
    else if (isFont(file, FONT_VERSION_0))
        old = true;
    else
        OS_Terminate();                 // doesn't come back
    NNSi_G2dUnpackNFT(file);
    NNSBinaryBlock* block = NNS_G2dFindBinaryBlock(file, FONT_BLOCK_INFORMATION);
    if (block == NULL) {
        *information = NULL;
        return 0;
    }
    *information = (NNSG2dFontInformation*)(block + 1);
    if (old) {                          // it has only two bytes of widths before the encoding
        (*information)->encoding = (*information)->defaultWidth.charWidth;
        (*information)->defaultWidth.charWidth = 0;
    }
    return old + 1;
}

u16 NNSi_G2dSplitCharUTF16(const u16** string)
{
    const u16* place = *string;
    u16 character = *place;
    *string = place + 1;
    return character;
}

}
