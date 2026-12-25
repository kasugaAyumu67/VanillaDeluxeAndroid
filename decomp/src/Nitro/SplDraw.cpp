#include "Nitro/Mi.hpp"
#include "Nitro/SplInternal.hpp"

#define FX32_ONE_THIRD FX32(1.0 / 3)
#define FX32_SQRT_ONE_THIRD FX32(0.5774)
#define FX32_COS_NEARLY_PARALLEL 0xCCD      // 0.8

// The scale animation goes up to here where width and height grow against each other.
#define SPL_OPPOSITE_SCALE_MAX 0x7FFF

void SPLi_KeepTexture(const SPLTexture* texture)
{
}

void SPLi_SetTexture(const SPLTexture* texture)
{
    SPLTextureParam param = texture->param;
    // 1 << 30: the texture matrix changes the texture coordinates.
    G3_TexImageParam(texture->texelsAddress >> 3 | param.format << 26 | 1 << 30 | param.sizeS << 20 | param.sizeT << 23
                     | param.repeat << 16 | param.flip << 18 | param.transparentColor0 << 29);
    G3_TexPlttBase(texture->paletteAddress >> (4 - (param.format == GX_TEXFMT_PLTT4)));
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_Scale(texture->width << 12, texture->height << 12, 0);
    G3_MtxMode(GX_MTXMODE_POSITION);
}

// Returns whether there is anything to see.
static inline bool setPolygonAttr(const SPLManager* manager, const SPLParticle* particle)
{
    s32 alpha = particle->alpha * (particle->animAlpha + 1) >> 5;
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, particle->polygonID, alpha, manager->polygonAttr);
    return alpha != 0;
}

static inline void setColor(const SPLParticle* particle, const SPLEmitter* emitter)
{
    u16 a = particle->color;
    u16 b = emitter->color;
    s32 red = (a & 0x1F) * (b & 0x1F) >> 5;
    s32 green = (a & 0x3E0) * (b & 0x3E0) >> 15;
    s32 blue = (a & 0x7C00) * (b & 0x7C00) >> 25;
    G3_Color(GX_RGB(red, green, blue));
}

static inline void getSize(const SPLParticle* particle, const SPLResourceHeader* header, fx32& width, fx32& height)
{
    height = particle->baseScale;
    width = FX_Mul(height, header->aspectRatio);
    switch (header->scaleDirection) {
    case SPL_SCALE_BOTH:
        width = FX_Mul(width, particle->animScale);
        height = FX_Mul(height, particle->animScale);
        break;
    case SPL_SCALE_WIDTH:
        width = FX_Mul(width, particle->animScale);
        break;
    case SPL_SCALE_HEIGHT:
        height = FX_Mul(height, particle->animScale);
        break;
    case SPL_SCALE_OPPOSITE:
        width = FX_Mul(width, particle->animScale);
        height = SPL_OPPOSITE_SCALE_MAX - width;
        break;
    }
}

// In the world, or from the emitter's base position when the camera turns around that.
static inline void getPosition(const SPLManager* manager, const SPLParticle* particle, fx32* x, fx32* y, fx32* z)
{
    const SPLResourceHeader* header = manager->currentEmitter->resource->header;
    *x = particle->position.x + particle->emitterPosition.x;
    *y = particle->position.y + particle->emitterPosition.y;
    *z = particle->position.z + particle->emitterPosition.z;
    if (header->aroundBasePosition) {
        *x -= header->emitterBasePosition.x;
        *y -= header->emitterBasePosition.y;
        *z -= header->emitterBasePosition.z;
    }
}

static inline void translateToBasePosition(const SPLManager* manager)
{
    const VecFx32& position = manager->currentEmitter->resource->header->emitterBasePosition;
    G3_Translate(position.x, position.y, position.z);
}

// ---------------------------------------------------------------- polygons in the world

