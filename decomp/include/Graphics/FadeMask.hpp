#pragma once

#include "Graphics/Model.hpp"

// The shapes the picture closes and opens through, as models with a hole.
class FadeMask {
public:
    enum Shape {
        CIRCLE,
        FADE_CIRCLE,
        BOWSER,
        MARIO,
        LUIGI,
        WARIO,
        YOSHI,
        STAR,
        SLIDE_DOWN,                 // these two have no hole: they come down or up
        SLIDE_UP,
        SHAPE_COUNT
    };

    enum Mode {                     // where the hole is
        MODE_PLAYER = 0,            // around the first player
        MODE_CENTER = 1,
        MODE_ENDING = 2,            // around Bowser Jr. in the ending
        MODE_PLAYER_ON_SCREEN = 3,  // around the first player, by its place on the screen
        MODE_PLAYER_ON_SCREEN_2 = 4 // 48 pixels further up
    };

    Model models[SHAPE_COUNT];

    FadeMask();
    virtual ~FadeMask();

    bool loadModels();
    void updateTransition(Shape shape, VecFx32* scale, u16 diffuse, s32 alpha, Mode mode);
    static bool loadMaskModelFile();
    bool loadMaskModels();
    bool update(Shape shape, VecFx32* scale, u16 diffuse, s32 alpha, Mode mode);        // draws it
    static u8 getCharacterFadeMaskID(u8 character);

    static const u32 modelIDs[SHAPE_COUNT];
    static const u8 characterFadeMaskIDs[2];    // Shape, by Character
};
CHECK_SIZEOF(FadeMask, 0x5A4);
