// ov008
#include "Ending/SubScreen.hpp"
#include "Ending/Script.hpp"
#include "Ending/Wave.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/OAM.hpp"
#include "Nitro/Fx.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#include "System/Touch.hpp"

const u16 End::SubScreen::subBGPalette[1] = { 0xFFFF };
const u16 End::SubScreen::mainBGPalette[1] = { 0 };

enum {
    FILE_CREDITS_TILES = 0x4A3,
    FILE_CREDITS_PALETTE = 0x4A4,
    FILE_CREDITS_MAP = 0x4A5,
    FILE_MAIN_TILES = 0x4A6,
    FILE_MAIN_PALETTE = 0x4A7,
    FILE_MAIN_MAP = 0x4A8
};

enum { SFX_NO_WAVE = 0x148 };

#define MUSIC_FRAMES 16135
#define FADE_IN_FRAMES 90               // of a page's letters
#define FADE_OUT_FRAMES 65
#define FIRST_PAGE_FRAMES 446
#define MUSIC_FADE_FRAMES 300
#define BG_FADE_FRAMES 60

#define CENTER_X 124                    // letters come from around here
#define CENTER_Y 88
#define SPACE_WIDTH 8
#define PALETTES 7                      // from normal to hardly visible
#define FADE_DISTANCE 0x400             // 64 pixels: how far away a letter is hardly visible

