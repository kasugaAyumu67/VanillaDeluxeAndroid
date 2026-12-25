#pragma once

#include "Graphics/FrameCtrl.hpp"
#include "Math/Vec.hpp"
#include "Nitro/G3d.hpp"

// The minigames have their own copies of the main program's classes for models (Graphics/Model.hpp, Animation.hpp).
namespace Minigame {

class ModelBase {
public:
    NNSG3dRenderObj renderObj;

    ModelBase();
    virtual ~ModelBase();

    static NNSG3dResMdl* loadModel(void* file, u32 modelID, NNSG3dResTex** texture);
};
CHECK_SIZEOF(ModelBase, 0x58);

class Model : public ModelBase {
public:
    NNSG3dResMdl* data;
    NNSG3dResTex* texture;
    MtxFx43 matrix;                     // where it stands

    Model();
    virtual ~Model();
    virtual void null();
    virtual void render(const VecFx32* scale);          // NULL: as it is
    virtual void render();                              // where the model before it was
    virtual void renderScaled(const VecFx32* scale);    // the same as the first

    bool create(void* file, u32 modelID, u32 polygonID);
    void renderModel();
    void flush() const;

    void setInitFunction(NNSG3dSbcCallBackFunc function);       // called before each drawing
    // function gets called when drawing comes to a command (NNSG3dSbcCommand), or address in the commands.
    void setCommandCallback(NNSG3dSbcCallBackFunc function, u8* address, u8 command, NNSG3dSbcCallBackTiming timing);
    NNSG3dResMatData* getMaterialData(u32 index);

    // The same through the table, as the game does it even with a model that is a member.
    void draw(const VecFx32* scale) { render(scale); }
    void draw() { render(); }
    void callNull() { null(); }
};
CHECK_SIZEOF(Model, 0x90);

// With an animation of its joints.
class ModelAnm : public Model {
public:
    FrameCtrl frameController;
    NNSG3dAnmObj* animation;
    NNSG3dResAnm* resAnimation;
    void* animFile;
    u32 animID;

    ModelAnm();
    virtual ~ModelAnm();
    virtual void render(const VecFx32* scale);
    virtual void render();
    virtual void renderScaled(const VecFx32* scale);

    bool create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID);
    void init(void* animFile, u32 animID, FrameCtrl::Type type, fx32 speed, u16 startFrame);    // goes on when it is that one

    void update() { frameController.update(); }
    bool finished() const { return frameController.finished(); }
    u16 getFrame() const { return frameController.getFrame(); }
    void setFrame(u16 frame) { frameController.setFrame(frame); }
};
CHECK_SIZEOF(ModelAnm, 0xAC);

// The same, going over from one animation into the next.
class BlendModelAnm : public Model {
public:
    struct BlendAnimation {
        NNSG3dAnmObj* animation;
        bool attached;
    };

    FrameCtrl frameController;
    void* animFile;                     // of the first animation
    NNSG3dResAnm* currentAnimation;
    NNSG3dResAnm* lastAnimation;
    BlendAnimation blendAnims[2];
    u32 currentAnimID;
    u32 lastAnimID;
    fx32 blendRatio;                    // of the current one
    fx32 blendStep;
    s8 current;                         // in blendAnims
    s8 last;

    BlendModelAnm();
    virtual ~BlendModelAnm();
    virtual void render(const VecFx32* scale);
    virtual void render();
    virtual void renderScaled(const VecFx32* scale);

    bool create(void* modelFile, void* animFile, u32 modelID, u32 animID, u32 polygonID);
    void attachAnimation(BlendAnimation* anim);
    void detachAnimation(BlendAnimation* anim);
    void update();
    void pushAnimation(void* animFile, u32 animID, s32 steps, FrameCtrl::Type type, fx32 speed, u16 startFrame);    // steps: frames

    void applyBlend();
    bool finished() const { return frameController.finished(); }
};
CHECK_SIZEOF(BlendModelAnm, 0xCC);

// A model of one shape with one material: drawn often, or as a shadow.
class ShapeModel {
public:
    NNSG3dResMdl* data;
    NNSG3dResTex* texture;

    ShapeModel();
    virtual ~ShapeModel();

    void create(void* file, u32 modelID, void* textureFile);    // textureFile may be NULL
    void render(const MtxFx43* matrix, BOOL sendMaterial, const VecFx32* scale, u32 materialID, u32 shapeID);
    void renderShadow(const MtxFx43* matrix, fx32 scaleX, fx32 scaleY, fx32 scaleZ, u8 alpha);
};
CHECK_SIZEOF(ShapeModel, 0xC);

}
