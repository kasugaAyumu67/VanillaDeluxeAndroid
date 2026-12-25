#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Object 0x10A shows only where something is: the lowest tile of the wall that closes a boss's room to the right.
class BossRoomMarker : public StageEntity {
public:
    enum ObjectID { BOSS_ROOM_MARKER_ID = 0x10A };

    virtual s32 onCreate();
    virtual ~BossRoomMarker() {}
    virtual bool updateMain();

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BossRoomMarker, 0x3F4);
