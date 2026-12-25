#pragma once

#include "Entity/Process.hpp"
#include "Minigame/Fader.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// Changes nothing on the screens: a fade is over at once.
class InstantFader : public FaderBase {
public:
    enum State { FADED_IN = 1, FADED_OUT };

    s32 state;                          // State

    InstantFader();
    virtual ~InstantFader();
    virtual void update();
    virtual bool fadeIn(s32 frames, s32 unused);
    virtual bool fadeOut(s32 frames, s32 unused);
    virtual bool isFadedIn();
    virtual bool isFadedOut();
    virtual bool isFading();
    virtual void setFadedOut();
    virtual void setFadedIn();
};
CHECK_SIZEOF(InstantFader, 8);

// Shows nothing until the program is loaded, then goes on to SCENE_FIRST. The constructor and the table are in ov001.
class BootScene : public Scene {
public:
    enum Step { READ_SAVE = 0, DONE = 7 };

    u16 timer;
    u16 unk66;
    u32 unk68;
    u8 step;                            // Step
    InstantFader fader;

    virtual ~BootScene();
    virtual s32 onCreate();
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();

    static bool loaded;
};
CHECK_SIZEOF(BootScene, 0x78);

Object* createBootScene();
extern const ObjectProfile bootSceneProfile;

}
