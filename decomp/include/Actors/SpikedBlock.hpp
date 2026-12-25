#pragma once

#include "Actors/HitBlock.hpp"
#include "Entity/Process.hpp"

// A block with spikes on one side that turns over every now and then. Object 0xFB.
class SpikedBlock : public HitBlockBase {
public:
    typedef bool (SpikedBlock::*StateFunction)();

    enum ObjectID { SPIKED_BLOCK_252 = 0xFC };
    enum Picture { PICTURE_252, PICTURE_OTHERS, PICTURE_USED };     // the first two are the same
    enum { ITEM_AT_ONCE = 0, ITEM_ONLY_ONCE = 3 };  // indices of items: a coin comes at the hit, the others at its end

    enum Setting {
        SETTING_ITEM = 0xF,
        SETTING_CLOCKWISE_SHIFT = 4         // the other way round
    };

    enum { SPAWN_FLAG_USED = 2 };           // in the flags of its place in the stage
    enum { TURN_PAUSE = 80 };

    const StateFunction* updateFunction;
    Collider collider;
    Vec3 colliderScale;
    Vec2 tile;                              // in pixels, y downwards; not fixed point
    u32 angle;                              // of the spikes: 0 is up, 0x8000 down
    s32 item;                               // index of items
    u16 picture;                            // Picture
    u16 turnedOver;                         // it goes on to the second half of its turn
    u16 clockwise;
    u16 pause;                              // until it turns on
    u16 used;
    u16 hitDirection;                       // Block::HitDirection
    s8 playerID;                            // who hit it
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~SpikedBlock() {}
    virtual bool updateMain();

    void becomeUsed();
    void finish();                          // the jump
    void updateHits();
    void hurt(Player* player);
    void hurtPlayers(const s8 (&touching)[Game::PLAYER_MAX]);   // playersOnTop or playersBelow
    void dropBlockItem();

    void updateState();
    bool switchState(const StateFunction& function);
    bool upState();
    bool mainState();
    bool downState();

    static Object* construct();

    static const StateFunction upFunction;
    static const StateFunction mainFunction;
    static const StateFunction downFunction;
    static const u16 pieces[2];             // by used
    static const u32 turnEnds[2];           // by turnedOver
    static const s32 pictures[3];           // of Stage::anmTilesOamTable, by Picture
    static const s32 items[4];              // of StageEntity::droppedItems
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBlock, 0x4C0);

class SpikedBlock252 : public SpikedBlock {
public:
    virtual ~SpikedBlock252() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBlock252, 0x4C0);

class SpikedBlock253 : public SpikedBlock {
public:
    virtual ~SpikedBlock253() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBlock253, 0x4C0);
