#pragma once

#include "Actors/SwayingMushroom.hpp"

// A mushroom that comes out of the ground in the Mega Goomba's room, where it is the way to the key. It has its own copies
// of what draws a StretchingMushroom: ov049 is there without that one's overlay.

// Its cap: pieces 16 pixels wide, an end on each side and any number of middle ones. Points as in MushroomPictures.hpp.
class RisingMushroomCap {
public:
    Texture texture;
    TextureInfo info;
    fx16 top;
    fx16 bottom;
    fx16 left;
    fx16 rightEnd;                          // where the last piece begins

    void render(const Vec3& position);
    void setup(fx32 y, s32 middles);
    void setY(fx32 y);                      // of its middle
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(RisingMushroomCap, 0x18);

// Straight. The position is its foot.
class RisingMushroomStem {
public:
    Texture texture;
    u32 topParams;                          // textures: just below the cap,
    u32 params;                             // and the rest, which repeats
    u32 paletteParams;

    void render(const Vec3& position, fx32 fullHeight, fx32 height);
    void setup();
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(RisingMushroomStem, 0x14);

class RisingMushroomPicture {
public:
    RisingMushroomCap cap;
    RisingMushroomStem stem;
    fx32 fullHeight;
    fx32 height;

    void setHeight(fx32 height);
    void render(const Vec3& position);      // of its foot
    void setup(fx32 fullHeight, fx32 height, s32 middles);
    bool load();
    static void loadFiles();
};
CHECK_SIZEOF(RisingMushroomPicture, 0x34);

// Object 0xC0. It comes with its event, and gets taller under a player like a StretchingMushroom.
class RisingMushroom : public LiftBase {
public:
    typedef bool (RisingMushroom::*StateFunction)(void* arg);
    typedef void (RisingMushroom::*RenderFunction)();

    enum ObjectID { RISING_MUSHROOM_ID = 0xC0 };

    enum Setting {
        SETTING_WIDTH = 0xF,                // of the cap: its middle pieces
        SETTING_HEIGHT = 0xF0,              // in 16 pixels, less 1, like the next one
        SETTING_TARGET = 0xF00,             // the height it gets
        SETTING_COMES_BACK = 0x1000         // to its first height, without a player
    };

    MushroomPlatforms platforms;
    RisingMushroomPicture picture;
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
    bool playerTouches;                     // its collider: one that is about to land on it, too

    RisingMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~RisingMushroom() {}
    virtual bool updateMain();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool returnState(void* arg);            // to its first height, or stay there
    bool stretchState(void* arg);           // SETTING_COMES_BACK: while a player is on it
    bool stretchOnceState(void* arg);
    bool waitState(void* arg);
    bool hiddenState(void* arg);            // until its event comes
    bool checkEventOver();                  // then it goes
    void makeSmoke();
    s32 isPlayerOn();                       // 0, else 1 or 2: 1 when it is on ground for its CollisionMgr too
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
    void updateCollider();
};
CHECK_SIZEOF(RisingMushroom, 0x5A0);

inline bool isSet(const RisingMushroom::StateFunction& function) { return *(const u32*)&function != 0; }
