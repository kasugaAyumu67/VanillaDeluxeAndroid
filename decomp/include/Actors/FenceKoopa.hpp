#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Koopa Troopa that climbs around on a fence, on both of its sides: object 0x60.
class FenceKoopa : public StageEntity {
public:
    typedef bool (FenceKoopa::*StateFunction)();

    enum Setting {
        SETTING_PALETTE = 1,                // index of paletteOffsets
        SETTING_VERTICAL_SHIFT = 4,         // it climbs up and down, not sideways
        SETTING_BACK_LAYER_SHIFT = 8,       // it starts behind the fence
        SETTING_FAST = 0x1000
    };

    enum Animation {
        ANIMATION_CLIMB_VERTICAL,
        ANIMATION_CLIMB_HORIZONTAL,
        ANIMATION_GRAB_TOP,                 // over the fence's upper edge: it reaches for it, then jumps
        ANIMATION_JUMP_OVER
    };

    ModelAnm model;
    StateFunction updateFunction;
    StateFunction prevUpdateFunction;
    fx32 climbDistance;                     // sideways since it turned; from half a tile on it looks for the fence's end
    fx32 climbOverPosY;                     // it doesn't fall below this
    bool verticalFlag;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~FenceKoopa();
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onStomped();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static void setMaterialPalette(ModelAnm& model, u32 materialID, u32 paletteID);

    TileType checkAdjacentTile(const CollisionMgr::PointSensor& sensor) const;      // the fence there; TILE_EMPTY: none

    void updateState();
    bool switchState(StateFunction function);
    bool verticalClimbOverJumpState();
    bool verticalClimbOverGrabState();
    bool horizontalFlipSideState();                     // around the fence's side; vertical ones never do it
    bool verticalClimbState();                          // LEFT is down
    bool horizontalClimbState();

    static bool loadResources();
    static void loadModel();
    static Object* construct();

    static const u16 paletteOffsets[2];
    static const fx16 climbVelocities[2];               // by direction
    static const fx16 climbFastVelocities[2];
    static const s16 layerRotationY[2];                 // by backLayer
    static const CollisionMgr::PointSensor sideSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;

    static u16 paletteBase;                             // where the model's palette is in video memory

private:
    bool isFast() const { return settings & SETTING_FAST; }
    s32 getTurnStep() const;                            // of rotation.y, on its way to the other side
    void changeSides();
    void showLayer();                                   // it is on the side of the fence that backLayer says
};
CHECK_SIZEOF(FenceKoopa, 0x4B8);

inline bool isSet(const FenceKoopa::StateFunction& function) { return *(const u32*)&function != 0; }
