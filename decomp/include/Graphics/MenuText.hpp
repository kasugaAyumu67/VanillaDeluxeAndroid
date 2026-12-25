#pragma once

#include "Graphics/FontCache.hpp"
#include "Graphics/FontRenderer.hpp"
#include "Nitro/Gx.hpp"

// The messages of a menu, as sprites: one text or two, on either screen, and a loading icon. How they are drawn follows
// from which of the set functions was last.
class MenuText {
public:
    enum { SPRITE_COUNT = 16, SECOND_RESULT = 5, SECOND_MODE = 4 };         // where the second text's sprites begin
    typedef void (MenuText::*DrawFunction)();

    void* bmg;                      // the file with the messages
    DrawFunction drawFunction;      // NULL: no text
    GXOamAttr sprites[SPRITE_COUNT];
    GXOamAttr loadingIcon;
    s32 x;
    s32 y;
    s32 x2;                         // of the second text
    s32 y2;
    s32 loadingTimer;               // frames, -1: no loading icon
    s32 loadingFrame;

    MenuText();
    virtual ~MenuText();

    void loadFile(u32 scriptFile);  // Font::ScriptFile
    void unloadFile();
    void draw();
    void clear();

    // Message stringIndex of the file.
    void setText(const u32& stringIndex, s32 tileBase, s32 palette);        // upper screen
    void setSelectFileText(const u32& stringIndex, s32 x, s32 y);           // lower screen
    void setErrorText(const u32& stringIndex);
    void setConnectText(const u32& stringIndex);
    void setPlayerText(const u32& stringIndex);             // with the other player's name in it
    void setResultTexts(s32 x, s32 y, s32 x2, s32 y2);      // the words for the two players
    void setModeTexts(BOOL second, BOOL highlight);         // the two ways to play, and which one is selected

    void showLoadingIcon();
    void hideLoadingIcon();
    void updateLoadingIcon();

    void drawLoadingIcon();
    void drawSelectFileText();
    void drawResultTexts();
    void drawModeTexts();
    void drawText();

    void clearSprites();
    static u8 getYOffset(s32 height, s32 lineCount, s32 margin);            // to be in the middle
    // As TextBox::loadOAMAttributes, for the lower screen: its sprites' tile numbers count single tiles.
    void loadSubOAMAttributes(FontTile* tiles, s32 count, GXOamAttr* sprites, u16 tileBase, u16 palette, u8 priority);
};
CHECK_SIZEOF(MenuText, 0xB0);

inline bool isSet(const MenuText::DrawFunction& function) { return *(const u32*)&function != 0; }

// A single character, for the loading icon.
class CharacterCache : public FontCache {
public:
    u16 cache[2];

    CharacterCache();
    virtual ~CharacterCache();
    virtual u32 getCacheSize();
    virtual u16* getCachePtr();

    void setCharacter(u32 character);
};
CHECK_SIZEOF(CharacterCache, 0x28);

extern NicknameCache otherPlayerName;

// What is left when the game can't go on.
namespace StopScreen {

extern MenuText* text;

void setup();
void drawFirstFrames();
s32 update();                       // App::updateTask while it is shown
void show();                        // never returns
void showConnectionError();         // the same with a sound, for Net

}
