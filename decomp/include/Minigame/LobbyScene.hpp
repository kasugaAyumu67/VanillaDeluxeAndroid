#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/TouchSprite.hpp"

namespace Minigame {

// A group that was found, with the name of its parent.
class ParentButton : public SlidingSprite {
public:
    u16 index;
    u16 picture;                        // MenuSprite

    ParentButton();
    virtual ~ParentButton();
    virtual void draw();

    void setup(s32 index);
    void slide(s32 count, s32 place);   // among count of them; place count: out of the screen. place < 0: its own index
    void hide();
};
CHECK_SIZEOF(ParentButton, 0x44);

// "Start Game": the parent has it as soon as another player is there.
class StartGameButton : public SlidingSprite {
public:
    s32 shown;

    StartGameButton();
    virtual ~StartGameButton();
    virtual void update();
    virtual void draw();

    void setup();
    void slide(bool shown);
    bool isPressed(s32 console);
};
CHECK_SIZEOF(StartGameButton, 0x44);

// The players gather. The parent of a new group waits for the others, sends them the program and goes on when all have it;
// a console that joins chooses the parent and then starts anew with what it got: MultiBootScene.
class LobbyScene : public Scene {
public:
    enum Mode { MULTIBOOT_PARENT, PARENT, CHILD, FAKE_CHILD };          // the scene's setting

    enum Step {
        CHOOSE_PARENT,
        GATHERING,
        SENDING_PROGRAM,
        CHOOSE_MULTIBOOT_PARENT,
        DOWNLOADING,
        DOWNLOAD_FAILED,
        SYNCHRONIZING,
        SHOWING_PLAYERS,
        LOADING_SOUNDS,
        WAITING_FOR_OTHERS,
        LEAVING = 12,
        DISCONNECTING,
        FAILED,
        DONE
    };

    BackButton backButton;
    PlayerIcon icons[4];
    ParentButton parentButtons[4];
    StartGameButton startButton;
    fx32 scrollX;                       // of the pattern on the upper screen
    s32 mode;                           // Mode
    s32 step;                           // Step
    s32 timer;
    s32 chosenParent;
    u32 waitSound;                      // Sound::runSound
    u16 loadingMessagePending;
    u16 messageTimer;
    u16 iconTimer;
    u8 archivesLoaded;                  // 0 or not
    u8 iconCount;                       // how many are at their places
    u8 iconsReady;                      // 0 or not

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~LobbyScene();

    void runWaitSound();
    void leave();
    void chooseAgain();
    void showMessage(s16 messageID);
    void drawNames();

    void updateParents();
    void updateIcons();
};
CHECK_SIZEOF(LobbyScene, 0x35C);

Object* createLobbyScene();
extern ObjectProfile lobbySceneProfile;

}
