#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerResources.hpp"
#include "Sound/SNDInternal.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

using namespace PlayerResources;

enum PlayerNode {                       // joints of the body's model
    NODE_SKELETON = 1,
    NODE_FACE = 15
};

bool Game::loadPlayerResources()
{
    FS::Cache::loadFile(FILE_PL, true);
    FS::Cache::loadFile(FILE_PL2, true);
    if (!isVS())
        FS::Cache::loadFile(FILE_PLNOVS, true);
    FS::Cache::loadFile(FILE_MARIO, true);
    FS::Cache::loadFile(FILE_LUIGI, true);
    if (getPlayerCount() == 1) {
        if (getPlayerCharacter(0) == LUIGI) {
            FS::Cache::loadFile(FILE_PL_LUIGI, true);
            setupLuigiResources();
        } else {
            FS::Cache::loadFile(FILE_PL_MARIO, true);
            setupMarioResources();
        }
    } else {
        FS::Cache::loadFile(FILE_PL_LUIGI, true);
        FS::Cache::loadFile(FILE_PL_MARIO, true);
        setupMarioResources();
        setupLuigiResources();
    }
    PlayerCap::loadResources();
    PlayerShell::loadResources();
    return true;
}

bool Game::setupLuigiResources()
{
    enum { TEXTURE = LUIGI * TEXTURE_SLOTS, PALETTE = LUIGI * PALETTE_SLOTS };

    NNSG3dResMdlSet* models = loadModels(FILE_LUIGI_MODEL);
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
    keepHead(getMaterials(models, SMALL), PALETTE + PALETTE_DEAD_HEAD + 1, TEXTURE + TEXTURE_DEAD_HEAD + 2);

    models = loadModels(FILE_LUIGI_DEAD_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), TEXTURE + TEXTURE_DEAD_HEAD_NO_CAP);
    return true;
}

bool Game::setupMarioResources()
{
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
    keepHead(getMaterials(models, SMALL), PALETTE_DEAD_HEAD + 1, TEXTURE_DEAD_HEAD + 2);

    models = loadModels(FILE_MARIO_DEAD_HEAD_NO_CAP);
    keepTextures(getMaterials(models, LARGE), TEXTURE_DEAD_HEAD_NO_CAP);
    return true;
}

void Game::playTransitionMusic(s32 seqID)
{
    SND::Internal::resumeSeq(0, 30);
    SND::playBGM(seqID, false);
    SND::Internal::setTempoRatio(0x100);
}

// For each joint of a player's body. The animation moves the skeleton as a whole, but the joints stay as far apart as
// the model has them: Mario and Luigi share animations. The head turns to what the player looks at.
void Game::playerModelCallback(NNSG3dRS_* rs)
{
    s32 nodeID = NNS_G3dRSGetCurrentNodeID(rs);
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    NNSG3dResNodeData* node = NNS_G3dGetNodeDataByIdx(rs->pResNodeInfo, nodeID);
    if (nodeID != NODE_SKELETON && !(node->flag & NNS_G3D_RESNODE_TRANS_ZERO)) {
        const VecFx32* translation = (const VecFx32*)(node + 1);
        joint->trans.x = translation->x;
        joint->trans.y = translation->y;
        joint->trans.z = translation->z;
    }
    if (nodeID != NODE_FACE)
        return;

    const Player* player = (const Player*)rs->pRenderObj->ptrUser;
    if (player == NULL || !player->lookAtActive)
        return;
    node->flag &= ~NNS_G3D_RESNODE_ROT_ZERO;
    MtxFx43 rotation;
    MTX_Copy33To43_(&joint->rot, &rotation);
    MTX::setRotationZ(modelMatrix, player->lookAtRotation);
    MTX_Concat43(&rotation, &modelMatrix, &modelMatrix);
    MTX::getRotation(modelMatrix, joint->rot);
}