namespace End {

namespace SubScreen {

GXOamAttr charOamAttr = { { 1 << 30 }, { 0xFFFF0000 } };       // 16 x 16 pixels

const u8 fontOffsetsX[FONT_SIZE] = {
    3, 3, 3, 3, 3, 4, 3, 3, 5, 3, 4, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 3, 4, 3, 4, 4, 6, 3, 4, 6, 3, 4, 4, 4, 3, 5, 4, 4, 4, 3, 3, 3, 4, 4,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 5, 5, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 4, 4, 4, 4, 3, 4, 4, 4, 4,
    6, 5, 2, 4, 3, 3, 6
};

const u8 fontWidths[FONT_SIZE] = {
    11, 11, 11, 10, 10, 10, 11, 11, 7, 11, 10, 11, 12, 11, 11, 10, 12, 11, 11, 11, 11, 12, 12, 12, 12, 10,
    9, 9, 9, 9, 9, 9, 9, 9, 5, 9, 9, 6, 12, 9, 9, 9, 9, 8, 9, 9, 9, 10, 12, 10, 9, 9,
    11, 11, 11, 11, 11, 10, 10, 10, 10, 7, 7, 7, 7, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    10, 9, 9, 9, 9, 9, 9, 9, 9, 9, 6, 6, 7, 7, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    5, 7, 12, 8, 10, 12, 5
};

u8 stateStep;
bool bgFadeEnabled;
s32 basePageDuration;
s32 bgFadeTimer;
s32 stateCooldown;
s32 state;
s32 pageDurationOffset;
u32 executionTimer;
s32 pageDurationFactor;
s32 scriptEntriesCount;
s32 charCursor;
s32 currentPage;
s32 pagesCount;

String strings[STRING_COUNT];

u8 charsWavePaletteOffset[CHAR_COUNT];
u8 charsFadePaletteOffset[CHAR_COUNT];
u8 chars[CHAR_COUNT];
s16 charsFadeAngle[CHAR_COUNT];
u32 charsObjCharName[CHAR_COUNT];
s32 charsFadeVelocity[CHAR_COUNT];
s32 charsFadeOffsetY[CHAR_COUNT];
s32 charsPositionX[CHAR_COUNT];
s32 charsPositionY[CHAR_COUNT];
s32 charsOffsetX[CHAR_COUNT];
s32 charsOffsetY[CHAR_COUNT];
s32 charsFadeOffset[CHAR_COUNT];
s32 charsWaveOffsetX[CHAR_COUNT];
s32 charsWaveOffsetY[CHAR_COUNT];
s16 charsWaveAngle[WAVE_COUNT][CHAR_COUNT];
s32 charsWaveFactor[WAVE_COUNT][CHAR_COUNT];
s32 charsWaveOffset[WAVE_COUNT][CHAR_COUNT];

s32 getInactiveWaveID()
{
    for (s32 i = 0; i < WAVE_COUNT; i++) {
        if (waves[i].isInactive())
            return i;
    }
    return -1;
}

void stopWaves(u32 stringID)
{
    for (s32 i = 0; i < WAVE_COUNT; i++)
        waves[i].unaffectString(stringID);
}

void updateCharWaves(s32 charID)
{
    for (s32 i = 0; i < WAVE_COUNT; i++) {
        if (waves[i].isActive() && !waves[i].charAffected(charID))
            charsWaveFactor[i][charID] = waves[i].updateChar(charsPositionX[charID], charsPositionY[charID], charID, i);
    }
}

void updateStringWaves(u32 stringID)
{
    const String& string = strings[stringID];
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
        updateCharWaves(id);
        charsWaveOffsetX[id] = 0;
        charsWaveOffsetY[id] = 0;
        for (s32 i = 0; i < WAVE_COUNT; i++) {
            s32& offset = charsWaveOffset[i][id];
            s32& factor = charsWaveFactor[i][id];
            if (offset == 0 && factor == 0)
                continue;
            if (offset >= -0x100 && offset <= 0x100 && factor >= -0x20 && factor <= 0x20) {
                offset = 0;
                factor = 0;
                continue;
            }

            // A spring with friction.
            offset += factor;
            factor = factor * 15 >> 4;
            factor -= offset >> 5;
            charsWaveOffsetX[id] += offset * FX_Cos(charsWaveAngle[i][id]) >> 12;
            charsWaveOffsetY[id] += offset * FX_Sin(charsWaveAngle[i][id]) >> 12;
        }
        if (charsWavePaletteOffset[id] != 0)
            charsWavePaletteOffset[id]--;
    }
}

void updateWavesDistance()
{
    for (s32 i = 0; i < WAVE_COUNT; i++)
        waves[i].updateDistance();
}

bool getCharBlink(s32 charID)
{
    s32 blink = false;
    for (s32 i = 0; i < WAVE_COUNT; i++)
        blink |= waves[i].getBlink(charID);
    return blink;
}

void updateWavesBlink()
{
    for (s32 i = 0; i < WAVE_COUNT; i++)
        waves[i].updateBlink();
}

void updateChars()
{
    if (Touch::isPressed(Touch::consoles[Touch::localConsoleID])) {
        s32 waveID = getInactiveWaveID();
        u8 x = Touch::consoles[Touch::localConsoleID].x;
        u8 y = Touch::consoles[Touch::localConsoleID].y;
        if (waveID != -1)
            waves[waveID].init(x, y);
        else
            Wave::playSFX(x, y, SFX_NO_WAVE);
    }

    updateWavesDistance();
    for (s32 i = 0; i < STRING_COUNT; i++) {
        if (strings[i].pagesLeft != String::UNUSED)
            updateStringWaves(i);
    }
    updateWavesBlink();
}

void enableBGFade()
{
    bgFadeEnabled = true;
}

bool shownFirstPage()
{
    return stateStep != 0;
}

void render()
{
    if (state >= STATE_FADE_IN_CHARS && state <= STATE_SWITCH_PAGE)
        renderChars();
}

static inline bool updateCooldown()     // true: it is over
{
    if (stateCooldown <= 0)
        return true;
    stateCooldown--;
    return false;
}

void update()
{
    switch (state) {
    case STATE_START:
        state = STATE_INIT;
        break;
    case STATE_INIT:
        if (Game::fader.fadedIn()) {
            SND::playBGM(BGM_ENDING, false);
            GXS_LoadOBJPltt(subOBJPalette, 0, sizeof(subOBJPalette));
            initScript();
            loadPage(0);
            fadeInChars();
            executionTimer = 0;
        }
        break;
    case STATE_FADE_IN_CHARS:
        if (fadeInChars())
            state = STATE_IDLE;
        updateCooldown();
        break;
    case STATE_IDLE:
        if (updateCooldown())
            startCharsFadeOut();
        break;
    case STATE_FADE_OUT_CHARS:
        if (stateStep == 0) {
            stateStep = 1;
        }
        else if (stateStep == 1 && currentPage >= pagesCount - 1) {
            SND::stopBGM(MUSIC_FADE_FRAMES);
            stateStep = 2;
        }
        if (fadeOutChars())
            state = STATE_SWITCH_PAGE;
        updateCooldown();
        break;
    case STATE_SWITCH_PAGE:
        if (updateCooldown() && switchPage())
            fadeInChars();
        break;
    case STATE_WAIT_FADE_TRIGGER:
        if (bgFadeEnabled)
            startBGFade();
        break;
    case STATE_FADE_IN_BG:
        bgFadeTimer++;
        if (bgFadeTimer >= BG_FADE_FRAMES) {
            G2S_BlendNone();
            state = STATE_END;
        }
        else {
            s32 alpha = bgFadeTimer * 16 / BG_FADE_FRAMES;
            G2S_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BACKDROP, alpha, 16 - alpha);
        }
        break;
    case STATE_END:
        break;
    }

