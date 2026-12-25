#pragma once

#include "Math/Matrix.hpp"
#include "Math/Vec.hpp"
#include "Nitro/G3d.hpp"

// A 3D model ready to be drawn.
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
    MtxFx43 matrix;                 // where it stands

    Model();
    virtual ~Model();
    virtual void null();
    virtual void render(const VecFx32* scale);                          // scale may be NULL
    virtual void render(const MtxFx43& transform, const VecFx32* scale);        // instead of matrix
    virtual void render();                                              // where the model before it was

    bool create(void* file, u32 modelID, u32 polygonID);
    void renderModel();
    void flush() const;

    // function gets called when drawing comes to a command (NNSG3dSbcCommand), or address in the commands.
    void setCommandCallback(NNSG3dSbcCallBackFunc function, u8* address, u8 command, NNSG3dSbcCallBackTiming timing);

    NNSG3dResMatData* getMaterialData(u32 index);
    NNSG3dResMat* getMaterialCollection();
    s32 getMaterialIndex(const NNSG3dResName* name);
    NNSG3dResNodeInfo* getNodeInfo();
    s32 getNodeIndex(const NNSG3dResName* name);

    // Where a node was when the model was drawn last; false when it has no matrix of its own.
    static bool getNodeMatrixInternal(NNSG3dResNodeInfo* nodeInfo, u32 node, MtxFx43* matrix);
    bool getNodeMatrix(u32 node, MtxFx43* matrix);
    bool getNodePosition(u32 node, Vec3& position);
    bool restoreNodeMatrix(u32 node);       // for drawing something there

    // The same through the table, as the game does it even with a model that is a member.
    void draw(const VecFx32* scale) { render(scale); }
    void draw(const MtxFx43& transform, const VecFx32* scale) { render(transform, scale); }
    void draw() { render(); }
    void drawAt(const MtxFx43& transform, const VecFx32* scale) { matrix = transform; render(scale); }

    // Skipped: only the matrices are worked out.
    void setSkipped(bool skipped)
    {
        if (skipped)
            renderObj.flag |= NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW;
        else
            renderObj.flag &= ~NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW;
    }

    // Instead of the materials' own colors.
    void setLighting(u16 diffuse, u16 ambient)
    {
        NNSi_G3dModifyMatFlag(data, true, NNS_G3D_MATFLAG_DIFFUSE);
        NNSi_G3dModifyMatFlag(data, true, NNS_G3D_MATFLAG_AMBIENT);
        NNS_G3dMdlSetMdlDiffAll(data, diffuse);
        NNS_G3dMdlSetMdlAmbAll(data, ambient);
    }

    void setOwner(void* owner) { renderObj.ptrUser = owner; }       // for the callback
    u32 getMaterialCount() const { return data->info.numMat; }
    u32 getNodeCount() const { return data->info.numNode; }
};
CHECK_SIZEOF(Model, 0x90);
