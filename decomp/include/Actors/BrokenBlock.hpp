#pragma once

#include "Actors/HitBlock.hpp"
#include "Entity/Process.hpp"

// Stands where a block just broke: its pieces fly off, and for a moment it still throws up who is on top. Object 0xF1.
class BrokenBlock : public HitBlockBase {
public:
    typedef bool (BrokenBlock::*StateFunction)(u8 slot);

    enum Setting {
        SETTING_DIRECTION_SHIFT = 4,        // Block::HitDirection
        SETTING_PLAYER_SHIFT = 16,          // who hit it; 3 for nobody
        SETTING_PIECES_SHIFT = 20,          // which pieces
        SETTING_ACTOR_TYPE_SHIFT = 24       // ActorType of what hit it
    };

    enum { STATE_SLOTS = 5, STATE_SLOT = 4 };   // only this one is used
    enum { NOBODY = 3 };
    enum { LIFE_TIME = 4 };

    Collider collider;
    ColliderInfo colliderInfo;
    Vec3 colliderScale;
    StateFunction updateFunctions[STATE_SLOTS];
    u16 timer;
    u16 unk4DE;
    u16 unk4E0;                             // 0 to 3 by chance, the upper two when a mega player hit it; never read
    u16 stateSlot;
    u16 hasCollider;
    s8 updateSteps[STATE_SLOTS];
    u8 hitDirection;                        // Block::HitDirection

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~BrokenBlock() {}
    virtual void onBlockHit();

    bool updateState(u8 slot);
    bool switchState(StateFunction function, u8 slot);
    bool breakState(u8 slot);
    void pushPlayers();

    static Object* construct();

    static const CollisionMgr::PointSensor topSensor;
    static const ActorProfile profile;
};
CHECK_SIZEOF(BrokenBlock, 0x4EC);

inline bool isSet(const BrokenBlock::StateFunction& function) { return *(const u32*)&function != 0; }
