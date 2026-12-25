#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"

// A fir branch with snow on it: object 0xD4. The snow comes down when a player gets near, and buries who it falls on.
// The branch then springs up. Its own position is where the branch grows from the tree.
class SnowyBranch : public StageEntity {
public:
    typedef bool (SnowyBranch::*StateFunction)(void* arg);

    enum Setting { SETTING_LEFT = 1 };          // the branch points to the left

    enum ModelID {
        MODEL_SNOW,
        MODEL_BRANCH_RIGHT,
        MODEL_BRANCH_LEFT,
        MODEL_PILE,
        MODEL_COUNT
    };

    enum SnowShape {
        SNOW_ON_BRANCH = 0,                     // also while it falls
        SNOW_PILE = 4
    };

    Model models[MODEL_COUNT];
    Player* player;                             // the one it fell on, or NULL
    Vec3 spawnPosition;
    Vec3 snowPosition;
    Vec3 snowRestPosition;                      // on the branch
    Vec3 branchPosition;
    Vec3 pileScale;
    Vec3s branchRotation;
    FxRect snowBox;
    u8 unk6A4[4];
    fx32 gravity;
    s32 frames;                                 // left in a state; for the branch: how long it still swings
    s32 timer;                                  // until the branch springs up; of the pile, see pileState()
    s32 swingAngle;
    StateFunction updateFunction;
    s16 updateStep;
    u16 snowShape;                              // SnowShape
    u8 isLeft;
    u8 swingsBack;
    u8 springStep;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SnowyBranch() {}
    virtual bool updateMain();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool goneState(void* silent);
    bool pileState(void* arg);
    bool landState(void* arg);
    bool fallState(void* arg);
    bool loosenState(void* arg);
    bool shakeState(void* arg);
    bool waitState(void* arg);
    bool switchState(StateFunction function, void* arg);

    inline void swingBranch();
    inline void springBranch();
    inline void burst();

    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SnowyBranch, 0x6C8);

inline bool isSet(const SnowyBranch::StateFunction& function) { return *(const u32*)&function != 0; }
