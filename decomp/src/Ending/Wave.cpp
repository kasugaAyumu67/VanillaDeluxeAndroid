// ov008
#include "Ending/Wave.hpp"
#include "Ending/Script.hpp"
#include "Ending/SubScreen.hpp"
#include "Sound/SND.hpp"

enum { SFX_NO_CHAR = 0x148, SFX_SHARP_S = 0x14D };

#define MAX_DISTANCE 256
#define DISTANCE_STEP 2                 // each frame
#define FLASH_FRAMES 24
#define BLINK_FRAMES 66
#define BLINK_PERIOD 12
#define TOUCH_DISTANCE_SQ 64            // 8 pixels

namespace End {

const s32 Wave::symbolsSFXIDs[7] = { 0x15B, 0x15E, 0x16A, 0x163, 0x167, 0x177, 0x178 };

const s32 Wave::diacriticsSFXIDs[22] = {
    0x36, 0x37, 0x3B, 0x3C, 0x3D, 0x77, 0xF6, 0xFC, 0xFF, 0x10A, 0x101,
    0x102, 0x104, 0x109, 0x10D, 0x10E, 0x10F, 0x110, 0x170, 0x174, 0x13A, 0x13E
};

const s32 Wave::standardSFXIDs[26] = {
    0x34, 0x35, 0x39, 0x6E, 0x6F, 0x70, 0xF5, 0xFA, 0x128, 0x103, 0x123, 0x10B, 0x166,
    0x14F, 0x149, 0x152, 0x153, 0x168, 0x16C, 0x171, 0x172, 0x17B, 0x17C, 0x1A9, 0x1AB, 0x1AD
};

Wave waves[WAVE_COUNT];

void Wave::playSFX(u32 x, u32 y, s32 sfxID)
{
    Vec3 position(x, y, SFX_SCREEN_POSITION);
    SND::playSFX(sfxID, &position);
}

s32 Wave::getSFXID()
{
    if (charID < 0)
        return SFX_NO_CHAR;

    u8 c = SubScreen::chars[charID];
    if (c >= Script::UPPER_A && c <= Script::UPPER_Z)
        return standardSFXIDs[(u8)(c - Script::UPPER_A)];
    if (c >= Script::LOWER_A && c <= Script::LOWER_Z)
        return standardSFXIDs[(u8)(c - Script::LOWER_A)];
    if (c >= Script::UPPER_A_GRAVE && c <= Script::UPPER_U_UMLAUT)
        return diacriticsSFXIDs[(u8)(c - Script::UPPER_A_GRAVE)];
    if (c >= Script::LOWER_A_GRAVE && c <= Script::LOWER_U_UMLAUT)
        return diacriticsSFXIDs[(u8)(c - Script::LOWER_A_GRAVE)];
    if (c == Script::SHARP_S)
        return SFX_SHARP_S;
    if (c >= Script::PERIOD && c <= Script::APOSTROPHE)
        return symbolsSFXIDs[(u8)(c - Script::PERIOD)];
    return SFX_NO_CHAR;
}

s32 Wave::getCharID(u32 x, u32 y)
{
    s32 closest = NO_CHAR;
    s32 closestDistanceSq = TOUCH_DISTANCE_SQ;
    for (s32 i = 0; i < SubScreen::STRING_COUNT; i++) {
        const SubScreen::String& string = SubScreen::strings[i];
        if (string.pagesLeft == SubScreen::String::UNUSED)
            continue;
        for (s32 id = string.firstCharID; id <= string.lastCharID; id++) {
            if (SubScreen::charsOffsetX[id] != 0 || SubScreen::charsOffsetY[id] != 0)
                continue;
            s32 distanceY = SubScreen::charsPositionY[id] + 8 - y;
            s32 distanceX = SubScreen::charsPositionX[id] + 8 - x;
            s32 distanceSq = distanceX * distanceX + distanceY * distanceY;
            if (distanceSq < closestDistanceSq) {
                closestDistanceSq = distanceSq;
                closest = id;
            }
        }
    }
    return closest;
}

void Wave::affectChar(s32 id)
{
    affectedChars[id >> 5 & (CHAR_WORDS - 1)] |= 1 << (id & 31);
}

s32 Wave::updateChar(u32 x, u32 y, s32 id, u32 waveID)
{
    s32 distanceY = y - originY;
    s32 distanceX = x - originX;
    s32 distanceSq = distanceX * distanceX + distanceY * distanceY;
    if (affectDistanceSq < distanceSq)
        return 0;

    affectChar(id);
    if (SubScreen::charsOffsetX[id] != 0 || SubScreen::charsOffsetY[id] != 0)
        return 0;

    SubScreen::charsWavePaletteOffset[id] = FLASH_FRAMES;
    if (distanceSq == 0)
        return 0;
    SubScreen::charsWaveAngle[waveID][id] = FX_Atan2Idx(distanceY, distanceX);
    return charAcceleration;
}

bool Wave::charAffected(s32 id)
{
    return (affectedChars[id >> 5 & (CHAR_WORDS - 1)] & 1 << (id & 31)) != 0;
}

void Wave::init(u32 x, u32 y)
{
    reset();
    active = true;
    originX = x;
    originY = y;
    affectDistance = 0;
    affectDistanceSq = 0;
    charAcceleration = 0;
    charID = getCharID(x, y);
    if (charID >= 0)
        blinkTimer = BLINK_FRAMES;
    playSFX(x, y, getSFXID());
}

bool Wave::isActive()
{
    return active == true;
}

bool Wave::isInactive()
{
    return active == false;
}

bool Wave::getBlink(s32 id)
{
    if (active != true || charID != id)
        return false;
    s32 timer = blinkTimer;
    while (timer > BLINK_PERIOD)
        timer -= BLINK_PERIOD;
    return timer > BLINK_PERIOD / 2;
}

void Wave::updateBlink()
{
    if (active == true && charID != NO_CHAR && blinkTimer > 0)
        blinkTimer--;
}

void Wave::updateDistance()
{
    if (active != true)
        return;
    affectDistance += DISTANCE_STEP;
    if (affectDistance >= MAX_DISTANCE) {
        reset();
        return;
    }
    affectDistanceSq = affectDistance * affectDistance;
    charAcceleration = (MAX_DISTANCE - affectDistance) * 3;
}

void Wave::unaffectString(u32 stringID)
{
    const SubScreen::String& string = SubScreen::strings[stringID];
    s32 id = string.firstCharID;
    s32 bit = id & 31;
    s32 word = id >> 5 & (CHAR_WORDS - 1);
    for (; id <= string.lastCharID; id++) {
        affectedChars[word] |= 1 << bit;
        if (++bit >= 32) {
            bit = 0;
            word++;
        }
    }
}

void Wave::reset()
{
    affectDistance = 8;
    active = false;
    for (s32 i = 0; i < CHAR_WORDS; i++)
        affectedChars[i] = 0;
    charID = NO_CHAR;
}

Wave::~Wave()
{
}

Wave::Wave()
{
}

}
