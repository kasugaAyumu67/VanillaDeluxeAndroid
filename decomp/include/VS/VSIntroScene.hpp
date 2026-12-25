#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Nitro/Gx.hpp"

// "Ready!" below the player's face, before each course of Mario vs. Luigi. Meanwhile the course's files are loaded.
class VSIntroScene : public Scene {
public:
    s32 timer;                      // frames

    VSIntroScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~VSIntroScene();

    static Object* construct();
    static const ObjectProfile profile;

    static u16 backdropColor;       // black
    static GXOamAttr readyPicture[];
    static GXOamAttr marioPicture[];
    static GXOamAttr luigiPicture[];
};
CHECK_SIZEOF(VSIntroScene, 0x68);
