#pragma once

#include "Graphics/OAM.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"

enum {
    SFX_FIREBALL_HIT = 0x125        // it hits something that doesn't mind
};

class Fireball {
public:
    typedef bool (Fireball::*StateFunction)(void* arg);

    enum OwnerType {                // up to 1 it is the player's number
        OWNER_PIRANHA_PLANT = 2,
        OWNER_FIRE_BRO = 3,
        OWNER_COUNT
    };

    enum PiranhaDirection {         // bits
        PIRANHA_LEFT = 1,
        PIRANHA_DOWN = 2
    };

    enum Animation { ANIMATION_FLY, ANIMATION_TRAIL };

    StateFunction updateFunction;
    Vec3 position;
    Vec3 lastPosition;
    Vec3 velocity;
    Vec3 scale;
    Vec3s rotation;
    OAM::Anim anim;
    fx32 accelY;
    fx32 targetVelocityY;
    u32 unk78;
    u32 unk7C;
    bool active;
    s8 ownerType;                   // OwnerType
    s8 playerID;
    s8 updateStep;
    u8 drawFlags;                   // OAM::Flags
    u8 direction;                   // StageActor::Direction, of a Piranha Plant's PiranhaDirection
    u8 id;                          // its place among all of them
    u8 trailTimer;
    u8 viewID;

    Fireball();
    virtual ~Fireball();

    bool create(s8 ownerType, const Vec3& position, u8 direction, const Vec3* unused, u8 id);
    void createPlayer();
    void createPiranhaPlant();
    void createFireBro();
    void destroy();
    void extinguish();              // with some smoke
    void destroyEnemy();            // a player's only gets an update
    void update();

    bool switchState(StateFunction function, void* arg);
    bool playerState(void* arg);
    bool piranhaPlantState(void* arg);
    bool fireBroState(void* arg);

    void updateDrawPriority(const Vec3& position);          // behind water and such
    void updateVerticalVelocity();
    bool updatePlayerCollider();                            // both true when it hit something
    bool updateEnemyCollider();
    void applyBouncePlayer(u32 steepness, bool uphill);     // uphill: the ground rises to the right
    void applyBounceEnemy(u32 steepness, bool uphill);
    static void playerActiveCallback(ActiveCollider& self, ActiveCollider& other);

    enum { COUNT = 16 };

    static const s16 rotationsY[2];                         // by direction
    static const fx32 piranhaVelocitiesY[2];                // [1]: when the player is far away
    static const fx32 fireBroVelocitiesX[2];
    static const fx32 piranhaVelocitiesX[2];
    static const fx32 playerVelocitiesX[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const FxRect activeBox;
    static const AcConfig enemyAcConfig;
    static const AcConfig playerAcConfig;
    static const fx32 playerBounceVelocitiesX[CollisionMgr::STEEPNESS_COUNT][2];    // [1]: downhill
    static const fx32 playerBounceVelocitiesY[CollisionMgr::STEEPNESS_COUNT][2];
    static const fx32 enemyBounceVelocitiesX[CollisionMgr::STEEPNESS_COUNT][2];
    static const fx32 enemyBounceVelocitiesY[CollisionMgr::STEEPNESS_COUNT][2];
    static GXOamAttr* const pictures[8];
    static const OAM::Anim::FrameEntry animations[2];       // by Animation
    static ActiveCollider activeCollider;                   // for whichever is updated now
    static PlatformMgr platformManagers[COUNT];             // by id
    static CollisionMgr collisionManagers[COUNT];

private:
    bool isOut() const;
    void burst();
    bool hitsEnemyTarget(Player*& player) const;
};
CHECK_SIZEOF(Fireball, 0x8C);

inline bool isSet(const Fireball::StateFunction& function) { return *(const u32*)&function != 0; }

// All of them, in the stage's scene.
class FireballHandler {
public:
    enum { FIREBALL_COUNT = Fireball::COUNT };

    Fireball fireballs[FIREBALL_COUNT];

    FireballHandler();
    virtual ~FireballHandler();
    bool init() const;
    bool spawn(s8 ownerType, const Vec3& position, u8 direction, const Vec3* unused);
    void destroyEnemy();
    void update();
    void render();
};
CHECK_SIZEOF(FireballHandler, 0x8C4);

namespace Fireballs {

// False when there are too many already.
bool spawnFireBroFireball(const Vec3& position, u8 direction);
bool spawnPiranhaPlantFireball(const Vec3& position, u8 direction, const Vec3* unused);
bool spawnPlayerFireball(s8 playerID, const Vec3& position, u8 direction);
bool spawn(s8 ownerType, const Vec3& position, u8 direction, const Vec3* unused);
void destroyEnemyFireballs();
bool loadResources();
bool init();
void update();
void render();

enum { PLAYER_LIMIT = 2, ENEMY_LIMIT = 12 };

extern s8 activeFireballs[Fireball::OWNER_COUNT];           // by OwnerType
extern FireballHandler* fireballHandler;

}