// Puts the particle's position into matrix and gives it to the hardware, after the camera's.
static inline void loadPolygonMatrix(const SPLManager* manager, const SPLParticle* particle, MtxFx43& matrix)
{
    getPosition(manager, particle, &matrix.m[3][0], &matrix.m[3][1], &matrix.m[3][2]);
    if (!manager->currentEmitter->resource->header->aroundBasePosition) {
        G3_LoadMtx43(manager->viewMatrix);
        G3_MultMtx43(&matrix);
    } else {
        G3_Identity();
        translateToBasePosition(manager);
        G3_MultMtx43(manager->viewMatrix);
        G3_MultMtx43(&matrix);
    }
}

static inline void getDirection(const SPLParticle* particle, bool facesEmitter, VecFx32& out)
{
    if (!facesEmitter) {
        VEC_Normalize(&particle->velocity, &out);
    } else {
        VEC_Normalize(&particle->position, &out);
        out.x = -out.x;
        out.y = -out.y;
        out.z = -out.z;
    }
}

// Turns what stands upright so that it points along the particle's direction.
static inline void turnToDirection(const SPLParticle* particle, bool facesEmitter, MtxFx43& matrix)
{
    MtxFx43 axes;
    MTX_Identity43_(&axes);
    VecFx32 direction;
    getDirection(particle, facesEmitter, direction);
    VecFx32 other = { 0, FX32(1), 0 };
    fx32 cos = VEC_DotProduct(&direction, &other);
    if (cos > FX32_COS_NEARLY_PARALLEL || cos < -FX32_COS_NEARLY_PARALLEL) {
        other.x = FX32(1);
        other.y = 0;
        other.z = 0;
    }
    VecFx32 across;
    VecFx32 forward;
    VEC_CrossProduct(&direction, &other, &across);
    VEC_CrossProduct(&direction, &across, &forward);
    axes.m[0][0] = across.x;
    axes.m[0][1] = across.y;
    axes.m[0][2] = across.z;
    axes.m[1][0] = direction.x;
    axes.m[1][1] = direction.y;
    axes.m[1][2] = direction.z;
    axes.m[2][0] = forward.x;
    axes.m[2][1] = forward.y;
    axes.m[2][2] = forward.z;
    MTX_Concat43(&matrix, &axes, &matrix);
}

static inline void drawPlane(const SPLEmitter* emitter)
{
    const SPLResourceHeader* header = emitter->resource->header;
    SPLi_PlaneFuncs[header->polygonPlane](emitter->texS, emitter->texT, header->offsetX, header->offsetY);
}

static inline void drawChildPlane(const SPLEmitter* emitter)
{
    SPLi_PlaneFuncs[emitter->resource->child->polygonPlane](emitter->childTexS, emitter->childTexT, 0, 0);
}

void SPLi_DrawChildDirectionalPolygon(SPLManager* manager, SPLParticle* child)
{
    if (!setPolygonAttr(manager, child))
        return;
    const SPLResource* resource = manager->currentEmitter->resource;
    MtxFx43 rotation;
    SPLi_RotationFuncs[resource->child->rotationAxis](FX_Sin(child->rotation), FX_Cos(child->rotation), &rotation);
    turnToDirection(child, resource->child->facesEmitter, rotation);

    fx32 width, height;
    getSize(child, resource->header, width, height);
    MtxFx43 scale;
    MtxFx43 matrix;
    MTX_Scale43_(&scale, width, height, height);
    MTX_Concat43(&rotation, &scale, &matrix);           // unlike a parent's: the size is along the world's axes
    loadPolygonMatrix(manager, child, matrix);
    setColor(child, manager->currentEmitter);
    drawChildPlane(manager->currentEmitter);
}

