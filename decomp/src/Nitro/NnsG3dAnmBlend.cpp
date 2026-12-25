#include "Nitro/G3dInternal.hpp"

// How several animations of the same thing go together. The first object isn't NULL.

extern "C" {
// Something is seen when one of them shows it.
BOOL NNSi_G3dAnmBlendVis(NNSG3dVisAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    BOOL found = false;
    result->isVisible = false;
    do {
        u32 data = object->mapData[index];
        if (data & NNS_G3D_ANMOBJ_MAPDATA_EXIST) {
            NNSG3dVisAnmResult one;
            ((NNSG3dFuncAnmVis)object->funcAnm)(&one, object, data & NNS_G3D_ANMOBJ_MAPDATA_INDEX);
            result->isVisible |= one.isVisible;
            found = true;
        }
        object = object->next;
    } while (object != NULL);
    return found;
}

void NNSi_G3dAddWeightedScale(VecFx32* sum, const VecFx32* scale, fx32 ratio, BOOL isOne)
{
    if (isOne) {
        sum->x += ratio;
        sum->y += ratio;
        sum->z += ratio;
        return;
    }
    sum->x += ratio * scale->x >> 12;
    sum->y += ratio * scale->y >> 12;
    sum->z += ratio * scale->z >> 12;
}

// Each changes the result of those before it.
BOOL NNSi_G3dAnmBlendMat(NNSG3dMatAnmResult* result, const NNSG3dAnmObj* object, u32 index)
{
    BOOL found = false;
    do {
        u32 data = object->mapData[index];
        if (data & NNS_G3D_ANMOBJ_MAPDATA_EXIST) {
            ((NNSG3dFuncAnmMat)object->funcAnm)(result, object, data & NNS_G3D_ANMOBJ_MAPDATA_INDEX);
            found = true;
        }
        object = object->next;
    } while (object != NULL);
    return found;
}
}
