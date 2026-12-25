#pragma once

#include "Entity/Actor.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"

class Player;

// An actor of a stage: it collides with others, with tiles and with platforms.
class StageActor : public Actor {
public:
    enum Direction { RIGHT, LEFT };

    enum PushedSide {               // where platforms and such push it, bits
        PUSHED_FROM_LEFT = 1,
        PUSHED_FROM_RIGHT = 2,
        PUSHED_FROM_BELOW = 4,
        PUSHED_FROM_ABOVE = 8
    };

    enum CarryWeight { CARRY_NORMAL, CARRY_LIGHT, CARRY_HEAVY };

    typedef bool (*IsBehindTargetFunction)(fx32 x, fx32 target);
    typedef Player* (*GetClosestPlayerFunction)(u32 x, u32 y, s32* distanceX, s32* distanceY);

    ActiveCollider activeCollider;
    CollisionMgr collisionMgr;
    PlatformMgr platformMgr;
    u8 carryWeight;                 // CarryWeight
    u8 direction;                   // Direction it looks or goes in
    u8 viewID;
    u8 sidesPushed;                 // PushedSide
    s32 updating;                   // preUpdate() let it through in this frame

    StageActor();
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual ~StageActor();

    bool isInFrontOfTarget(const StageActor& target) const;     // it is to the right of it: the Direction towards it
    bool isBehindTarget(const StageActor& target) const;        // to the left: the Direction away from it
    bool isInActiveView() const;                                // a player is in the same view
    bool isOutOfViewVertical(const FxRect& boundingBox, s32 playerID) const;    // below it
    Player* getClosestPlayer(s32* distanceX, s32* distanceY) const;     // distances in pixels

    fx32 getCenterX() const { return position.x + centerOffset.x; }
    fx32 getCenterY() const { return position.y + centerOffset.y; }

    // Stages can be endless: what is compared and drawn then depends on Game::wrapType.
    static void initWrapFunctions(u32 wrapType);
    static void setIsBehindTargetFunction(u32 wrapType);
    static void setWrapPositionFunction(u32 wrapType);
    static void setGetClosestPlayerFunction(u32 wrapType);
    static bool isBehindTargetWrap(fx32 x, fx32 target);
    static bool isBehindTargetNoWrap(fx32 x, fx32 target);
    static Player* getClosestPlayerWrap(u32 x, u32 y, s32* distanceX, s32* distanceY);
    static Player* getClosestPlayerNoWrap(u32 x, u32 y, s32* distanceX, s32* distanceY);
    static void wrapPosition(Vec3& position, Vec3s* rotation, bool wrapLeft);

    static IsBehindTargetFunction isBehindTargetFunction;
    static GetClosestPlayerFunction getClosestPlayerFunction;
    static const GetClosestPlayerFunction getClosestPlayerFunctions[3];     // by wrap type
    static const IsBehindTargetFunction isBehindTargetFunctions[3];
};
CHECK_SIZEOF(StageActor, 0x2C4);

// The direction something goes in.
inline u8 getDirectionOf(fx32 velocity) { return velocity < 0; }

inline fx32 ActiveCollider::getX() const { return config.rect.x + owner->position.x; }
inline fx32 ActiveCollider::getY() const { return config.rect.y + owner->position.y; }
