#pragma once

#include "Actors/HitBlock.hpp"
#include "Entity/Process.hpp"

// A block whose item changes all the time until somebody hits it. Object 0x101.
class RouletteBlock : public HitBlockBase {
public:
    typedef bool (RouletteBlock::*StateFunction)();

    enum { SETTING_KIND = 0xF };            // which of the lists below
    enum { KIND_COUNT = 2, ITEM_COUNT = 4 };

    Collider collider;
    const StateFunction* updateFunction;
    Vec3 colliderScale;
    Vec3 startPosition;                     // what ObjectMemory knows it by
    Vec2 itemScale;
    u16 kind;
    u16 itemIndex;                          // which one it shows
    u16 itemTimer;                          // until the next one
    u16 itemPicture;                        // of Item::pictures
    u8 hitDirection;                        // Block::HitDirection
    bool used;
    u8 itemDirection;
    s8 playerID;                            // who hit it
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~RouletteBlock() {}

    u16 getItemIndex() const { return itemIndex + kind * ITEM_COUNT; }
    s32 getItem() const { return items[getItemIndex()]; }
    void becomeUsed();
    void finish();                          // the jump
    void releaseItem();
    bool updateHits();                      // true when somebody hit it

    bool updateState();
    bool switchState(const StateFunction& function);
    bool upState();
    bool rollState();
    bool downState();

    static Object* construct();

    static const StateFunction upFunction;
    static const StateFunction rollFunction;
    static const StateFunction downFunction;
    static const u16 itemPictures[KIND_COUNT * ITEM_COUNT];
    static const s32 items[KIND_COUNT * ITEM_COUNT];        // SpawnItem
    static const ColliderInfo colliderInfo;
    static const ActorProfile profile;
};
CHECK_SIZEOF(RouletteBlock, 0x4C8);
