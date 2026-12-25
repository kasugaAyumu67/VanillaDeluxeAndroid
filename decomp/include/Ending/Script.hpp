#pragma once

#include "Types.hpp"

namespace End {

// The text of the credits.
namespace Script {

enum Char {                         // the letters' numbers in the font
    UPPER_A = 0,
    UPPER_Z = 0x19,
    LOWER_A = 0x1A,
    LOWER_Z = 0x33,
    UPPER_A_GRAVE = 0x34,           // those with a mark, in the order of Latin-1: AAAA C EEEE IIII N OOOO UUUU
    UPPER_U_UMLAUT = 0x49,
    SHARP_S = 0x4A,
    LOWER_A_GRAVE = 0x4B,           // the same small
    LOWER_U_UMLAUT = 0x60,
    PERIOD = 0x61,
    HYPHEN = 0x64,
    AMPERSAND = 0x66,
    APOSTROPHE = 0x67,
    SPACE = 0x68,
    TERMINATOR = 0x69
};

}

struct ScriptEntry {
    enum Palette { RED = 0, BLUE = 8 };

    const u8* string;               // Script::Char, NULL at the end
    u8 page;
    u8 positionY;
    u8 palette;                     // Palette
    bool twoPages;                  // it stays for the next one
};
CHECK_SIZEOF(ScriptEntry, 8);

extern const ScriptEntry script[115];

}
