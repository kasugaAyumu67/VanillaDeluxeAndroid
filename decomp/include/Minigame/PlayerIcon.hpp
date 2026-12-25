#pragma once

#include "Minigame/TouchSprite.hpp"

namespace Minigame {

// A player's plate with the face and the name.
class PlayerPlate : public SlidingSprite {
public:
    u16 picture;                        // MenuSprite
    u8 player;
    u8 screen;                          // Screen, or 2 for both
    bool blinking;
    u8 blinkTimer;

    PlayerPlate();
    virtual ~PlayerPlate();
    virtual void draw();

    void setup(s32 player, s16 x, s16 y, s32 screen);       // also draws the name into the sprites' tiles
    void markLocalPlayer();             // blinks if that is this console's
};
CHECK_SIZEOF(PlayerPlate, 0x48);

// On the lower screen, while the players gather.
class PlayerIcon : public PlayerPlate {
public:
    PlayerIcon();
    virtual ~PlayerIcon();

    void setup(s32 player);
    void join();                        // slides to its place among the players there are, with its name
};
CHECK_SIZEOF(PlayerIcon, 0x48);

// With the place and the points in the match so far.
class ScorePlate : public PlayerPlate {
public:
    s32 points;
    u8 showScore;                       // 0 or not
    u8 place;                           // 0 is the first

    ScorePlate();
    virtual ~ScorePlate();
    virtual void draw();

    void setup(s32 player, s32 screen, u8 showScore);       // in the order of the places
};
CHECK_SIZEOF(ScorePlate, 0x50);

}
