// ov008
#include "WorldMap/WorldmapEntityModel.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_HAMMER_BRO_ANIMATION = 0x513,
    FILE_HAMMER_BRO = 0x514,
    FILE_FLYING_BLOCK = 0x5B4,
    FILE_FLYING_BLOCK_PATTERN = 0x5B5,
    FILE_HAMMER = 0x61F,
    FILE_SHADOW_ANIMATION = 0x626,
    FILE_SHADOW = 0x627,
    FILE_FLYING_BLOCK_ANIMATION = 0x628
};

#define NODE_HAND 3                     // of the Hammer Bro.
#define OWN_PALETTE 0xFFFF

typedef MainSave::WorldmapActor WorldmapActor;

u16 WorldmapEntityModel::paletteBase;
u32 WorldmapEntityModel::shadowAnimations[2];
u32 WorldmapEntityModel::bodyAnimations[2][2];

const u16 WorldmapEntityModel::paletteOffsets[2] = { 0, OWN_PALETTE };

const WorldmapEntityModel::Files WorldmapEntityModel::files[2] = {
    { FILE_HAMMER_BRO, FILE_HAMMER_BRO_ANIMATION },
    { FILE_FLYING_BLOCK, FILE_FLYING_BLOCK_ANIMATION }
};

bool WorldmapEntityModel::loadFiles()
{
    void* file = FS::Cache::loadFile(FILE_HAMMER_BRO, false);
    if (file != NULL) {
        NNSG3dResMat* materials = NNS_G3dGetMat(NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0));
        paletteBase = NNS_G3dGetMatDataByIdx(materials, 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_HAMMER_BRO_ANIMATION, false);
    FS::Cache::loadFile(FILE_HAMMER, false);
    FS::Cache::loadFile(FILE_FLYING_BLOCK, false);
    FS::Cache::loadFile(FILE_FLYING_BLOCK_PATTERN, false);
    FS::Cache::loadFile(FILE_FLYING_BLOCK_ANIMATION, false);
    FS::Cache::loadFile(FILE_SHADOW, false);
    FS::Cache::loadFile(FILE_SHADOW_ANIMATION, false);
    return true;
}

void WorldmapEntityModel::setAnimation(u32 animation)
{
    body.init(bodyAnimations[type][animation], FrameCtrl::LOOPING, FX32(0.5), 0);
    if (type == WorldmapActor::FLYING_BLOCK)
        shadowAnimation.init(shadowAnimations[animation], FrameCtrl::LOOPING, FX32(0.5), 0);
}

void WorldmapEntityModel::update()
{
    body.update();
    if (type == WorldmapActor::FLYING_BLOCK)
        shadowAnimation.update();
}

void WorldmapEntityModel::render(const MtxFx43& matrix, const Vec3* scale, const Vec3& offset)
{
    if (paletteOffsets[type] != OWN_PALETTE)
        body.getMaterialData(0)->texPlttBase = paletteBase + paletteOffsets[type];
#ifdef NSMB_PC
    PC_modelVariant = type == WorldmapActor::FLYING_BLOCK;      // the red one
#endif
    body.drawAt(matrix, scale);

    switch (type) {
    case WorldmapActor::HAMMER_BRO: {
        MtxFx43 hand;
        if (!body.getNodeMatrix(NODE_HAND, &hand))
            return;
        Game::modelMatrix = hand;
        MTX::rotateX(Game::modelMatrix, -0x4000);
        MTX::rotateY(Game::modelMatrix, -0x8000);
        MTX::translate(Game::modelMatrix, 0, FX32(5), 0);
        part.drawAt(Game::modelMatrix, scale);
        break;
    }
    case WorldmapActor::FLYING_BLOCK: {
        MtxFx43 down;
        MtxFx43 ground;
        MTX::setTranslation(down, 0, -offset.y, 0);
        MTX_Concat43(&down, &matrix, &ground);
        part.drawAt(ground, scale);
        break;
    }
    }
}

bool WorldmapEntityModel::create(u32 newType)
{
    void* modelFile = FS::Cache::getFile(files[newType].model);
    if (!body.create(modelFile, FS::Cache::getFile(files[newType].animation), 0, 0, 0))
        return false;
    switch (newType) {
    case WorldmapActor::HAMMER_BRO:
        if (!part.create(FS::Cache::getFile(FILE_HAMMER), 0, 0))
            return false;
        break;
    case WorldmapActor::FLYING_BLOCK:
        if (!bodyPattern.createCtrl(&body.renderObj, FS::Cache::getFile(FILE_FLYING_BLOCK_PATTERN), 0, body.texture))
            return false;
        bodyPattern.setFrame(1);
        if (!part.create(FS::Cache::getFile(FILE_SHADOW), 0, 0))
            return false;
        if (!shadowAnimation.createCtrl(&part.renderObj, FS::Cache::getFile(FILE_SHADOW_ANIMATION), 0, NULL))
            return false;
        break;
    }
    type = newType;
    return true;
}

WorldmapEntityModel::~WorldmapEntityModel()
{
}

WorldmapEntityModel::WorldmapEntityModel()
{
}
