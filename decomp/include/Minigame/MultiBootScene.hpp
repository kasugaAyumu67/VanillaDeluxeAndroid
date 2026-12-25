#pragma once

#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"
#include "Entity/Process.hpp"

namespace Minigame {

// The first scene of a console that got the program from another one: loads the rest while the players gather.
class MultiBootScene : public Scene {
public:
    enum Step { CONNECTING, LOADING, WAITING_FOR_OTHERS, UNUSED, LEAVING, DONE };

    PlayerIcon* icons;                  // four, once their code is there
    fx32 scrollX;                       // of the pattern on the upper screen
    s32 step;                           // Step
    s32 timer;
    u16 messageTimer;                   // until the second message
    u16 iconTimer;
    u8 iconCount;                       // how many are at their places
    bool iconsReady;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MultiBootScene();

    void updateIcons();
};
CHECK_SIZEOF(MultiBootScene, 0x7C);

Object* createMultiBootScene();
extern ObjectProfile multiBootSceneProfile;

void resetArchiveScenes();              // no scene's archives are mounted
extern u16 archiveScene;                // SceneID: the one whose archives are wanted
extern u16 mountedArchiveScene;         // and the one whose are there

extern u16 lobbyScene;                  // ov130: where the players go once all are there
void loadMenuSounds(void* unused);      // ov130: a task

}
