#pragma once

#include "System/SoftReset.hpp"

namespace Minigame {

// Leaves the sound as the main program expects it.
class SoftResetListener : public SoftReset::Listener {
public:
    SoftResetListener();
    virtual ~SoftResetListener();
    virtual void onReset();
};

extern SoftResetListener softResetListener;

}
