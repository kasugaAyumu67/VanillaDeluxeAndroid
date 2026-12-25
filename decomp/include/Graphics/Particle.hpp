#pragma once

#include "Math/Vec.hpp"
#include "Nitro/Spl.hpp"

namespace Particle {

// Particles by their number in the file of the stages. Many effects are several at once.
enum ID {
    BIG_FLASH = 0x6F,
    BIG_EXPANDING_GRAY_SMOKE = 0x70,
    FLASH = 0x71,
    EXPANDING_GRAY_SMOKE = 0x72,
    BIG_SMOKE_PUFF_1 = 0x76,
    BIG_SMOKE_PUFF_2 = 0x77,
    BIG_SMOKE_PUFF_3 = 0x78,
    SMOKE_PUFF_1 = 0x79,
    SMOKE_PUFF_2 = 0x7A,
    WORLD_CANNON_STAR = 0x7E,
    WORLD_CANNON_SMOKE = 0x7F,
    CANNON_SMOKE_1 = 0x98,
    CANNON_SMOKE_2 = 0x99,
    GLITTER_STARS = 0x9C,
    LAVA_SPLASH_1 = 0xA1,
    LAVA_SPLASH_2 = 0xA2,
    POISON_SPLASH_1 = 0xA3,
    POISON_SPLASH_2 = 0xA4,
    WATER_SPLASH_1 = 0xA5,
    WATER_SPLASH_2 = 0xA6,
    LITTLE_WHITE_SMOKE = 0xCF,
    BIG_ROCK_SMOKE = 0xD4,
    ROCK_SMOKE = 0xD5,
    BUBBLES = 0xDA,
    LITTLE_SMOKE_PUFF = 0xE3,
    SAND_SMOKE = 0xEB
};

// Decides what an emitter does while it is in use.
class ControllerBase {
public:
    // The emitter was started, or run again.
    virtual void spawn(SPLEmitter* emitter);
    // Every frame: false when the emitter is to go. generate: it was run since the last frame.
    virtual bool destroy(SPLEmitter* emitter, bool generate);
};
CHECK_SIZEOF(ControllerBase, 4);

// The emitter stays for good and is shared by everyone who runs it: each run lets it emit once, where it is then.
class Controller : public ControllerBase {
public:
    fx16 emissionFraction;          // what the last run left over, for the next one

    Controller();
    virtual void spawn(SPLEmitter* emitter);
    virtual bool destroy(SPLEmitter* emitter, bool generate);
};
CHECK_SIZEOF(Controller, 8);

// The same with particles that live only in water, lava or poison.
class ControllerLiquid : public Controller {
public:
    ControllerLiquid() {}
    virtual bool destroy(SPLEmitter* emitter, bool generate);
};
CHECK_SIZEOF(ControllerLiquid, 8);

// The emitter goes when it isn't run anymore, but only after its last particle; those live only in a liquid.
class ControllerManualLiquid : public ControllerBase {
public:
    ControllerManualLiquid() {}
    virtual bool destroy(SPLEmitter* emitter, bool generate);
};
CHECK_SIZEOF(ControllerManualLiquid, 4);

// The emitter goes with all its particles as soon as it isn't run anymore.
class ControllerManual : public ControllerBase {
public:
    ControllerManual() {}
    virtual bool destroy(SPLEmitter* emitter, bool generate);

    static ControllerManual* getHandlerController();
};
CHECK_SIZEOF(ControllerManual, 4);

class Emitter {
public:
    u32 emitterID;                  // 0: free
    u32 particleID;
    u8 active;                      // true: run since the last frame
    SPLEmitter* splEmitter;
    ControllerBase* controller;     // NULL: goes when it isn't run anymore, its particles stay to their end
    Emitter* newer;
    Emitter* older;

