#pragma once

#include "Graphics/FontRenderer.hpp"
#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

// A text in the middle of the screen, with two choices below it or its lines being the choices.
class TextBox {
public:
    enum Type { STANDARD, DIALOG };                 // DIALOG: with two choices below
    enum TextVisibility { VISIBLE, CREATED, HIDDEN };
    enum {
        OBJ_TILE_SIZE = 0x20,                       // bytes
        TEXT_WIDTH = 28,                            // tiles
        TEXT_HEIGHT = 12,
        OPTION_WIDTH = 8,
        OPTION_HEIGHT = 2,
        LINE_MARGIN = 3,                            // pixels
        LINE_HEIGHT = FONT_LINE_HEIGHT + LINE_MARGIN
    };

    GXOamAttr textOAMAttributes[8];
    GXOamAttr leftOAMAttributes[2];
    GXOamAttr rightOAMAttributes[2];
    u32 lineCount;
    u8 leftSelectArrow[6];                          // x of the arrows around each line
    u8 rightSelectArrow[6];
    u8 leftDialogArrow[2];                          // around each choice
    u8 rightDialogArrow[2];
    u8 yOffset;
    u8 type;                                        // Type
    u8 visibility;                                  // TextVisibility

    TextBox();
    ~TextBox();

    void setDefaultBox();
    void setStandardBox();
    void setDialogBox();

    // Message stringIndex of a file. NULL: no room, or no such message.
    FontString* loadText(void* bmg, const u32& stringIndex);
    FontString* loadText(void* bmg, const u32& stringIndex, u32 vramOffset);
    void loadSingleplayerDialogOptions();           // the texts of the two choices
    void loadMultiplayerDialogOptions();
    void loadLeftDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset);
    void loadRightDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset);
    FontString* loadDialogOption(void* bmg, const u32& stringIndex, u32 vramOffset, GXOamAttr* tileAttributes);

    void renderText(s32 x, s32 y);
    void renderArrows(u8 option, s32 x, s32 y);
    static void renderAButton(s32 x, s32 y);
    static void renderOpaqueBox(s32 x, s32 y, const Vec2* scale);

    u32 getLineCount();
    void calculateYOffset(u32 lines);
    u32 getArrowSelectRight(u8 option);
    u32 getArrowSelectLeft(u8 option);
    u32 getArrowSelectY(u8 option);
    u32 getArrowDialogRight(u8 option);
    u32 getArrowDialogLeft(u8 option);
    static u32 getArrowDialogY();

    // Makes the sprites of a text. tileBase counts in tiles of 0x20 bytes.
    static void loadOAMAttributes(FontTile* tiles, u32 count, GXOamAttr* tileAttributes, u16 tileBase, u8 palette, u8 priority);
};
CHECK_SIZEOF(TextBox, 0x78);

extern GXOamAttr arrowLeftOAM[];
extern GXOamAttr arrowRightOAM[];
extern GXOamAttr aButtonOAM[];
extern GXOamAttr opaqueBoxOAM[];         // a box 192 pixels wide, around the middle
