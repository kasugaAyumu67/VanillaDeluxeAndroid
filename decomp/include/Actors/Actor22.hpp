#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Does nothing. Object 0x16.
class Actor22 : public StageEntity {
public:
    Actor22() {}
    virtual ~Actor22();

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(Actor22, 0x3F4);
