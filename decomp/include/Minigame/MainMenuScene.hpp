#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/ListMenuScene.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/TouchSprite.hpp"

namespace Minigame {

class MainMenuButton : public SlidingSprite {
public:
    enum Index { VS_BATTLE, SINGLE_PLAYER };

    s32 picture;                        // MenuSprite

    MainMenuButton();
    virtual ~MainMenuButton();
    virtual void draw();

    void setup(s32 index);
    bool isPressed();
};
CHECK_SIZEOF(MainMenuButton, 0x44);

// "Tap to Select" on the upper screen, with an arrow on each side that moves up and down.
class TapToSelect : public SlidingSprite {
public:
    s32 stepTimer;
    s32 movingUp;
    s32 visible;
    s32 arrowOffset;                    // 0 to 8

    TapToSelect();
    virtual ~TapToSelect();
    virtual void draw();

    void setup();
};
CHECK_SIZEOF(TapToSelect, 0x50);

// Vs. Battle or 1 Player: the first scene when the game itself starts the minigames.
class MainMenuScene : public Scene {
public:
    enum Step { FADE_IN, BUTTONS_COMING, READY };

    BackButton backButton;              // to the game's title screen
    MainMenuButton vsButton;
    MainMenuButton singleButton;
    TapToSelect hint;
    u8 step;                            // Step

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MainMenuScene();
};
CHECK_SIZEOF(MainMenuScene, 0x1A0);

Object* createMainMenuScene();
extern ObjectProfile mainMenuSceneProfile;

// The same for the developers. Nothing leads here.
class DebugMenuScene : public ListMenuScene {
public:
    enum Item {
        SINGLE_PLAYER_MODE,
        MULTIBOOT_PARENT,
        PARENT,
        CHILD,
        FAKE_CHILD,                     // plays without other consoles
        ITEM_COUNT
    };

    virtual ~DebugMenuScene();
    virtual void initItems();
    virtual const char* getItemName(s32 index);
    virtual void select(s32 index);
};
CHECK_SIZEOF(DebugMenuScene, 0x7C);

Object* createDebugMenuScene();
extern ObjectProfile debugMenuSceneProfile;

}
