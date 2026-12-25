#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Puts tiles into the level, or takes them away, when its event goes on and off. Object 0xCE.
class TileGod : public StageEntity {
public:
    typedef bool (TileGod::*StateFunction)();

    enum BlockType {
        BLOCK_RED,
        BLOCK_BRICK,
        BLOCK_BLUE_COIN,
        BLOCK_STONE,
        BLOCK_WOOD,
        BLOCK_NOTHING,
        BLOCK_TYPE_COUNT
    };

    enum PatternType {
        PATTERN_SOLID,
        PATTERN_CHECKERBOARD,
        PATTERN_REVERSE_CHECKERBOARD
    };

    enum Setting {
        SETTING_HEIGHT = 0xF,               // in tiles
        SETTING_WIDTH_SHIFT = 4,
        SETTING_CREATE_FIRST_SHIFT = 8,
        SETTING_BLOCK_SHIFT = 12,
        SETTING_PATTERN_SHIFT = 16,
        SETTING_SINGLE_USE_SHIFT = 28
    };

    const StateFunction* updateFunction;
    EventMask prevEventMask;                // which of its events were on
    u32 tilesWidth;
    u32 tilesHeight;
    u32 createFirst;                        // the event brings the tiles; else it takes them away
    u32 blockType;                          // BlockType
    u32 singleUse;
    u32 patternType;                        // PatternType
    u16 keepActive;
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual ~TileGod() {}
    virtual bool updateMain();

    void updateTiles(bool create, bool silent);

    void updateState();
    bool switchState(const StateFunction& function);
    bool mainState();

    static Object* construct();

    static const StateFunction mainFunction;
    static const u16 tileIDTable[BLOCK_TYPE_COUNT];     // StageLayout::Replacement
    static const ActorProfile profile;
};
CHECK_SIZEOF(TileGod, 0x41C);
