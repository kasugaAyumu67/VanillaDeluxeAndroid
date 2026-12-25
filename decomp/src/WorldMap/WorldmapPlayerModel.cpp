// ov008
#include "WorldMap/WorldmapPlayerModel.hpp"
#include "Graphics/GFX.hpp"
#include "Player/PlayerBase.hpp"
#include "Player/PlayerResources.hpp"
#include "System/Cache.hpp"

using namespace PlayerResources;

#define ANIMATION_COUNT 6

const u32 WorldmapPlayerModel::runAnimations[2] = { 0, 6 };
const u32 WorldmapPlayerModel::walkAnimations[2] = { 2, 8 };
const u32 WorldmapPlayerModel::idleAnimations[2] = { 1, 7 };

const WorldmapPlayerModel::Look WorldmapPlayerModel::looks[6] = {
    { PlayerModel::MODEL_SMALL, 0 },
    { PlayerModel::MODEL_LARGE, 0 },
    { PlayerModel::MODEL_LARGE, 1 },
    { PlayerModel::MODEL_SMALL, 0 },
    { PlayerModel::MODEL_LARGE, 0 },
    { PlayerModel::MODEL_LARGE, 0 }
};

const WorldmapPlayerModel::AnimationInfo WorldmapPlayerModel::animations[ANIMATION_COUNT] = {
    { FILE_PL_MAP, 9, FX32(1), FrameCtrl::LOOPING, 10, 0 },
    { FILE_PL_MAP, 2, FX32(1), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_MAP, 0, FX32(1), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_MAP, 3, FX32(1), FrameCtrl::LOOPING, 0, 0 },
    { FILE_PL_MAP, 4, FX32(1), FrameCtrl::ONCE, 0, 0 },
    { FILE_PL_MAP, 5, FX32(1), FrameCtrl::ONCE, 0, 0 }
};

// The same as Game::setupMarioResources() and setupLuigiResources(), without the small players' dead heads.
bool WorldmapPlayerModel::loadFiles()
{
    enum { LUIGI_TEXTURE = LUIGI * TEXTURE_SLOTS, LUIGI_PALETTE = LUIGI * PALETTE_SLOTS };

    NNSG3dResMdlSet* models = loadModels(FILE_MARIO_MODEL);
    keepBody(getMaterials(models, LARGE), PALETTE_BODY, TEXTURE_BODY);
    keepBody(getMaterials(models, SMALL), PALETTE_BODY + 1, TEXTURE_BODY + 1);

    models = loadModels(FILE_MARIO_HEAD_CAP);
    keepHead(getMaterials(models, LARGE), PALETTE_HEAD, TEXTURE_HEAD_CAP);
    keepHead(getMaterials(models, SMALL), PALETTE_HEAD + 1, TEXTURE_HEAD_CAP + 2);

    models = loadModels(FILE_MARIO_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), TEXTURE_HEAD_NO_CAP);
    keepTextures(getMaterials(models, SMALL), TEXTURE_HEAD_NO_CAP + 2);

    models = loadModels(FILE_MARIO_DEAD_HEAD);
    keepHead(getMaterials(models, LARGE), PALETTE_DEAD_HEAD, TEXTURE_DEAD_HEAD);

    models = loadModels(FILE_MARIO_DEAD_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), TEXTURE_DEAD_HEAD_NO_CAP);

    models = loadModels(FILE_LUIGI_MODEL);
    keepBody(getMaterials(models, LARGE), LUIGI_PALETTE + PALETTE_BODY, LUIGI_TEXTURE + TEXTURE_BODY);
    keepBody(getMaterials(models, SMALL), LUIGI_PALETTE + PALETTE_BODY + 1, LUIGI_TEXTURE + TEXTURE_BODY + 1);

    models = loadModels(FILE_LUIGI_HEAD_CAP);
    keepHead(getMaterials(models, LARGE), LUIGI_PALETTE + PALETTE_HEAD, LUIGI_TEXTURE + TEXTURE_HEAD_CAP);
    keepHead(getMaterials(models, SMALL), LUIGI_PALETTE + PALETTE_HEAD + 1, LUIGI_TEXTURE + TEXTURE_HEAD_CAP + 2);

    // It goes on with the head with the cap, not with this file's.
    FS::Cache::loadFile(FILE_LUIGI_HEAD_NO_CAP, true);
    keepTextures(getMaterials(models, LARGE), LUIGI_TEXTURE + TEXTURE_HEAD_NO_CAP);
    keepTextures(getMaterials(models, SMALL), LUIGI_TEXTURE + TEXTURE_HEAD_NO_CAP + 2);

    models = loadModels(FILE_LUIGI_DEAD_HEAD);
    keepHead(getMaterials(models, LARGE), LUIGI_PALETTE + PALETTE_DEAD_HEAD, LUIGI_TEXTURE + TEXTURE_DEAD_HEAD);

    models = loadModels(FILE_LUIGI_DEAD_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), LUIGI_TEXTURE + TEXTURE_DEAD_HEAD_NO_CAP);

    FS::Cache::loadFile(FILE_PL_MAP, true);
    FS::Cache::loadFile(FILE_MARIO, true);
    FS::Cache::loadFile(FILE_LUIGI, true);
    PlayerCap::loadResources();
    PlayerShell::loadResources();
    return true;
}

