#pragma once

#include "Actors/SwayingMushroom.hpp"

// A mushroom that gets taller or lower while a player stands on it. Object 0xBF.
class StretchingMushroom : public LiftBase {
public:
    typedef bool (StretchingMushroom::*StateFunction)(void* arg);
    typedef void (StretchingMushroom::*RenderFunction)();

    enum Setting {
        SETTING_WIDTH = 0xF,                // of the cap: its middle pieces
        SETTING_HEIGHT = 0xF0,              // in 16 pixels, less 1, like the next one
        SETTING_TARGET = 0xF00,             // the height it gets
        SETTING_COMES_BACK = 0x1000         // to its first height, without a player
    };

    MushroomPlatforms platforms;
    StretchingMushroomPicture picture;
    RenderFunction renderFunction;
    StateFunction updateFunction;
    fx32 height;
    fx32 firstHeight;
    fx32 targetHeight;
    fx32 halfWidth;                         // of the top platform
    s16 speed;
    s8 updateStep;
    bool needsEvent;                        // it is only there while its event is on
    bool comesBack;
    u8 timer;
    bool playerTouches;                     // its collider: one that is about to land on it, too
    u8 type;                                // StretchingMushroomCap::Type

    StretchingMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~StretchingMushroom() {}
    virtual bool updateMain();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool vanishState(void* arg);
    bool returnState(void* arg);            // to its first height, or stay there
    bool stretchState(void* arg);           // SETTING_COMES_BACK: while a player is on it
    bool stretchOnceState(void* arg);
    bool waitState(void* arg);
    bool hiddenState(void* arg);
    void makeSmoke();
    s32 isPlayerOn();                       // 0, else 1 or 2: 1 when it is on ground for its CollisionMgr too
    void playSound();
    void stretchTo(fx32 height);
    void placePlatforms(const Vec2& center, fx32 height);
    void unlinkPlatforms();
    void linkPlatforms();
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    void renderPicture();
    void renderNothing();

    static void touchCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const AcConfig colliderConfig;
    static const ActorProfile profile;

private:
    bool isEventOn() const;
    void updateCollider();
};
CHECK_SIZEOF(StretchingMushroom, 0x5A0);

inline bool isSet(const StretchingMushroom::StateFunction& function) { return *(const u32*)&function != 0; }
