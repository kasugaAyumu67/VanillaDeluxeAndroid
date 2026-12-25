#pragma once

#include "Entity/Scene.hpp"

struct ObjectProfile;

// Scene 12: on the upper screen Bowser Jr. drags his father away below pictures of all stages that were completed, on
// the lower one run the credits. Then the game asks whether to save.
class EndingScene : public Scene {
public:
    u32 unk64;

    EndingScene() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~EndingScene();

    static Object* construct();
    static const ObjectProfile profile;
    static s32 sseqIDs[2];
    static s32 sfxSets[2];
};
CHECK_SIZEOF(EndingScene, 0x68);
