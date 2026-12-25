#include "Graphics/FadeMask.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/View.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"

namespace End {
struct BowserJr {
    static const Vec3& getPosition();           // ov008
};
}

#define MASK_MODEL_FILE 0xC5300614
#define MASK_POLYGON_ID 14
#define MASK_Z FX32(1008)                       // in front of everything

const u8 FadeMask::characterFadeMaskIDs[2] = { MARIO, LUIGI };
const u32 FadeMask::modelIDs[SHAPE_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 8 };

u8 FadeMask::getCharacterFadeMaskID(u8 character)
{
    return characterFadeMaskIDs[character];
}

bool FadeMask::update(Shape shape, VecFx32* scale, u16 diffuse, s32 alpha, Mode mode)
{
    updateTransition(shape, scale, diffuse, alpha, mode);
    return true;
}

bool FadeMask::loadMaskModels()
{
    return loadModels();
}

bool FadeMask::loadMaskModelFile()
{
    FS::Cache::loadFile(MASK_MODEL_FILE, true);
    return true;
}

// From a place on the camera's picture to the one in the world.
static inline void toWorld(Vec3& position, const View* camera)
{
    Game::modelMatrix = GFX::cameraRotation;
    MTX_MultVec43(&position, &Game::modelMatrix, &position);
    VEC_Add(&position, &((const OrthoView*)camera)->target, &position);
}

void FadeMask::updateTransition(Shape shape, VecFx32* scale, u16 diffuse, s32 alpha, Mode mode)
{
    Vec3 position;
    Vec3 size(FX_Mul(scale->x, GFX::cameraScale), FX_Mul(scale->y, GFX::cameraScale), FX32(1));
    const View* camera = GFX::camera;
    u32 localID = Game::localPlayerID;
    s16 angle = 0;

    if (mode == MODE_CENTER) {
        position.x = 0;
        position.y = 0;
        position.z = MASK_Z;
        if (shape == SLIDE_DOWN) {
            position.y = (FX32(1) - scale->z) * 256 + FX32(96);
        } else if (shape == SLIDE_UP) {
            position.y = -((FX32(1) - scale->z) * 256) - FX32(96);
            angle = -0x8000;
        }
        toWorld(position, camera);
    } else if (mode == MODE_PLAYER) {
        Player* player = Game::getPlayer(0);
        Vec3 target = player->position;
        position.x = 0;
        position.y = target.y + (player->currentPowerup == POWERUP_SMALL ? FX32(400) : FX32(408));
        position.z = MASK_Z;
        toWorld(position, camera);
    } else if (mode == MODE_PLAYER_ON_SCREEN || mode == MODE_PLAYER_ON_SCREEN_2) {
        Player* player = Game::getPlayer(0);
        Vec3 target = player->position;
        fx32 screenY = -(target.y + Stage::cameraY[0]);
        position.x = ((target.x - Stage::cameraX[0] + 1) & ~0xFFF) + FX32(8);
        if (mode == MODE_PLAYER_ON_SCREEN) {
            if (player->currentPowerup == POWERUP_MINI) {
                position.x -= FX32(4);
                position.y = FX32(156) - screenY;
            } else {
                position.y = (player->currentPowerup == POWERUP_SMALL ? FX32(160) : FX32(168)) - screenY;
            }
        } else {
            position.y = (player->currentPowerup == POWERUP_SMALL ? FX32(208) : FX32(216)) - screenY;
        }
        position.z = MASK_Z;
        toWorld(position, camera);
    } else {
        Vec3 target = End::BowserJr::getPosition();
        position.x = target.x - FX32(144);
        position.y = target.y + FX32(120);
        position.z = MASK_Z;
        toWorld(position, camera);
    }
    if (mode != MODE_PLAYER_ON_SCREEN && mode != MODE_PLAYER_ON_SCREEN_2) {
        position.x += Stage::cameraWidth[localID] / 2;
        position.y += Stage::cameraHeight[localID] / 2;
    }

    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX_Concat43(&GFX::cameraRotation, &Game::modelMatrix, &Game::modelMatrix);
    MTX::rotateZ(Game::modelMatrix, angle);
    Model& model = models[shape];
    model.matrix = Game::modelMatrix;
    NNS_G3dMdlSetMdlDiffAll(model.data, diffuse);
    NNS_G3dMdlSetMdlAlphaAll(model.data, alpha);
    model.render(&size);
}

bool FadeMask::loadModels()
{
    for (s32 i = 0; i < SHAPE_COUNT; i++) {
        if (!models[i].create(FS::Cache::getFile(MASK_MODEL_FILE), modelIDs[i], MASK_POLYGON_ID))
            return false;
    }
    return true;
}

FadeMask::~FadeMask()
{
}

FadeMask::FadeMask()
{
}
