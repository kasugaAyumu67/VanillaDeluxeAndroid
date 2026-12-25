#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// A Fire Bar, object 0x41: a row of fireballs, or two opposite ones, that turns around a block.
class FireBar : public StageEntity {
public:
    typedef bool (FireBar::*StateFunction)();

    enum Setting {
        SETTING_LENGTH = 0xF,
        SETTING_DOUBLE_SIDED_SHIFT = 4,     // 4 bits; only 1 means it
        SETTING_FASTER_SHIFT = 8,           // 4 bits
        SETTING_CLOCKWISE = 0x1000
    };

    enum {
        MAX_BALLS = 32,                     // both sides together, without the one in the middle
        BALL_DISTANCE = 12
    };

    Model model;
    AnimationCtrl textureAnimation;
    const StateFunction* updateFunction;
    ActiveCollider fireballColliders[MAX_BALLS];
    Vec3 fireballPositions[MAX_BALLS];      // from the middle; the other side's follow after the first side's
    u32 unused1CB4;
    s16 spinRotation;
    u16 length;                             // the balls of a side
    u16 doubleSided;
    u16 faster;
    u16 clockwise;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~FireBar() {}
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction sMain;
    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    void placeBall(u32 index, s32 distance, s16 angle);
    void updateBallCollider(u32 index);
    void drawBall(const Vec3& place, const VecFx32& size);
};
CHECK_SIZEOF(FireBar, 0x1CC4);
