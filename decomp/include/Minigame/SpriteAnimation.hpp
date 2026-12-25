#pragma once

#include "Math/Vec.hpp"
#include "Minigame/Picture.hpp"

namespace Minigame {

// Several pictures one after the other.
class SpriteAnimation {
public:
    struct Frame {
        GXOamAttr* picture;             // NULL: nothing
        s32 duration;                   // in vertical blanks
        s32 unk8;                       // nobody reads it
    };

    struct Data {
        const Frame* frames;
        s32 frameCount;
    };

    enum { FOREVER = 0 };               // for loops
    enum { BOTH_SCREENS = 2 };          // for screen: as if they were one below the other

    const Frame* frames;
    GXOamAttr* picture;                 // the present one
    Vec2 scale;                         // like drawPicture()'s
    s32 frameCount;
    s32 frame;
    s32 duration;
    s32 timer;
    s32 screenGap;                      // pixels between the screens, for BOTH_SCREENS
    u16 rotation;
    s8 palette;                         // or OWN_PALETTE
    s8 priority;                        // or OWN_PRIORITY
    u8 loops;                           // how often it still runs
    bool playing;
    bool visible;
    bool doubleSize;                    // when it is scaled or turned: the sprites' boxes are twice as large
    s32 screen;

    SpriteAnimation();
    virtual ~SpriteAnimation();

    bool start(const Data* data, s32 screen, u8 loops, bool playing, bool visible);
    void update();
    void draw(s32 x, s32 y);
    bool setFrame(s32 frame);           // false: it doesn't have that many
    void restart();
};
CHECK_SIZEOF(SpriteAnimation, 0x38);

}
