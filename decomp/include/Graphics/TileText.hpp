#pragma once

#include "Net/Net.hpp"
#include "System/App.hpp"

// Text for the screens that come without the fonts of Font: the minigames, the download from another console and errors.
// It is drawn straight into the tiles of a background, a line at a time; a character is two tiles high.
namespace TileText {

#define TILE_TEXT_CHARACTER_COUNT 388

enum Code {                             // what a message has among its characters
    LINE_END = 0xFD,
    ESCAPE = 0xFE,                      // then a word: its lower byte says how many words to skip, the upper one what
                                        // it is; then its parameter
    TEXT_END = 0xFF
};

enum EscapeCommand {
    ESCAPE_NICKNAME = 1,                // parameter 1: that of the console nicknameAid
    ESCAPE_BUTTON = 2                   // the picture of a button, two characters
};

struct Nickname {
    u16 characters[MB_USER_NAME_LENGTH];    // in the font's order
    u8 length;
    u8 width;                           // pixels
};
CHECK_SIZEOF(Nickname, 0x16);

extern u8 darker;                       // which of colorMasks the message is drawn with
extern u8 nicknameAid;
extern u8 areaWidth;                    // tiles
extern u8 areaHeight;
extern u8 pixelX;                       // where the next character goes in the tile, 0 to 7
extern u16 firstTile;                   // the first free one
extern u16 blankTile;
extern u16 paletteBits;                 // of the screen's entries
extern u16 usedTiles;                   // from firstTile on
extern s32 lineRow;                     // where the next character goes in the line's tiles, a word for each row
extern const u8* characterWidths;
extern u32* lowerTiles;                 // the line that is being drawn
extern u16* screenEntries;
extern u16* areaEntries;                // the message's place on the screen
extern const u16* nextCharacter;        // of the message
extern u8* tiles;                       // of the background
extern u8* messageFile;
extern u8* fontTiles;                   // 32 tiles in a row
extern u32* upperTiles;
extern s16 messageID;                   // the last one drawn, -1: none

extern const u8 buttonCharacters[];     // the first of each two
extern const u32 colorMasks[2];
extern const u16 nicknameSpriteTiles[4];    // for each console, in units of four tiles
extern const u16 characterCodes[TILE_TEXT_CHARACTER_COUNT];     // UTF-16
extern const u8 widths[TILE_TEXT_CHARACTER_COUNT];

enum Screens { MAIN_SCREEN, SUB_SCREEN, BOTH_SCREENS };

// Into the tiles of sprites, three of 32x16 pixels.
void drawNicknameSprites(const Net::ConsoleInfo* console, s32 screens, s32 slot, s32 centered, u8 darker);
void drawNickname(u16 aid, s32 entry, s32 width, s32 centered, u8 darker);      // next to the message, on the same screen
void drawNickname(const Net::ConsoleInfo* console, u8* tiles, s32 width, s32 centered, u8 darker);
void drawMessage(s16 messageID, u16 tile, u16 entry, s32 centered, u8 darker);  // both from the area's first on

void drawCharacter(u16 character, u8 darker);
void drawEscape(const u16* escape);
bool drawLine(u8 pixelX);               // true: that was the last one
s32 getEscapeWidth(const u16* escape);
s32 getLineWidth(const u16* text);
void beginLine(u8 pixelX);
void convertNickname(const Net::ConsoleInfo* console, Nickname* nickname);
u16 getUnknownCharacter();              // for what the font doesn't have

void clearArea(u16* entries, u8 width, u8 height);
void setArea(u16* screenEntries, u16 firstEntry, u8 width, u8 height);
void setTiles(u8* tiles, u16 blankTile);
void setup(u8* tiles, u16 blankTile, u8 palette, u16* screenEntries, u16 firstEntry, u8 width, u8 height);
// Clears the whole area.
void setupScreen(u8* tiles, u16 blankTile, u8 palette, u16* screenEntries, u16 firstEntry, u8 width, u8 height);

inline s32 getMaxLineWidth() { return App::region == 'J' ? 29 : 60; }     // tiles

void setFontFile(void* file);           // these two unload the one before
void setMessageFile(void* file);
void initialize();                      // before anything else

}
