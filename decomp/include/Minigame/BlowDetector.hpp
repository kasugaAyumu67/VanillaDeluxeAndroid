#pragma once

#include "Nitro/Mic.hpp"

// ov127: tells from the microphone's last samples whether someone blows at it. Wind is loud and its waves are long, but not
// all of the same length as with a voice.
namespace Minigame {
namespace BlowDetector {

enum Strictness {
    LOOSE,                              // also quiet blowing, and one frame sooner
    NORMAL,                             // from the start
    STRICT
};

void setup();                           // for the recording of Microphone::setup(); it is on then
void turnOn();
void turnOff();
BOOL isOn();
void setStrictness(u8 strictness);
u8 detect();                            // every frame: how strong it is; 0 for no blowing, 255 at most

}
}
