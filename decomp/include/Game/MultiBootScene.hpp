#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Net/Net.hpp"

// The first scene of a console that got the game from another one for Mario vs. Luigi: loads the rest while the
// animation plays, and gets the other player's options.
class MultiBootScene : public Scene {
public:
    enum Step { CONNECTING, LOADING, SENDING_OPTIONS, AWAITING_OPTIONS, AWAITING_OTHER, DONE };

    struct Options {                // from OptionSave
        u8 controls;
        u8 soundMode;
    };

    LoadingAnimation animation;
    Net::PacketBuffer optionsBuffer;
    s32 step;                       // Step
    s32 timer;                      // frames
    u8 receivedMask;                // the consoles whose options are here, bits

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MultiBootScene();

    void setupScreens();
    void receiveOptions(s32 consoleID);
    bool allOptionsReceived() const;

    static void onOptionsReceived(u16 consoleID, void* scene);
    static void load(void* unused);         // a task
    static void loadFiles();

    static BOOL animate;
};
CHECK_SIZEOF(MultiBootScene, 0x108);

Object* createMultiBootScene();
extern ObjectProfile multiBootSceneProfile;