void SPLi_DrawDirectionalPolygon(SPLManager* manager, SPLParticle* particle)
{
    if (!setPolygonAttr(manager, particle))
        return;
    const SPLResourceHeader* header = manager->currentEmitter->resource->header;
    MtxFx43 rotation;
    SPLi_RotationFuncs[header->rotationAxis](FX_Sin(particle->rotation), FX_Cos(particle->rotation), &rotation);
    turnToDirection(particle, header->facesEmitter, rotation);

    fx32 width, height;
    getSize(particle, header, width, height);
    MtxFx43 scale;
    MtxFx43 matrix;
    MTX_Scale43_(&scale, width, height, height);
    MTX_Concat43(&scale, &rotation, &matrix);
    loadPolygonMatrix(manager, particle, matrix);
    setColor(particle, manager->currentEmitter);
    drawPlane(manager->currentEmitter);
}

void SPLi_DrawChildPolygon(SPLManager* manager, SPLParticle* child)
{
    if (!setPolygonAttr(manager, child))
        return;
    const SPLResource* resource = manager->currentEmitter->resource;
    MtxFx43 rotation;
    rotation.m[0][0] = child->angularVelocity;          // SPLi_RotateRandom picks its axis by this
    SPLi_RotationFuncs[resource->child->rotationAxis](FX_Sin(child->rotation), FX_Cos(child->rotation), &rotation);

    fx32 width, height;
    getSize(child, resource->header, width, height);
    MtxFx43 scale;
    MtxFx43 matrix;
    MTX_Scale43_(&scale, width, height, height);
    MTX_Concat43(&rotation, &scale, &matrix);
    loadPolygonMatrix(manager, child, matrix);
    setColor(child, manager->currentEmitter);
    drawChildPlane(manager->currentEmitter);
}

void SPLi_DrawPolygon(SPLManager* manager, SPLParticle* particle)
{
    if (!setPolygonAttr(manager, particle))
        return;
    const SPLResourceHeader* header = manager->currentEmitter->resource->header;
    MtxFx43 rotation;
    rotation.m[0][0] = particle->angularVelocity;
    SPLi_RotationFuncs[header->rotationAxis](FX_Sin(particle->rotation), FX_Cos(particle->rotation), &rotation);

    fx32 width, height;
    getSize(particle, header, width, height);
    MtxFx43 scale;
    MtxFx43 matrix;
    MTX_Scale43_(&scale, width, height, height);
    MTX_Concat43(&scale, &rotation, &matrix);
    loadPolygonMatrix(manager, particle, matrix);
    setColor(particle, manager->currentEmitter);
    drawPlane(manager->currentEmitter);
}

// ---------------------------------------------------------------- billboards, which always face the camera

// Turned by an angle on the screen, whose sine and cosine these are.
static inline void loadBillboardMatrix(const SPLManager* manager, const VecFx32& position, fx32 sin, fx32 cos, fx32 width,
                                       fx32 height)
{
    MtxFx43 matrix;
    matrix.m[0][0] = FX_Mul(cos, width);
    matrix.m[0][1] = FX_Mul(sin, width);
    matrix.m[0][2] = 0;
    matrix.m[1][0] = FX_Mul(-sin, height);
    matrix.m[1][1] = FX_Mul(cos, height);
    matrix.m[1][2] = 0;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = FX32(1);
    matrix.m[3][0] = position.x;
    matrix.m[3][1] = position.y;
    matrix.m[3][2] = position.z;
    G3_Identity();
    if (manager->currentEmitter->resource->header->aroundBasePosition)
        translateToBasePosition(manager);
    G3_MultMtx43(&matrix);
}

