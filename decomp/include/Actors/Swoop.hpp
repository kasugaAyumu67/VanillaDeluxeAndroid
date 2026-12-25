#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Swoop: object 0x5A. The bat hangs from the ceiling until a player comes near below it.
class Swoop : public StageEntity {
public:
    typedef bool (Swoop::*StateFunction)();

    enum { SETTING_BIG = 1 };

    enum ModelID {
        MODEL_HANGING,
        MODEL_FLYING,
        MODEL_COUNT
    };

    ModelAnm models[MODEL_COUNT];
    StateFunction updateFunction;
    s16 shownRotationY;                     // while manualTimerA runs: at the player it hit
    u8 modelID;                             // ModelID
    s8 targetPlayerID;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Swoop() {}
    virtual bool updateMain();
    virtual void onStomped();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool hurt(Player& player);

    bool leaveState();
    bool swoopState();
    bool dropState();
    bool hangState();
    bool updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();

    static const fx32 velocitiesX[2];       // by direction
    static const AcConfig acConfig;
    static const AcConfig bigAcConfig;
    static const ActorProfile profile;

private:
    ModelAnm& getModel() { return models[modelID]; }
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool isUnderCeiling() const;
    bool isShakenBy(s32 playerID, u32 collisionTypes) const;
    void drop(s32 distanceX, const Player& player);
};
CHECK_SIZEOF(Swoop, 0x554);

inline bool isSet(const Swoop::StateFunction& function) { return *(const u32*)&function != 0; }