    bool start(u32 emitterID, u32 particleID, const VecFx32* position, const VecFx16* axis, const fx32* collisionY,
               const fx16* scale, ControllerBase* controller);
    void end();
};
CHECK_SIZEOF(Emitter, 0x1C);

// The emitters that run for more than a moment.
class EmitterSystem {
public:
    u32 lastEmitterID;              // counts up; the next emitter gets the next number
    u8 current;                     // where to look for a free emitter
    Emitter emitters[64];
    Emitter* newestEmitters[16];    // by the lower bits of the ID

    EmitterSystem();
    void unregisterEmitter(Emitter* emitter);
    void registerEmitter(Emitter* emitter);
    u32 startEmitter(u32 particleID, const VecFx32* position, const VecFx16* axis, const fx32* collisionY,
                     const fx16* scale, ControllerBase* controller);
    Emitter* getEmitter(u32 emitterID);
    void unregisterAllEmitters();
    void destroyAllEmitters();      // every frame: those that nobody needs anymore
};
CHECK_SIZEOF(EmitterSystem, 0x748);

struct BossFileInfo {
    u32 fileID;
    s32 areaID;                     // Stage::loadedAreaID
};

// All particles of a scene. A burst (create...) needs nothing more. Something that lasts has an emitter: run it every
// frame with the ID the last run returned, 0 the first time. When it isn't run anymore its controller ends it.
class Handler {
public:
    enum FileID { COURSE, WORLD_MAP, CUTSCENE };

    // An emitter for one kind of smoke or so, for everybody.
    template<class T> struct SharedEmitter {
        u32 emitterID;
        T controller;

        u32 run(u32 particleID, fx32 x, fx32 y, fx32 z)
        {
            emitterID = runEmitter(emitterID, particleID, Vec3(x, y, z), NULL, NULL, NULL, &controller);
            return emitterID;
        }
    };

    SPLArcHdr* file;
    SPLArcHdr* bossFile;
    SPLManager* splManager;
    SPLManager* bossSPLManager;     // NULL without a boss that has particles of its own
    EmitterSystem emitterSystem;
    SharedEmitter<Controller> smokePuff;
    SharedEmitter<ControllerLiquid> bubbles;
    ControllerManualLiquid controllerManualLiquid;
    ControllerManual controllerManual;
    SharedEmitter<Controller> rockSmoke;
    SharedEmitter<Controller> bigRockSmoke;
    SharedEmitter<Controller> flash;
    SharedEmitter<Controller> expandingGraySmoke;
    SharedEmitter<Controller> bigFlash;
    SharedEmitter<Controller> bigExpandingGraySmoke;
    SharedEmitter<Controller> littleSmoke;
    SharedEmitter<Controller> littleWhiteSmoke;
    SharedEmitter<Controller> unused;
    SharedEmitter<Controller> glitterStars;

    Handler();
    virtual ~Handler();
    void init(u32 fileID);          // FileID
    void initBoss();
    void updateParticles();

    static void renderParticles();
    static void disable();          // for one frame

    // One burst. position is where the particle's emitter goes; the arguments replace what the file says.
    static SPLEmitter* createParticle(u32 particleID, const Vec3& position);
    static void createParticleAxis(u32 particleID, const Vec3& position, const VecFx16* axis);     // which way they fly
    static void createParticleRadius(u32 particleID, const Vec3& position, const fx32* radius);    // how far around
    static void createParticleLife(u32 particleID, const Vec3& position, const u16* frames);       // of each particle
    // callback gets the new emitter and arg. Without an arg it isn't called.
    static void createParticleEx(u32 particleID, const Vec3& position, void* arg, SPLInitializeFunc callback);
    static void createParticleBoss(u32 particleID, const Vec3& position);                          // of the boss's file
    static void createParticleBossSimpleCollisionY(u32 particleID, const Vec3& position, const fx32* collisionY);

