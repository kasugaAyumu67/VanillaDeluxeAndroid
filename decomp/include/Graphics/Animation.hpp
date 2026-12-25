#pragma once

#include "Graphics/FrameCtrl.hpp"
#include "Graphics/Model.hpp"

// Moves or changes a model that isn't its own: joints, textures, materials, what is visible.
class Animation {
public:
    NNSG3dRenderObj* renderObj;
    NNSG3dResMdl* modelInfo;
    NNSG3dResTex* texture;
    void* animFile;
    NNSG3dAnmObj* animation;
    u32 animID;                     // in animFile
    u16 frameCount;

    Animation();
    virtual ~Animation();

    bool create(NNSG3dRenderObj* model, void* animFile, u32 animID, NNSG3dResTex* texture);     // texture may be NULL
    void init(u32 animID, u16 startFrame);
    bool reset(u32 animID);         // to another one of the file; not attached
    void attach();
    void detach();

    void setFrame(fx32 frame) { animation->frame = frame; }
};
CHECK_SIZEOF(Animation, 0x20);

class AnimationCtrl : public Animation {
public:
    FrameCtrl frameController;

    AnimationCtrl();
    virtual ~AnimationCtrl();

    bool createCtrl(NNSG3dRenderObj* model, void* animFile, u32 animID, NNSG3dResTex* texture);
    void init(u32 animID, FrameCtrl::Type type, fx32 speed, u16 startFrame);    // goes on when it is animID already
    void update();
    void setFrame(u16 frame);

    void apply() { animation->frame = frameController.currentFrame; }
    bool finished() const { return frameController.finished(); }
    u16 getFrame() const { return frameController.getFrame(); }
    fx32 getSpeed() const { return frameController.speed; }
    void setSpeed(fx32 speed) { frameController.speed = speed; }
};
CHECK_SIZEOF(AnimationCtrl, 0x2C);

// A model with an animation of its joints.
class ModelAnm : public Model {
public:
    FrameCtrl frameController;
    void* animFile;
    NNSG3dAnmObj* animation;
    u32 animID;

    ModelAnm();
    virtual ~ModelAnm();
    virtual void render(const VecFx32* scale);
    virtual void render(const MtxFx43& transform, const VecFx32* scale);
    virtual void render();

    bool create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID);
    void init(u32 animID, FrameCtrl::Type type, fx32 speed, u16 startFrame);    // goes on when it is animID already

    void update() { frameController.update(); }
    bool finished() const { return frameController.finished(); }
    u16 getFrame() const { return frameController.getFrame(); }
    void setFrame(u16 frame) { frameController.setFrame(frame); }
    fx32 getSpeed() const { return frameController.speed; }
    void setSpeed(fx32 speed) { frameController.speed = speed; }
};
CHECK_SIZEOF(ModelAnm, 0xA8);

// The same, going over from one animation into the next.
class BlendModelAnm : public Model {
public:
    struct BlendAnimation {
        NNSG3dAnmObj* animation;
        bool attached;
    };

    FrameCtrl frameController;
    void* animFile;
    BlendAnimation blendAnims[2];
    u32 currentAnimID;
    u32 lastAnimID;
    fx32 blendRatio;                // of the current one
    fx32 blendStep;
    s8 current;                     // in blendAnims
    s8 last;

    BlendModelAnm();
    virtual ~BlendModelAnm();
    virtual void render(const VecFx32* scale);
    virtual void render(const MtxFx43& transform, const VecFx32* scale);
    virtual void render();

    bool create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID);
    void attachAnimation(BlendAnimation* anim);
    void detachAnimation(BlendAnimation* anim);
    void update();
    void pushAnimation(u32 animID, u32 steps, FrameCtrl::Type type, fx32 speed, u16 startFrame);        // steps: frames

    void applyBlend();
    bool finished() const { return frameController.finished(); }
};
CHECK_SIZEOF(BlendModelAnm, 0xC4);
