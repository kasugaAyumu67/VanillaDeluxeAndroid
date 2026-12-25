#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"
#include "Physics/Platform.hpp"

// Seven squares side by side, with arrows on three of them.
class ArrowLiftPicture {
public:
    enum Tile {
        TILE_PLAIN,
        TILE_DOWN,                          // the red ones show where it goes
        TILE_DOWN_WHITE,
        TILE_LEFT,
        TILE_LEFT_WHITE,
        TILE_RIGHT,
        TILE_RIGHT_WHITE,
        TILE_UP,
        TILE_UP_WHITE,
        TILE_COUNT
    };

    enum Place {
        PLACE_LEFT = 0,
        PLACE_MIDDLE = 3,
        PLACE_RIGHT = 6,
        PLACE_COUNT = 7
    };

    Texture texture;
    TextureInfo infos[TILE_COUNT];
    u8 tiles[PLACE_COUNT];                  // Tile

    void render(const Vec3& position, u16 angle);
    void setup();
    bool load();
    static void* loadFile();
};
CHECK_SIZEOF(ArrowLiftPicture, 0x58);

// Goes up or down once enough players stand on it, and to the side they lean to. Object 0xC6.
class ArrowLift : public StageEntity {
public:
    typedef bool (ArrowLift::*StateFunction)(void* arg);

    enum Setting {
        SETTING_MOVEMENT = 3,               // Movement
        SETTING_START = 0x30,               // Start
        SETTING_STAYS = 0x100,              // it can't be destroyed
        SETTING_TIMEOUT = 0x3000,           // Timeout
        SETTING_TIME = 0xF0000,             // in units of 64 frames; 0 is 5
        SETTING_AFTER_CHECKPOINT = 0x100000 // it is only there once the checkpoint was reached
    };

    enum Movement {
        MOVES_UP,
        MOVES_DOWN,
        MOVES_BOTH                          // up; down for a while when a player on it hits the ceiling
    };

    enum Start {
        START_ONE_PLAYER,
        START_ALL_PLAYERS,
        START_AT_ONCE
    };

    enum Timeout {                          // when its time runs. After that it goes and can come again
        TIMEOUT_NONE,
        TIMEOUT_ALWAYS,
        TIMEOUT_EMPTY,                      // while nobody is on it
        TIMEOUT_NOT_ALL                     // while not every player is on it
    };

    enum RiderFlag {                        // what those on it touch, bits
        RIDER_HITS_CEILING = 1,
        RIDER_HITS_WALL = 2
    };

    ArrowLiftPicture picture;
    RotatingPlatform platform;
    StateFunction updateFunction;
    u32 stays;
    s16 timeLimit;
    s16 timeLeft;
    u8 movement;                            // Movement
    u8 ridersToStart;
    u8 timeout;                             // Timeout
    u8 ridersToStay;
    u8 turnCooldown;                        // frames until it can turn around again
    bool destroyTried;                      // nothing reads it
    u8 downTimer;                           // frames until it goes up again
    s8 updateStep;
    u8 goesDown : 1;                        // of MOVES_BOTH

    ArrowLift() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~ArrowLift() {}
    virtual bool updateMain();

    bool topState(void* arg);
    bool moveState(void* arg);
    bool waitState(void* arg);
    void turnTowards(s16 angle);
    // How many players are on it. leaning: how far they are to the right of its middle, together. turned: one did a
    // ground pound.
    s32 updateRiders(fx32& leaning, BOOL& turned, u32& flags);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static void crush(StageEntity& entity); // one on it that touches a ceiling
    static bool loadResources();
    static Object* construct();

    static const s16 leaningSpeeds[3];      // to the side, by the number of players
    static const s32 middleTiles[2];        // ArrowLiftPicture::Tile, by goesDown
    static const fx32 verticalSpeeds[2];
    static const ActorProfile profile;

private:
    void showArrows(bool white);
};
CHECK_SIZEOF(ArrowLift, 0x4D8);

inline bool isSet(const ArrowLift::StateFunction& function) { return *(const u32*)&function != 0; }
