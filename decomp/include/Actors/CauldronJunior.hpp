#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

enum { CAULDRON_BONE_COUNT = 7, CAULDRON_BONE_MODELS = 5 };

// How Dry Bowser's bones fly into the cauldron: each to the same place, along a curve of its own.
class BoneThrow {
public:
    Vec3 target;
    fx32 curvatures[CAULDRON_BONE_COUNT];
    fx32 heights[CAULDRON_BONE_COUNT];      // of the curve over the straight way, now
    fx32 stepsX[CAULDRON_BONE_COUNT];       // the straight way, in a frame
    fx32 stepsY[CAULDRON_BONE_COUNT];
    s32 durations[CAULDRON_BONE_COUNT];     // frames
    s32 frames[CAULDRON_BONE_COUNT];

    BoneThrow();
    ~BoneThrow();

    void start(const Vec3& target, const Vec3& position, s32 bone, fx32 height, s32 duration);
    bool update(Vec3& position, s32 bone);          // true when it has arrived
};
CHECK_SIZEOF(BoneThrow, 0xB8);

// Object 0x74, Bowser Jr. with his cauldron in the last castle: he throws in his father's bones, and the giant Bowser comes
// out of it.
class CauldronJunior : public StageEntity {
public:
    typedef bool (CauldronJunior::*StateFunction)(s32 arg);

    enum ObjectID { CAULDRON_JUNIOR_ID = 0x74 };

    enum CauldronAnimation {
        CAULDRON_SHAKES,
        CAULDRON_BOILS,
        CAULDRON_SWELLS
    };

    enum JuniorAnimation {
        JUNIOR_NOTICES,
        JUNIOR_THROWS,
        JUNIOR_CHEERS,
        JUNIOR_IS_GLAD,
        JUNIOR_LAUGHS,
        JUNIOR_WAITS,
        JUNIOR_WATCHES
    };

    enum BoilPhase {                        // phase in boilState()
        BOIL_STARTS,
        BOIL_GOES_ON,
        BOIL_SHAKES,
        BOIL_SWELLS
    };

    ModelAnm cauldronModel;
    ModelAnm juniorModel;
    ModelAnm unusedModel;
    Model boneModels[CAULDRON_BONE_MODELS];
    Animation bibAnimation;                 // where his bib is
    BoneThrow boneThrow;
    Vec3 brewPosition;                      // what is in the cauldron, when it was drawn last
    u32 steamEmitter;
    u32 fireEmitters[2];
    u16 steamTime;
    Vec3 juniorPosition;
    Vec3s juniorRotation;
    Vec3 juniorScale;
    fx32 bibFrame;
    Vec3 bonePositions[CAULDRON_BONE_COUNT];
    Vec3s boneRotations[CAULDRON_BONE_COUNT];
    Vec3 boneTarget;
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    s16 phase;                              // in waitState(): the player is there
    s16 timer;
    s16 soundTimer;                         // in throwState(): it was played
    u8 wigglingBone;
    u8 lastWigglingBone;
    u8 wiggleTimer;
    u8 wiggleCount;                         // WIGGLE_OVER: the next bone
    bool cauldronBroken;
    bool fightIsOn;                         // the giant Bowser tells him when his roar ends
    bool bonesVisible;

    CauldronJunior() {}
    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~CauldronJunior() {}
    virtual bool updateMain();

    void updateBrewPosition();
    bool updateState();
    bool leaveState(s32 arg);               // the fight is on: he joins it as BowserJr
    bool laughState(s32 arg);
    bool turnToPlayerState(s32 arg);
    bool cheerState(s32 arg);
    bool boilState(s32 arg);
    bool turnToCauldronState(s32 arg);
    bool throwState(s32 arg);
    bool noticeState(s32 arg);
    bool waitState(s32 arg);
    bool switchState(StateFunction function, s32 arg);

    static bool loadResources();
    static Object* construct();

    static const u8 wiggleCounts[4];        // these by bone, of the first four
    static const u8 wiggleTimes[4];
    static const s16 wiggleAngles[4];
    static const s16 wiggleMiddles[4];
    static const u8 boneModelIDs[CAULDRON_BONE_COUNT];      // these by bone
    static const fx32 throwHeights[CAULDRON_BONE_COUNT];
    static const s32 throwDurations[CAULDRON_BONE_COUNT + 1];
    static const s16 boneAngles[CAULDRON_BONE_COUNT][3];
    static const VecFx32 boneOffsets[CAULDRON_BONE_COUNT];  // from him, to the left
    static const CollisionMgr::PointSensor bottomSensor;
    static const ActorProfile profile;

private:
    void updateFire();
    void updateSteam(u32 particleID);
};
CHECK_SIZEOF(CauldronJunior, 0xAD0);

inline bool isSet(const CauldronJunior::StateFunction& function) { return *(const u32*)&function != 0; }
