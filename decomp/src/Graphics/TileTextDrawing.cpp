#include "Graphics/TileText.hpp"
#include "Nitro/Mi.hpp"

namespace TileText {

#define FONT_ROW_CHARACTERS 32
#define TILE_WORDS 8

const u8 buttonCharacters[] = { 242, 244, 246, 248, 250, 252, 254 };
const u32 colorMasks[2] = { 0xFFFFFFFF, 0xDDDDDDDD };

// The part of a row that doesn't fit into this tile goes to the next one.
static inline void drawRow(u32* line, u32 pixels, s32 shift)
{
    if (shift == 0) {
        line[lineRow] = pixels;
    } else {
        line[lineRow] |= pixels << shift * 4;
        line[lineRow + TILE_WORDS] = pixels >> (8 - shift) * 4;
    }
}

void drawCharacter(u16 character, u8 darker)
{
    u32 mask = colorMasks[darker & 1];
    s32 tile = (character & (FONT_ROW_CHARACTERS - 1)) + (character & 0x1E0) * 2;
    const u32* upper = (const u32*)(fontTiles + tile * 32);
    const u32* lower = upper + FONT_ROW_CHARACTERS * TILE_WORDS;
    s32 shift = pixelX;
    for (s32 i = 0; i < 8; i++) {
        u32 upperPixels = *upper & mask;
        u32 lowerPixels = *lower & mask;
        drawRow(upperTiles, upperPixels, shift);
        drawRow(lowerTiles, lowerPixels, shift);
        upper++;
        lower++;
        lineRow++;
    }
    lineRow -= 8;

    s32 x = shift + characterWidths[character];
    if (x >= 8) {
        lineRow += x & ~7;
        x &= 7;
    }
    pixelX = x;
}

void drawEscape(const u16* escape)
{
    u16 parameter = escape[1];
    switch (escape[0] >> 8) {
    case ESCAPE_NICKNAME:
        if (parameter == 1) {
            Nickname nickname;
            convertNickname(Net::getConsoleGameInfo(nicknameAid), &nickname);
            for (s32 i = 0; i < nickname.length; i++)
                drawCharacter(nickname.characters[i], darker);
        }
        break;
    case ESCAPE_BUTTON:
        u8 character = buttonCharacters[parameter];
        drawCharacter(character, darker);
        drawCharacter((u8)(character + 1), darker);
        break;
    }
}

bool drawLine(u8 pixelX)
{
    beginLine(pixelX);
    while (true) {
        switch (*nextCharacter) {
        case TEXT_END:
            return true;
        case ESCAPE:
            drawEscape(nextCharacter + 1);
            nextCharacter += nextCharacter[1] & 0xFF;
            break;
        case LINE_END:
            nextCharacter++;
            return false;
        default:
            drawCharacter(*nextCharacter, darker);
            nextCharacter++;
            break;
        }
    }
}

s32 getEscapeWidth(const u16* escape)
{
    u16 parameter = escape[1];
    switch (escape[0] >> 8) {
    case ESCAPE_NICKNAME:
        if (parameter == 1) {
            Nickname nickname;
            convertNickname(Net::getConsoleGameInfo(nicknameAid), &nickname);
            return nickname.width;
        }
        return 0;
    case ESCAPE_BUTTON:
        u8 character = buttonCharacters[parameter];
        return characterWidths[character] + characterWidths[character + 1];
    }
    return 0;
}

s32 getLineWidth(const u16* text)
{
    s32 width = 0;
    while (true) {
        u16 character = *text;
        switch (character) {
        case ESCAPE:
            width += getEscapeWidth(text + 1);
            text += text[1] & 0xFF;
            break;
        case LINE_END:
        case TEXT_END:
            return width;
        default:
            width += characterWidths[character];
            text++;
            break;
        }
    }
}

void beginLine(u8 pixelX)
{
    TileText::pixelX = pixelX;
    lineRow = 0;
    s32 size = getMaxLineWidth() * 32;
    MIi_CpuClear32(0, upperTiles, size);
    MIi_CpuClear32(0, lowerTiles, size);
}

#define FULL_WIDTH_EXCLAMATION_MARK 0xFF01
#define FULL_WIDTH_QUESTION_MARK 0xFF1F

void convertNickname(const Net::ConsoleInfo* console, Nickname* nickname)
{
    if (console == NULL) {
        nickname->length = 0;
        nickname->width = 0;
        return;
    }
    s32 length = console->user.nameLength;
    u8 width = 0;
    for (s32 i = 0; i < length; i++) {
        u16 code = console->user.name[i];
        if (code == FULL_WIDTH_EXCLAMATION_MARK || code == FULL_WIDTH_QUESTION_MARK)
            code = (code & 0xFF) + 0x20;
        s32 character;
        for (character = 0; character < TILE_TEXT_CHARACTER_COUNT; character++) {
            if (code == characterCodes[character])
                break;
        }
        nickname->characters[i] = character < TILE_TEXT_CHARACTER_COUNT ? character : getUnknownCharacter();
        width += characterWidths[nickname->characters[i]];
    }
    nickname->length = length;
    nickname->width = width;
}

}
