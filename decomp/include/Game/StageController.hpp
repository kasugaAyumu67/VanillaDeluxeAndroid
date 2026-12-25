#pragma once

#include "Entity/Actor.hpp"

#define ACTOR_CATEGORY_CONTROLLERS 0x40 // besides the one of its type

// An actor that runs something in a stage without being seen.
class StageController : public Actor {
public:
    bool runsWhenHeld;

    static bool held;               // the others wait; nothing sets it

    StageController();
    virtual bool preUpdate();
    virtual ~StageController();
};
CHECK_SIZEOF(StageController, 0x124);
