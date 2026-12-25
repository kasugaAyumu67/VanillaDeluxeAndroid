// ov010
#include "Game/Projectile.hpp"
#include "System/Heap.hpp"

void ProjectileHandler::destroy()
{
    for (s8 i = 0; i < MODEL_COUNT; i++) {
        if (models[i] != NULL) {
            delete models[i];
            models[i] = NULL;
        }
    }
    modelHeap->destroy();
    modelHeap = NULL;
}

void ProjectileHandler::update()
{
    for (s32 i = 0; i < PROJECTILE_COUNT; i++) {
        if (projectiles[i].active)
            projectiles[i].update();
    }
}

void ProjectileHandler::renderSingle(Projectile& projectile)
{
    models[projectile.modelID]->render(projectile);
}

void ProjectileHandler::render()
{
    for (s32 i = 0; i < PROJECTILE_COUNT; i++) {
        if (projectiles[i].active)
            projectiles[i].render();
    }
}

bool ProjectileHandler::spawn(s8 type, const Vec3& position, u16 timer, s32 param, const Vec3* scale, const Vec3s* rotation)
{
    for (s32 i = 0; i < PROJECTILE_COUNT; i++) {
        if (!projectiles[i].active)
            return projectiles[i].spawn(type, position, timer, param, scale, rotation);
    }
    return false;
}

bool ProjectileHandler::spawn(s8 type, const Vec3& position, u16 timer, u8 direction, const Vec3* scale)
{
    for (s32 i = 0; i < PROJECTILE_COUNT; i++) {
        if (!projectiles[i].active)
            return projectiles[i].spawn(type, position, timer, direction, scale);
    }
    return false;
}

bool ProjectileHandler::init()
{
    modelHeap = FrameHeap::create(0x50, Memory::gameHeapPtr);
    for (s32 i = 0; i < MODEL_COUNT; i++) {
        switch (i) {
        case Projectile::BOOMERANG:
            models[i] = new BoomerangModel;
            break;
        case Projectile::HAMMER:
            models[i] = new HammerModel;
            break;
        case Projectile::SLEDGEHAMMER:
            models[i] = new SledgehammerModel;
            break;
        case Projectile::MUMMIPOKEY_STONE:
            models[i] = new MummipokeyStoneModel;
            break;
        case Projectile::DRY_BOWSER_BONE:
            models[i] = new DryBowserBoneModel;
            break;
        default:
            continue;
        }
        Heap* heap = Heap::setCurrent(modelHeap);
        bool created = models[i]->create();
        Heap::setCurrent(heap);
        if (!created) {
            delete models[i];
            models[i] = NULL;
        }
    }
    modelHeap->resizeToFit();
    return true;
}

ProjectileHandler::~ProjectileHandler()
{
    Projectiles::projectileHandler = NULL;
}

ProjectileHandler::ProjectileHandler()
{
    Projectiles::projectileHandler = this;
    for (s32 i = 0; i < MODEL_COUNT; i++)
        models[i] = NULL;
    modelHeap = NULL;
}
