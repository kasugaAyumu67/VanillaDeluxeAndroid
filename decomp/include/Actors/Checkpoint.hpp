#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Game/StageProgress.hpp"
#include "Graphics/Animation.hpp"
#include "Math/ArcFunction.hpp"

// The flag that comes up over the player's head and then flies to the bottom screen.
struct CheckpointFlag {
    ModelAnm* model;                        // the checkpoint's
    ArcFunction flight;
    Vec3 position;
    Vec3 scale;
    s32 waitTimer;                          // until it flies
    s16 rotation;
    bool visible;
    u8 unk57;
    bool shrinks;                           // it has been at its largest

    CheckpointFlag();

    void render();
    bool update();                          // true when it is there
};
CHECK_SIZEOF(CheckpointFlag, 0x5C);

// The place in the middle of a stage from where it goes on after the player has died: a line that the player crosses to
// the side (object 0x9F) or on the way up or down (object 0x9E).
class Checkpoint : public StageEntity {
public:
    enum { SETTING_HALF_TILE = 1 };         // the line is in the middle of the tile

    ModelAnm model;
    ProgressBarObject progress;
    CheckpointFlag flag;
    u8 side;                                // the direction to the player when it was made
    bool collected;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Checkpoint() {}
    virtual bool updateMain();

    bool checkPlayerInRange() const;        // it is on the other side of the line

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(Checkpoint, 0x51C);

namespace VerticalCheckpoint {
Object* construct();                        // a Checkpoint too; it looks at its own number
extern const ActorProfile profile;
}