// Returns false for one that goes straight to or from the camera: it isn't drawn.
static inline bool loadDirectionalMatrix(const SPLManager* manager, const SPLParticle* particle, bool isChild)
{
    const MtxFx43* view = manager->viewMatrix;
    const SPLResource* resource = manager->currentEmitter->resource;
    const SPLResourceHeader* header = resource->header;
    fx32 width, height;
    getSize(particle, header, width, height);
    VecFx32 position;
    getPosition(manager, particle, &position.x, &position.y, &position.z);

    VecFx32 across;
    if (header->aroundBasePosition)
        across = particle->velocity;
    else
        getDirection(particle, isChild ? resource->child->facesEmitter : header->facesEmitter, across);
    VecFx32 look = { view->m[0][2], view->m[1][2], view->m[2][2] };
    VEC_CrossProduct(&across, &look, &across);
    if (across.x == 0 && across.y == 0 && across.z == 0)
        return false;
    VEC_Normalize(&across, &across);
    MtxFx33 viewRotation;
    MI_Copy36B(view, &viewRotation);
    MTX_MultVec33(&across, &viewRotation, &across);
    MTX_MultVec43(&position, view, &position);

    // The more it moves across the screen, the longer it is.
    VecFx32 direction = particle->velocity;
    VEC_Normalize(&direction, &direction);
    fx32 depth = FX_Mul(direction.x, -view->m[0][2]) + FX_Mul(direction.y, -view->m[1][2])
        + FX_Mul(direction.z, -view->m[2][2]);
    if (depth < 0)
        depth = -depth;
    height = FX_Mul(height, FX_Mul(FX32(1) - depth, manager->currentEmitter->resource->header->stretch) + FX32(1));
    loadBillboardMatrix(manager, position, across.y, across.x, width, height);
    return true;
}

static inline void loadAngleMatrix(const SPLManager* manager, const SPLParticle* particle, fx32 width, fx32 height)
{
    VecFx32 position;
    getPosition(manager, particle, &position.x, &position.y, &position.z);
    MTX_MultVec43(&position, manager->viewMatrix, &position);
    loadBillboardMatrix(manager, position, FX_Sin(particle->rotation), FX_Cos(particle->rotation), width, height);
}

static inline void drawFlat(const SPLEmitter* emitter)
{
    const SPLResourceHeader* header = emitter->resource->header;
    SPLi_DrawPlaneXY(emitter->texS, emitter->texT, header->offsetX, header->offsetY);
}

static inline void drawChildFlat(const SPLEmitter* emitter)
{
    SPLi_DrawPlaneXY(emitter->childTexS, emitter->childTexT, 0, 0);
}

void SPLi_DrawChildDirectionalBillboard(SPLManager* manager, SPLParticle* child)
{
    if (!setPolygonAttr(manager, child))
        return;
    if (!loadDirectionalMatrix(manager, child, true))
        return;
    setColor(child, manager->currentEmitter);
    drawChildFlat(manager->currentEmitter);
}

void SPLi_DrawDirectionalBillboard(SPLManager* manager, SPLParticle* particle)
{
    if (!setPolygonAttr(manager, particle))
        return;
    if (!loadDirectionalMatrix(manager, particle, false))
        return;
    setColor(particle, manager->currentEmitter);
    drawFlat(manager->currentEmitter);
}

void SPLi_DrawChildBillboard(SPLManager* manager, SPLParticle* child)
{
    if (!setPolygonAttr(manager, child))
        return;
    fx32 width, height;
    getSize(child, manager->currentEmitter->resource->header, width, height);
    loadAngleMatrix(manager, child, width, height);
    setColor(child, manager->currentEmitter);
    drawChildFlat(manager->currentEmitter);
}

void SPLi_DrawBillboard(SPLManager* manager, SPLParticle* particle)
{
    if (!setPolygonAttr(manager, particle))
        return;
    const SPLResourceHeader* header = manager->currentEmitter->resource->header;
    fx32 width, height;
    getSize(particle, header, width, height);
    if (header->scaleDirection == SPL_SCALE_OPPOSITE)   // here the height keeps to the particle's own size
        height = FX_Mul(particle->baseScale, SPL_OPPOSITE_SCALE_MAX - particle->animScale);
    loadAngleMatrix(manager, particle, width, height);
    setColor(particle, manager->currentEmitter);
    drawFlat(manager->currentEmitter);
}

