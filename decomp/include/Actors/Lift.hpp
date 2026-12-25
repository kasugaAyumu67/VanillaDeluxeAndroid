#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Physics/Platform.hpp"

// A lift's picture: two ends, 16 pixels wide each, and between them a middle as long as needed.
class LiftPicture {
public:
    enum Flag { MIRRORED = 1 };

    Texture texture;
    TextureInfo leftEnd;
    TextureInfo middle;
    TextureInfo rightEnd;
    Vec3 scale;
    u8 flags;                               // Flag

    void setScale(fx32 scale);
    // offset: from the position to the upper left corner.
    void render(const Vec3& position, const Vec3& offset, fx32 width, u16 angle);
    void setup(u8 flags);
    void setupTextures();
    bool load(u32 fileID);
    static void loadFile(u32 fileID);
};
CHECK_SIZEOF(LiftPicture, 0x34);

// What all kinds of thin lifts come from: each is drawn a little farther back than the one before it.
class LiftBase : public StageEntity {
public:
    enum { DEPTH_COUNT = 32 };

    LiftBase() {}
    virtual s32 onCreate();
    virtual ~LiftBase() {}

    static bool resetDepth();

    static u8 nextDepth;
};
CHECK_SIZEOF(LiftBase, 0x3F4);

// A lift that can appear and disappear.
class Lift : public LiftBase {
public:
    enum SizeState {
        SIZE_HIDDEN,
        SIZE_GROWING,                       // it swings around its full size
        SIZE_FULL,
        SIZE_SHRINKING
    };

    LiftPicture picture;
    s16 size;
    s16 swing;
    u16 swingAngle;
    u8 sizeState;                           // SizeState

    Lift() {}
    virtual s32 onCreate();
    virtual bool onPrepareResources();
    virtual ~Lift() {}

    void show();                            // at once
    void shrink();
    void grow();
    void updateSize();
    void hide();                            // at once
    bool isHidden() const { return sizeState == SIZE_HIDDEN; }

    static bool loadResources();
};
CHECK_SIZEOF(Lift, 0x430);

// Goes up and down. Object 0xA1.
class VerticalLift : public Lift {
public:
    typedef bool (VerticalLift::*StateFunction)(void* arg);

    enum Setting { SETTING_WIDTH = 7 };     // tiles, less one; the others are LiftPath's

    RotatingPlatform platform;
    fx32 ends[2];
    Vec3 spawnPosition;
    Vec3 pictureOffset;
    StateFunction updateFunction;
    fx32 width;
    u32 needsEvent;
    s16 speed;
    s8 updateStep;
    u8 backward;
    u8 startsBackward;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~VerticalLift() {}
    virtual bool updateMain();

    bool moveState(void* arg);
    bool hiddenState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();
    static const s16 speeds[2];
    static const ActorProfile profile;
};
CHECK_SIZEOF(VerticalLift, 0x4E0);

// Goes left and right. Objects 0xA2 and 0xA3.
class HorizontalLift : public Lift {
public:
    typedef bool (HorizontalLift::*StateFunction)(void* arg);

    enum Setting { SETTING_WIDTH = 0xF };   // tiles, less one; the others are LiftPath's

    StateFunction updateFunction;
    RotatingPlatform platform;
    FxRect viewBox;
    Vec3 pictureOffset;
    fx32 offset;                            // from its position: that doesn't change
    fx32 ends[2];                           // of the offset
    fx32 width;
    fx32 halfWidth;
    u32 needsEvent;
    s16 speed;
    s16 step;
    s8 updateStep;
    u8 startDirection;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~HorizontalLift() {}
    virtual bool updateMain();
    virtual bool skipRender();

    bool moveState(void* arg);
    bool hiddenState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static Object* construct();
    static Object* construct163();
    static const s16 speeds[2];
    static const ActorProfile profile;
    static const ActorProfile profile163;
};
CHECK_SIZEOF(HorizontalLift, 0x4E8);

inline bool isSet(const VerticalLift::StateFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const HorizontalLift::StateFunction& function) { return *(const u32*)&function != 0; }
