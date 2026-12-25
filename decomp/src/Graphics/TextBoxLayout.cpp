#include "Graphics/Font.hpp"
#include "Graphics/TextBox.hpp"

u32 TextBox::getLineCount()
{
    return lineCount;
}

void TextBox::calculateYOffset(u32 lines)
{
    u32 height = lines * LINE_HEIGHT - LINE_MARGIN;
    if (type == DIALOG)
        yOffset = (73 - height) / 2 + 2;
    else
        yOffset = (TEXT_HEIGHT * 8 - height) / 2;
}

u32 TextBox::getArrowSelectRight(u8 option)
{
    return rightSelectArrow[option];
}

u32 TextBox::getArrowSelectLeft(u8 option)
{
    return leftSelectArrow[option];
}

u32 TextBox::getArrowSelectY(u8 option)
{
    return 0x37 + yOffset + option * LINE_HEIGHT;
}

u32 TextBox::getArrowDialogRight(u8 option)
{
    return rightDialogArrow[option];
}

u32 TextBox::getArrowDialogLeft(u8 option)
{
    return leftDialogArrow[option];
}

u32 TextBox::getArrowDialogY()
{
    return 0x86;
}

void TextBox::setDialogBox()
{
    type = DIALOG;
    visibility = HIDDEN;
}

void TextBox::setStandardBox()
{
    type = STANDARD;
    visibility = HIDDEN;
}

FontString* TextBox::loadDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset, GXOamAttr* tileAttributes)
{
    u16 tileBase = vramOffset / OBJ_TILE_SIZE;
    loadOAMAttributes(Font::yesNoOptionTiles, 2, tileAttributes, tileBase, 0, 0);
    u8* dest = (u8*)GX_VRAM_OBJ + tileBase * OBJ_TILE_SIZE;
    FontString* string = Font::getFontRenderer()->setupAndRender(dest, OPTION_WIDTH, OPTION_HEIGHT, bmg, stringIndex);
    if (string) {
        string->setFontTileList(Font::yesNoOptionTiles, 2);
        string->align = FontString::CENTERED;
    }
    return string;
}
