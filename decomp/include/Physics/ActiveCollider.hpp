#pragma once

#include "Math/Vec.hpp"
#include "Physics/Layer.hpp"

class Player;
class StageActor;
class ActiveCollider;

// What something is. AcConfig::detectGroups has a bit for each.
enum AcGroup {
    GROUP_PLAYER,
    GROUP_PLAYER_SPECIAL,           // the player's second collider, for attacks with a reach of their own
    GROUP_2,
    GROUP_3,
    GROUP_ENTITY,
    GROUP_CHASER,                   // such as Chain Chomps
    GROUP_ITEM,
    GROUP_FIREBALL,
    GROUP_BULLET,
    GROUP_DEBRIS,
    GROUP_COUNT
};

// What it does to others. AcConfig::detectAttacks has a bit for each it can be hurt by.
enum AcAttack {
    ATTACK_NONE,
    ATTACK_FIREBALL,
    ATTACK_STARMAN,
    ATTACK_3,
    ATTACK_4,
    ATTACK_SLIDING,
    ATTACK_6,
    ATTACK_7,
    ATTACK_8,
    ATTACK_FENCE_SLAM,
    ATTACK_ENTITY                   // a shell and other things that were thrown
};

enum AcOption {
    AC_NO_DISTANCE = 1,             // nobody asks how far it reaches into others
    AC_OPTION_2 = 2,
    AC_NO_BOUNCE = 0x8000           // shells don't turn around at it
};

#define AC_BIT(index) (1 << (index))
#define AC_PLAYERS (AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_PLAYER_SPECIAL))
#define AC_ALL_ATTACKS (0xFFFF & ~AC_BIT(ATTACK_NONE))

typedef void (*AcCallback)(ActiveCollider& self, ActiveCollider& other);

struct AcConfig {
    FxRect rect;                    // around the owner's position
    u8 group;                       // AcGroup
    u8 attack;                      // AcAttack
    u16 detectGroups;               // both sides must want to meet the other
    u16 detectAttacks;
    u16 options;                    // AcOption
    AcCallback callback;
};
CHECK_SIZEOF(AcConfig, 0x1C);

// Finds out when two actors touch each other. Once a frame, all that are linked are tried with one another.
class ActiveCollider {
public:
    enum Shape {
        RECTANGLE,
        ROUND,
        TRAPEZOID_H,                // left and right sides are upright
        TRAPEZOID_V,                // top and bottom are level
        SHAPE_COUNT
    };

    enum CollisionFlag {
        ATTACK_FAILED = 1,          // its attack does nothing to what it touched
        ATTACK_RESISTED = 2         // it was attacked with something that does nothing to it
    };

    enum CollisionState {
        DISABLED = 1,
        DONE = 2                    // touches nothing more in this frame
    };

    typedef bool (*CheckFunction)(ActiveCollider& a, ActiveCollider& b);

    StageActor* owner;
    u16 userData;
    u16 unk0A;
    ActiveCollider* prev;
    ActiveCollider* next;
    AcConfig config;
    Vec2 intersectionCenter;                // its own middle when it last touched something
    fx32 intersectionDistX[GROUP_COUNT];    // half of how far they are in each other; points away from the other
    fx32 intersectionDistY[GROUP_COUNT];
    union {                                 // the corners of a trapezoid, from the owner's position
        struct {                            // x
            fx32 topLeft;
            fx32 topRight;
            fx32 bottomLeft;
            fx32 bottomRight;
        } trapV;
        struct {                            // y
            fx32 leftTop;
            fx32 leftBottom;
            fx32 rightTop;
            fx32 rightBottom;
        } trapH;
    };
    u32 sharedData;
    u16 collidedGroups;
    u16 collidedAttacks;                    // those that hurt it
    u8 layerID;                             // CollisionLayer
    u8 collisionFlags;                      // CollisionFlag
    u8 collisionState;                      // CollisionState
    s8 collidedPlayerID;
    bool linked;
    u8 unkA9;
    u8 shape;                               // Shape
    u8 unkAB;
    u16 collidedGroupsPrev;                 // in the frame before
    u16 unkAE;

    ActiveCollider();
    virtual ~ActiveCollider();

    void init(StageActor* owner, const AcConfig& config, u8 layerID);
    void rotatePosition(s16 angle, fx32 x, fx32 y);     // the box around a point that turns around the owner
    void clearCollision();
    void link();
    void unlink();
    void clearLink();
    u16 processSingle();            // tries this one with all that are linked; the groups it touched
    u16 processAnonymous(const Vec3& position, const AcConfig& config, u8 layerID);     // without an actor
    Player* getPlayer() const;      // the last one it touched
    bool checkRectIntersection(ActiveCollider& other) const;    // other is completely inside

    bool isOff() const { return (collisionState & (DISABLED | DONE)) != 0; }
    inline fx32 getX() const;       // the middle of its box; with StageActor.hpp
    inline fx32 getY() const;

    // What follows when two touch each other.
    void meet(ActiveCollider& other, u16 groupBit, u16 otherGroupBit)
    {
        collidedGroups |= otherGroupBit;
        other.collidedGroups |= groupBit;
    }
    void attack(ActiveCollider& other, u16 attackBit, u16 detectAttacks)
    {
        if ((detectAttacks & attackBit) != 0) {
            other.collidedAttacks |= attackBit;
        } else {
            collisionFlags |= ATTACK_FAILED;
            other.collisionFlags |= ATTACK_RESISTED;
        }
    }
    void callBack(ActiveCollider& other)
    {
        if (config.callback != NULL)
            config.callback(*this, other);
    }
    bool check(ActiveCollider& other) { return checkFuncTable[(u8)(shape + (other.shape << 2))](*this, other); }

    static void initSystem();
    static void initFunctions(u32 wrapType);
    static void processAll();

    static bool checkRectRect(ActiveCollider& a, ActiveCollider& b);
    static bool checkRectRectWrap(ActiveCollider& a, ActiveCollider& b);
    static bool checkRectRectWrapCore(ActiveCollider& a, ActiveCollider& b, fx32 ax, fx32 bx);
    static bool checkRoundRound(ActiveCollider& a, ActiveCollider& b);
    static bool checkTrapHOther(ActiveCollider& a, ActiveCollider& b);
    static bool checkOtherTrapH(ActiveCollider& a, ActiveCollider& b);
    static bool checkTrapVOther(ActiveCollider& a, ActiveCollider& b);
    static bool checkOtherTrapV(ActiveCollider& a, ActiveCollider& b);

    // Where a point is, seen from a slanted side of a trapezoid.
    enum SlopeSide {
        BEYOND_SLOPE,               // past its ends
        AFTER_SLOPE,                // to the right of it or above
        BEFORE_SLOPE                // to the left of it, below, or on it
    };
    static u32 checkTrapVerticalSlope(fx32 topX, fx32 top, fx32 bottomX, fx32 bottom, fx32 x, fx32 y);
    static bool checkTrapVerticallyInside(fx32 top, fx32 bottom, fx32 otherTop, fx32 otherBottom);
    static u32 checkTrapHorizontalSlope(fx32 left, fx32 leftY, fx32 right, fx32 rightY, fx32 x, fx32 y);
    static bool checkTrapHorizontallyInside(fx32 left, fx32 right, fx32 otherLeft, fx32 otherRight);

    static CheckFunction checkFuncRect[3];                              // by wrap type
    static ActiveCollider* listHead;
    static ActiveCollider* listTail;
    static CheckFunction checkFuncTable[SHAPE_COUNT * SHAPE_COUNT];     // by b's shape, then a's
};
CHECK_SIZEOF(ActiveCollider, 0xB0);
