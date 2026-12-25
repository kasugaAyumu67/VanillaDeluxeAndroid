#include "Graphics/Font.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/TextBox.hpp"
#include "System/FS.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

// Where the texts go in the sprites' video memory.
#define TEXT_VRAM 0x1D580
#define LEFT_OPTION_VRAM 0x1D380
#define RIGHT_OPTION_VRAM 0x1D180

#define CENTER_X 0x80
#define LEFT_OPTION_X 0x50          // their middles
#define RIGHT_OPTION_X 0xB0
#define OPTION_Y 0x7E
#define ARROW_DISTANCE 4            // between a text and its arrows
#define TEXT_COLOR 13

void TextBox::loadRightDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset)
{
    FontString* string = loadDialogOption(bmg, stringIndex, vramOffset, rightOAMAttributes);
    leftDialogArrow[1] = RIGHT_OPTION_X - OPTION_WIDTH * 4;
    rightDialogArrow[1] = RIGHT_OPTION_X + OPTION_WIDTH * 4;
    if (!string)
        return;
    s32 width = string->getIndexedLineWidth(0);
    if (width >= 0) {
        s32 distance = (width >> 1) + ARROW_DISTANCE;
        leftDialogArrow[1] = RIGHT_OPTION_X - distance;
        rightDialogArrow[1] = RIGHT_OPTION_X + distance;
    }
}

void TextBox::loadLeftDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset)
{
    FontString* string = loadDialogOption(bmg, stringIndex, vramOffset, leftOAMAttributes);
    leftDialogArrow[0] = LEFT_OPTION_X - OPTION_WIDTH * 4;
    rightDialogArrow[0] = LEFT_OPTION_X + OPTION_WIDTH * 4;
    if (!string)
        return;
    s32 width = string->getIndexedLineWidth(0);
    if (width >= 0) {
        s32 distance = (width >> 1) + ARROW_DISTANCE;
        leftDialogArrow[0] = LEFT_OPTION_X - distance;
        rightDialogArrow[0] = LEFT_OPTION_X + distance;
    }
}

void TextBox::loadMultiplayerDialogOptions()
{
    void* bmg = FS::loadExtFile(Font::getScriptFileID(Font::SCRIPT_VS));
    loadLeftDialogOption(bmg, 17, LEFT_OPTION_VRAM);
    loadRightDialogOption(bmg, 18, RIGHT_OPTION_VRAM);
    FS::unloadFile(bmg);
}

void TextBox::loadSingleplayerDialogOptions()
{
    void* bmg = FS::loadExtFile(Font::getScriptFileID(Font::SCRIPT_GAME));
    loadLeftDialogOption(bmg, 0, LEFT_OPTION_VRAM);
    loadRightDialogOption(bmg, 1, RIGHT_OPTION_VRAM);
    FS::unloadFile(bmg);
}

void TextBox::setDefaultBox()
{
    type = STANDARD;
    visibility = HIDDEN;
}

