#include "Game/Game.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Scene.hpp"
#include "System/App.hpp"

namespace Minigame {

Scene::~Scene()
{
}

void Scene::resetDisplay()
{
    initGraphics();
    G3X_Init();
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    G3_LightVector(0, 0, FX16(-0.7071), FX16(-0.7071));
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, false);
    G3_MaterialColorSpecEmi(0, 0, false);
    setup3D(0);
}

void Scene::disableVRAMBanks()
{
    Game::disableVRAMBanks();
}

void Scene::initGraphics()
{
    App::initGraphics();
}

}
