#pragma once

// The particle library of the DS middleware (SPL): what the game's code uses of it.
#include "Nitro/Fx.hpp"

// A file of particle resources (SPA): the resources and the textures follow.
struct SPLArcHdr {
    u32 magic;
    u32 version;
    u16 resourceCount;
    u16 textureCount;
    u32 unkC;
    u32 resourceSize;               // bytes, all of them
    u32 textureSize;
    u32 textureOffset;              // the textures are the last part of the file
    u32 unk1C;
};
CHECK_SIZEOF(SPLArcHdr, 0x20);

struct SPLParticle {
    SPLParticle* next;
    SPLParticle* prev;
    VecFx32 position;               // from emitterPosition
    VecFx32 velocity;
    s16 rotation;
    s16 angularVelocity;
    u16 lifeTime;                   // frames
    u16 age;                        // gone after lifeTime
    u16 loopRateStep;               // how far a frame goes through the animations that loop, 1/256 of 1/255
    u16 lifeRateStep;               // and through those that take the whole life
    u8 texture;
    u8 loopRateOffset;
    u16 alpha : 5;
    u16 animAlpha : 5;
    u16 polygonID : 6;
    fx32 baseScale;
    fx16 animScale;
    u16 color;
    VecFx32 emitterPosition;        // where the emitter was when it came out
};
CHECK_SIZEOF(SPLParticle, 0x44);

struct SPLParticleList {
    SPLParticle* first;
    s32 count;
    SPLParticle* last;
};

enum SPLResourceFlag {
    SPL_RESOURCE_SELF_MAINTAINING = 0x4000      // its emitters go away on their own, and nobody gets to hold them
};

enum SPLEmissionShape {             // where particles come out, around the emitter
    SPL_SHAPE_POINT,
    SPL_SHAPE_SPHERE_SURFACE,
    SPL_SHAPE_CIRCLE,
    SPL_SHAPE_CIRCLE_EVEN,          // all of a frame at the same distances
    SPL_SHAPE_SPHERE,
    SPL_SHAPE_DISC,
    SPL_SHAPE_CYLINDER_SURFACE,
    SPL_SHAPE_CYLINDER,
    SPL_SHAPE_HEMISPHERE_SURFACE,
    SPL_SHAPE_HEMISPHERE,
    SPL_SHAPE_BOX_SURFACE,
    SPL_SHAPE_BOX
};

enum SPLDrawType {
    SPL_DRAW_BILLBOARD,
    SPL_DRAW_DIRECTIONAL_BILLBOARD,             // stretched along the way it goes
    SPL_DRAW_POLYGON,
    SPL_DRAW_DIRECTIONAL_POLYGON
};

enum SPLEmissionAxis {
    SPL_AXIS_Z,
    SPL_AXIS_Y,
    SPL_AXIS_X,
    SPL_AXIS_EMITTER                // the emitter's own
};

enum SPLScaleDirection {            // what the scale animation changes
    SPL_SCALE_BOTH,
    SPL_SCALE_WIDTH,
    SPL_SCALE_HEIGHT,
    SPL_SCALE_OPPOSITE              // one grows while the other shrinks
};

