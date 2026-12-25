#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/BoxPicture.hpp"
#include "Physics/Collider.hpp"
#include "Physics/Platform.hpp"

// A box of any size that goes up and down or left and right, with a pause at each end. It can have spikes on one or two
// sides. All of them move together: where one starts follows from the time. Object 0xA8.
class SpikedBoxLift : public StageEntity {
public:
    typedef bool (SpikedBoxLift::*StateFunction)(void* arg);

    enum Setting {
        SETTING_WIDTH = 0xF,                // tiles, less one
        SETTING_HEIGHT = 0xF0,              // the same
        SETTING_SPEED = 0x300,
        SETTING_DISTANCE = 0x7000,          // tiles
        SETTING_BACKWARD = 0x8000,          // left or down from its place instead of right or up
        SETTING_PAUSE_FORWARD = 0xF0000,    // at the right or upper end: 16 frames each, less one
        SETTING_PAUSE_BACKWARD = 0xF00000,  // at the other end
        SETTING_SPIKES = 0x7000000,         // Spikes
        SETTING_HORIZONTAL = 0x10000000,
        SETTING_SOLID = 0x60000000          // Solid
    };

    enum Spikes {
        SPIKES_NONE,
        SPIKES_ABOVE,
        SPIKES_BELOW,
        SPIKES_ABOVE_AND_BELOW,
        SPIKES_RIGHT,
        SPIKES_LEFT,
        SPIKES_LEFT_AND_RIGHT
    };

    enum Solid {
        SOLID_ALL,
        SOLID_ONLY_BELOW,
        SOLID_NOT_BELOW
    };

    enum SpikeCollider {
        COLLIDER_ABOVE_LEFT,                // these are only at the corners: the rest is up to topCallback()
        COLLIDER_ABOVE_RIGHT,
        COLLIDER_BELOW,
        COLLIDER_COUNT
    };

    enum SpikePlatform {                    // the upper edges of the spikes at the sides, to stand on
        PLATFORM_LEFT,
        PLATFORM_RIGHT,
        PLATFORM_COUNT
    };

    enum Corner {
        CORNER_TOP_LEFT,
        CORNER_BOTTOM_RIGHT,
        CORNER_COUNT
    };

    enum { MOVE_COUNT = 2, SPEED_COUNT = 4 };

    struct Move {
        fx32 target;                        // the offset at its end
        s16 speed;
        s16 acceleration;
        u16 pause;                          // after it
    };
    CHECK_SIZEOF(Move, 0xC);

    struct Speed {
        s16 speed;
        s16 acceleration;
        u8 accelerationTime;                // it covers half a tile meanwhile, and again when it slows down
        u8 cruiseTime;                      // for each tile between
    };
    CHECK_SIZEOF(Speed, 6);

    BoxPicture picture;
    Collider collider;
    FxRect viewBox;
    ActiveCollider spikeColliders[COLLIDER_COUNT];
    RotatingPlatform platforms[PLATFORM_COUNT];
    Vec2 pictureOffset;                     // from the top left corner to the middle of the box without its spikes
    Move moves[MOVE_COUNT];
    Vec2 spikePositions[COLLIDER_COUNT];    // without the offset
    Vec2 corners[CORNER_COUNT];             // of the collider, the same
    StateFunction updateFunction;
    const Move* move;
    fx32 rightPlatformX;
    fx32 acceleration;
    fx32 speed;
    fx32 offset;                            // from its position: that doesn't change
    fx32 width;
    fx32 minOffset;
    fx32 maxOffset;
    u16 cruiseTime;                         // frames at full speed
    u16 timer;                              // until the next state
    s8 updateStep;
    u8 accelerationTime;
    u8 spikes;                              // Spikes
    u8 moveIndex;
    u8 horizontal;

    SpikedBoxLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SpikedBoxLift();
    virtual bool updateMain();
    virtual bool skipRender();

    fx32 getRight();                        // for Bowser Jr., who stays on it
    fx32 getLeft();
    fx32 getMiddle() const
    {
        fx32 middle = (corners[CORNER_TOP_LEFT].x + corners[CORNER_BOTTOM_RIGHT].x) >> 1;
        return position.x + middle + (horizontal ? offset : 0);
    }

    void startCycle();
    bool startMove(u32& time);
    void setMove(u32 index)
    {
        moveIndex = index;
        move = &moves[moveIndex];
    }

    bool waitState(void* arg);
    bool slowDownState(void* arg);
    bool cruiseState(void* arg);
    bool speedUpState(void* arg);
    bool stillState(void* arg);
    bool updateState(void* arg);
    void switchState(StateFunction function, void* arg);

    void initCorners(u32 spikes, s32 tilesX, s32 tilesY);
    void unlinkSpikeColliders();
    void moveSpikeColliders();
    void unlinkPlatforms();
    void updatePlatforms();
    void movePlatforms();
    void linkPlatforms(u32 spikes);
    void initPlatforms(s32 tilesX);
    void setRightPlatformX(s32 tilesX);
    void linkSpikeColliders(u32 spikes);
    void initSpikeColliders(s32 tilesX, s32 tilesY);
    void setSpikePositions(s32 tilesX, s32 tilesY);

    // What touches it between it and something else can get crushed; players get hurt where the spikes are.
    static void sideCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static void spikesCallback(ActiveCollider& self, ActiveCollider& other);

    static bool loadResources();
    static Object* construct();

    static const u8 pictureSpikes[8];       // BoxPicture::Spikes for each of ours
    static const Speed speeds[SPEED_COUNT];
    static const AcConfig spikesAboveAcConfig;
    static const AcConfig spikesBelowAcConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpikedBoxLift, 0x8BC);

inline bool isSet(const SpikedBoxLift::StateFunction& function) { return *(const u32*)&function != 0; }
