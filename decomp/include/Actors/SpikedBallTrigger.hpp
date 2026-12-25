#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Lets the SpikedBall with its ID roll once the tile at its place is solid. Object 0x68, not seen.
class SpikedBallTrigger : public StageEntity {
public:
    enum { SETTING_ID = 0xF };

    u8 spikedBallID;
    u32 unk3F4;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual ~SpikedBallTrigger() {}
    virtual bool updateMain();

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBallTrigger, 0x3F8);
