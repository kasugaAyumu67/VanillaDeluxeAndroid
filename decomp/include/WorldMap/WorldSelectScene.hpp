#pragma once

#include "Entity/Scene.hpp"

struct ObjectProfile;

// Scene 8, for the developers: the eight worlds in a ring (WorldSelectRing), to choose the one whose map comes next.
class WorldSelectScene : public Scene {
public:
    u32 unk64;

    WorldSelectScene() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~WorldSelectScene();

    static Object* construct();
    static const ObjectProfile profile;
};
CHECK_SIZEOF(WorldSelectScene, 0x68);
