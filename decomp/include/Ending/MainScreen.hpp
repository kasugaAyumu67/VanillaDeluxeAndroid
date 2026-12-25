#pragma once

#include "Graphics/TextBox.hpp"

namespace End {

// What the upper screen asks when the pictures are over: whether to save, and whether to go to the title without it.
namespace MainScreen {

enum State {
    STATE_NONE,
    STATE_INIT,
    STATE_FADE_IN = 4,
    STATE_SAVE_REQUEST,
    STATE_EXIT_REQUEST,
    STATE_SAVE,
    STATE_EXIT,
    STATE_END
};

enum Selection { SELECTION_YES, SELECTION_NO };

void setup();
void update();
void render();
void destroy();

void setSaveRequest();
void setExitRequest();
void setSave();
void setExit();
void setStoryCompleted();           // begins it

void loadText(u32 stringIndex, bool dialogBox);

extern TextBox textbox;
extern void* bmg;
extern u8 state;                    // State
extern u8 dialogSelection;          // Selection
extern s32 dialogTimer;
extern s32 brightnessTimer;

}

}
