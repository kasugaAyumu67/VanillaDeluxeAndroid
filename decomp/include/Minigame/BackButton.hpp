#pragma once

#include "Minigame/TouchSprite.hpp"

namespace Minigame {

// At the bottom of most menus. It comes up from below when it is shown and goes there when it isn't.
class BackButton : public SlidingSprite {
public:
    Vec2 hiddenPosition;
    Vec2 shownPosition;
    s32 shown;
    u16 picture;                        // MenuSprite

    BackButton();
    virtual ~BackButton();
    virtual void update();
    virtual void draw();

    void setup(s16 x, s16 y, u8 enabled, bool shown);       // enabled: false for the gray one
    bool isPressed(s32 console);        // with its sound; it can be pressed only once
    void slide(bool shown);
};
CHECK_SIZEOF(BackButton, 0x60);

// "START Options" at the top of the screen, comes down from above.
class StartOptionsSign : public SlidingSprite {
public:
    Vec2 shownPosition;
    s32 shown;
    u16 picture;                        // MenuSprite
    u8 visible;                         // 0 or not

    StartOptionsSign();
    virtual ~StartOptionsSign();
    virtual void update();
    virtual void draw();

    void setup(s16 x, s16 y, u8 visible, bool shown);
    void slideIn();
};
CHECK_SIZEOF(StartOptionsSign, 0x54);

}
