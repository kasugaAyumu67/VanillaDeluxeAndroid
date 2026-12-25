#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"

// Comes after all other actors in each frame: object 0x145. Then all colliders are in their places and can look for each
// other, and the effects can be drawn over everything.
class StageLateActor : public Actor {
public:
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~StageLateActor();

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(StageLateActor, 0x120);
