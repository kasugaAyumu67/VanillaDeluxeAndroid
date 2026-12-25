#pragma once

// The PC build's file select has two rows more than the DS's, for the minigames and Mario vs. Luigi (on the DS those are in a menu
// before it), and shows who plays beside the selected file. The game draws each row where the DS has it, or as sprites of the upper
// screen, which isn't shown then; the program puts them all at their places (pc/screen/files.cpp).
#include "PC/View.hpp"
#include "Title/TitleScene.hpp"

enum PCFileSelection {                      // more of TitleScene::FileSelection
    PC_SELECT_MINIGAMES = TitleScene::SELECT_ERASE + 1,
    PC_SELECT_MARIO_VS_LUIGI
};

inline bool PC_hasTitleRows() { return PC_value(PC_HUD_PIECES) != 0; }
bool PC_isModeSelected(const TitleScene& scene);        // one of the two rows (not inline: the switches after it stay as they are)

s32 PC_touchedTitleRow();                   // PCFileTouch, -1: none of them
void PC_changeCharacter(s32 way);        // 1: the next one, -1: the one before
// How far a row is out to the right while all of them come or leave.
s32 PC_rowDistance(const TitleScene& scene, s32 row);
s32 PC_rowFrames();                         // of all that
void PC_drawTitleRows(const TitleScene& scene);
void PC_forgetTitleRows();                  // they are loaded again before they are drawn next
