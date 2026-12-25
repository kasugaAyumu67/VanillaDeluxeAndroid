#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/OAM.hpp"

// A door that is only there while its event is on, object 0x107.
class HiddenDoor : public StageEntity {
public:
    typedef bool (HiddenDoor::*StateFunction)(void* arg);

    enum Setting {
        SETTING_ENTRANCE = 0xFF,
        SETTING_AREA_SHIFT = 8              // from 1; 0: the same area
    };

    StateFunction updateFunction;
    s8 updateStep;                          // -1: the state ends
    s8 shown;                               // bool, as the next ones
    s8 eventOn;
    s8 eventWasOn;                          // in the frame before

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~HiddenDoor() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);

    bool updateEvent();
    void enter();                           // the player that touches it

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool idleState(void* arg);
    bool appearState(void* arg);
    bool disappearState(void* arg);

    static GXOamAttr* picture;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void letIn(Player& player);
    void puff();
};
CHECK_SIZEOF(HiddenDoor, 0x400);

inline bool isSet(const HiddenDoor::StateFunction& function) { return *(const u32*)&function != 0; }
