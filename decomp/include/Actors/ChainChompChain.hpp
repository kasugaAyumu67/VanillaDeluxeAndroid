#pragma once

#include "Graphics/Model.hpp"
#include "Math/Vec.hpp"

class ChainChompChainLink {
public:
    typedef void (ChainChompChainLink::*StateFunction)();

    StateFunction updateFunction;
    Vec3 origin;                    // where the chain puts it
    Vec3 position;                  // where it is drawn
    Vec2 velocity;
    fx32 offsetY;                   // from origin to position, while the chain swings

    ChainChompChainLink() {}
    ~ChainChompChainLink() {}

    void explode();
    void update();
    void create();
    void moveState();
    void idleState();
};
CHECK_SIZEOF(ChainChompChainLink, 0x38);

// Links from a Chain Chomp to its post, the first one next to the Chain Chomp. Each state moves them; it gets the position
// of the Chain Chomp.
class ChainChompChain {
public:
    typedef void (ChainChompChain::*StateFunction)(const Vec3& position);

    enum { LINK_COUNT = 7, TRAIL_LENGTH = 32 };

    StateFunction updateFunction;
    Vec3 origin;                    // the end at the post
    ChainChompChainLink links[LINK_COUNT];
    Vec2 trail[TRAIL_LENGTH];       // where a loose chain was in the last frames: a ring; each link is two frames behind
    Model linkModel;
    u32 visible;                    // the model could be made
    Vec3 linkScale;
    fx32 looseDistanceY;
    fx32 reboundStrength;           // of the swing after it was pulled tight
    u16 reboundAngle;
    u8 trailIndex;                  // the newest one

    void explode();
    void loosen(const Vec3& position);          // it isn't tied to the post anymore
    void tighten();
    void render();
    void update(const Vec3& position);
    void create(const Vec3& origin);

    void explodeState(const Vec3& position);
    void looseState(const Vec3& position);
    void defaultState(const Vec3& position);    // it lies on the ground
    void tightState(const Vec3& position);
    void pulledState(const Vec3& position);     // straight from the Chain Chomp towards the post

    Vec3 getLinkPosition(u8 index) const;       // of the trail
    void updateLinkDistance(const Vec3& position, fx32 length);
    void updateLinkGravity(const Vec3& position);

    bool prepareModel();
    static void loadModel();

    static const fx32 defaultLinkScale;
    static const fx32 defaultLooseDistance;

private:
    ChainChompChainLink* linksEnd() { return links + LINK_COUNT; }
    void putInTrail(u32 index, const Vec3& position);
};
CHECK_SIZEOF(ChainChompChain, 0x3D0);
