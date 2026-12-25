// ov011
#include "Player/PlayerModel.hpp"
#include "Player/PlayerResources.hpp"

using namespace PlayerResources;

u16 PlayerShell::paletteParams;
u32 PlayerShell::textureParams;

bool PlayerShell::render(int skip, s8 texPalette, u16 diffuse, u16 ambient, int toon)
{
    model.setSkipped(skip);
    NNSG3dResMatData* material = model.getMaterialData(0);
    model.setLighting(diffuse, ambient);
    if (toon) {
        NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_TOON);
        material->texImageParam = 0;
        model.draw();
        NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_MODULATE);
        material->texImageParam = textureParams;
    } else {
        model.draw();
    }
    return true;
}

bool PlayerShell::create()
{
    return model.create(FS::Cache::getFile(FILE_SHELL), 0, 1) ? true : false;
}

PlayerShell::~PlayerShell()
{
}

PlayerShell::PlayerShell()
{
}

bool PlayerShell::loadResources()
{
    NNSG3dResMatData* material = NNS_G3dGetMatDataByIdx(getMaterials(loadModels(FILE_SHELL), 0), 0);
    paletteParams = material->texPlttBase;
    textureParams = material->texImageParam;
    return true;
}
