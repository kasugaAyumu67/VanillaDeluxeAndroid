#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

class Lakithunder;

enum { SFX_THUNDER = 0x5D };

// The lightning that Lakithunder makes: it grows down from his cloud. Object 0x61.
class LightningBolt : public StageEntity {
public:
    typedef bool (LightningBolt::*StateFunction)(s32 arg);

    enum { EMITTER_COUNT = 3 };

    StateFunction updateFunction;
    Lakithunder* lakithunder;
    Vec3 hitPositions[2];                   // where each player was hit
    FxRect hitbox;
    fx32 halfHeight;
    fx32 depth;                             // of the hitbox's middle, below him
    u32 boltEmitterIDs[EMITTER_COUNT];
    u32 groundEmitterIDs[EMITTER_COUNT];
    u16 endTimer;
    u16 groundTimer;
    u16 shakeTimer;
    u16 growTimer;
    u16 shrinking;
    u8 shakes;                              // bool: the screen
    u8 ending;
    u8 timer;
    s8 updateStep;                          // -1: the state ends
    u8 playerHit[2];

    LightningBolt() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~LightningBolt() {}
    virtual bool updateMain();

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    void setLakithunder(Lakithunder* owner);
    static LightningBolt* spawn(const Vec3& position);
    bool strikeState(s32 arg);
    bool updateState(s32 arg);
    bool switchState(StateFunction function, s32 arg);

    static Object* construct();

    static const AcConfig acConfig;
    static const s32 burnSFX[2];            // by player
    static const ActorProfile profile;

private:
    void applyHitbox();
};
CHECK_SIZEOF(LightningBolt, 0x460);

inline bool isSet(const LightningBolt::StateFunction& function) { return *(const u32*)&function != 0; }
