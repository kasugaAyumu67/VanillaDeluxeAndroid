#pragma once

#include "Entity/Object.hpp"
#include "Math/Vec.hpp"

enum ActorType {
    ACTOR_NORMAL,
    ACTOR_PLAYER,
    ACTOR_STAGE_ENTITY,
    ACTOR_STAGE_ACTOR
};

#define ACTOR_CATEGORY(type) (1 << (type) | ACTOR_CATEGORY_ANY)
#define ACTOR_CATEGORY_ANY 0x80
#define ACTOR_CATEGORY_ENTITIES 0x24    // StageEntity: its type and one more of its own

// Something with a place in the world.
class Actor : public Object {
public:
    Vec3 position;
    Vec3 lastPosition;
    Vec3 lastStep;                  // how far it moved in the frame before
    Vec3 centerOffset;              // from position to its middle
    Vec3s rotation;
    Vec3s lastRotation;             // where setDirectionalVelocity3D() goes
    fx32 velH;                      // along the ground
    fx32 targetVelH;
    fx32 accelV;                    // negative: down
    fx32 targetVelV;                // the fastest it falls
    fx32 accelH;
    u32 unkC8;
    Vec3 velocity;
    Vec3 targetVelocity;
    Vec3 scale;
    Vec3 accel;                     // for one frame: from wind and such
    Vec3 velocityLimit;
    u8 actorType;                   // ActorType
    bool visible;
    s8 linkedPlayerID;              // the player it is there for, or -1
    u8 actorCategory;               // the bits of Stage's freeze flags it listens to

    Actor();
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual bool preDestroy();
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual bool preRender();
    virtual void postRender(BaseReturnState state);
    virtual ~Actor();
    virtual void setX(fx32 x);
    virtual void moveX(fx32 offset);

    void linkPlayer(s8 playerID);

    void applyVelocity();
    void applyDirectionalVelocity(s16 rotation);
    void applyDirectionalVelocity3D();
    void applyVelocityToPosition(const Vec3& step);
    Vec3 applyAcceleration(const Vec3& speed) const;       // within velocityLimit
    void setDirectionalVelocity3D();
    void updateHorizontalVelocity();                // velocity towards targetVelocity
    void updateVerticalVelocity();
    void updateHorizontalVelocityClamped();         // velH towards targetVelH
    void updateVerticalVelocityClamped();
    void updateVelocityClamped();
    void attenuateAcceleration();
    Vec3 getCenteredPosition() const;

    u32 getActorCount(u16 objectID);
    static void setSpawnParams(const Vec3* position, const Vec3s* rotation, const fx32* scale, const s8* playerID);
    static Actor* spawnActor(u16 objectID, u32 settings, const Vec3* position, const Vec3s* rotation, const fx32* scale, const s8* playerID);

    static const Vec3* spawnPosition;
    static const Vec3s* spawnRotation;
    static const s8* spawnPlayerLink;
    static const fx32* spawnScale;
};
CHECK_SIZEOF(Actor, 0x120);
