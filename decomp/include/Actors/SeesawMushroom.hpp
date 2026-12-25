#pragma once

#include "Actors/SwayingMushroom.hpp"

// A mushroom that turns around its middle, to the side with the weight. Object 0xBE.
class SeesawMushroom : public LiftBase {
public:
    enum Setting { SETTING_WIDTH = 0x30 };  // of the cap: its middle pieces

    MushroomPlatforms platforms;
    SeesawMushroomPicture picture;
    Vec3 pictureOrigin;                     // its middle. The position is the foot of its stem
    Vec2 center;                            // from the position
    fx32 halfWidth;                         // of the top platform
    s16 turnSpeed;
    s16 angle;
    u8 stopTimer;                           // frames it doesn't turn after a player on it touched a wall

    SeesawMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~SeesawMushroom() {}
    virtual bool updateMain();

    s32 getTorque();                        // of the players on it
    s32 getReturnTorque() const;            // back to level
    void placePlatforms(u16 angle);

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(SeesawMushroom, 0x6EC);
