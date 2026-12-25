#pragma once

#include "Math/Vec.hpp"

// Turns the coins and question blocks among a stage's tiles, and lets the bricks shine. Those that are objects look at the
// same frames.
class AnimatedTiles {
public:
    enum { FRAME_COUNT = 4 };

    AnimatedTiles();
    virtual ~AnimatedTiles();
    static bool update();           // every frame

    static u8 coinFrame;
    static u8 brickFrame;
    static u8 brickTimer;           // until the next one
    static u8 coinTimer;            // counts up, through two turns
    static u8 questionBlockTimer;
    static u8 questionBlockFrame;
    static Vec3s coinRotation;      // for those that are drawn as models
    static Vec3s questionBlockRotation;
    static const u8 brickDurations[FRAME_COUNT];
    static const u8 questionBlockDurations[FRAME_COUNT];
};
CHECK_SIZEOF(AnimatedTiles, 4);