    executionTimer++;
    if (state < STATE_WAIT_FADE_TRIGGER)
        updateChars();
}

void setup()
{
    GXS_LoadOBJ(subOBJ, 0, sizeof(subOBJ));
    GXS_LoadOBJPltt(subOBJPalette, 0, sizeof(subOBJPalette));

    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(GX_BGCNT(0, 0, 15, 0, 0));
    void* file = FS::loadExtFile(FILE_CREDITS_TILES);
    GXS_LoadBG0Char(file, 0, 0x6000);
    FS::unloadFile(file);
    FS::loadBGSubPalette(FILE_CREDITS_PALETTE, 0);
    file = FS::loadExtFile(FILE_CREDITS_MAP);
    GXS_LoadBG0Scr(file, 0, 0x800);
    FS::unloadFile(file);
    GXS_SetVisiblePlane(GX_PLANE_OBJ);

    G2_SetBG1Priority(2);
    G2_SetBG1Control(GX_BGCNT(0, GX_BGCNT_256_COLORS, 15, 0, 0));
    G2_SetBG1Offset(0, 0);
    file = FS::loadExtFile(FILE_MAIN_TILES);
    GX_LoadBG1Char(file, 0, 0x5000);
    FS::unloadFile(file);
    FS::loadBGPalette(FILE_MAIN_PALETTE, 0, false);
    file = FS::loadExtFile(FILE_MAIN_MAP);
    GX_LoadBG1Scr(file, 0, 0x800);
    FS::unloadFile(file);
    u32 planes = Game::visiblePlaneMain | GX_PLANE_BG1;
    GX_SetVisiblePlane(planes);
    Game::visiblePlaneMain = planes;

    // Only the backdrop's color.
    GXS_LoadBGPltt(subBGPalette, 0, sizeof(u16));
    GX_LoadBGPltt(mainBGPalette, 0, sizeof(u16));

    initScript();
    for (s32 i = 0; i < WAVE_COUNT; i++)
        waves[i].reset();
    for (s32 i = 0; i < CHAR_COUNT; i++)
        charsWavePaletteOffset[i] = 0;
    stateStep = 0;
    bgFadeEnabled = false;
}

void startBGFade()
{
    G2S_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BACKDROP, 0, 16);
    GXS_SetVisiblePlane(GX_PLANE_BG0);
    state = STATE_FADE_IN_BG;
    bgFadeTimer = 0;
}

bool fadeOutChars()
{
    s32 done = true;
    for (s32 i = 0; i < STRING_COUNT; i++) {
        if (strings[i].pagesLeft == String::ONE_PAGE)
            done &= fadeOutString(i);
    }
    return done;
}

bool fadeOutString(u32 stringID)
{
    const String& string = strings[stringID];
    bool done = true;
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
        s32 offset = charsFadeOffset[id];
        if (offset >= FADE_DISTANCE) {
            charsFadePaletteOffset[id] = PALETTES;
            continue;
        }
        if (offset <= 0) {
            // The closer to the center, the sooner it goes.
            offset += 5;
            if (offset > 0) {
                charsFadeOffset[id] = 1;
                charsFadeVelocity[id] = offset * 8;
            }
            else {
                charsFadeOffset[id] = offset;
            }
        }
        else {
            charsFadeOffset[id] += charsFadeVelocity[id];
            charsFadeVelocity[id] += 12;
            fadeChar(id);
        }
        done = false;
    }
    if (!done)
        applyFadeOffsetY(stringID, true);
    return done;
}

void startCharsFadeOut()
{
    s32 largest = 0;
    for (s32 i = 0; i < STRING_COUNT; i++) {
        if (strings[i].pagesLeft == String::ONE_PAGE) {
            s32 offset = startStringFadeOut(i);
            if (largest < offset)
                largest = offset;
        }
    }
    for (s32 i = 0; i < STRING_COUNT; i++) {
        if (strings[i].pagesLeft == String::ONE_PAGE)
            reduceFadeOffset(i, 224);
    }
    state = STATE_FADE_OUT_CHARS;
    stateCooldown = FADE_OUT_FRAMES;
}

void reduceFadeOffset(u32 stringID, s32 amount)
{
    const String& string = strings[stringID];
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++)
        charsFadeOffset[id] -= amount;
}

