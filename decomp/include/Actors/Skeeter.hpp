#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Skeeter, object 0x51: skates on the water in bursts and drops bombs into it.
class Skeeter : public StageEntity {
public:
    typedef bool (Skeeter::*StateFunction)();

    enum { SKEETER = 0x51 };

    enum Setting {
        SETTING_STILL = 1,                  // it stays in its place and drops one bomb after the other
        SETTING_ONLY_ONE = 0x10,            // it waits until there is no other
        SETTING_FOLLOWS_VIEW = 0x100        // it doesn't go away when the players are far
    };

    ModelAnm model;
    StateFunction updateFunction;
    Vec3 bodyOffset;                        // where the model has its body, from its position
    u8 bombCount;                           // since it moved last; nothing reads it
    bool hitWall;
    u8 bombDelay;
    u8 unk4B7;
    bool invisible;                         // the model is only worked out, for bodyOffset
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Skeeter() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void onStomped();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    Player* findPlayer(fx32* distanceX, fx32* distanceY);   // the closest one; x is where it will be in 64 frames

    bool updateState();
    bool switchState(StateFunction function);
    bool attackState();
    bool turnState();
    bool skateState();

    static bool loadResources();
    static Object* construct();

    static const fx32 velocitiesX[2];       // by direction, as the next one
    static const fx32 fastVelocitiesX[2];
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    Vec3 getCenter() const { return Vec3(position.x + centerOffset.x, position.y + centerOffset.y, position.z); }
    bool isOffScreen(s8 playerID) const;    // to the side
    void burst(const Vec3& center);
};
CHECK_SIZEOF(Skeeter, 0x4BC);

inline bool isSet(const Skeeter::StateFunction& function) { return *(const u32*)&function != 0; }
