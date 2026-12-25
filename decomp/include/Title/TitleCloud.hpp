#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"

class TitleDemo;

// The cloud that Bowser Jr. sends to the castle: object 305. Its lightning strikes three times.
class TitleCloud : public Actor {
public:
    typedef void (TitleCloud::*StateFunction)();

    enum State {
        STATE_GONE,
        STATE_COMING,
        STATE_THUNDER,
        STATE_LEAVING,
        STATE_COUNT
    };

    enum {
        STRIKE_COUNT = 3,
        LIGHTNING_PARTS = 5,        // particles from PARTICLE_TITLE_LIGHTNING_GLOW on
        STRIKE_FLASHES = 1,         // of strike: while the lightning is there
        STRIKE_NONE = 0xF0
    };

    u8 strike;                      // which one in the upper four bits
    u8 state;                       // State
    s16 swayAngle;
    fx16 particleScale;
    s32 timer;
    fx32 swayWidth;
    TitleDemo* demo;
    u32 cloudEmitters[2];
    u32 lightningEmitters[LIGHTNING_PARTS];
    u32 smokeEmitter;
    u32 unk154;                     // two more emitters that nothing uses
    u32 unk158;

    TitleCloud();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~TitleCloud();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    void runSmoke();                // out of the castle
    void runLightning(s32 number);
    void runCloud();
    void setLight(s32 brightness);  // of the whole scene, 0 to 31
    void sway(s32 speed, s32 slowing);

    void updateGone();
    void updateComing();
    void updateThunder();
    void updateLeaving();

    static const StateFunction stateFunctions[STATE_COUNT];
    static const fx32 strikesX[STRIKE_COUNT];
};
CHECK_SIZEOF(TitleCloud, 0x15C);

inline bool isSet(const TitleCloud::StateFunction& function) { return *(const u32*)&function != 0; }