s32 startStringFadeOut(u32 stringID)
{
    const String& string = strings[stringID];
    s32 distanceY = string.positionY - CENTER_Y;
    if (distanceY < 0)
        distanceY = -distanceY;

    s32 largest = 0;
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
        s32 x = charsPositionX[id];
        if (x > CENTER_X)
            charsFadeOffset[id] = distanceY + (x - CENTER_X);
        else
            charsFadeOffset[id] = distanceY + (CENTER_X - x);
        if (charsFadeOffset[id] > largest)
            largest = charsFadeOffset[id];
        charsFadeVelocity[id] = 0;
        charsOffsetX[id] = 0;
        charsOffsetY[id] = 0;
        charsFadePaletteOffset[id] = 0;
    }
    return largest;
}

bool fadeInChars()
{
    s32 done = true;
    for (s32 i = 0; i < STRING_COUNT; i++) {
        if (strings[i].pagesLeft != String::UNUSED)
            done &= fadeInString(i);
    }
    return done;
}

bool fadeInString(u32 stringID)
{
    String& string = strings[stringID];
    string.fadeInTimer = (string.fadeInTimer + 1) & 63;
    bool done = true;
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
        s32 offset = charsFadeOffset[id];
        if (offset == 0) {
            charsFadePaletteOffset[id] = 0;
            continue;
        }

        done = false;
        s32 time = (charsFadeVelocity[id] + string.fadeInTimer) & 31;
        s32 step = 80 - ((FX_Cos(time << 11) + FX32(1)) >> 9);
        if (step < 16)
            step = 16;
        if (offset <= step) {
            charsFadeOffset[id] = 0;
            charsOffsetX[id] = 0;
            charsOffsetY[id] = 0;
            charsFadePaletteOffset[id] = 0;
        }
        else {
            charsFadeOffset[id] -= step;
            fadeChar(id);
        }
    }
    if (!done)
        applyFadeOffsetY(stringID, false);
    return done;
}

void fadeChar(u32 charID)
{
    s32 offset = charsFadeOffset[charID];
    charsOffsetX[charID] = offset * FX_Cos(charsFadeAngle[charID]) >> 12;
    charsOffsetY[charID] = offset * FX_Sin(charsFadeAngle[charID]) >> 12;
    if (offset >= FADE_DISTANCE)
        charsFadePaletteOffset[charID] = PALETTES;
    else
        charsFadePaletteOffset[charID] = offset >> 7 & 7;
}

void applyFadeOffsetY(u32 stringID, bool fadeOut)
{
    const String& string = strings[stringID];
    for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
        s32 offset = charsFadeOffset[id];
        if (offset <= 0 || (fadeOut && offset > FADE_DISTANCE))
            continue;
        s32 height = offset >> 6;
        if (height > 8)
            height = 8;
        s32 period = charsFadeOffsetY[id];
        s32 angle = (string.fadeInTimer % period << 16) / period;
        charsOffsetY[id] += (height * (FX_Cos(angle) + FX32(1)) >> 9) - height * 8;
    }
}

bool switchPage()
{
    currentPage++;
    if (currentPage >= pagesCount) {
        state = STATE_WAIT_FADE_TRIGGER;
        return false;
    }

    charCursor = 0;
    for (s32 i = 0; i < STRING_COUNT; i++) {
        String& string = strings[i];
        if (string.pagesLeft == String::ONE_PAGE) {
            stopWaves(i);
            string.pagesLeft = String::UNUSED;
        }
        else if (string.pagesLeft == String::TWO_PAGES) {
            charCursor = string.lastCharID + 1;
        }
    }
    loadPage(currentPage);
    return true;
}

void loadPage(u32 page)
{
    s32 entry = -1;
    for (s32 i = 0; i < scriptEntriesCount; i++) {
        if (page == script[i].page) {
            entry = i;
            break;
        }
    }
    if (entry == -1)
        return;

    s32 count = 0;
    for (s32 i = 0; i < STRING_COUNT; i++, entry++) {
        if (page != script[entry].page)
            break;
        count++;
        String& string = strings[i];
        if (string.pagesLeft == String::UNUSED) {
            string.positionY = script[entry].positionY;
            string.palette = script[entry].palette;
            string.firstCharID = charCursor;
            loadString(string.positionY, script[entry].string);
            string.lastCharID = charCursor - 1;
            string.fadeInTimer = 0;
        }
        string.pagesLeft = script[entry].twoPages ? String::TWO_PAGES : String::ONE_PAGE;
    }

    s32 duration = basePageDuration * (count + pageDurationFactor) >> 6;
    stateCooldown = duration - pageDurationOffset + FADE_IN_FRAMES;
    if (page == 0)
        stateCooldown = FIRST_PAGE_FRAMES;
    pageDurationOffset = duration;
    pageDurationFactor += count;
    state = STATE_FADE_IN_CHARS;
}