// ---------------------------------------------------------------- how polygons turn and lie

void SPLi_RotateY(fx32 sin, fx32 cos, MtxFx43* m)
{
    m->m[0][0] = cos;
    m->m[0][1] = 0;
    m->m[0][2] = -sin;
    m->m[1][0] = 0;
    m->m[1][1] = FX32(1);
    m->m[1][2] = 0;
    m->m[2][0] = sin;
    m->m[2][1] = 0;
    m->m[2][2] = cos;
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

void SPLi_RotateDiagonal(fx32 sin, fx32 cos, MtxFx43* m)
{
    fx32 part = FX_Mul(FX32(1) - cos, FX32_ONE_THIRD);
    fx32 turn = FX_Mul(sin, FX32_SQRT_ONE_THIRD);
    m->m[0][0] = part + cos;
    m->m[0][1] = part - turn;
    m->m[0][2] = part + turn;
    m->m[1][0] = part + turn;
    m->m[1][1] = part + cos;
    m->m[1][2] = part - turn;
    m->m[2][0] = part - turn;
    m->m[2][1] = part + turn;
    m->m[2][2] = part + cos;
    m->m[3][0] = 0;
    m->m[3][1] = 0;
    m->m[3][2] = 0;
}

static inline void setDiagonal(VecFx32& axis, s32 x, s32 y, s32 z)
{
    axis.x = x * FX32_SQRT_ONE_THIRD;
    axis.y = y * FX32_SQRT_ONE_THIRD;
    axis.z = z * FX32_SQRT_ONE_THIRD;
}

void SPLi_RotateRandom(fx32 sin, fx32 cos, MtxFx43* m)
{
    VecFx32 axis;
    s32 bits = m->m[0][0];
    if (bits & 1)
        setDiagonal(axis, 1, 1, 1);
    else if (bits & 0x10)
        setDiagonal(axis, -1, 1, 1);
    else if (bits & 0x100)
        setDiagonal(axis, 1, -1, 1);
    else if (bits & 0x1000)
        setDiagonal(axis, 1, 1, -1);
    else
        setDiagonal(axis, -1, 1, -1);
    MTX_RotAxis43(m, &axis, sin, cos);
}

const SPLPlaneFunc SPLi_PlaneFuncs[2] = { SPLi_DrawPlaneXY, SPLi_DrawPlaneXZ };
const SPLRotationFunc SPLi_RotationFuncs[3] = { SPLi_RotateY, SPLi_RotateDiagonal, SPLi_RotateRandom };

void SPLi_DrawPlaneXZ(fx16 texS, fx16 texT, fx16 offsetX, fx16 offsetZ)
{
    fx16 left = offsetX - FX32(1);
    fx16 right = offsetX + FX32(1);
    fx16 back = offsetZ - FX32(1);
    fx16 front = offsetZ + FX32(1);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx10(left, 0, front);
    G3_TexCoord(texS, 0);
    G3_Vtx10(right, 0, front);
    G3_TexCoord(texS, texT);
    G3_Vtx10(right, 0, back);
    G3_TexCoord(0, texT);
    G3_Vtx10(left, 0, back);
    G3_End();
}

void SPLi_DrawPlaneXY(fx16 texS, fx16 texT, fx16 offsetX, fx16 offsetY)
{
    fx16 left = offsetX - FX32(1);
    fx16 right = offsetX + FX32(1);
    fx16 bottom = offsetY - FX32(1);
    fx16 top = offsetY + FX32(1);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx10(left, top, 0);
    G3_TexCoord(texS, 0);
    G3_Vtx10(right, top, 0);
    G3_TexCoord(texS, texT);
    G3_Vtx10(right, bottom, 0);
    G3_TexCoord(0, texT);
    G3_Vtx10(left, bottom, 0);
    G3_End();
}
