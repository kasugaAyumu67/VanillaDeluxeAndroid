#pragma once

#include "Actors/SwingingRope.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Collider.hpp"

class Item;

// A "?" block that swings on a rope: object 0xFA. With an event it falls down only when that comes.
class SwingingBlock : public StageEntity3D {
public:
    typedef bool (SwingingBlock::*StateFunction)();

    enum Setting {
        SETTING_ITEM = 0xF,                 // index of droppedItems
        SETTING_4_SHIFT = 4,
        SETTING_8_SHIFT = 8,
        SETTING_START_HEIGHT_SHIFT = 12,    // a byte each, in tiles
        SETTING_FULL_HEIGHT_SHIFT = 20
    };

    SwingingRope rope;
    Model usedModel;                        // instead of the question mark when it is empty
    Collider collider;
    Vec3 colliderScale;
    Vec3 ropeTop;
    Vec2 tile;                              // in pixels, y downwards; not fixed point
    const StateFunction* updateFunction;
    Item* item;
    u32 itemGUID;
    fx32 itemOffset;                        // how far it has come out
    fx32 startHeight;                       // from the top of the rope to the block
    fx32 fullHeight;
    u32 setting4;                           // nothing reads these two
    u32 setting8;
    u32 unk6D4;
    u32 unk6D8;
    u32 itemIndex;                          // of droppedItems
    u16 timer;                              // counts down; nothing starts it
    u16 unk6E2;
    u16 unk6E4;
    u16 unk6E6;
    u16 used;
    u16 itemComesOut;                       // HitBlockBase::Hit: where to
    u16 gone;                               // a mega player broke it: only the rope is left
    u16 unk6EE;
    // Who touches it in this frame, by player: the player's number, else -1.
    s8 playersOnTop[Game::PLAYER_MAX];
    s8 playersBelow[Game::PLAYER_MAX];
    s8 playerID;                            // who hit it
    s8 megaPlayers[Game::PLAYER_MAX];
    u8 megaDirections[Game::PLAYER_MAX];    // Block::HitDirection
    bool megaHit;
    bool knocksOff;                         // it was hit from below: what stands on it flies off
    u8 hit;                                 // HitBlockBase::Hit
    u8 side;                                // HitBlockBase::Side: where a player pushes it
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SwingingBlock() {}
    virtual bool updateMain();

    bool goneState();                       // until the rope is up
    bool waitState();                       // for its event
    bool mainState();

    bool updateHits();                      // true when it was hit from below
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
    static const ColliderInfo colliderInfo;
    static const StateFunction goneFunction;
    static const StateFunction mainFunction;
    static const StateFunction waitFunction;
    static const ActorProfile profile;

private:
    void placeOnRope();
};
CHECK_SIZEOF(SwingingBlock, 0x700);
