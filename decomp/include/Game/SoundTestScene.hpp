#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"

// The developers' sound test: object 16, SCENE_SOUND_TEST. What drew it is gone.
class SoundTestScene : public Scene {
public:
    enum Row { ROW_MUSIC, ROW_EFFECT, ROW_COUNT };

    s32 row;                                // Row
    s32 seqID;
    s32 sfxID;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~SoundTestScene() {}

    static Object* construct();

    static const ObjectProfile profile;
};
CHECK_SIZEOF(SoundTestScene, 0x70);
