#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Objects of an area's file that only tell StageLayout where the camera may go, when they are made. Then they are gone.
// Their position is a place's lower left corner.

// A whole ScrollRoom, as high as the screen. Objects 0x10E and 0x10F.
class ScrollRoomObject : public StageEntity {
public:
    enum Setting {
        SETTING_HEIGHT = 0xFF,              // how many pixels the room reaches below its position
        SETTING_WIDTH_SHIFT = 8,            // in tiles
        SETTING_INSIDE_HEIGHT_SHIFT = 12,   // where the player counts as being in it, in tiles
        SETTING_ABOVE = 0xF0000000          // not 0: above, not below
    };

    virtual s32 onCreate();
    virtual ~ScrollRoomObject() {}

    static Object* construct();
    static Object* constructConditional();

    static const ActorProfile profile;
    static const ActorProfile conditionalProfile;
};
CHECK_SIZEOF(ScrollRoomObject, 0x3F4);

// The left or right end of a ScrollRoom, as high as the screen. The other end is the object with the same height. Objects
// 0x110 and 0x111.
class ScrollRoomEnd : public StageEntity {
public:
    enum Setting {
        SETTING_HEIGHT = 0xFF,              // as in ScrollRoomObject
        SETTING_KIND_SHIFT = 8,             // of the room; also the width of the right end, in tiles
        SETTING_ABOVE = 0xF0000000
    };

    virtual s32 onCreate();
    virtual ~ScrollRoomEnd() {}

    static Object* constructLeft();
    static Object* constructRight();

    static const ActorProfile leftProfile;
    static const ActorProfile rightProfile;
};
CHECK_SIZEOF(ScrollRoomEnd, 0x3F4);

// The same for a room that reaches up or down to the end of the view. Objects 0x112, 0x113, 0x11B and 0x11C.
class OpenScrollRoomEnd : public StageEntity {
public:
    enum Setting {
        SETTING_HEIGHT = 0xFF,
        SETTING_KIND_SHIFT = 8,
        SETTING_NOT_CLOSED = 0x1000,        // the camera can be on the other side
        SETTING_DOWNWARD = 0xF0000000       // not 0: down to the end of the view, not up
    };

    virtual s32 onCreate();
    virtual ~OpenScrollRoomEnd() {}

    static Object* constructLeft();
    static Object* constructRight();
    static Object* constructConditionalLeft();
    static Object* constructConditionalRight();

    static const ActorProfile leftProfile;
    static const ActorProfile rightProfile;
    static const ActorProfile conditionalLeftProfile;
    static const ActorProfile conditionalRightProfile;
};
CHECK_SIZEOF(OpenScrollRoomEnd, 0x3F4);

// A CameraSlope. Object 0x11A.
class CameraSlopeObject : public StageEntity {
public:
    enum Setting {
        SETTING_RISE = 0xFF,                // how much higher the camera is at the right end, signed; pixels
        SETTING_WIDTH_SHIFT = 8,            // pixels
        SETTING_HEIGHT_SHIFT = 16
    };

    virtual s32 onCreate();
    virtual ~CameraSlopeObject() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(CameraSlopeObject, 0x3F4);

// Makes the camera scroll by itself along a path. Object 0x114.
class AutoScrollStart : public StageEntity {
public:
    enum Setting {
        SETTING_STAYS = 0x800000,           // it does it whenever the camera doesn't scroll yet
        SETTING_FIRST_NODE = 0xFF000000     // for who starts from the checkpoint; without it: for the stage's start
    };

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~AutoScrollStart() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(AutoScrollStart, 0x3F4);

// Stops the camera at one side. Object 0x115.
class ScrollLimit : public StageEntity {
public:
    enum Setting {
        SETTING_LEFT = 1,                   // the picture's left edge stops, else the right one
        SETTING_HEIGHT = 0xFF0,             // pixels; 0: for ScrollStops
        SETTING_LOCK = 0xF0000000,          // not 0: a ScrollLock instead
        SETTING_LOCK_X = 0x10000000,        // from its position on
        SETTING_LOCK_DOWN = 0x20000000
    };

    virtual s32 onCreate();
    virtual bool updateMain();
    virtual ~ScrollLimit() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(ScrollLimit, 0x3F4);
