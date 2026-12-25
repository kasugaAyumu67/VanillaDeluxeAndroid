#pragma once

#include "Types.hpp"

namespace End {

enum { WAVE_COUNT = 4 };

// What a touch does to the credits: a circle grows from there and pushes each letter away, once. The letter that was
// touched blinks and chooses the sound.
class Wave {
public:
    enum { NO_CHAR = -1, CHAR_WORDS = 4 };

    s32 affectDistance;             // pixels: the circle's radius
    s32 affectDistanceSq;
    s32 charAcceleration;           // less and less with the radius
    u32 active;
    u32 originX;
    u32 originY;
    s32 charID;                     // that was touched
    s32 blinkTimer;
    u32 affectedChars[CHAR_WORDS];  // bits: the ones the circle has reached

    Wave();
    ~Wave();

    void init(u32 x, u32 y);
    void reset();
    bool isActive();
    bool isInactive();

    void affectChar(s32 id);
    bool charAffected(s32 id);
    void unaffectString(u32 stringID);      // its letters stay where they are: they count as reached

    s32 updateChar(u32 x, u32 y, s32 id, u32 waveID);       // returns how fast the letter goes away
    void updateDistance();
    void updateBlink();
    bool getBlink(s32 id);

    s32 getSFXID();
    s32 getCharID(u32 x, u32 y);                            // the letter closest to the point, or NO_CHAR
    static void playSFX(u32 x, u32 y, s32 sfxID);

    static const s32 standardSFXIDs[26];
    static const s32 diacriticsSFXIDs[22];
    static const s32 symbolsSFXIDs[7];
};
CHECK_SIZEOF(Wave, 0x30);

extern Wave waves[WAVE_COUNT];

}
