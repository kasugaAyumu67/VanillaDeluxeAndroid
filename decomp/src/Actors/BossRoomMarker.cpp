// ov040
#include "Actors/BossRoomMarker.hpp"

const ActorProfile BossRoomMarker::profile = { construct, BOSS_ROOM_MARKER_ID, 0x9C, NULL };

s32 BossRoomMarker::onCreate()
{
    forceUpdate = true;
    collisionType = COLLISION_UNK1;
    return 1;
}

bool BossRoomMarker::updateMain()
{
    return true;
}

Object* BossRoomMarker::construct()
{
    return new BossRoomMarker;
}
