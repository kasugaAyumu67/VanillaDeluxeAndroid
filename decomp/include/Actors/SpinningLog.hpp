#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"

// A log that begins to roll when someone stands on it, faster and faster, and throws them off: object 0xE3.
class SpinningLog : public StageEntity {
public:
    Model model;
    RotatingPlatform platform;              // its top; sinks while the log rolls
    s16 rolledAngle;                        // since someone stands on it
    s16 unk4F6;
    u8 ridden;                              // bool

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SpinningLog() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();

    static const RotatingPlatformInfo platformInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpinningLog, 0x4FC);
