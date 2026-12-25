#pragma once

#include "Actors/ClimbingRope.hpp"
#include "Entity/Process.hpp"

// The same as the rope, but it looks like a vine. Object 0xC5.
class ClimbingVine : public ClimbingRope {
public:
    HangingVineStrip vineStrip;

    ClimbingVine() {}
    virtual bool onPrepareResources();
    virtual ~ClimbingVine() {}
    virtual void setupStrip();
    virtual void setNode(const Vec2& node, s32 index);
    virtual void setNodeLength(fx32 length, s32 index);
    virtual void drawStrip(const Vec3& position, s32 nodeCount);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(ClimbingVine, 0xAD4);