struct SPLResourceHeader {
    union {
        u32 flags;                  // SPLResourceFlag
        struct {
            u32 shape : 4;                      // SPLEmissionShape
            u32 drawType : 2;                   // SPLDrawType
            u32 axisType : 2;                   // SPLEmissionAxis
            u32 hasScaleAnim : 1;
            u32 hasColorAnim : 1;
            u32 hasAlphaAnim : 1;
            u32 hasTexAnim : 1;
            u32 hasRotation : 1;
            u32 randomAngle : 1;
            u32 selfMaintaining : 1;
            u32 followEmitter : 1;              // particles move along with it
            u32 hasChild : 1;
            u32 rotationAxis : 2;               // of polygons: an index of SPLi_RotationFuncs
            u32 polygonPlane : 1;               // an index of SPLi_PlaneFuncs
            u32 randomLoopStart : 1;
            u32 childrenBehind : 1;             // they are drawn first
            u32 hideParent : 1;
            u32 aroundBasePosition : 1;         // the camera turns around emitterBasePosition
            u32 hasGravity : 1;
            u32 hasRandomForce : 1;
            u32 hasMagnet : 1;
            u32 hasSpin : 1;
            u32 hasCollisionPlane : 1;
            u32 hasConvergence : 1;
            u32 fixedPolygonID : 1;
            u32 childFixedPolygonID : 1;
        };
    };
    VecFx32 emitterBasePosition;
    fx32 emissionCount;
    fx32 radius;
    fx32 length;
    fx32 depth;
    VecFx16 axis;
    u16 color;
    fx32 initVelocityPosition;
    fx32 initVelocityAxis;
    fx32 baseScale;
    fx16 aspectRatio;
    u16 startDelay;                 // frames
    s16 minAngularVelocity;
    s16 maxAngularVelocity;
    u16 initAngle;
    u8 emissionCountVariance;       // the variances: 255 for 0 to 2 times as much
    u8 unk3F;
    u16 emitterLifeTime;            // frames, 0 for ever
    u16 particleLifeTime;
    u8 scaleVariance;
    u8 lifeTimeVariance;            // only shorter
    u8 initVelocityVariance;
    u8 unk47;
    u8 emissionInterval;            // frames
    u8 baseAlpha;
    u8 airResistance;               // 0x80: none, less slows down
    u8 texture;
    u32 loopFrames : 8;             // of the animations that loop
    u32 stretch : 16;               // of directional billboards that move across the screen
    u32 texRepeatS : 2;             // the texture is there 1, 2, 4 or 8 times
    u32 texRepeatT : 2;
    u32 scaleDirection : 3;         // SPLScaleDirection
    u32 facesEmitter : 1;           // directional ones turn to the emitter
    u32 flipS : 1;
    u32 flipT : 1;
    u32 unk50 : 3;
    u32 axisFromCamera : 1;
    u32 : 26;
    fx16 offsetX;                   // of the polygon from the particle's position
    fx16 offsetY;
    u32 unk58;
    u16 boxAngle;
    u16 unk5E;
};
CHECK_SIZEOF(SPLResourceHeader, 0x60);

// The rate animations go by runs from 0 to 255 in a particle's life, or in the resource's loopFrames.
struct SPLScaleAnim {
    fx16 start;
    fx16 middle;
    fx16 end;
    u8 inEnd;                       // where start has become middle
    u8 outStart;                    // where middle starts to become end
    u16 loop : 1;
    u16 : 15;
    u16 unkA;
};
CHECK_SIZEOF(SPLScaleAnim, 0xC);

struct SPLColorAnim {
    u16 start;                      // the middle one is the resource's color
    u16 end;
    u8 inStart;
    u8 middle;
    u8 outEnd;
    u8 unk7;
    u16 random : 1;                 // one of the three colors for life
    u16 loop : 1;
    u16 interpolate : 1;
    u16 : 13;
    u16 unkA;
};
CHECK_SIZEOF(SPLColorAnim, 0xC);

struct SPLAlphaAnim {
    u16 start : 5;
    u16 middle : 5;
    u16 end : 5;
    u16 : 1;
    u16 variance : 8;
    u16 loop : 1;
    u16 : 7;
    u8 inEnd;
    u8 outStart;
    u16 unk6;
};
CHECK_SIZEOF(SPLAlphaAnim, 8);

struct SPLTexAnim {
    u8 textures[8];
    u32 count : 8;
    u32 step : 8;                   // how long each one is there
    u32 random : 1;                 // one of them for life
    u32 loop : 1;
    u32 : 14;
};
CHECK_SIZEOF(SPLTexAnim, 0xC);

enum SPLChildRotation {
    SPL_CHILD_ROTATION_NONE,
    SPL_CHILD_ROTATION_ANGLE,       // the parent's
    SPL_CHILD_ROTATION_VELOCITY     // and its speed
};