void loadString(u8 y, const u8* string)
{
    s32 x = 128 - ((s32)getStringWidth(string, STRING_LENGTH) >> 1);
    s32 distanceY = y - CENTER_Y;
    if (distanceY < 0)
        distanceY = -distanceY;

    for (s32 i = 0; i < STRING_LENGTH; i++) {
        u8 c = string[i];
        if (c >= Script::TERMINATOR)
            return;
        if (c != Script::SPACE) {
            if (charCursor >= CHAR_COUNT)
                return;
            charsPositionX[charCursor] = x - getCharOffsetX(c);
            charsPositionY[charCursor] = y;
            s32 charX = charsPositionX[charCursor];
            charsObjCharName[charCursor] = ((string[i] & 0xF) << 1) + ((string[i] & 0x70) << 2);
            chars[charCursor] = string[i];

            // The further from the center, the later it is there.
            if (charX > CENTER_X)
                charsOffsetX[charCursor] = ((distanceY + (charX - CENTER_X)) * 2 + 80) << 4;
            else
                charsOffsetX[charCursor] = ((distanceY + (CENTER_X - charX)) * 2 + 80) << 4;
            charsFadeOffset[charCursor] = charsOffsetX[charCursor];
            charsFadeVelocity[charCursor] = (Game::getRandom() & 0x7C) >> 2;
            charsFadeOffsetY[charCursor] = ((Game::getRandom() & 0x7C) >> 2) + 10;
            charsOffsetY[charCursor] = 0;
            charsWaveOffsetX[charCursor] = 0;
            charsWaveOffsetY[charCursor] = 0;
            for (s32 wave = 0; wave < WAVE_COUNT; wave++) {
                charsWaveOffset[wave][charCursor] = 0;
                charsWaveFactor[wave][charCursor] = 0;
            }
            charsFadeAngle[charCursor] =
                FX_Atan2Idx(charsPositionY[charCursor] - 96, charsPositionX[charCursor] - CENTER_X);
            charsFadePaletteOffset[charCursor] = PALETTES;
            charCursor++;
        }
        x += getCharWidth(string[i]);
    }
}

void renderChars()
{
    for (s32 i = 0; i < STRING_COUNT; i++) {
        const String& string = strings[i];
        if (string.pagesLeft == String::UNUSED)
            continue;
        for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
            charOamAttr.tile = charsObjCharName[id];
            s32 palette = string.palette;
            s32 paletteOffset = charsFadePaletteOffset[id] + (charsWavePaletteOffset[id] >> 2);
            if (paletteOffset >= PALETTES)
                paletteOffset = PALETTES;
            if (getCharBlink(id))
                palette = palette == ScriptEntry::RED ? ScriptEntry::BLUE : ScriptEntry::RED;
            OAM::drawSub(&charOamAttr, charsPositionX[id] + (charsOffsetX[id] >> 4) + (charsWaveOffsetX[id] >> 8),
                         charsPositionY[id] + (charsOffsetY[id] >> 4) + (charsWaveOffsetY[id] >> 8), OAM::NO_TRANSFORM,
                         paletteOffset + palette, 0, OAM::SETTINGS_NONE);
        }
    }
}

void initScript()
{
    charCursor = 0;
    currentPage = 0;
    stateCooldown = 0;
    state = STATE_START;
    for (s32 i = 0; i < STRING_COUNT; i++)
        strings[i].pagesLeft = String::UNUSED;

    scriptEntriesCount = 0;
    pagesCount = 0;
    for (s32 i = 0; i >= 0; i++) {
        scriptEntriesCount++;
        if (script[i].string == NULL) {
            pagesCount++;
            break;
        }
        if (script[i].page > pagesCount)
            pagesCount = script[i].page;
    }

    s32 frames = MUSIC_FRAMES - (pagesCount - 1) * (FADE_IN_FRAMES + FADE_OUT_FRAMES);
    basePageDuration = (frames << 6) / (scriptEntriesCount - 1);
    pageDurationOffset = 0;
    pageDurationFactor = 0;
}

u32 getStringWidth(const u8* string, s32 length)
{
    s32 width = 0;
    for (s32 i = 0; i < length; i++) {
        if (string[i] >= Script::TERMINATOR)
            break;
        width += getCharWidth(string[i]);
    }
    return width;
}

u8 getCharWidth(u8 c)
{
    if (c > Script::SPACE)
        return 0;
    if (c == Script::SPACE)
        return SPACE_WIDTH;
    return fontWidths[c];
}

u8 getCharOffsetX(u8 c)
{
    if (c < Script::SPACE)
        return fontOffsetsX[c];
    return 0;
}

}

}
