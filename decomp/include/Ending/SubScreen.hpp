#pragma once

#include "Nitro/Gx.hpp"

namespace End {

// The credits on the lower screen: pages of up to six strings, whose letters fly in and out. A string can stay for two
// pages. Letters are numbered in the order in which they are loaded.
namespace SubScreen {

enum { STRING_COUNT = 6, STRING_LENGTH = 40, CHAR_COUNT = 128, FONT_SIZE = 104 };

enum State {
    STATE_START,
    STATE_INIT,                     // it waits for the scene's fade
    STATE_FADE_IN_CHARS,
    STATE_IDLE,
    STATE_FADE_OUT_CHARS,
    STATE_SWITCH_PAGE,
    STATE_WAIT_FADE_TRIGGER,        // after the last page
    STATE_FADE_IN_BG,
    STATE_END
};

struct String {
    enum Pages { UNUSED, ONE_PAGE, TWO_PAGES };

    u8 firstCharID;
    u8 lastCharID;
    u8 positionY;
    u8 palette;
    u8 pagesLeft;                   // Pages
    s32 fadeInTimer;
};
CHECK_SIZEOF(String, 0xC);

void setup();
void update();
void render();
void renderChars();

void initScript();
bool switchPage();
void loadPage(u32 page);
void loadString(u8 y, const u8* string);

void updateChars();
void updateStringWaves(u32 stringID);
void updateCharWaves(s32 charID);
void updateWavesDistance();
void updateWavesBlink();
s32 getInactiveWaveID();            // -1: none
void stopWaves(u32 stringID);
bool getCharBlink(s32 charID);

void enableBGFade();                // the picture may come once the pages are over
void startBGFade();
bool shownFirstPage();

void startCharsFadeOut();
s32 startStringFadeOut(u32 stringID);           // returns the largest of its charsFadeOffset
bool fadeOutChars();                            // true once all are gone
bool fadeOutString(u32 stringID);
bool fadeInChars();                             // true once all are there
bool fadeInString(u32 stringID);
void fadeChar(u32 charID);
void reduceFadeOffset(u32 stringID, s32 amount);
void applyFadeOffsetY(u32 stringID, bool fadeOut);

u32 getStringWidth(const u8* string, s32 length);
u8 getCharWidth(u8 c);
u8 getCharOffsetX(u8 c);            // empty pixels on its left

extern s32 state;                   // State
extern u8 stateStep;                // of the music: 1 once the first page has gone, 2 when it is fading out
extern s32 stateCooldown;
extern u32 executionTimer;
extern bool bgFadeEnabled;
extern s32 bgFadeTimer;

// How long a page is shown: as long as its entries of the script take, all together until the music ends.
extern s32 basePageDuration;        // of an entry, 26.6
extern s32 pageDurationOffset;      // the pages before
extern s32 pageDurationFactor;      // the entries before

extern s32 scriptEntriesCount;      // the end counts, too
extern s32 currentPage;
extern s32 pagesCount;
extern s32 charCursor;              // where the next string's letters go

extern String strings[STRING_COUNT];

extern u8 chars[CHAR_COUNT];                    // Script::Char
extern u32 charsObjCharName[CHAR_COUNT];        // the first of its tiles
extern u8 charsWavePaletteOffset[CHAR_COUNT];   // 0x18 when a wave comes, then down to 0
extern u8 charsFadePaletteOffset[CHAR_COUNT];   // up to 7: hardly visible
extern s32 charsPositionX[CHAR_COUNT];          // pixels, where it belongs
extern s32 charsPositionY[CHAR_COUNT];
extern s32 charsOffsetX[CHAR_COUNT];            // 1/16 pixels, from there
extern s32 charsOffsetY[CHAR_COUNT];
extern s16 charsFadeAngle[CHAR_COUNT];          // the way it comes and goes
extern s32 charsFadeVelocity[CHAR_COUNT];       // 1/16 pixels a frame; coming: frames it is ahead of the timer
extern s32 charsFadeOffset[CHAR_COUNT];         // 1/16 pixels, the distance; less than 0: it waits
extern s32 charsFadeOffsetY[CHAR_COUNT];        // how many frames it takes to go up and down once
extern s32 charsWaveOffsetX[CHAR_COUNT];        // 1/256 pixels, of all waves together
extern s32 charsWaveOffsetY[CHAR_COUNT];
extern s16 charsWaveAngle[4][CHAR_COUNT];
extern s32 charsWaveFactor[4][CHAR_COUNT];      // 1/256 pixels a frame
extern s32 charsWaveOffset[4][CHAR_COUNT];      // 1/256 pixels, the distance

extern GXOamAttr charOamAttr;
extern const u8 fontOffsetsX[FONT_SIZE];
extern const u8 fontWidths[FONT_SIZE];

// Pictures.
extern const u8 subOBJ[0x3800];
extern const u16 subOBJPalette[0x100];
extern const u16 mainBGPalette[1];
extern const u16 subBGPalette[1];

}

}