// The particles that come out of particles.
struct SPLChildResource {
    u16 usesBehaviors : 1;
    u16 hasScaleAnim : 1;
    u16 fadesOut : 1;
    u16 rotationType : 2;           // SPLChildRotation
    u16 followEmitter : 1;
    u16 useChildColor : 1;
    u16 drawType : 2;               // SPLDrawType
    u16 rotationAxis : 2;
    u16 polygonPlane : 1;
    u16 : 4;
    s16 initVelocityRandom;
    fx16 endScale;
    u16 lifeTime;                   // frames
    u8 velocityRatio;               // of the parent's velocity, 1/256
    u8 scaleRatio;                  // of the parent's scale, 1/64
    u16 color;
    u8 emissionCount;
    u8 emissionDelay;               // of the parent's life, 1/256
    u8 emissionInterval;            // frames
    u8 texture;
    u32 texRepeatS : 2;
    u32 texRepeatT : 2;
    u32 flipS : 1;
    u32 flipT : 1;
    u32 facesEmitter : 1;
    u32 : 25;
    fx16 gravity;
    u16 unk16;
};
CHECK_SIZEOF(SPLChildResource, 0x18);

// Behaviors: what moves particles besides their own velocity. acceleration is for one frame.
typedef void (*SPLBehaviorFunc)(const void* data, SPLParticle* particle, VecFx32* acceleration,
                                struct SPLEmitter* emitter);

struct SPLBehavior {
    SPLBehaviorFunc func;
    const void* data;
};

struct SPLGravity {
    VecFx16 force;
    u16 unk6;
};
CHECK_SIZEOF(SPLGravity, 8);

struct SPLRandomForce {
    VecFx16 force;
    u16 interval;                   // frames
};
CHECK_SIZEOF(SPLRandomForce, 8);

struct SPLMagnet {
    VecFx32 target;
    fx16 force;
    u16 unkE;
};
CHECK_SIZEOF(SPLMagnet, 0x10);

struct SPLSpin {
    u16 angle;                      // a frame
    u16 axis;                       // x, y, z
};
CHECK_SIZEOF(SPLSpin, 4);

enum SPLCollision {
    SPL_COLLISION_KILL,
    SPL_COLLISION_BOUNCE
};

struct SPLCollisionPlane {
    fx32 y;
    fx16 elasticity;
    u16 type : 2;                   // SPLCollision
    u16 : 14;
};
CHECK_SIZEOF(SPLCollisionPlane, 8);

struct SPLConvergence {
    VecFx32 target;
    fx16 force;
    u16 unkE;
};
CHECK_SIZEOF(SPLConvergence, 0x10);

struct SPLResource {
    SPLResourceHeader* header;
    const SPLScaleAnim* scaleAnim;  // NULL for what it doesn't have
    const SPLColorAnim* colorAnim;
    const SPLAlphaAnim* alphaAnim;
    const SPLTexAnim* texAnim;
    const SPLChildResource* child;
    SPLBehavior* behaviors;
    u16 behaviorCount;
    u16 pad;
};
CHECK_SIZEOF(SPLResource, 0x20);

enum SPLEmitterState {
    SPL_EMITTER_TERMINATE = 1,      // goes away once its last particle is gone
    SPL_EMITTER_STOP_EMISSION = 2,
    SPL_EMITTER_STOP_CALC = 4,
    SPL_EMITTER_STOP_DRAW = 8,
    SPL_EMITTER_STARTED = 0x10
};

#define SPL_NO_COLLISION_PLANE ((fx32)0x80000000)

enum SPLCallbackTime {
    SPL_BEFORE_FRAME,
    SPL_AFTER_FRAME
};

typedef void (*SPLCallback)(struct SPLEmitter* emitter, s32 time);     // SPLCallbackTime

struct SPLEmitter {
    SPLEmitter* next;
    SPLEmitter* prev;
    SPLParticleList particles;
    SPLParticleList childParticles; // that came out of other particles
    SPLResource* resource;
    u32 state;                      // SPLEmitterState
    VecFx32 position;
    VecFx32 velocity;
    VecFx32 particleInitVelocity;
    u16 age;
    fx16 emissionFraction;          // what is left of emissionCount after whole particles
    VecFx16 axis;                   // which way the particles go
    u16 angle;
    fx32 emissionCount;             // particles each time
    fx32 radius;
    fx32 length;
    fx32 depth;
    fx32 initVelocityPosition;      // away from the emitter's middle
    fx32 initVelocityAxis;          // along axis
    fx32 baseScale;
    u16 particleLifeTime;           // frames
    u16 color;
    fx32 collisionPlaneHeight;      // instead of the resource's, unless SPL_NO_COLLISION_PLANE
    fx16 texS;                      // how often the texture is there, negative: mirrored
    fx16 texT;
    fx16 childTexS;
    fx16 childTexT;
    u32 emissionInterval : 8;       // frames
    u32 baseAlpha : 8;
    u32 updateCycle : 3;            // 0: every frame, otherwise when it is 1 more than the manager's cycle
    u32 unk84 : 13;
    VecFx16 crossAxis1;             // across axis
    VecFx16 crossAxis2;
    SPLCallback callback;           // before and after each frame
    u32 unk98;
    u32 unk9C;
    u16 boxAngle;
    u16 unkA2;
};
CHECK_SIZEOF(SPLEmitter, 0xA4);

