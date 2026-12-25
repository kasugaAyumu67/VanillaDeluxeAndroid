#pragma once

#include "Types.hpp"

// Back to the first menu when L, R, Start and Select are held, in the minigames' program.
namespace SoftReset {

class Listener {
public:
    Listener();
    virtual ~Listener();
    virtual void onReset();
};

extern u8 requested;                // the scene that runs ends
extern Listener* listener;
extern u8 disabled;                 // until the first scene has ended
extern u8 waitRelease;              // the buttons have to be let go first

void update();
void finish();                      // the scene is gone

}
