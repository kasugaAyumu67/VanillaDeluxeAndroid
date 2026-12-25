// ov011
#include "Game/Game.hpp"
#include "Player/PlayerModel.hpp"
#include "Player/PlayerResources.hpp"

using namespace PlayerResources;

#define MATRIX_CAP 0x1D             // the last slots of the matrix stack are taken: PlayerModel::render()

const u32 PlayerModel::headPatternFileIDs[2] = { FILE_MARIO, FILE_LUIGI };

const PlayerModel::HeadAnimation PlayerModel::luigiHeadAnimations[9] = {
    { 0, FrameCtrl::LOOPING, FX32(0.5), 0 },
    { 1, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 2, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 3, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 4, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 5, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 6, FrameCtrl::ONCE, FX32(1), 0 },
    { 8, FrameCtrl::ONCE, FX32(1), 0 },
    { 7, FrameCtrl::ONCE, FX32(1), 0 }
};

const PlayerModel::HeadAnimation PlayerModel::marioHeadAnimations[9] = {
    { 0, FrameCtrl::LOOPING, FX32(0.5), 0 },
    { 1, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 2, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 3, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 4, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 5, FrameCtrl::ONCE, FX32(0.5), 0 },
    { 6, FrameCtrl::ONCE, FX32(1), 0 },
    { 8, FrameCtrl::ONCE, FX32(1), 0 },
    { 7, FrameCtrl::ONCE, FX32(1), 0 }
};

const PlayerModel::HeadAnimation* const PlayerModel::headAnimations[2] = { marioHeadAnimations, luigiHeadAnimations };

const u32 PlayerModel::bodyModelIDs[2] = { LARGE, SMALL };

const u16 PlayerModel::bodyPaletteOffsets[4] = { 0, 0x20, 0x40, 0x60 };
const u16 PlayerModel::headPaletteOffsets[4] = { 0, 0x20, 0, 0x20 };

const u32 PlayerModel::bodyModelFileIDs[2] = { FILE_MARIO_MODEL, FILE_LUIGI_MODEL };

const u32 PlayerModel::capHeadPaletteSlots[2][2] = {
    { PALETTE_HEAD, PALETTE_HEAD + 1 },
    { PALETTE_SLOTS + PALETTE_HEAD, PALETTE_SLOTS + PALETTE_HEAD + 1 }
};

const u32 PlayerModel::bodyPaletteSlots[2][2] = {
    { PALETTE_BODY, PALETTE_BODY + 1 },
    { PALETTE_SLOTS + PALETTE_BODY, PALETTE_SLOTS + PALETTE_BODY + 1 }
};

const u32 PlayerModel::deadHeadPaletteSlots[2][2] = {
    { PALETTE_DEAD_HEAD, PALETTE_DEAD_HEAD + 1 },
    { PALETTE_SLOTS + PALETTE_DEAD_HEAD, PALETTE_SLOTS + PALETTE_DEAD_HEAD + 1 }
};

const u32 PlayerModel::headModelIDs[2][2] = {
    { LARGE, SMALL },
    { LARGE, SMALL }
};

const u32 PlayerModel::headModelFileIDs[2][4] = {
    { FILE_MARIO_HEAD_CAP, FILE_MARIO_HEAD_NO_CAP, FILE_MARIO_DEAD_HEAD, FILE_MARIO_DEAD_HEAD_NO_CAP },
    { FILE_LUIGI_HEAD_CAP, FILE_LUIGI_HEAD_NO_CAP, FILE_LUIGI_DEAD_HEAD, FILE_LUIGI_DEAD_HEAD_NO_CAP }
};

void PlayerModel::setBodyModelOwner(void* owner)
{
    for (s32 i = 0; i < 2; i++)
        models[i].body->setOwner(owner);
}

