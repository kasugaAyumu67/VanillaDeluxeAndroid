#pragma once

#include "Math/Vec.hpp"
#include "Physics/Layer.hpp"

class CollisionMgr;
class StageActor;

typedef void (*ColliderCallback)(StageActor& self, StageActor& other);

struct ColliderInfo {
    fx32 left;
    fx32 top;
    fx32 right;
    fx32 bottom;
    ColliderCallback topCallback;           // another actor stands on it
    ColliderCallback bottomCallback;        // hits it from below
    ColliderCallback sideCallback;
};
CHECK_SIZEOF(ColliderInfo, 0x1C);

// A solid box that moves with an actor. Others stand on it and run into it through their CollisionMgr, as if it were
// a tile.
class Collider {
public:
    enum Side {                     // of a CollisionMgr, for its list of what stands on a collider
        SIDE_TOP,
        SIDE_BOTTOM,
        SIDE_SIDES,
        SIDE_COUNT
    };

    enum UpdateFlag {
        GROUND_POUNDED = 1,
        IGNORED = 2,
        COLLECTED = 4,              // as a coin tile is
        TOUCHED_FROM_RIGHT = 8,
        TILES_FIRST = 0x10,         // whoever stands on a tile doesn't stand on it
        SKIP_TOP = 0x20,
        SKIP_BOTTOM = 0x40,
        SKIP_SIDES = 0x80
    };

    enum OptionFlag {
        NO_DESTRUCTION = 1,         // what breaks blocks goes through it
        MOVE_WITH_SIZE = 2,         // those on top follow its top left corner when initRect() moves that
        NO_CARRY_SIDEWAYS = 4,
        NOT_GROUND = 8,             // standing on it doesn't count as being on the ground
        NO_BREAK_PARTICLES = 0x10,
        PUSHABLE_LEFT = 0x20,
        PUSHABLE_RIGHT = 0x40,
        FLAT_GROUND = 0x80          // CollisionMgr::GROUND_COLLIDER_FLAT too for those on top
    };

    StageActor* owner;
    Collider* prev;
    Collider* next;
    CollisionMgr* managers[SIDE_COUNT];     // of the actors at it, by side: lists
    ColliderCallback topCallback;
    ColliderCallback bottomCallback;
    ColliderCallback sideCallback;
    Vec2 originPointAbs;                    // left and top, in the stage
    Vec2 endPointAbs;                       // right and bottom
    Vec2 originPoint;                       // the same from the owner's position
    Vec2 endPoint;
    Vec2 originPointDelta;                  // how far initRect() moved its left and top
    u32 tileType;                           // the behavior of the tile it stands for
    u32 collisionResult;                    // CollisionMgr::Result of what touched it
    bool registered;                        // it is linked
    u8 layerID;                             // CollisionLayer
    u8 updateFlag;                          // UpdateFlag
    u8 optionFlag;                          // OptionFlag

    Collider();
    ~Collider();

    void init(StageActor* owner, const ColliderInfo& info, u32 tileType, u8 layerID, const Vec3* scale);
    void initEx(StageActor* owner, fx32 left, fx32 top, fx32 right, fx32 bottom, ColliderCallback topCallback,
                ColliderCallback bottomCallback, ColliderCallback sideCallback, u32 tileType, u8 layerID, const Vec3* scale);
    void initRect(const ColliderInfo& info, const Vec3* scale);
    void initRect(const Vec2& originPoint, const Vec2& endPoint, const Vec3* scale);
    void initRectEx(fx32 left, fx32 top, fx32 right, fx32 bottom, const Vec3* scale);
    void reset();
    void link();
    void unlink();
    void updatePosition();                  // every frame, after its owner moved
    void updatePlayerInteraction();         // takes those on top along

    static bool isInside(fx32 x, fx32 y, u8 layerID);       // whether a place is in one, coins left out

    static Collider* listHead;
    static Collider* listTail;
};
CHECK_SIZEOF(Collider, 0x6C);
