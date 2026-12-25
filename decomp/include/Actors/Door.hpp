#pragma once

#include "Graphics/Animation.hpp"
#include "Math/Vec.hpp"

enum DoorFile {
    FILE_DOOR = 0x601,
    FILE_BOSS_DOOR = 0x603,
    FILE_BOSS_CASTLE_DOOR = 0x605,
    FILE_GHOST_HOUSE_DOOR = 0x607
};

// The model of a door the player goes through; the player has it and draws it.
class Door {
public:
    enum Type {
        STANDARD,
        STANDARD_GHOST_HOUSE,
        BOSS,
        BOSS_CASTLE
    };

    struct Animations {
        u32 open;
        u32 close;
    };

    ModelAnm model;
    const Animations* animations;   // of its type
    Vec3 position;
    Vec3 scale;
    u32 modelFileID;
    u32 animationFileID;
    BOOL boss;
    u32 type;                       // Type
    BOOL closed;                    // its sound was heard
    u32 animation;                  // the one that plays

    Door();
    virtual ~Door();

    bool init(bool boss);           // the type also depends on the area's tiles
    bool render();
    bool open();                    // every frame; true once it is open
    bool close();
    static bool loadModels();

    static const u32 openSfxIDsForType[4];
    static const u32 closeSfxIDsForType[4];
    static const Animations animIDsForType[4];
};
CHECK_SIZEOF(Door, 0xE8);
