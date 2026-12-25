#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Graphics/Model.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/Collider.hpp"

// The flagpole at the end of a level: object 0x24. The tiles have the pole; this is its flag, the base that players
// stand on, and what happens when one gets there. Mega Mario breaks the pole off, and it flies away as one model.
class Flagpole : public StageEntity3DAnm {
public:
    typedef bool (Flagpole::*StateFunction)();

    enum Setting { SETTING_SECRET_EXIT_SHIFT = 28 };        // not 0: the red flag

    enum Points {                           // from 1, as an index of Effect::pointsPictures
        POINTS_NONE = 0,
        POINTS_8000 = 8,
        POINTS_ONE_UP = 9
    };

    enum { HEIGHT_COUNT = 8 };

    const StateFunction* updateFunction;
    Model wholeModel;                       // the pole and the flag in one
    Vec3 flagPosition;
    Vec3 colliderScale;
    Collider baseCollider;
    ActiveCollider aboveCollider;           // nobody gets over the pole
    ActiveCollider topCollider;
    fx32 pointsY;                           // where the points show; they rise while the player slides down
    fx32 poleX;
    fx32 poleTopY;
    fx32 poleBottomY;
    u32 isSecretExit;
    u16 topTouched;                         // the player is at the very top: for a 1-Up
    u16 lastTopTouched;                     // the same in the frame before
    u16 points;                             // Points
    u16 grabbedPlayerID;
    u8 unk758[2];
    u8 isBroken;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Flagpole() {}

    bool endState();
    bool slideState();
    bool brokenState();
    bool waitState();
    void removePoleTiles();
    bool checkGrabbed();                    // true when a player has just got to it
    bool updateState();
    bool switchState(const StateFunction& function);

    static void aboveCallback(ActiveCollider& self, ActiveCollider& other);
    static void topCallback(ActiveCollider& self, ActiveCollider& other);
    static void baseTopCallback(StageActor& self, StageActor& other);
    static void baseSideCallback(StageActor& self, StageActor& other);

    static bool loadResources();
    static Object* construct();

    static const fx32 brokenVelocitiesX[2];         // by direction
    static const u16 heightPoints[HEIGHT_COUNT];    // Points, by how far below the top it was grabbed
    static const s32 heightScores[HEIGHT_COUNT];
    static const AcConfig poleAcConfig;
    static const AcConfig topAcConfig;
    static const AcConfig aboveAcConfig;
    static const ColliderInfo baseColliderInfo;

    static const StateFunction slideFunction;
    static const StateFunction waitFunction;
    static const StateFunction brokenFunction;
    static const StateFunction endFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Flagpole, 0x75C);
