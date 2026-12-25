#include "Nitro/G3dInternal.hpp"

// What all models share: the camera, the projection, the lights, the base matrix and the material for those that don't
// have their own. It is kept in the form of commands, and goes to the geometry engine at once.

extern "C" {
void NNSi_G3dGlbCalcWV();

NNSG3dGlb_ NNS_G3dGlb;

const MtxFx43* NNS_G3dGlbGetInvWV()
{
    if (!(NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_BASE_CAMERA)) {
        NNSi_G3dGlbCalcWV();
        NNS_G3dGlb.flag |= NNS_G3D_GLB_FLAG_BASE_CAMERA;
    }
    return &NNS_G3dGlb.invBaseCameraMtx;
}

const MtxFx43* NNS_G3dGlbGetWV()
{
    if (!(NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_BASE_CAMERA)) {
        NNSi_G3dGlbCalcWV();
        NNS_G3dGlb.flag |= NNS_G3D_GLB_FLAG_BASE_CAMERA;
    }
    return &NNS_G3dGlb.baseCameraMtx;
}

void NNSi_G3dGlbCalcWV()
{
    // The rotation and the translation follow each other, like the rows of a matrix.
    MTX_Concat43((const MtxFx43*)&NNS_G3dGlb.prmBaseRot, &NNS_G3dGlb.cameraMtx, &NNS_G3dGlb.baseCameraMtx);
    MTX_ScaleApply43(&NNS_G3dGlb.baseCameraMtx, &NNS_G3dGlb.baseCameraMtx, NNS_G3dGlb.prmBaseScale.x,
                     NNS_G3dGlb.prmBaseScale.y, NNS_G3dGlb.prmBaseScale.z);
    MTX_Inverse43(&NNS_G3dGlb.baseCameraMtx, &NNS_G3dGlb.invBaseCameraMtx);
}

const MtxFx43* NNS_G3dGlbGetInvV()
{
    if (!(NNS_G3dGlb.flag & NNS_G3D_GLB_FLAG_INV_CAMERA)) {
        MTX_Inverse43(&NNS_G3dGlb.cameraMtx, &NNS_G3dGlb.invCameraMtx);
        NNS_G3dGlb.flag |= NNS_G3D_GLB_FLAG_INV_CAMERA;
    }
    return &NNS_G3dGlb.invCameraMtx;
}

void NNS_G3dGlbPolygonAttr(s32 lights, s32 polygonMode, s32 cull, s32 polygonID, s32 alpha, s32 misc)
{
    NNS_G3dGlb.prmPolygonAttr = G3_PACK_POLYGON_ATTR(lights, polygonMode, cull, polygonID, alpha, misc);
}

void NNS_G3dGlbMaterialColorSpecEmi(u16 specular, u16 emission, s32 shininess)
{
    NNS_G3dGlb.prmMatColor1 = G3_PACK_SPE_EMI(specular, emission, shininess != 0);
}

void NNS_G3dGlbMaterialColorDiffAmb(u16 diffuse, u16 ambient, s32 setVertexColor)
{
    NNS_G3dGlb.prmMatColor0 = G3_PACK_DIF_AMB(diffuse, ambient, setVertexColor != 0);
}

void NNS_G3dGlbLightColor(s32 light, u16 color)
{
    NNS_G3dGlb.lightColor[light] = G3_PACK_LIGHT_COLOR(light, color);
}

void NNS_G3dGlbLightVector(s32 light, fx16 x, fx16 y, fx16 z)
{
    NNS_G3dGlb.lightVec[light] = G3_PACK_LIGHT_VECTOR(light, x, y, z);
}

void NNS_G3dGlbSetBaseScale(const VecFx32* scale)
{
    NNS_G3dGlb.prmBaseScale = *scale;
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_BASE;
}

void NNS_G3dGlbSetBaseTrans(const VecFx32* trans)
{
    NNS_G3dGlb.prmBaseTrans = *trans;
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAGS_OF_BASE;
}

void NNS_G3dGlbFlushP()
{
    NNS_G3dGeBufferOP_N(NNS_G3dGlb.cmd0, &NNS_G3dGlb.projectionMode, &NNS_G3dGlb.flag - &NNS_G3dGlb.projectionMode);
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAG_FLUSH_WVP;
    NNS_G3dGlb.flag &= ~NNS_G3D_GLB_FLAG_FLUSH_VP;
}

void NNS_G3dGlbInit()
{
    NNS_G3dGlb.cmd0 = G3OP_PACK(G3OP_MTX_MODE, G3OP_MTX_LOAD_4x4, G3OP_MTX_MODE, G3OP_MTX_LOAD_4x3);
    NNS_G3dGlb.projectionMode = GX_MTXMODE_PROJECTION;
    NNS_G3dGlb.cameraMode = GX_MTXMODE_POSITION_VECTOR;
    NNS_G3dGlb.cmd1 = G3OP_PACK(G3OP_LIGHT_VECTOR, G3OP_LIGHT_VECTOR, G3OP_LIGHT_VECTOR, G3OP_LIGHT_VECTOR);
    NNS_G3dGlb.cmd2 = G3OP_PACK(G3OP_DIF_AMB, G3OP_SPE_EMI, G3OP_POLYGON_ATTR, G3OP_VIEWPORT);
    NNS_G3dGlb.cmd3 = G3OP_PACK(G3OP_LIGHT_COLOR, G3OP_LIGHT_COLOR, G3OP_LIGHT_COLOR, G3OP_LIGHT_COLOR);
    NNS_G3dGlb.cmd4 = G3OP_PACK(G3OP_MTX_MULT_4x3, G3OP_MTX_SCALE, G3OP_TEXIMAGE_PARAM, G3OP_NOP);
    MTX_Identity43_(&NNS_G3dGlb.cameraMtx);
    MTX_Identity44_(&NNS_G3dGlb.projMtx);

    NNS_G3dGlb.lightVec[0] = G3_PACK_LIGHT_VECTOR(0, -FX16(0.5774), -FX16(0.5774), -FX16(0.5774));
    NNS_G3dGlb.lightVec[1] = G3_PACK_LIGHT_VECTOR(1, -FX16(1), 0, 0);
    NNS_G3dGlb.lightVec[2] = G3_PACK_LIGHT_VECTOR(2, FX16(1) - 1, 0, 0);
    NNS_G3dGlb.lightVec[3] = G3_PACK_LIGHT_VECTOR(3, 0, -FX16(1), 0);
    NNS_G3dGlb.prmMatColor0 = G3_PACK_DIF_AMB(GX_RGB(16, 16, 16), GX_RGB(16, 16, 16), true);
    NNS_G3dGlb.prmMatColor1 = G3_PACK_SPE_EMI(GX_RGB(16, 16, 16), GX_RGB(16, 16, 16), true);
    NNS_G3dGlb.prmPolygonAttr = G3_PACK_POLYGON_ATTR(0xF, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 31, 0);
    NNS_G3dGlb.prmViewPort = G3_PACK_VIEWPORT(0, 0, 255, 191);
    NNS_G3dGlb.lightColor[0] = G3_PACK_LIGHT_COLOR(0, GX_RGB(31, 31, 31));
    NNS_G3dGlb.lightColor[1] = G3_PACK_LIGHT_COLOR(1, GX_RGB(31, 0, 0));
    NNS_G3dGlb.lightColor[2] = G3_PACK_LIGHT_COLOR(2, GX_RGB(0, 31, 0));
    NNS_G3dGlb.lightColor[3] = G3_PACK_LIGHT_COLOR(3, GX_RGB(0, 0, 31));

    NNS_G3dGlb.prmBaseTrans.x = 0;
    NNS_G3dGlb.prmBaseTrans.y = 0;
    NNS_G3dGlb.prmBaseTrans.z = 0;
    MTX_Identity33(&NNS_G3dGlb.prmBaseRot);
    NNS_G3dGlb.prmBaseScale.x = FX32(1);
    NNS_G3dGlb.prmBaseScale.y = FX32(1);
    NNS_G3dGlb.prmBaseScale.z = FX32(1);
    NNS_G3dGlb.prmTexImage = 0;
    NNS_G3dGlb.flag = 0;

    // Where the camera matrix above looks from.
    NNS_G3dGlb.camPos.x = NNS_G3dGlb.camPos.y = NNS_G3dGlb.camPos.z = 0;
    NNS_G3dGlb.camUp.x = NNS_G3dGlb.camUp.z = 0;
    NNS_G3dGlb.camUp.y = FX32(1);
    NNS_G3dGlb.camTarget.x = NNS_G3dGlb.camTarget.y = 0;
    NNS_G3dGlb.camTarget.z = -FX32(1);
}
}
