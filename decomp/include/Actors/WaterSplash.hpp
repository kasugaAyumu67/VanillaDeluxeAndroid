#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

// Where a player comes through the surface of the water: object 0x12E.
class WaterSplash : public Actor {
public:
    ModelAnm model;
    Animation materialAnimation;            // it follows the joints' one

    WaterSplash();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~WaterSplash();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(WaterSplash, 0x1E8);
