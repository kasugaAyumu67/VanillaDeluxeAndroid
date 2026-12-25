#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

class TitleDemo;

// Flowers by the way, object 312: they bend when someone runs past. settings: which one of the two.
class TitleFlower : public Actor {
public:
    enum { FLOWER_COUNT = 2 };
    enum AnimationID { ANIMATION_BREEZE, ANIMATION_BEND_RIGHT, ANIMATION_BEND_LEFT };

    ModelAnm model;
    TitleDemo* demo;
    const Actor* passer;            // who bends it now, or NULL

    TitleFlower() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~TitleFlower() {}

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning
    void bend(const Actor* actor, u32 animationID);     // once for each time someone comes past

private:
    static const fx32 positionsX[FLOWER_COUNT];
};
CHECK_SIZEOF(TitleFlower, 0x1D0);
