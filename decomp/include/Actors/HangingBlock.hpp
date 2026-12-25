#pragma once

#include "Actors/HangingRope.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Collider.hpp"

class Item;

// A "?" block at the end of a white rope that a hit makes swing: object 0x102. With an event it is only there while that is
// on: the rope lets it down and pulls it up again.
class HangingBlock : public StageEntity3D {
public:
    typedef bool (HangingBlock::*StateFunction)();

    enum { SETTING_ITEM = 0x1F };           // index of droppedItems

    enum Whip {                             // what a hit does to the rope
        WHIP_PULL,                          // up: it was hit from below
        WHIP_RIGHT = 2,
        WHIP_LEFT
    };

    HangingRope rope;
    Model usedModel;                        // instead of the question mark when it is empty
    const StateFunction* updateFunction;
    u32 itemGUID;
    Collider collider;
    Item* item;
    Vec3 colliderScale;
    Vec2 tile;                              // in pixels, y downwards; not fixed point
    Vec2 place;                             // where it was put, for ObjectMemory
    fx32 startY;                            // nothing reads it
    fx32 itemOffset;                        // how far the item has come out
    u32 unkA64;
    u32 unkA68;
    u32 itemIndex;                          // of droppedItems
    u32 comesBack;                          // goes up by itself after a while and comes down again; nothing sets it
    fx32 linkLength;                        // of the rope now
    fx32 endLength;                         // and where that is going: LINK_LONG or LINK_SHORT
    u16 timer;                              // counts down; nothing starts it
    u16 whip;                               // Whip
    u16 unkA80;
    u16 whipTimer;
    u16 used;
    u16 itemComesOut;                       // HitBlockBase::Hit: where to
    u16 goesUp;                             // once cooldownA is 0
    u16 staysActive;                        // it came down in this stage: it goes when it is up, not with the distance
    u16 gone;                               // a mega player broke it: only the rope is left
    // Who touches it in this frame, by player: the player's number, else -1.
    s8 playersOnTop[Game::PLAYER_MAX];
    s8 playersBelow[Game::PLAYER_MAX];
    s8 playersAtSide[Game::PLAYER_MAX];
    s8 megaPlayers[Game::PLAYER_MAX];
    u8 megaDirections[Game::PLAYER_MAX];    // Block::HitDirection
    bool megaHit;
    s8 playerID;                            // who hit it
    s8 updateStep;
    u8 hit;                                 // HitBlockBase::Hit
    bool knocksOff;                         // it was hit from below: what stands on it flies off
    u8 side;                                // HitBlockBase::Side: where a player pushes it
    bool isStoodOn;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~HangingBlock() {}
    virtual bool updateMain();

    void updateGoingUp();
    void updateEvent();
    bool goneState();
    bool whipState();                       // for some frames after a hit
    bool mainState();

    bool updateHits();                      // true when it was hit from below or the side
    void bumpPlayers();
    void bumpPlayer(s32 playerID);
    void updateItem();
    void releaseItem();
    bool updateState();
    bool switchState(const StateFunction* function);

    static bool loadResources();
    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static Object* construct();

    static const u16 pieces[2];             // by used
    static const u8 upDelays[4];            // one of them by chance
    static const fx32 whipForces[2];        // for WHIP_RIGHT and WHIP_LEFT
    static const ColliderInfo colliderInfo;
    static const StateFunction whipFunction;
    static const StateFunction goneFunction;
    static const StateFunction mainFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(HangingBlock, 0xAA0);