void TextBox::renderArrows(u8 option, s32 x, s32 y)
{
#ifdef NSMB_PC
    x += PC_value(PC_TEXT_SHIFT);
#endif
    if (visibility == HIDDEN)
        return;
    if (type == DIALOG) {
        y += getArrowDialogY();
        OAM::draw(arrowLeftOAM, x + getArrowDialogLeft(option), y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
        OAM::draw(arrowRightOAM, x + getArrowDialogRight(option), y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
    } else {
        y += getArrowSelectY(option);
        OAM::draw(arrowLeftOAM, x + getArrowSelectLeft(option), y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
        OAM::draw(arrowRightOAM, x + getArrowSelectRight(option), y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
    }
}

void TextBox::renderText(s32 x, s32 y)
{
#ifdef NSMB_PC
    x += PC_value(PC_TEXT_SHIFT);
#endif
    if (visibility == HIDDEN)
        return;
    if (visibility == CREATED) {        // the renderer hasn't drawn it yet
        visibility = VISIBLE;
        return;
    }
    OAM::draw(textOAMAttributes, x + CENTER_X - TEXT_WIDTH * 4, y + 0x30 + yOffset, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
              OAM::SETTINGS_NONE);
    if (type == DIALOG) {
        OAM::draw(rightOAMAttributes, x + RIGHT_OPTION_X - OPTION_WIDTH * 4, y + OPTION_Y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
                  OAM::SETTINGS_NONE);
        OAM::draw(leftOAMAttributes, x + LEFT_OPTION_X - OPTION_WIDTH * 4, y + OPTION_Y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
                  OAM::SETTINGS_NONE);
    }
}

FontString* TextBox::loadText(void* bmg, const u32& stringIndex)
{
    return loadText(bmg, stringIndex, TEXT_VRAM);
}

FontString* TextBox::loadText(void* bmg, const u32& stringIndex, u32 vramOffset)
{
    u16 tileBase = vramOffset / OBJ_TILE_SIZE;
    loadOAMAttributes(Font::gameTextboxTiles, 8, textOAMAttributes, tileBase, 0, 0);
    u8* dest = (u8*)GX_VRAM_OBJ + tileBase * OBJ_TILE_SIZE;
    FontString* string = Font::getFontRenderer()->setupAndRender(dest, TEXT_WIDTH, TEXT_HEIGHT, bmg, stringIndex);
    for (u32 i = 0; i < 6; i++) {
        leftSelectArrow[i] = 0x30;
        rightSelectArrow[i] = 0xD0;
    }

    if (string) {
        string->setFontTileList(Font::gameTextboxTiles, 8);
        lineCount = string->getLineCount();
        calculateYOffset(lineCount);
        string->yOffset = 0;
        string->yMargin = LINE_MARGIN;
        string->paletteIndices[0] = TEXT_COLOR;
        string->align = FontString::CENTERED;
        for (u32 i = 0; i < lineCount; i++) {
            s32 width = string->getIndexedLineWidth(i);
            if (width >= 0) {
                s32 distance = (width >> 1) + ARROW_DISTANCE;
                leftSelectArrow[i] = CENTER_X - distance;
                rightSelectArrow[i] = CENTER_X + distance;
            }
        }
    }
    visibility = CREATED;
    return string;
}

TextBox::~TextBox()
{
}

TextBox::TextBox()
{
}

void TextBox::renderAButton(s32 x, s32 y)
{
#ifdef NSMB_PC
    x += PC_value(PC_TEXT_SHIFT);
#endif
    OAM::draw(aButtonOAM, x + 0xDC, y + 0x87, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

void TextBox::renderOpaqueBox(s32 x, s32 y, const Vec2* scale)
{
#ifdef NSMB_PC
    x += PC_value(PC_TEXT_SHIFT);
#endif
    OAM::draw(opaqueBoxOAM, x + CENTER_X, y + 0x60, OAM::FLAGS_NONE, 0, 0, scale, 0, NULL, OAM::SETTINGS_NONE);
}

void TextBox::loadOAMAttributes(FontTile* tiles, u32 count, GXOamAttr* tileAttributes, u16 tileBase, u8 palette, u8 priority)
{
    GXOamAttr* sprite = tileAttributes;
    for (s32 i = 0; i < (s32)count; i++, tiles++, sprite++) {
        sprite->y = tiles->yPosition * 8;
        sprite->effect = GX_OAM_EFFECT_NONE;
        sprite->mode = GX_OAM_MODE_NORMAL;
        sprite->mosaic = false;
        sprite->colorMode = 0;
        sprite->shape = tiles->tileShape >> 14;
        sprite->x = tiles->xPosition * 8;
        sprite->matrix = 0;
        sprite->size = tiles->tileShape >> 30;
        sprite->tile = (tileBase + tiles->tileOffset) / 4;      // a sprite's tile numbers count in 0x80 bytes
        sprite->priority = priority;
        sprite->palette = palette;
        sprite->attr3 = 0;
    }
    tileAttributes[count - 1].attr3 = 0xFFFF;
}