void PlayerModel::setBodyModelCallback(NNSG3dSbcCallBackFunc callback)
{
    for (s32 i = 0; i < 2; i++)
        models[i].body->setCommandCallback(callback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

// The dead heads without a cap have only one model.
bool PlayerModel::loadHead()
{
    for (u32 i = 0; i < 2; i++) {
        for (u32 head = 0; head < 4; head++) {
            models[i].heads[head] = new Model;
            if (models[i].heads[head] == NULL)
                return false;
            u32 modelID = head < HEAD_DEAD_NO_CAP ? headModelIDs[playerID][i] : LARGE;
            void* file = FS::Cache::getFile(headModelFileIDs[playerID][head]);
            if (!models[i].heads[head]->create(file, modelID, 1))
                return false;
            NNS_G3dMdlSetMdlPolygonIDAll(models[i].heads[head]->data, 1);
            NNSi_G3dModifyPolygonAttrMask(models[i].heads[head]->data, true, GX_POLYGON_ATTR_MODE_MASK);
        }
    }
    NNSG3dResMdl* data = models[MODEL_LARGE].heads[HEAD_CAP]->data;
    void* file = FS::Cache::getFile(headPatternFileIDs[playerID]);
    if (file == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(file, 0);
    if (anm == NULL)
        return false;
    headAnimation = (NNSG3dAnmObj*)new u8[NNS_G3dAnmObjCalcSizeRequired(anm, data)];
    if (headAnimation == NULL)
        return false;
    headAnmResource = NULL;
    setHeadAnimation(anm, FrameCtrl::LOOPING, FX32(1), 0);
    return true;
}

bool PlayerModel::loadBody(u32 animationFileID)
{
    for (s32 i = 0; i < 2; i++) {
        models[i].body = new Model;
        if (models[i].body == NULL)
            return false;
        if (!models[i].body->create(FS::Cache::getFile(bodyModelFileIDs[playerID]), bodyModelIDs[i], 1))
            return false;
        NNSG3dResMdl* data = models[i].body->data;
        if (data->info.firstUnusedMtxStackID > MATRIX_CAP + 1)
            return false;
        NNSi_G3dModifyPolygonAttrMask(data, true, GX_POLYGON_ATTR_MODE_MASK);
    }
    Model* model = getBody();
    NNSG3dResMdl* data = model->data;
    void* file = FS::Cache::getFile(animationFileID);
    if (file == NULL)
        return false;
    NNSG3dResAnm* anm = NNS_G3dGetAnmByIdx(file, 0);
    if (anm == NULL)
        return false;
    u32 size = NNS_G3dAnmObjCalcSizeRequired(anm, data);
    for (s32 i = 0; i < 2; i++) {
        bodyAnimations[i] = (NNSG3dAnmObj*)new u8[size];
        if (bodyAnimations[i] == NULL)
            return false;
        NNS_G3dAnmObjInit(bodyAnimations[i], anm, data, NULL);
    }
    NNSG3dAnmObj* animation = getActiveAnimation();
    NNS_G3dRenderObjAddAnmObj(&model->renderObj, animation);
    bodyFrameController.init(anm->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    bodyAnimationMapData = new u16[animation->numMapData];
    if (bodyAnimationMapData == NULL)
        return false;
    for (s32 node = 0; node < animation->numMapData; node++)
        bodyAnimationMapData[node] = animation->mapData[node];
    currentBodyAnmResource = anm;
    lastBodyAnmResource = NULL;
    partialBodyAnimation = (NNSG3dAnmObj*)new u8[size];
    if (partialBodyAnimation == NULL)
        return false;
    NNS_G3dAnmObjInit(partialBodyAnimation, anm, data, NULL);
    partialBodyFrameController.init(anm->numFrame, FrameCtrl::LOOPING, FX32(1), 0);
    partialBodyAnmResource = anm;
    return true;
}

bool PlayerModel::create(u8 playerID, u32 animationFileID)
{
    this->playerID = playerID;
    if (!loadBody(animationFileID))
        return false;
    if (!loadHead())
        return false;
    if (!cap.create(this->playerID))
        return false;
    if (!shell.create())
        return false;
    setBodyModelCallback(Game::playerModelCallback);
    return true;
}

PlayerModel::~PlayerModel()
{
}

PlayerModel::PlayerModel()
{
    activeAnimationIndex = 0;
    animationNodeDisableIndex = -1;
    partialBodyActive = false;
    bodyAnmBlendRatio = FX32(1);
    playerID = 0;
    modelState = MODEL_LARGE;
    headState = HEAD_CAP;
    headFrameController.init(0, FrameCtrl::LOOPING, 0, 0);
    MtxFx43* transform = &nodeTransforms.rightWrist;
    for (s32 i = 0; i < 10; i++)
        MTX_Identity43_(transform++);
}
