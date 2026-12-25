#pragma once

#include "Entity/Scene.hpp"

struct ObjectProfile;

// Scene 7, for the developers: loads one of the three save files or makes all of them anew. It shows nothing.
class SaveSelectScene : public Scene {
public:
    enum { ENTRY_RESET = 3 };       // after the files

    s32 unk64;                      // set to 0 and never read
    s32 selected;                   // the file's number, or ENTRY_RESET

    SaveSelectScene() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~SaveSelectScene();

    static Object* construct();
    static const ObjectProfile profile;

    static u16 backdropColor;       // of the lower screen: black
};
CHECK_SIZEOF(SaveSelectScene, 0x6C);
