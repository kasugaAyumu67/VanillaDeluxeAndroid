#pragma once

#include "Graphics/UI.hpp"
#include "System/App.hpp"
#include "System/Touch.hpp"
#include "Title/TitleScene.hpp"

// Questions in the file select: Yes and No are where Copy and Erase were, further to the middle, and the layout still
// has those boxes in front of theirs.
#define TITLE_YES_LEFT 40
#define TITLE_YES_RIGHT 120
#define TITLE_NO_LEFT 136

inline s32 TitleScene::getTouchedAnswer()
{
    switch (UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0])) {
    case TOUCH_COPY:
        if (Touch::playerX[0] >= TITLE_YES_LEFT)
            return ANSWER_YES;
        break;
    case TOUCH_ERASE:
        if (Touch::playerX[0] <= TITLE_YES_RIGHT)
            return ANSWER_YES;
        if (Touch::playerX[0] >= TITLE_NO_LEFT)
            return ANSWER_NO;
        break;
    case TOUCH_YES:
        return ANSWER_YES;
    case TOUCH_NO:
        return ANSWER_NO;
    }
    return ANSWER_NONE;
}

// Nothing may stop the program while it writes a file.
static inline void beginWriting()
{
    App::sleepControl |= App::WRITING_SAVE;
    Scene::softResetEnabled = false;
}

static inline void endWriting()
{
    App::sleepControl &= ~App::WRITING_SAVE;
    Scene::softResetEnabled = true;
}