    // Returns the ID for the next frame; 0 when there is no emitter left. Of the arguments after position any may be NULL.
    // collisionY: how high the floor is on which the particles land.
    static u32 runEmitter(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis, const fx32* collisionY,
                          const fx16* scale, ControllerBase* controller);
    static u32 runEmitterBoss(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis,
                              const fx32* collisionY, const fx16* scale, ControllerBase* controller);
    static u32 runEmitterInitialVelocityAxis(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis,
                                             const fx32* collisionY, const fx16* scale, const fx16* velocity,
                                             ControllerBase* controller);
    // The particles are gone as soon as it isn't run anymore. Liquid: they are gone outside of water, lava and poison.
    static u32 runEmitterManual(u32 emitterID, u32 particleID, fx32 x, fx32 y, fx32 z, const VecFx16* axis);
    static u32 runEmitterManualLiquid(u32 emitterID, u32 particleID, fx32 x, fx32 y, fx32 z, const VecFx16* axis);

    static void setEmitterParticleLife(u32 emitterID, u16 frames);
    static void setEmitterGenerationRate(u32 emitterID, u32 particles);
    static void stopEmitterGeneration(u32 emitterID);
    static void stopEmitterGenerationBoss(u32 emitterID);
    static SPLEmitter* getSPLEmitter(u32 emitterID);        // it must exist
    static SPLEmitter* getSPLEmitterSafe(u32 emitterID);    // NULL when it is gone

    static void setPolygonAttributeBoss(u32 attribute);     // more bits for the polygons of the boss's particles
    static void resetPolygonAttributeBoss();

    static void createSmokePuff(const Vec3& position);
    static void createBigSmokePuff(const Vec3& position);
    static void createWaterParticles(const Vec3& position);
    static void createLavaParticles(const Vec3& position);
    static void createPoisonedWaterParticles(const Vec3& position);

    // One emitter each for everybody: call them whenever some is to come out. They return its ID.
    static u32 createSmokePuff(fx32 x, fx32 y, fx32 z);
    static u32 createBubbles(fx32 x, fx32 y, fx32 z);       // only in a liquid
    static u32 createRockSmoke(fx32 x, fx32 y, fx32 z);
    static u32 createBigRockSmoke(fx32 x, fx32 y, fx32 z);
    static u32 createRockExplosion(fx32 x, fx32 y, fx32 z);
    static u32 createBigRockExplosion(fx32 x, fx32 y, fx32 z);
    static u32 createSandSmoke(fx32 x, fx32 y, fx32 z);
    static u32 createLittleWhiteSmoke(fx32 x, fx32 y, fx32 z);
    static u32 createGlitterStars(fx32 x, fx32 y, fx32 z);

    static const BossFileInfo* getBossParticleInfo(u32 areaID);       // NULL for an area without
    static u32 getBossParticleFileID();                         // of the loaded area
    static void* allocate(u32 size);                            // for the particle library

    static void setAxisCallback(SPLEmitter* emitter, const VecFx16& axis);
    static void setRadiusCallback(SPLEmitter* emitter, const fx32& radius);
    static void setSimpleCollisionYCallback(SPLEmitter* emitter, const fx32& collisionY);
    static void setParticleLifeCallback(SPLEmitter* emitter, const u16& frames);

    static bool bParticlesEnabled;          // on again after a frame
    static u16 nMaxSPLParticles;
    static u16 nMaxSPLParticlesBoss;
    static u16 nMaxSPLEmitters;
    static u16 nMaxSPLEmittersBoss;
    static u16 nMaxSystemEmitters;          // of EmitterSystem
    static void* pParticleHeapBeg;          // all memory of the particle library
    static void* pParticleHeapCur;
    static void* pParticleHeapEnd;
    static SPLArcHdr* pMiniGamesSPA;
    static SPLManager* pCurSPLManager;      // the one create... and run... use now
    static Handler* pHandler;
    static SPLArcHdr* pMainGameSPA;         // of Mario vs. Luigi
};
CHECK_SIZEOF(Handler, 0x7F4);

}
