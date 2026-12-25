#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Physics/Collider.hpp"
#include "Physics/LineController.hpp"

// Blocks in the shape of an arch: a bar on top and a leg below each end.
class ArchPicture {
public:
    Texture texture;
    TextureInfo info;
    u32 barEndBottom;                       // texture coordinates, for G3_DirectTexCoord
    u32 barEndTop;
    u32 legBottomLeft;
    u32 legBottomRight;
    fx16 left;                              // of the arch, in units of 64 pixels like the next ones
    fx16 right;
    fx16 leftLegRight;
    fx16 legBottom;
    fx16 rightLegLeft;

    void render(const Vec3& position);
    void setup(s32 width, s32 legHeight);   // tiles
    bool load();
    static void* loadFile();

    void draw();
    void setSize(s32 width, s32 legHeight);
    void setTexCoords(s32 width, s32 legHeight);
};
CHECK_SIZEOF(ArchPicture, 0x2C);

// An arch that a wheel pulls along the dotted lines, and the players in or on it with it. Object 0xD1.
class ArchLift : public StageEntity {
public:
    typedef bool (ArchLift::*StateFunction)(void* arg);

    enum Setting {
        SETTING_WIDTH = 3,                  // tiles, less 4
        SETTING_LEG_HEIGHT = 0x3000,        // tiles, less 3
        SETTING_LEFTWARDS = 0x10000,
        SETTING_WAITS = 0x100000,           // until a player touches it
        SETTING_SPEED = 0x3000000
    };

    enum { WHEEL_NODE = 2, SPEED_COUNT = 4 };

    Model wheel;
    ArchPicture picture;
    Collider barCollider;
    Collider leftLegCollider;
    Collider rightLegCollider;
    LineController line;
    Vec3 movedFrom;                         // its position in the frame before
    bool playersTouch[2];
    StateFunction updateFunction;
    s16 wheelSpeed;
    s16 wheelAngle;
    s8 updateStep;
    bool touched;
    u8 turnTimer;                           // frames it stands still at a line's end

    ArchLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~ArchLift() {}
    virtual bool updateMain();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    bool moveState(void* arg);
    bool waitState(void* arg);
    void movePlayers();
    void pushSideways(StageActor& other, const Collider& collider);
    void noteTouch(StageActor& other);
    void setPlayerTouches(s8 playerID);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void modelCallback(NNSG3dRS* rs);
    static void rightLegSideCallback(StageActor& self, StageActor& other);
    static void leftLegSideCallback(StageActor& self, StageActor& other);
    static void barSideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();

    static const s16 wheelSpeeds[2][SPEED_COUNT];       // by SETTING_LEFTWARDS
    static const s16 lineSpeeds[2][SPEED_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(ArchLift, 0x68C);

inline bool isSet(const ArchLift::StateFunction& function) { return *(const u32*)&function != 0; }