void WorldmapPlayerModel::setHeadAnimation(u32 newAnimation)
{
    if (headAnimation == newAnimation)
        return;
    headAnimation = newAnimation;
    const PlayerModel::HeadAnimation* info = &PlayerModel::headAnimations[playerID][headAnimation];
    void* file = FS::Cache::getFile(PlayerModel::headPatternFileIDs[playerID]);
    if (file == NULL)
        return;
    NNSG3dResAnm* resource = NNS_G3dGetAnmByIdx(file, info->index);
    if (resource != NULL)
        model.setHeadAnimation(resource, info->type, info->speed, info->startFrame);
}

// The one before goes on in the new one at the frame it is at with keepFrame.
void WorldmapPlayerModel::setAnimation(u32 newAnimation, BOOL keepFrame)
{
    animation = newAnimation;
    const AnimationInfo* info = &animations[animation];
    u32 index = info->index;
    u16 startFrame;
    if (keepFrame)
        startFrame = model.getCurrentAnimationFrame();
    else if (info->speed >= 0)
        startFrame = 0;
    else
        startFrame = model.getAnimationFrameCount() - 1;

    switch (animation) {
    case ANIM_IDLE:
        if (modelState != PlayerModel::MODEL_SMALL)
            index = idleAnimations[playerID];
        break;
    case ANIM_WALK:
        index = walkAnimations[playerID];
        break;
    case ANIM_RUN:
        index = runAnimations[playerID];
        break;
    }

    void* file = FS::Cache::getFile(info->fileID);
    if (file != NULL) {
        NNSG3dResAnm* resource = NNS_G3dGetAnmByIdx(file, index);
        if (resource != NULL)
            model.setBodyAnimation(resource, 0, info->type, info->speed, startFrame);
    }
    setHeadAnimation(info->headAnimation);
}

void WorldmapPlayerModel::update(BOOL paused)
{
    if (!paused)
        model.update();
}

void WorldmapPlayerModel::render(MtxFx43& matrix, Vec3& scale)
{
    if (powerup == MODEL_POWERUP_SHELL)
        model.flags |= PlayerModel::RENDER_SHELL;
    else
        model.flags &= ~PlayerModel::RENDER_SHELL;
    model.render(matrix, scale, look->texPalette, false, GFX::diffuseColor, GFX::ambientColor, false);
}

bool WorldmapPlayerModel::create(u8 newPlayerID, s8 newPowerup, u32 newAnimation)
{
    if (!model.create(newPlayerID, FILE_PL_MAP))
        return false;
    playerID = newPlayerID;
    switch (newPowerup) {
    case POWERUP_SMALL:
    case POWERUP_SUPER:
    case POWERUP_FIRE:
        powerup = newPowerup;
        break;
    case POWERUP_SHELL:
        powerup = MODEL_POWERUP_SHELL;
        break;
    case POWERUP_MEGA:
    case POWERUP_MINI:
    default:
        powerup = MODEL_POWERUP_SMALL;
        break;
    }
    look = &looks[powerup];
    modelState = look->modelState;
    model.modelState = modelState;
    model.flags &= ~PlayerModel::RENDER_NO_CAP_HEAD;
    animation = -1;
    setAnimation(newAnimation, false);
    return true;
}

WorldmapPlayerModel::~WorldmapPlayerModel()
{
}

WorldmapPlayerModel::WorldmapPlayerModel()
{
}
