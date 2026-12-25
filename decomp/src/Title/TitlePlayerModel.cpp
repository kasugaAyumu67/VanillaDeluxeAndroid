// ov009
#include "Title/TitlePlayerModel.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Nitro/G3d.hpp"
#include "Player/PlayerResources.hpp"
#include "System/Cache.hpp"

#define FILE_PL_TTL 0x6E5

using namespace PlayerResources;

const TitlePlayerModel::Look TitlePlayerModel::looks[SIZE_COUNT] = {
    { PlayerModel::MODEL_SMALL, 0 },
    { PlayerModel::MODEL_LARGE, 0 }
};

const u32 TitlePlayerModel::animationNumbers[ANIMATION_COUNT] = {
    0, 2, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17
};

const TitlePlayerModel::AnimationSettings TitlePlayerModel::animationSettings[ANIMATION_COUNT] = {
    { FILE_PL_TTL, 0, FX32(2), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 2, FX32(3), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 1, FX32(4), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 3, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 4, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 5, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 6, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 7, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 8, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 9, FX32(1), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 10, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 11, FX32(1), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 12, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 13, FX32(1), FrameCtrl::ONCE, 5, 0 },
    { FILE_PL_TTL, 14, FX32(1), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 15, FX32(4), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 16, FX32(2), FrameCtrl::LOOPING, 5, 0 },
    { FILE_PL_TTL, 17, FX32(2), FrameCtrl::LOOPING, 5, 0 }
};

// As Game::loadPlayerResources does it for two players.
bool TitlePlayerModel::loadResources()
{
    enum { TEXTURE = LUIGI * TEXTURE_SLOTS, PALETTE = LUIGI * PALETTE_SLOTS };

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
    keepBody(getMaterials(models, LARGE), PALETTE + PALETTE_BODY, TEXTURE + TEXTURE_BODY);
    keepBody(getMaterials(models, SMALL), PALETTE + PALETTE_BODY + 1, TEXTURE + TEXTURE_BODY + 1);

    models = loadModels(FILE_LUIGI_HEAD_CAP);
    keepHead(getMaterials(models, LARGE), PALETTE + PALETTE_HEAD, TEXTURE + TEXTURE_HEAD_CAP);
    keepHead(getMaterials(models, SMALL), PALETTE + PALETTE_HEAD + 1, TEXTURE + TEXTURE_HEAD_CAP + 2);

    // It goes on with the head with the cap, not with this file's.
    FS::Cache::loadFile(FILE_LUIGI_HEAD_NO_CAP, true);
    keepTextures(getMaterials(models, LARGE), TEXTURE + TEXTURE_HEAD_NO_CAP);
    keepTextures(getMaterials(models, SMALL), TEXTURE + TEXTURE_HEAD_NO_CAP + 2);

    models = loadModels(FILE_LUIGI_DEAD_HEAD);
    keepHead(getMaterials(models, LARGE), PALETTE + PALETTE_DEAD_HEAD, TEXTURE + TEXTURE_DEAD_HEAD);

    models = loadModels(FILE_LUIGI_DEAD_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), TEXTURE + TEXTURE_DEAD_HEAD_NO_CAP);

    FS::Cache::loadFile(FILE_PL_TTL, true);
    FS::Cache::loadFile(FILE_MARIO, true);
    FS::Cache::loadFile(FILE_LUIGI, true);
    PlayerCap::loadResources();
    PlayerShell::loadResources();
    return true;
}

void TitlePlayerModel::setModelState(s32 newState)
{
    if (newState == modelState)
        return;
    model.switchBodyAnimations(modelState, newState);
    modelState = newState;
    model.modelState = modelState;
}

void TitlePlayerModel::setSize(s32 newSize)
{
    if (newSize == size)
        return;
    size = newSize;
    look = &looks[size];
    setModelState(look->modelState);
}

void TitlePlayerModel::setHeadAnimation(s32 animation)
{
    if (headAnimationID == animation)
        return;
    headAnimationID = animation;
    const PlayerModel::HeadAnimation* settings = &PlayerModel::headAnimations[playerID][headAnimationID];
    void* file = FS::Cache::getFile(PlayerModel::headPatternFileIDs[playerID]);
    if (file == NULL)
        return;
    void* resource = NNS_G3dGetAnmByIdx(file, settings->index);
    if (resource != NULL)
        model.setHeadAnimation(resource, settings->type, settings->speed, settings->startFrame);
}

void TitlePlayerModel::setAnimation(s32 animation, bool keepFrame)
{
    animationID = animation;
    const AnimationSettings* settings = &animationSettings[animationID];
    u16 startFrame;
    if (keepFrame) {
        startFrame = model.getCurrentAnimationFrame();
    } else if (settings->speed >= 0) {
        startFrame = 0;
    } else {
        startFrame = model.getAnimationFrameCount() - 1;
    }
    u32 number = animationNumbers[animation];
    void* file = FS::Cache::getFile(settings->fileID);
    if (file != NULL) {
        void* resource = NNS_G3dGetAnmByIdx(file, number);
        if (resource != NULL)
            model.setBodyAnimation(resource, 0, settings->type, settings->speed, startFrame);
    }
    setHeadAnimation(settings->headAnimationID);
}

void TitlePlayerModel::update()
{
    model.update();
}

void TitlePlayerModel::render(Vec3& scale)
{
    model.flags &= ~PlayerModel::RENDER_SHELL;
    model.render(Game::modelMatrix, scale, look->palette, 0, GFX::diffuseColor, GFX::ambientColor, false);
}

bool TitlePlayerModel::create(u8 character, s32 animation)
{
    if (!model.create(character, FILE_PL_TTL))
        return false;
    playerID = character;
    size = SIZE_LARGE;
    look = &looks[size];
    modelState = look->modelState;
    model.modelState = modelState;
    model.flags &= ~PlayerModel::RENDER_NO_CAP_HEAD;
    animationID = -1;
    setAnimation(animation, false);
    return true;
}

TitlePlayerModel::~TitlePlayerModel()
{
}

TitlePlayerModel::TitlePlayerModel()
{
}
