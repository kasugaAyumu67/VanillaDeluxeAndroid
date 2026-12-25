#pragma once

#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"
#include "Math/Vec.hpp"

// A Hammer Bro. with his hammer, or a flying block with its shadow, on the world map.
class WorldmapEntityModel {
public:
    enum AnimationType { ANIM_WALK, ANIM_IDLE };

    ModelAnm body;
    AnimationCtrl bodyPattern;          // only the block's
    Model part;                         // the hammer or the shadow
    AnimationCtrl shadowAnimation;
    u32 type;                           // MainSave::WorldmapActor::Type

    WorldmapEntityModel();
    virtual ~WorldmapEntityModel();

    bool create(u32 type);
    void render(const MtxFx43& matrix, const Vec3* scale, const Vec3& offset);      // offset: from the ground
    void update();
    void setAnimation(u32 animation);   // AnimationType

    static bool loadFiles();

private:
    struct Files { u32 model, animation; };

    static u32 shadowAnimations[2];     // by AnimationType
    static u32 bodyAnimations[2][2];    // by type
    static u16 paletteBase;             // where the Hammer Bro.'s palette is
    static const u16 paletteOffsets[2]; // by type, from paletteBase; 0xFFFF: the model's own
    static const Files files[2];
};
CHECK_SIZEOF(WorldmapEntityModel, 0x198);