struct SPLEmitterList {
    SPLEmitter* first;
    s32 count;
    SPLEmitter* last;
};

union SPLTextureParam {
    u32 all;
    struct {
        u32 format : 4;             // GXTexFmt
        u32 sizeS : 4;              // 8 << sizeS texels
        u32 sizeT : 4;
        u32 repeat : 2;
        u32 flip : 2;
        u32 transparentColor0 : 1;
        u32 usesOther : 1;          // has no texels of its own
        u32 otherTexture : 8;
        u32 : 6;
    };
};

struct SPLTextureResource {
    u32 magic;
    SPLTextureParam param;
    u32 texelsSize;
    u32 paletteOffset;              // from here
    u32 paletteSize;
    u32 unk14[2];
    u32 size;                       // of all this
};
CHECK_SIZEOF(SPLTextureResource, 0x20);

struct SPLTexture {
    const SPLTextureResource* resource;
    u32 texelsAddress;              // in the texture memory
    u32 paletteAddress;
    SPLTextureParam param;          // the resource's
    u16 width;
    u16 height;
};
CHECK_SIZEOF(SPLTexture, 0x14);

typedef void* (*SPLAllocFunc)(u32 size);

struct SPLManager {
    SPLAllocFunc alloc;
    SPLEmitterList activeEmitters;
    SPLEmitterList inactiveEmitters;
    SPLParticleList inactiveParticles;
    SPLResource* resources;
    SPLTexture* textures;
    u16 resourceCount;
    u16 textureCount;
    u16 maxEmitters;
    u16 maxParticles;
    u32 minPolygonID : 6;           // particles get the numbers from min to max in turn, so that they blend
    u32 maxPolygonID : 6;
    u32 nextPolygonID : 6;
    u32 fixedPolygonID : 6;
    u32 drawBackwards : 1;          // the newest emitter last
    u32 unk39 : 7;
    u32 polygonAttr;                // more bits for every particle's polygon attribute
    SPLEmitter* currentEmitter;
    const MtxFx43* viewMatrix;
    u16 cycle;
    u16 pad;
};
CHECK_SIZEOF(SPLManager, 0x4C);

typedef void (*SPLInitializeFunc)(SPLEmitter* emitter, ...);
typedef u32 (*SPLLoadTexFunc)(u32 size, bool is4x4);            // where in the texture memory it goes
typedef u32 (*SPLLoadTexPlttFunc)(u32 size, bool is4Pltt);

extern "C" {
SPLManager* SPL_Init(SPLAllocFunc alloc, u16 maxEmitters, u16 maxParticles, u16 fixPolygonID, u16 minPolygonID,
                     u16 maxPolygonID);
void SPL_Load(SPLManager* manager, const SPLArcHdr* file);
bool SPL_LoadTexByVRAMManager(SPLManager* manager);
bool SPL_LoadTexPlttByVRAMManager(SPLManager* manager);
bool SPL_LoadTexByCallbackFunction(SPLManager* manager, SPLLoadTexFunc callback);
bool SPL_LoadTexPlttByCallbackFunction(SPLManager* manager, SPLLoadTexPlttFunc callback);
void SPL_Calc(SPLManager* manager);
void SPL_Draw(SPLManager* manager, const MtxFx43* viewMatrix);
// NULL when there are none left, or for a resource that maintains itself.
SPLEmitter* SPL_Create(SPLManager* manager, s32 resourceID, const VecFx32* position);
SPLEmitter* SPL_CreateWithInitialize(SPLManager* manager, s32 resourceID, const VecFx32* position, void* arg,
                                     SPLInitializeFunc initialize);
void SPL_Emit(SPLManager* manager, SPLEmitter* emitter);        // right now
}
