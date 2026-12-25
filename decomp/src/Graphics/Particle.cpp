#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Minigame/Program.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

bool Particle::Handler::bParticlesEnabled = true;
u16 Particle::Handler::nMaxSPLParticles;
u16 Particle::Handler::nMaxSPLParticlesBoss;
u16 Particle::Handler::nMaxSPLEmitters;
u16 Particle::Handler::nMaxSPLEmittersBoss;
u16 Particle::Handler::nMaxSystemEmitters;
void* Particle::Handler::pParticleHeapBeg;
void* Particle::Handler::pParticleHeapCur;
void* Particle::Handler::pParticleHeapEnd;
SPLArcHdr* Particle::Handler::pMiniGamesSPA;
SPLManager* Particle::Handler::pCurSPLManager;
Particle::Handler* Particle::Handler::pHandler;
SPLArcHdr* Particle::Handler::pMainGameSPA;

namespace Particle {

#define HEAP_SIZE 0x8C00
#define BOSS_HEAP_SIZE 0x5000
#define DEFAULT_BOSS_FILE 0x6C3

extern const u32 fileIDs[3];
extern const BossFileInfo bossFiles[9];

const u32 fileIDs[3] = { 0x6C1, 0x6CB, 0x6CC };          // by Handler::FileID

const BossFileInfo bossFiles[9] = {
    { 0x6C2, 19 }, { 0x6C3, 42 }, { 0x6C4, 64 }, { 0x6C5, 86 }, { 0x6C6, 105 }, { 0x6C7, 127 }, { 0x6C8, 150 }, { 0x6C9, 172 },
    { 0x6CA, 175 }
};

// The position that a stage which goes around has for it.
static inline void wrap(Vec3& position)
{
    if (App::getBootTarget() == App::BOOT_GAME)
        Game::wrapFunction(position, true);
}

// The textures are in video memory: gives the part of the file back that they were in.
static inline void cutTextures(SPLArcHdr* file)
{
    Heap* heap = Memory::currentHeapPtr;
    u32 size = file->textureOffset;
    Memory::sizeOf(heap, file);
    heap->reallocate(file, size);
}

static inline bool hasBossFile()
{
    return (Game::flags & Game::FLAG_COMMON_BOSS_CODE) && Handler::getBossParticleInfo(Stage::loadedAreaID) != NULL;
}

void Handler::disable()
{
    if (pHandler)
        bParticlesEnabled = false;
}

void Handler::resetPolygonAttributeBoss()
{
    if (pHandler && pHandler->bossSPLManager)
        pHandler->bossSPLManager->polygonAttr = 0;
}

void Handler::setPolygonAttributeBoss(u32 attribute)
{
    if (pHandler && pHandler->bossSPLManager)
        pHandler->bossSPLManager->polygonAttr = attribute;
}

u32 Handler::runEmitterInitialVelocityAxis(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis,
                                           const fx32* collisionY, const fx16* scale, const fx16* velocity,
                                           ControllerBase* controller)
{
    u32 newID = runEmitter(emitterID, particleID, position, axis, collisionY, scale, controller);
    Emitter* emitter = pHandler->emitterSystem.getEmitter(emitterID);       // not on its first run
    if (emitter && velocity && emitter->splEmitter)
        emitter->splEmitter->initVelocityAxis = *velocity;
    return newID;
}

void Handler::setEmitterParticleLife(u32 emitterID, u16 frames)
{
    SPLEmitter* emitter = getSPLEmitterSafe(emitterID);
    if (emitter)
        emitter->particleLifeTime = frames;
}

void Handler::setEmitterGenerationRate(u32 emitterID, u32 particles)
{
    SPLEmitter* emitter = getSPLEmitterSafe(emitterID);
    if (emitter)
        emitter->emissionCount = particles;
}

void Handler::stopEmitterGenerationBoss(u32 emitterID)
{
    if (pHandler->bossSPLManager == NULL)
        return;
    pCurSPLManager = pHandler->bossSPLManager;
    stopEmitterGeneration(emitterID);
    pCurSPLManager = pHandler->splManager;
}

void Handler::stopEmitterGeneration(u32 emitterID)
{
    SPLEmitter* emitter = getSPLEmitterSafe(emitterID);
    if (emitter)
        emitter->state |= SPL_EMITTER_STOP_EMISSION;
}

SPLEmitter* Handler::getSPLEmitterSafe(u32 emitterID)
{
    EmitterSystem* system = &pHandler->emitterSystem;
    if (system) {
        Emitter* emitter = system->getEmitter(emitterID);
        if (emitter)
            return emitter->splEmitter;
    }
    return NULL;
}

void Handler::createParticleBossSimpleCollisionY(u32 particleID, const Vec3& position, const fx32* collisionY)
{
    if (pHandler->bossSPLManager == NULL)
        return;
    pCurSPLManager = pHandler->bossSPLManager;
    createParticleEx(particleID, position, (void*)collisionY, (SPLInitializeFunc)setSimpleCollisionYCallback);
    pCurSPLManager = pHandler->splManager;
}

void Handler::createParticleBoss(u32 particleID, const Vec3& position)
{
    Vec3 wrapped(position);
    wrap(wrapped);
    SPL_Create(pHandler->bossSPLManager, particleID, &wrapped);
}

void Handler::createPoisonedWaterParticles(const Vec3& position)
{
    createParticle(POISON_SPLASH_1, position);
    createParticle(POISON_SPLASH_2, position);
}

void Handler::createLavaParticles(const Vec3& position)
{
    createParticle(LAVA_SPLASH_1, position);
    createParticle(LAVA_SPLASH_2, position);
}

void Handler::createWaterParticles(const Vec3& position)
{
    createParticle(WATER_SPLASH_1, position);
    createParticle(WATER_SPLASH_2, position);
}

void Handler::createSmokePuff(const Vec3& position)
{
    createParticle(SMOKE_PUFF_1, position);
    createParticle(SMOKE_PUFF_2, position);
}

void Handler::createBigSmokePuff(const Vec3& position)
{
    createParticle(BIG_SMOKE_PUFF_1, position);
    createParticle(BIG_SMOKE_PUFF_2, position);
    createParticle(BIG_SMOKE_PUFF_3, position);
}

u32 Handler::createBubbles(fx32 x, fx32 y, fx32 z)
{
    return pHandler->bubbles.run(BUBBLES, x, y, z);
}

u32 Handler::createGlitterStars(fx32 x, fx32 y, fx32 z)
{
    return pHandler->glitterStars.run(GLITTER_STARS, x, y, z);
}

u32 Handler::createLittleWhiteSmoke(fx32 x, fx32 y, fx32 z)
{
    return pHandler->littleWhiteSmoke.run(LITTLE_WHITE_SMOKE, x, y, z);
}

u32 Handler::createSandSmoke(fx32 x, fx32 y, fx32 z)
{
    return pHandler->littleSmoke.run(SAND_SMOKE, x, y, z);
}

u32 Handler::createBigRockExplosion(fx32 x, fx32 y, fx32 z)
{
    pHandler->bigFlash.run(BIG_FLASH, x, y, z);
    return pHandler->bigExpandingGraySmoke.run(BIG_EXPANDING_GRAY_SMOKE, x, y, z);
}

u32 Handler::createRockExplosion(fx32 x, fx32 y, fx32 z)
{
    pHandler->flash.run(FLASH, x, y, z);
    return pHandler->expandingGraySmoke.run(EXPANDING_GRAY_SMOKE, x, y, z);
}

u32 Handler::createBigRockSmoke(fx32 x, fx32 y, fx32 z)
{
    return pHandler->bigRockSmoke.run(BIG_ROCK_SMOKE, x, y, z);
}

u32 Handler::createRockSmoke(fx32 x, fx32 y, fx32 z)
{
    return pHandler->rockSmoke.run(ROCK_SMOKE, x, y, z);
}

u32 Handler::createSmokePuff(fx32 x, fx32 y, fx32 z)
{
    return pHandler->smokePuff.run(LITTLE_SMOKE_PUFF, x, y, z);
}

u32 Handler::runEmitterManual(u32 emitterID, u32 particleID, fx32 x, fx32 y, fx32 z, const VecFx16* axis)
{
    return runEmitter(emitterID, particleID, Vec3(x, y, z), axis, NULL, NULL, &pHandler->controllerManual);
}

u32 Handler::runEmitterManualLiquid(u32 emitterID, u32 particleID, fx32 x, fx32 y, fx32 z, const VecFx16* axis)
{
    return runEmitter(emitterID, particleID, Vec3(x, y, z), axis, NULL, NULL, &pHandler->controllerManualLiquid);
}

u32 Handler::runEmitterBoss(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis, const fx32* collisionY,
                            const fx16* scale, ControllerBase* controller)
{
    if (pHandler->bossSPLManager == NULL)
        return 0;
    pCurSPLManager = pHandler->bossSPLManager;
    u32 newID = runEmitter(emitterID, particleID, position, axis, collisionY, scale, controller);
    pCurSPLManager = pHandler->splManager;
    return newID;
}

u32 Handler::runEmitter(u32 emitterID, u32 particleID, const Vec3& position, const VecFx16* axis, const fx32* collisionY,
                        const fx16* scale, ControllerBase* controller)
{
    Vec3 wrapped(position);
    wrap(wrapped);

    EmitterSystem* system = &pHandler->emitterSystem;
    Emitter* emitter = system->getEmitter(emitterID);
    if (emitter == NULL)
        return system->startEmitter(particleID, &wrapped, axis, collisionY, scale, controller);

    emitter->active = true;
    SPLEmitter* splEmitter = emitter->splEmitter;
    splEmitter->position.x = wrapped.x + splEmitter->resource->header->emitterBasePosition.x;
    splEmitter->position.y = wrapped.y + splEmitter->resource->header->emitterBasePosition.y;
    splEmitter->position.z = wrapped.z + splEmitter->resource->header->emitterBasePosition.z;
    if (axis)
        splEmitter->axis = *axis;
    if (collisionY)
        splEmitter->collisionPlaneHeight = *collisionY;
    if (scale)
        splEmitter->baseScale = *scale;
    if (emitter->controller)
        emitter->controller->spawn(splEmitter);
    return emitter->emitterID;
}

SPLEmitter* Handler::getSPLEmitter(u32 emitterID)
{
    return pHandler->emitterSystem.getEmitter(emitterID)->splEmitter;
}

void Handler::createParticleLife(u32 particleID, const Vec3& position, const u16* frames)
{
    createParticleEx(particleID, position, (void*)frames, (SPLInitializeFunc)setParticleLifeCallback);
}

void Handler::setParticleLifeCallback(SPLEmitter* emitter, const u16& frames)
{
    emitter->particleLifeTime = frames;
}

void Handler::createParticleRadius(u32 particleID, const Vec3& position, const fx32* radius)
{
    createParticleEx(particleID, position, (void*)radius, (SPLInitializeFunc)setRadiusCallback);
}

void Handler::setRadiusCallback(SPLEmitter* emitter, const fx32& radius)
{
    emitter->radius = radius;
}

void Handler::setSimpleCollisionYCallback(SPLEmitter* emitter, const fx32& collisionY)
{
    emitter->collisionPlaneHeight = collisionY;
}

void Handler::createParticleAxis(u32 particleID, const Vec3& position, const VecFx16* axis)
{
    createParticleEx(particleID, position, (void*)axis, (SPLInitializeFunc)setAxisCallback);
}

void Handler::setAxisCallback(SPLEmitter* emitter, const VecFx16& axis)
{
    emitter->axis = axis;
}

void Handler::createParticleEx(u32 particleID, const Vec3& position, void* arg, SPLInitializeFunc callback)
{
    Vec3 wrapped(position);
    wrap(wrapped);
    if (arg)
        SPL_CreateWithInitialize(pCurSPLManager, particleID, &wrapped, arg, callback);
    else
        SPL_Create(pCurSPLManager, particleID, &wrapped);
}

SPLEmitter* Handler::createParticle(u32 particleID, const Vec3& position)
{
    Vec3 wrapped(position);
    wrap(wrapped);
    return SPL_Create(pHandler->splManager, particleID, &wrapped);
}

void Handler::renderParticles()
{
    if (pHandler == NULL)
        return;
    SPL_Draw(pHandler->splManager, &Game::viewMatrix);
    if (pHandler->bossSPLManager)
        SPL_Draw(pHandler->bossSPLManager, &Game::viewMatrix);
}

void Handler::updateParticles()
{
    // Without the other console waiting for a frame that is left out.
    if (bParticlesEnabled || (App::getBootTarget() == App::BOOT_GAME && Game::vsMode != Game::VS_OFF)) {
        emitterSystem.destroyAllEmitters();
        SPL_Calc(splManager);
        if (bossSPLManager)
            SPL_Calc(bossSPLManager);
    }
    bParticlesEnabled = true;
}

void Handler::initBoss()
{
    bossSPLManager = SPL_Init(allocate, nMaxSPLEmittersBoss, nMaxSPLParticlesBoss, 15, 16, 62);
    bossSPLManager->polygonAttr = 0;
    bossFile = (SPLArcHdr*)FS::Cache::loadFile(getBossParticleFileID(), false);
    SPL_Load(bossSPLManager, bossFile);
    SPL_LoadTexByVRAMManager(bossSPLManager);
    SPL_LoadTexPlttByVRAMManager(bossSPLManager);
    cutTextures(bossFile);
}

u32 Handler::getBossParticleFileID()
{
    const BossFileInfo* info = getBossParticleInfo(Stage::loadedAreaID);
    return info ? info->fileID : DEFAULT_BOSS_FILE;
}

const BossFileInfo* Handler::getBossParticleInfo(u32 areaID)
{
    for (s32 i = 0; i < 9; i++) {
        if (bossFiles[i].areaID == (s32)areaID)
            return &bossFiles[i];
    }
    return NULL;
}

void Handler::init(u32 fileID)
{
    u32 heapSize = HEAP_SIZE;
    if (App::getBootTarget() == App::BOOT_GAME) {
        nMaxSPLEmitters = 30;
        nMaxSPLParticles = 100;
        nMaxSystemEmitters = 30;
        if (hasBossFile()) {
            nMaxSPLEmittersBoss = 30;
            nMaxSPLParticlesBoss = 200;
            nMaxSystemEmitters += 30;
            heapSize += BOSS_HEAP_SIZE;
        } else if (fileID == WORLD_MAP) {
            nMaxSPLParticles = 150;
        }
    } else {
        nMaxSPLEmitters = 40;
        nMaxSPLParticles = 256;
        nMaxSystemEmitters = 40;
    }

    pParticleHeapBeg = new u8[heapSize];
    pParticleHeapCur = pParticleHeapBeg;
    pParticleHeapEnd = (u8*)pParticleHeapBeg + heapSize;
    splManager = SPL_Init(allocate, nMaxSPLEmitters, nMaxSPLParticles, 15, 16, 62);

    if (App::getBootTarget() == App::BOOT_GAME) {
        splManager->polygonAttr = 0;
        if (Game::vsMode != Game::VS_OFF)
            file = Minigame::getGameParticleFile();
        else
            file = (SPLArcHdr*)FS::Cache::loadFile(fileIDs[fileID], false);
    } else {
        splManager->polygonAttr = GX_POLYGON_ATTR_MISC_FOG;
        file = Minigame::getParticleFile();
    }
    SPL_Load(splManager, file);

    if (App::getBootTarget() == App::BOOT_GAME) {
        SPL_LoadTexByVRAMManager(splManager);
        SPL_LoadTexPlttByVRAMManager(splManager);
    } else {
        SPL_LoadTexByCallbackFunction(splManager, Minigame::allocateTexture);
        SPL_LoadTexPlttByCallbackFunction(splManager, Minigame::allocatePalette);
    }

    if (App::getBootTarget() == App::BOOT_GAME && Game::vsMode == Game::VS_OFF)
        cutTextures(file);
    if (App::getBootTarget() == App::BOOT_GAME && hasBossFile())
        initBoss();
    pCurSPLManager = splManager;
    bParticlesEnabled = true;
}

void* Handler::allocate(u32 size)
{
    void* block = pParticleHeapCur;
    pParticleHeapCur = (u8*)block + size;
    return block;
}

Handler::~Handler()
{
    if (pParticleHeapBeg) {
        emitterSystem.unregisterAllEmitters();
        delete[] (u8*)pParticleHeapBeg;
        pParticleHeapBeg = NULL;
    }
    splManager = NULL;
    bossSPLManager = NULL;
    pHandler = NULL;
}

Handler::Handler()
{
    pHandler = this;
    splManager = NULL;
    bossSPLManager = NULL;
    smokePuff.emitterID = 0;
    bubbles.emitterID = 0;
    rockSmoke.emitterID = 0;
    bigRockSmoke.emitterID = 0;
    flash.emitterID = 0;
    expandingGraySmoke.emitterID = 0;
    bigFlash.emitterID = 0;
    bigExpandingGraySmoke.emitterID = 0;
    littleSmoke.emitterID = 0;
    littleWhiteSmoke.emitterID = 0;
    unused.emitterID = 0;           // that of glitterStars isn't set
}

}
