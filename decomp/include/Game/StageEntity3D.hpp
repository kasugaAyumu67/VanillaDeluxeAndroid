#pragma once

#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// One that is drawn as a 3D model.
class StageEntity3D : public StageEntity {
public:
    Model model;
    Vec2 rotationTranslation;       // the point it turns around
    Vec2 renderOffset;
    bool fogFlag;
    u8 alpha;

    virtual s32 onRender();
    virtual ~StageEntity3D() {}
    virtual void preRender3D();
    virtual void postRender3D();
};
CHECK_SIZEOF(StageEntity3D, 0x4A0);

// The same with an animation.
class StageEntity3DAnm : public StageEntity {
public:
    ModelAnm model;
    u8 unk49C;
    u16 initRotation;
    Vec2 rotationTranslation;
    Vec2 renderOffset;
    bool fogFlag;
    u8 alpha;

    StageEntity3DAnm();
    virtual s32 onRender();
    virtual ~StageEntity3DAnm();
    virtual void updateAnimation();
    virtual void preRender3D();
    virtual void postRender3D();
};
CHECK_SIZEOF(StageEntity3DAnm, 0x4BC);
