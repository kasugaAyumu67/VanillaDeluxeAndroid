#pragma once

#include "Graphics/FadeMask.hpp"
#include "Nitro/Gx.hpp"

// Darkens or brightens both screens between two scenes.
class Fader {
public:
    enum FadingType {
        FADE_ONLY,
        STATIC_MASK,                // black borders, by the hardware's windows
        FADE_MASK
    };

    enum StaticMaskFlag {
        MASK_CLOSED = 1,            // the picture is dark at the start
        MASK_OPEN = 8
    };

    enum StaticMask {               // the shapes of STATIC_MASK
        RECTANGLE,
        RHOMBUS,
        ELLIPSE
    };

    enum State {                    // of each player's screens, bits
        FADING_IN = 1,              // cleared at the end
        STARTED_IN = 2,
        START_IN = 4,
        FADING_OUT = 8,
        STARTED_OUT = 0x10,
        START_OUT = 0x20,
        FADED_OUT = 0x40
    };

    enum Target {                   // the screens a player's fade covers, bits
        MAIN_SCREEN = 1,
        SUB_SCREEN = 2
    };

    FadeMask mask;
    s32 targetBrightness;           // 16 for white, -16 for black
    u32 fadingMode;                 // FadeMask::Mode
    fx32 brightnessFactor[2];
    fx32 brightnessIncrement[2];
    u8 fadingTarget[2];
    u8 fadingState[2];
    u8 fadeMaskShape[2];            // FadeMask::Shape, StaticMask
    u8 fadingType;                  // FadingType
    u8 enableDelay;                 // frames until the picture is shown behind the mask
    u8 unk5C4;
    bool fadingStopped;

    Fader();

    void setupSceneFading(FadingType type, bool fadeBright, bool staticBlend);
    void prepareFadeOut();
    void prepareFadeIn();
    void enableMainScreenFading();
    void disableMainScreenFading();
    void enableSubScreenFading();
    void disableSubScreenFading();

    bool fadeOut(s32 frames);       // for as long as it isn't done, every frame
    bool updateFadeOut(s32 frames, s32 playerID);
    bool updateFadeIn(s32 frames, s32 playerID);
    bool fadedOut();                // one of the players' screens is dark
    bool fadedIn();

    void update();                  // every frame
    void updateStaticMask(s32 playerID);
    void setupStaticMask(u32 flags, s32 playerID);

    // The player's screens change or are dark.
    bool isFading(s32 playerID) const { return (fadingState[playerID] & (FADING_IN | FADING_OUT | FADED_OUT)) != 0; }

    // Both screens stay dark until something fades them in.
    void setDark()
    {
        brightnessFactor[0] = FX32(1);
        brightnessFactor[1] = FX32(1);
    }

    static void hBlankIrqHandler();
    static void restoreAlphaBlending()
    {
        G2_SetBlendAlpha(alphaBlendingPlane1, alphaBlendingPlane2, alphaBlendingEVA, alphaBlendingEVB);
    }

    static u32 fadeFrames;          // instead of the length asked for
    static u8 activeFadeMasks;      // bits of the players whose picture is behind a mask
    static u32 alphaBlendingPlane1; // what to set once a fade is over
    static u32 alphaBlendingPlane2;
    static u32 alphaBlendingEVA;
    static u32 alphaBlendingEVB;
    static u8 staticMask[GX_LCD_HEIGHT];        // for each line how wide its black borders are
    static const fx32 staticCircleBounds[GX_LCD_HEIGHT];
};
CHECK_SIZEOF(Fader, 0x5C8);
