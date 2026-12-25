#pragma once

#include "Nitro/Gx.hpp"

// The options on the lower screen, in a stage and on the world map: how it sounds and which buttons do what. What the
// lower screen shows otherwise slides away for them and comes back afterwards.
namespace OptionsMenu {

enum Step {                         // a function for each; the pages of the lower screen have the same numbers
    CLOSED,
    HUD_LEAVES,                     // slideHUDOut()
    LOADING,                        // load()
    MENU_COMES,                     // slideIn()
    CHOOSING,                       // update()
    OK_GOES_DOWN,                   // pressOK()
    OK_COMES_UP,                    // releaseOK()
    WAITING,                        // wait()
    MENU_LEAVES,                    // slideOut()
    RESTORING,                      // restoreStage(), restoreMap()
    HUD_COMES,                      // slideHUDIn()
    STEP_COUNT
};

enum Row { ROW_SOUND, ROW_CONTROLS, ROW_OK };

extern u8 step;                     // Step
extern u8 slideTimer;
extern u8 row;                      // Row
extern s8 okTimer;
extern s32 hudX;                    // pixels: how far to the left the rest of the lower screen is
extern s32 menuX;                   // pixels to the right of its place
extern s32 controlsX;               // more of it for the second row
extern s32 okDepth;                 // while the button goes down, to the right and down
extern s32 okY;                     // from its place, down
extern u32 soundMode;               // OptionSave::Sound
extern u32 controls;                // OptionSave::Controls

// The title screen's options look the same.
extern GXOamAttr soundLabelPicture[];
extern GXOamAttr soundPanelPicture[];
extern GXOamAttr controlsLabelPicture[];
extern GXOamAttr controlsPanelPicture[];
extern GXOamAttr buttonsPicture[];
extern GXOamAttr okPicture[];
extern GXOamAttr leftArrowPicture[];
extern GXOamAttr rightArrowPicture[];
extern GXOamAttr surroundPicture[];
extern GXOamAttr headphonesPicture[];
extern GXOamAttr stereoPicture[];
extern GXOamAttr dashPicture[];
extern GXOamAttr jumpPicture[];
extern GXOamAttr groupXPicture[];       // what is behind the two buttons for jumping and the two for running
extern GXOamAttr groupBPicture[];

void render();
void restoreMap();
void restoreStage();
void load();
void slideHUDIn();
void slideOut();
void wait();
void releaseOK();
void pressOK();
void update();
void slideIn();
void slideHUDOut();
void open();

}
