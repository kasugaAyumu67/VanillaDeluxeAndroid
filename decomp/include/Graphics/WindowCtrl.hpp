#pragma once

#include "Types.hpp"

// The windows of the title screen's main screen.
class WindowCtrl {
public:
    enum Mode {
        OFF,
        COVER_BOTTOM                // the 3D picture stays out of the lowest 32 lines
    };

    bool dirty;
    u8 mode;                        // Mode
    u8 lastMode;

    void attach();                  // from now on updated every frame
    void update();
    void setMode(u8 mode);          // Mode
    void detach();
};
CHECK_SIZEOF(WindowCtrl, 3);
