// ov011
#include "Player/PlayerModel.hpp"
#include "Player/PlayerResources.hpp"

using namespace PlayerResources;

const u32 PlayerCap::modelFileIDs[2] = { FILE_MARIO_CAP, FILE_LUIGI_CAP };

const u16 PlayerCap::paletteOffsets[4] = { 0, 2, 0, 2 };

const PlayerCap::CapAnimation PlayerCap::capAnimations[9] = {
    { { { 0, 0 }, { 0, 0 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 1, 6 }, { 8, 10 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 2, 2 }, { 2, 2 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 3, 3 }, { 3, 3 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 4, 5 }, { 7, 9 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 11, 16 }, { 11, 16 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 13, 13 }, { 13, 13 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 14, 14 }, { 14, 14 } }, FrameCtrl::ONCE, FX32(1), 0 },
    { { { 15, 15 }, { 15, 15 } }, FrameCtrl::ONCE, FX32(1), 0 }
};

u16 PlayerCap::paletteParams[2];
u32 PlayerCap::textureParams[2];

void PlayerCap::setAnimation(u8 animType, int smallPlayer)
{
    this->animType = animType;
    const CapAnimation* info = &capAnimations[this->animType];
    animation.init(info->index[playerID][smallPlayer == true], 0);
    info = &capAnimations[this->animType];
    frameController.init(animation.frameCount, info->type, info->speed, info->startFrame);
}

bool PlayerCap::render(int skip, fx32 frame, s8 texPalette, u16 diffuse, u16 ambient, int toon)
{
    switch (animType) {
    case 0:
    case 5:
    case 6:
    case 7:
    case 8:
        animation.setFrame(frame);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    default:
        animation.setFrame(frameController.currentFrame);
        frameController.update();
        break;
    }
    model.setSkipped(skip);
    NNSG3dResMatData* material = model.getMaterialData(0);
    material->texPlttBase = paletteParams[playerID] + paletteOffsets[texPalette];
    model.setLighting(diffuse, ambient);
    if (toon) {
        NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_TOON);
        material->texImageParam = 0;
        model.draw();
        NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_MODULATE);
        material->texImageParam = textureParams[playerID];
    } else {
        model.draw();
    }
    return true;
}

bool PlayerCap::create(u8 playerID)
{
    this->playerID = playerID;
    if (!model.create(FS::Cache::getFile(modelFileIDs[playerID]), 0, 1))
        return false;
    return animation.create(&model.renderObj, FS::Cache::getFile(FILE_CAP_ANIMATIONS), 0, NULL) ? true : false;
}

PlayerCap::~PlayerCap()
{
}

PlayerCap::PlayerCap()
{
}

bool PlayerCap::loadResources()
{
    NNSG3dResMatData* material = NNS_G3dGetMatDataByIdx(getMaterials(loadModels(FILE_MARIO_CAP), 0), 0);
    paletteParams[0] = material->texPlttBase;
    textureParams[0] = material->texImageParam;
    material = NNS_G3dGetMatDataByIdx(getMaterials(loadModels(FILE_LUIGI_CAP), 0), 0);
    paletteParams[1] = material->texPlttBase;
    textureParams[1] = material->texImageParam;
    FS::Cache::loadFile(FILE_CAP_ANIMATIONS, true);
    return true;
}
