#pragma once

#include "Nitro/Gx.hpp"

// A boss that is beaten flashes white: its models are drawn with a fog that is equally dense everywhere.
class BossFlash {
public:
    enum Step {
        OFF,
        BRIGHTENS,
        DARKENS,
        TURNS_WHITE                 // and stays so
    };

    enum { TABLE_WORDS = 8 };

    static void setDensity(u32* table, u8 density)
    {
        for (s32 i = 0; i < TABLE_WORDS; i++)
            table[i] = density | (density << 24 | density << 16 | density << 8);
        G3X_SetFogTable(table);
    }

    static void setup() { G3X_SetFog(true, false, 2, 0x1800); }
    static void setWhite() { G3X_SetFogColor(GX_RGB(31, 31, 31), 31); }
};
