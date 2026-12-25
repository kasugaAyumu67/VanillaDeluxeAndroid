#pragma once

#include "Actors/BalanceLift.hpp"
#include "Actors/Lift.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TextureHelper.hpp"

// A straight line, 2 pixels wide.
class BalanceLinePicture {
public:
    Texture texture;
    TextureInfo info;

    void setup() { TextureHelper::setupTexture(texture, info, 0, 0, 0); }
    void render(const Vec3& position, fx32 length, u16 angle);     // up from there
    bool load();
    static void* loadFile();
};
CHECK_SIZEOF(BalanceLinePicture, 0x10);

// Two lifts that hang from a line over two pulleys: the one with a player on it goes down and pulls the other one up.
// When one gets to its pulley, both fall. Object 0xAC, its position is that of the left pulley.
class LiftBalance : public LiftBase {
public:
    typedef bool (LiftBalance::*StateFunction)(void* arg);
    typedef void (LiftBalance::*RenderFunction)();

    enum Setting {
        SETTING_WIDTH = 0xF,                // these three in tiles
        SETTING_RIGHT_LENGTH = 0xF0,
        SETTING_LEFT_LENGTH = 0xF00,
        SETTING_EVENT = 0x10000000          // there only while its event is on
    };

    enum { LEFT_LIFT, RIGHT_LIFT, LIFT_COUNT };

    enum LiftBit {                          // of getLiftsInUse()
        RIGHT_BIT = 1,
        LEFT_BIT = 2
    };

    Model pulley;
    BalanceLinePicture line;
    RenderFunction renderFunction;
    StateFunction updateFunction;
    BalanceLiftHandle lifts[LIFT_COUNT];
    Vec3 scoreOffset;                       // the lift the player was on when they came loose, from its own position
    fx32 startLength;                       // of the line at the left
    fx32 width;
    fx32 totalLength;                       // of the line at both sides
    fx32 leftLength;
    fx32 speed;                             // how fast leftLength gets longer
    u32 needsEvent;
    s16 pulleyAngle;
    s8 updateStep;                          // -1: the state ends
    u8 timer;
    s8 scorePlayerID;                       // -1: nobody

    LiftBalance() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~LiftBalance() {}
    virtual bool updateMain();

    bool fallenState(void* arg);
    bool breakState(void* arg);
    bool moveState(void* arg);
    bool weighState(void* arg);             // somebody is on a lift: it moves in a moment
    bool restState(void* arg);
    bool hiddenState(void* arg);

    s32 getLiftsInUse() const;              // LiftBit
    void dropLifts();
    void swingLifts();
    void placeLifts();
    void destroyLifts();
    void spawnLifts();
    void clearLifts();
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    void render();
    void renderNothing();
    void renderPulleys();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;

private:
    bool isTurnedOff() const;
};
CHECK_SIZEOF(LiftBalance, 0x4DC);

inline bool isSet(const LiftBalance::StateFunction& function) { return *(const u32*)&function != 0; }
