#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// A sign with an arrow that shows the way: object 0x4D.
class ArrowSign : public StageEntity3D {
public:
    typedef bool (ArrowSign::*StateFunction)();

    enum Setting {
        SETTING_RIGHT = 1,                  // the other model
        SETTING_ANGLE_SHIFT = 4,            // indices of the tables below, four bits each
        SETTING_OFFSET_Y_SHIFT = 8,
        SETTING_OFFSET_X_SHIFT = 12,
        SETTING_SMALL_SHIFT = 16,           // not 0: half as large
        SETTING_MASK = 0xF
    };

    const StateFunction* updateFunction;
    u8 isSmall;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~ArrowSign() {}
    virtual bool updateMain();

    bool mainState();
    bool doNothing();
    bool updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const fx32 offsetsX[3];
    static const s16 angles[8];
    static const fx32 offsetsY[4];
    static const fx32 smallOffsetsY[7];
    static const fx32 smallOffsetsX[9];

    static const StateFunction mainFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(ArrowSign, 0x4A8);
