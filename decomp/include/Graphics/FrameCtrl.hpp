#pragma once

#include "Nitro/Fx.hpp"

// Where an animation is.
class FrameCtrl {
public:
    enum Type {                     // the top bits of settings
        LOOPING = 0,
        ONCE = 0x40000000           // stops at an end; every value but 0 does
    };
    enum {
        TYPE_MASK = 0xC0000000,
        LENGTH_MASK = 0x3FFFFFFF
    };

    u32 settings;                   // Type, and how many frames it has as fx32
    fx32 currentFrame;
    fx32 speed;                     // frames each frame, negative: backwards

    void update();
    void init(u16 frames, Type type, fx32 speed, u16 startFrame);
    u16 getFrameCount() const;
    void setAnimationType(Type type);
    bool finished() const;          // at the end it moves towards
    bool passing(s16 targetFrame) const;    // the next update gets to targetFrame or past it

    u16 getFrame() const { return currentFrame >> 12; }
    void setFrame(u16 frame) { currentFrame = frame << 12; }
    fx32 length() const { return settings & LENGTH_MASK; }
    bool looping() const { return (settings & TYPE_MASK) == LOOPING; }
};
CHECK_SIZEOF(FrameCtrl, 0xC);
