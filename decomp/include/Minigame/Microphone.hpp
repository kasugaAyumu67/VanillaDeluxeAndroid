#pragma once

#include "Nitro/Mic.hpp"

// ov127: the microphone, for the games with balloons to blow at.
namespace Minigame {
namespace Microphone {

enum Measurement {                      // bits
    MEASURE_PEAK_INDEX = 1,             // which of the new samples was the loudest; needs the other too
    MEASURE_PEAK = 2
};

enum { MAX_GAIN = 3 };                  // PM_SetAmpGain

struct Setup {
    void* buffer;                       // for the recording, which goes around in it: a multiple of 32, at a multiple of 32
    u32 bufferSize;                     // bytes
    void* samples;                      // update() copies the new ones here
    u16 maxSamples;                     // at most so many each time
    MICSamplingType type;
    u32 frequency;                      // samples per second
    u32 measurements;                   // Measurement
};
CHECK_SIZEOF(Setup, 0x1C);

void init();
void setup(const Setup* setup);
MICResult start();                      // recording
void stop();
void setGain(u32 gain);
u16 update();                           // every frame: how many new samples there are
const MICAutoParam* getParam();         // NULL before setup()

}
}
