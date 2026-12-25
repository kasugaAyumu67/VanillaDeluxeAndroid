#pragma once

#include "Game/Stage.hpp"
#include "Game/StageEntity.hpp"

enum {
    FIRST_ENTITY_OBJECT = 10,       // the ones before don't become a StageEntity
    OBJECT_NONE = 0x145             // in Stage::objectIDTable for unused numbers: nothing is made
};

// What every kind of object in an area's file starts with, by its number there.
struct ObjectInfo {
    s16 x;                          // from the object's place to the entity's position, in pixels, y upward
    s16 y;
    u16 width;                      // the box that has to come near the screen, in units of 16 pixels
    u16 height;
    s16 boxX;                       // its top left corner, from the object's place
    s16 boxY;
    s16 viewOffsetX;                // StageEntity::viewOffset, in pixels
    s16 viewOffsetY;
    u16 properties;                 // StageEntity::Property
    u16 spawnSettings;              // StageEntity::SpawnSetting
};
CHECK_SIZEOF(ObjectInfo, 0x14);

// Which overlay a kind of object needs; the choice for each slot is up to the area.
struct ObjectBank {
    u8 slot;
    u8 choice;                      // from 1; 0 when it is always there
};

// A side of the rectangle that is near a camera, in units of 16 pixels: what touches it has just come into it.
struct SpawnEdge {
    enum Side {
        SIDE_START = -1,            // objects come in with their left or top side
        SIDE_END = 0,               // with the right or bottom side
        SIDE_NONE = 1               // the camera didn't move along this axis
    };

    enum { NOWHERE = 0x7FFFFFFF };  // for x and y: no object is there

    s32 x;
    s32 y;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    s32 sideX;                      // Side
    s32 sideY;
};
CHECK_SIZEOF(SpawnEdge, 0x20);

namespace Stage {

enum SpawnFlag {                    // of spawnFlags, bits
    OBJECT_SPAWNED = 1,             // it is there, or doesn't come again
    OBJECT_DESTROYED = 8            // for good
};

extern const ObjectInfo objectInfos[326];
extern const ObjectBank objectBanks[326];
extern const u16 startObjects[];            // the ones that are made with the area, wherever they are; ends with 0xFFFF

// Where each camera was when objects were last looked for: in pixels, and its last edges in units of 16.
extern s32 lastSpawnX[2];
extern s32 lastSpawnY[2];
extern s32 lastSpawnEdgeX[2];
extern s32 lastSpawnEdgeY[2];

// The object being made: its constructor may look at them, and at eventData.
extern u8* spawningFlags;                   // its spawnFlags
extern EventMask spawningEvents;

const ObjectBank& getObjectBank(u16 objectID);

// All objects near a player's camera: when the stage starts, or after a jump to another part.
void spawnObjects(u8 playerID, bool jumped);
void spawnObjectsInCamera(u8 playerID);     // of the player's view
void spawnFirstObjects(u8 playerID);
void spawnAllObjects(u8 playerID);          // the whole area's

void respawnObjects(u8 playerID);           // looks at everything around the camera again: the player went to another part
void setupObjects();                        // an area starts: nothing in it was made or taken yet

// Every frame: the objects that the camera just reached.
void updateObjects();
void updateRespawnTimers();                 // of the objects that come again, with two players
void spawnObjectsAhead(u8 playerID);
void spawnObjectsAtEdge(const SpawnEdge& edge, u8 playerID, bool moved);

bool isObjectInCamera(const StageObject& object, const ObjectInfo& info, u8 playerID);
StageEntity* spawnObject(const StageObject& object, const ObjectInfo& info, u8* flags, u16* respawnTimer, u8 viewID,
                         u8 playerID);

}

// What every new entity gets from its object's description, unless its constructor chose something else.
inline void setObjectInfo(StageEntity& entity, const ObjectInfo& info)
{
    entity.properties = info.properties;
    entity.spawnSettings = info.spawnSettings;
    entity.unk3E0 = false;
    if (entity.activeSize.x == 0 && entity.activeSize.y == 0) {
        entity.activeSize.x = info.width * 16;
        entity.activeSize.y = info.height * 16;
    }
    if (entity.viewOffset.x == 0 && entity.viewOffset.y == 0) {
        entity.viewOffset.x = info.viewOffsetX;
        entity.viewOffset.y = -info.viewOffsetY;
    }
    if (entity.renderSize.x == 0 && entity.renderSize.y == 0) {
        entity.renderSize.x = entity.activeSize.x;
        entity.renderSize.y = entity.activeSize.y;
    }
}
