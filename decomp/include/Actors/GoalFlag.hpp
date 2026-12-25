#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

// The flag that comes up on the castle at the end of a level, once the player has gone in. Object 0xEC.
class GoalFlag : public Actor {
public:
    typedef bool (GoalFlag::*StateFunction)(void* arg);

    ModelAnm model;
    StateFunction state;
    StateFunction prevState;
    fx32 height;                    // from its place, which is StageLayout::goalX and goalY
    s8 stateStep;

    GoalFlag();
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~GoalFlag();

    bool riseState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool spawn();
    static bool loadResources();
    static Object* construct();

    static BOOL playerInCastle;
    static const ActorProfile profile;
};
CHECK_SIZEOF(GoalFlag, 0x1E0);

inline bool isSet(const GoalFlag::StateFunction& function) { return *(const u32*)&function != 0; }
