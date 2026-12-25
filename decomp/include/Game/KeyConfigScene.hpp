#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"

// The developers' menu for the first player's buttons: object 17, SCENE_KEY_CONFIG. What drew it is gone.
class KeyConfigScene : public Scene {
public:
    enum { ACTION_COUNT = 6, KEY_COUNT = 6 };

    s32 action;                             // the row that is chosen
    s32 keyIndices[ACTION_COUNT];           // of keys

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~KeyConfigScene() {}

    static Object* construct();

    static const u16 keys[KEY_COUNT];
    static const s32 mappingIndices[ACTION_COUNT];      // the action's place in Input::Mapping
    static const ObjectProfile profile;
};
CHECK_SIZEOF(KeyConfigScene, 0x80);
