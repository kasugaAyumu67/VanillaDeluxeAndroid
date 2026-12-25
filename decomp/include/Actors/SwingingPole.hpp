#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/LineController.hpp"
#include "Physics/Pendulum.hpp"

// Draws the pole, 8 pixels wide, and its lower end.
class PoleRenderer {
public:
    Texture texture;
    TextureInfo poleInfo;
    TextureInfo endInfo;
    u32 bottomLeftTexCoord;                 // for G3_DirectTexCoord()
    u32 bottomRightTexCoord;
    fx16 length;                            // in units of 64 pixels

    void render(const Vec3& position, u16 angle);
    void create(fx32 length);
    void setupTextures();
    void setLength(fx32 length);
    bool prepareTexture();
    static void loadTexture();
};
CHECK_SIZEOF(PoleRenderer, 0x24);

// A pole that hangs from a wheel. Players that hold it make it swing with left and right, and up and down stop it. Some move
// along a line. Object 0xB8.
class SwingingPole : public StageEntity {
public:
    typedef bool (SwingingPole::*StateFunction)();

    enum Setting {
        SETTING_LENGTH = 7,                 // in tiles, less 4
        SETTING_ON_LINE = 0x10,
        SETTING_ON_LINE_SHIFT = 4,
        SETTING_LINE_LEFT = 0x100,          // where it starts to
        SETTING_LINE_LEFT_SHIFT = 8
    };

    enum AmplitudeChange { SWING_OUT, SWING_MORE, SWING_LESS };

    Model model;
    PoleRenderer renderer;
    StraightPendulum pendulum;
    LineController lineController;
    Vec3s wheelRotation;
    StateFunction updateFunction;
    fx32 length;
    s16 phase;                              // of the swing: its angle is the sine of this, times amplitude
    s16 phaseSpeed;                         // long ones are slower
    s16 lastPhase;
    s16 amplitude;                          // an angle
    s16 pushForce;                          // how much amplitude changes, by AmplitudeChange
    s16 stopForce;
    s16 dragForce;
    s16 wheelSpeed;
    s8 updateStep;
    u8 holderCount;
    u8 onLine;
    u8 turnTimer;                           // it rests at an end of its line

    SwingingPole() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SwingingPole();
    virtual bool updateMain();

    bool mainState();
    void updateAmplitude(s32 pushX, s32 stopping);
    void updateAngle();
    s32 getHolderKeys(s32& pushX, s32& pushes, s32& stops);     // of all who hold it; returns how many do

    void updateState();
    bool switchState(StateFunction function);

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    static bool loadResources();
    static Object* construct();

    static const s16 lineWheelSpeeds[2];    // by SETTING_LINE_LEFT
    static const fx32 lineSpeeds[2];
    static const ActorProfile profile;
};
CHECK_SIZEOF(SwingingPole, 0x5A4);

inline bool isSet(const SwingingPole::StateFunction& function) { return *(const u32*)&function != 0; }
