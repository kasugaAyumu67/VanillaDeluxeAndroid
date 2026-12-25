#pragma once

// The particle library's own functions.
#include "Nitro/Gx.hpp"
#include "Nitro/Spl.hpp"

// What particles and emitters both start with, and their lists.
struct SPLNode {
    SPLNode* next;
    SPLNode* prev;
};

struct SPLList {
    SPLNode* first;
    s32 count;
    SPLNode* last;
};

typedef void (*SPLRotationFunc)(fx32 sin, fx32 cos, MtxFx43* m);
typedef void (*SPLPlaneFunc)(fx16 texS, fx16 texT, fx16 offsetX, fx16 offsetY);
typedef void (*SPLDrawFunc)(SPLManager* manager, SPLParticle* particle);

extern "C" {
extern u32 SPLi_RandomSeed;
extern const SPLPlaneFunc SPLi_PlaneFuncs[2];
extern const SPLRotationFunc SPLi_RotationFuncs[3];

u32 SPLi_AllocPlttVram(u32 size, bool is4Pltt);
u32 SPLi_AllocTexVram(u32 size, bool is4x4);

void SPLi_InitEmitter(SPLEmitter* emitter, SPLResource* resource, const VecFx32* position);
void SPLi_CalcEmitter(SPLManager* manager, SPLEmitter* emitter);

// Take particles out of a list. They end early when it is empty.
void SPLi_EmitFrom(SPLManager* manager, SPLEmitter* emitter, SPLParticleList* from);
void SPLi_EmitParticles(SPLEmitter* emitter, SPLParticleList* from, const MtxFx43* viewMatrix);
void SPLi_EmitChildren(SPLParticle* parent, SPLEmitter* emitter, SPLParticleList* from);
void SPLi_RotateAroundY(u16 angle, VecFx32* out, const VecFx32* v);
void SPLi_ToEmitterAxes(VecFx32* out, const VecFx32* v, const SPLEmitter* emitter);
void SPLi_SetEmitterAxes(SPLEmitter* emitter);
void SPLi_RandomDirectionXY(VecFx32* out);
void SPLi_RandomDirection(VecFx32* out);

void SPLi_DrawEmitter(SPLManager* manager);
void SPLi_DrawParticles(SPLManager* manager);
void SPLi_DrawChildren(SPLManager* manager);
void SPLi_KeepTexture(const SPLTexture* texture);
void SPLi_SetTexture(const SPLTexture* texture);
void SPLi_DrawBillboard(SPLManager* manager, SPLParticle* particle);
void SPLi_DrawDirectionalBillboard(SPLManager* manager, SPLParticle* particle);
void SPLi_DrawPolygon(SPLManager* manager, SPLParticle* particle);
void SPLi_DrawDirectionalPolygon(SPLManager* manager, SPLParticle* particle);
void SPLi_DrawChildBillboard(SPLManager* manager, SPLParticle* child);
void SPLi_DrawChildDirectionalBillboard(SPLManager* manager, SPLParticle* child);
void SPLi_DrawChildPolygon(SPLManager* manager, SPLParticle* child);
void SPLi_DrawChildDirectionalPolygon(SPLManager* manager, SPLParticle* child);
void SPLi_RotateY(fx32 sin, fx32 cos, MtxFx43* m);
void SPLi_RotateDiagonal(fx32 sin, fx32 cos, MtxFx43* m);       // around (1, 1, 1)
void SPLi_RotateRandom(fx32 sin, fx32 cos, MtxFx43* m);         // around one of five axes, by what m starts with
void SPLi_DrawPlaneXZ(fx16 texS, fx16 texT, fx16 offsetX, fx16 offsetZ);
void SPLi_DrawPlaneXY(fx16 texS, fx16 texT, fx16 offsetX, fx16 offsetY);

// Animations, with a rate from 0 to 255.
void SPLi_AnimateChildAlpha(SPLParticle* child, const SPLResource* resource, s32 rate);
void SPLi_AnimateChildScale(SPLParticle* child, const SPLResource* resource, s32 rate);
void SPLi_AnimateTexture(SPLParticle* particle, const SPLResource* resource, s32 rate);
void SPLi_AnimateAlpha(SPLParticle* particle, const SPLResource* resource, s32 rate);
void SPLi_AnimateColor(SPLParticle* particle, const SPLResource* resource, s32 rate);
void SPLi_AnimateScale(SPLParticle* particle, const SPLResource* resource, s32 rate);

// Behaviors.
void SPLi_Converge(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);
void SPLi_Collide(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);
void SPLi_Spin(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);
void SPLi_Attract(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);
void SPLi_ApplyRandomForce(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);
void SPLi_ApplyGravity(const void* data, SPLParticle* particle, VecFx32* acceleration, SPLEmitter* emitter);

SPLNode* SPLi_Remove(SPLList* list, SPLNode* node);             // returns node
SPLNode* SPLi_PopFront(SPLList* list);                          // NULL when it is empty
void SPLi_PushFront(SPLList* list, SPLNode* node);
}

inline SPLParticle* SPLi_Remove(SPLParticleList* list, SPLParticle* particle)
{
    return (SPLParticle*)SPLi_Remove((SPLList*)list, (SPLNode*)particle);
}

inline SPLEmitter* SPLi_Remove(SPLEmitterList* list, SPLEmitter* emitter)
{
    return (SPLEmitter*)SPLi_Remove((SPLList*)list, (SPLNode*)emitter);
}

inline SPLParticle* SPLi_PopFront(SPLParticleList* list) { return (SPLParticle*)SPLi_PopFront((SPLList*)list); }
inline SPLEmitter* SPLi_PopFront(SPLEmitterList* list) { return (SPLEmitter*)SPLi_PopFront((SPLList*)list); }
inline void SPLi_PushFront(SPLParticleList* list, SPLParticle* p) { SPLi_PushFront((SPLList*)list, (SPLNode*)p); }
inline void SPLi_PushFront(SPLEmitterList* list, SPLEmitter* e) { SPLi_PushFront((SPLList*)list, (SPLNode*)e); }

inline u32 SPLi_Random()
{
    SPLi_RandomSeed = SPLi_RandomSeed * 0x5EEDF715 + 0x1B0CB173;
    return SPLi_RandomSeed;
}

// From -limit up to limit.
inline fx32 SPLi_RandomAround(fx32 limit)
{
    return (s32)(limit * (SPLi_Random() >> 23) - (limit << 8)) >> 8;
}

// From 0 to 1.
inline fx32 SPLi_RandomFx()
{
    return ((s32)(((SPLi_Random() >> 23) << 12) - FX32(256)) >> 9) + FX32(0.5);
}

// A value changed by up to variance/255 of itself, up or down.
inline s32 SPLi_Vary(s32 value, u8 variance)
{
    return value * (variance + 255 - ((s32)(variance * (SPLi_Random() >> 24)) >> 7)) >> 8;
}

// The same, but only down.
inline s32 SPLi_VaryDown(s32 value, u8 variance)
{
    return value * (255 - ((s32)(variance * (SPLi_Random() >> 24)) >> 8)) >> 8;
}
