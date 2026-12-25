#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Texture.hpp"
#include "Physics/Collider.hpp"

// A soft block of bricks, 96 pixels wide and 64 high: object 0xE9. One kind throws up what stands on it, by itself, the
// other only gives way under it.
class BouncyBricks : public StageEntity {
public:
    typedef void (BouncyBricks::*StateFunction)();

    enum Type {
        TYPE_BOUNCING,
        TYPE_SINKING
    };

    enum { SETTING_TYPE_SHIFT = 28 };
    enum { ROWS = 8 };                      // of the picture; it bulges in the middle when it gets lower

    Collider collider;
    u32 unk460[8];
    Texture texture;
    u32 textureParams;
    u32 paletteParams;
    StateFunction updateFunction;
    u32 type;                               // Type
    s32 waitTimer;                          // until it begins to stretch or to shrink
    u16 unk4A0;
    fx16 rowHeight;                         // in units of 256 pixels

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BouncyBricks() {}
    virtual bool updateMain();

    void updateState();
    void setType(u32 type);
    void bounceState();
    void sinkState();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

private:
    void throwUp();
};
CHECK_SIZEOF(BouncyBricks, 0x4A4);
