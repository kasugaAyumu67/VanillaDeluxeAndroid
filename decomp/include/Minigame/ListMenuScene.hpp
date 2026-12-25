#pragma once

#include "Minigame/Scene.hpp"

namespace Minigame {

// The developers' menus: a list of names, the same on both screens. Up and down, A, or the stylus.
class ListMenuScene : public Scene {
public:
    s32 enabled;                        // for the stylus
    s32 itemCount;
    s32 selected;
    s16 upTimer;                        // the selection moves on while the key is held, faster and faster
    s16 downTimer;
    s16 upDelay;                        // frames to the next one
    s16 upRepeats;
    s16 downDelay;
    s16 downRepeats;

    virtual bool preCreate();
    virtual bool preUpdate();
    virtual ~ListMenuScene() {}
    virtual void initItems() = 0;                       // sets itemCount
    virtual const char* getItemName(s32 index) = 0;
    virtual void select(s32 index) = 0;

    void drawItems();
    void updateSelection();
    bool isMovingDown();
    bool isMovingUp();
    void updateChoice();
};
CHECK_SIZEOF(ListMenuScene, 0x7C);

}
