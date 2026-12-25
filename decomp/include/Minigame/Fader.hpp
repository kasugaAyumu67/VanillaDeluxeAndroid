#pragma once

#include "Nitro/Fx.hpp"

namespace Minigame {

// Darkens or brightens both screens between two scenes.
class FaderBase {
public:
    virtual ~FaderBase();
    virtual void update() = 0;                          // every frame
    virtual bool fadeIn(s32 frames, s32 unused) = 0;    // true when that is done already
    virtual bool fadeOut(s32 frames, s32 unused) = 0;
    virtual bool isFadedIn() = 0;
    virtual bool isFadedOut() = 0;
    virtual bool isFading() = 0;
    virtual void setFadedOut() = 0;
    virtual void setFadedIn() = 0;
};

// To black, by the screens' brightness.
class BlackFader : public FaderBase {
public:
    fx32 darkness;                      // 0 to 1
    fx32 step;                          // added every frame

    BlackFader() : darkness(FX32(1)), step(0) {}
    virtual ~BlackFader();
    virtual void update();
    virtual bool fadeIn(s32 frames, s32 unused);
    virtual bool fadeOut(s32 frames, s32 unused);
    virtual bool isFadedIn();
    virtual bool isFadedOut();
    virtual bool isFading();
    virtual void setFadedOut();
    virtual void setFadedIn();

    bool advance();                     // true once it is over
};

// By the hardware's color effects.
class ColorFader : public BlackFader {
public:
    u16 color;                          // 0: to black, otherwise to white

    ColorFader() : color(0) {}
    virtual ~ColorFader();
    virtual void update();
};
CHECK_SIZEOF(ColorFader, 0x10);

extern const u16 blackBackdrop;         // the first color of the palettes

}
