#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Large seaweed behind everything: object 0x12D.
class Seaweed : public StageEntity3DAnm {
public:
    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Seaweed() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(Seaweed, 0x4BC);
