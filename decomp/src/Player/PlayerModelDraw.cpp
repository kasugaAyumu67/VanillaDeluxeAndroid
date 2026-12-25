// ov011
#include "Game/Game.hpp"
#include "Player/PlayerModel.hpp"
#include "Player/PlayerResources.hpp"

using namespace PlayerResources;

#define NODE_FACE 15

// Slots of the hardware's matrix stack.
enum MatrixSlot {
    MATRIX_BASE = 0,
    MATRIX_BODY = 8,                // the model leaves it there
    MATRIX_CAP = 0x1D,
    MATRIX_SHELL
};

inline void copyMatrix(u32 from, u32 to)
{
    NNS_G3dGeBufferOP_N(G3OP_MTX_RESTORE, &from, 1);
    NNS_G3dGeBufferOP_N(G3OP_MTX_STORE, &to, 1);
}

inline void restoreMatrix(u32 slot)
{
    NNS_G3dGeBufferOP_N(G3OP_MTX_RESTORE, &slot, 1);
}

u32 PlayerModel::deadBodyTextureSlots[2][2] = {
    { TEXTURE_BODY, TEXTURE_BODY + 1 },
    { TEXTURE_SLOTS + TEXTURE_BODY, TEXTURE_SLOTS + TEXTURE_BODY + 1 }
};

u32 PlayerModel::deadHeadTextureSlots[2][2][4] = {
    {
        { TEXTURE_HEAD_CAP, TEXTURE_HEAD_NO_CAP, TEXTURE_DEAD_HEAD, TEXTURE_DEAD_HEAD_NO_CAP },
        { TEXTURE_HEAD_CAP + 2, TEXTURE_HEAD_NO_CAP + 2, TEXTURE_DEAD_HEAD, TEXTURE_DEAD_HEAD_NO_CAP }
    },
    {
        {
            TEXTURE_SLOTS + TEXTURE_HEAD_CAP, TEXTURE_SLOTS + TEXTURE_HEAD_NO_CAP,
            TEXTURE_SLOTS + TEXTURE_DEAD_HEAD, TEXTURE_SLOTS + TEXTURE_DEAD_HEAD_NO_CAP
        },
        {
            TEXTURE_SLOTS + TEXTURE_HEAD_CAP + 2, TEXTURE_SLOTS + TEXTURE_HEAD_NO_CAP + 2,
            TEXTURE_SLOTS + TEXTURE_DEAD_HEAD, TEXTURE_SLOTS + TEXTURE_DEAD_HEAD_NO_CAP
        }
    }
};

void PlayerModel::restoreTextures()
{
    for (u32 i = 0; i < 2; i++) {
        NNSG3dResMatData* material = NNS_G3dGetMatDataByIdx(models[i].body->getMaterialCollection(), 0);
        material->texImageParam = Game::getPlayerTextureParams(deadBodyTextureSlots[playerID][i]);
        for (u32 head = 0; head < 4; head++) {
            NNSG3dResMat* materials = models[i].heads[head]->getMaterialCollection();
            u32 slot = deadHeadTextureSlots[playerID][i][head];
            for (u32 j = 0; j < materials->dict.numEntry; j++) {
                material = NNS_G3dGetMatDataByIdx(materials, j);
                material->texImageParam = Game::getPlayerTextureParams(slot + j);
            }
        }
    }
}

void PlayerModel::disableHeadToon(Model& model)
{
    NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_MODULATE);
}

void PlayerModel::disableBodyToon(Model& model)
{
    NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_MODULATE);
}

void PlayerModel::enableHeadToon(Model& model)
{
    NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_TOON);
}

void PlayerModel::enableBodyToon(Model& model)
{
    NNS_G3dMdlSetMdlPolygonModeAll(model.data, GX_POLYGONMODE_TOON);
}

// texPalette: 0 normal, 1 fire, 3 in one color with toon.
void PlayerModel::render(MtxFx43& bodyModelMatrix, Vec3& scale, s8 texPalette, int skip, u16 diffuse, u16 ambient, int toon)
{
    if (toon)
        texPalette = 3;
    NNSG3dResMatData* material = getBody()->getMaterialData(0);
    material->texPlttBase =
        Game::getPlayerPaletteParams(bodyPaletteSlots[playerID][modelState]) + bodyPaletteOffsets[texPalette];

    Model* body = getBody();
    NNSG3dAnmObj* animation = getActiveAnimation();
    NNSG3dAnmObj* fading = getFadingAnimation();
    if ((u8)(flags & RENDER_NO_CAP_HEAD) || (u8)(flags & RENDER_SEPARATE_CAP))
        headState = (u8)(flags & RENDER_DEAD_HEAD) ? HEAD_DEAD_NO_CAP : HEAD_NO_CAP;
    else
        headState = (u8)(flags & RENDER_DEAD_HEAD) ? HEAD_DEAD : HEAD_CAP;
    Model* head = getHead();
    switch (headState) {
    case HEAD_CAP:
        material = getHead()->getMaterialData(1);
        material->texPlttBase =
            Game::getPlayerPaletteParams(capHeadPaletteSlots[playerID][modelState]) + headPaletteOffsets[texPalette];
        break;
    case HEAD_DEAD:
        material = getHead()->getMaterialData(1);
        material->texPlttBase =
            Game::getPlayerPaletteParams(deadHeadPaletteSlots[playerID][modelState]) + headPaletteOffsets[texPalette];
        break;
    }

    body->matrix = bodyModelMatrix;
    body->setSkipped(skip);
    head->setSkipped(skip);
    body->setLighting(diffuse, ambient);
    head->setLighting(diffuse, ambient);
    animation->frame = bodyFrameController.currentFrame;
    animation->ratio = bodyAnmBlendRatio;
    fading->ratio = FX32(1) - bodyAnmBlendRatio;
    if (toon) {
        enableBodyToon(*body);
        body->render(&scale);
        disableBodyToon(*body);
        copyMatrix(MATRIX_BODY, MATRIX_SHELL);
        copyMatrix(MATRIX_BASE, MATRIX_CAP);
        saveNodeTransforms();
        body->restoreNodeMatrix(NODE_FACE);
        enableHeadToon(*head);
        head->render();
        disableHeadToon(*head);
    } else {
        body->render(&scale);
        copyMatrix(MATRIX_BODY, MATRIX_SHELL);
        copyMatrix(MATRIX_BASE, MATRIX_CAP);
        saveNodeTransforms();
        body->restoreNodeMatrix(NODE_FACE);
        if (headState < HEAD_DEAD) {
            headAnimation->frame = headFrameController.currentFrame;
            NNS_G3dRenderObjAddAnmObj(&head->renderObj, headAnimation);
            head->render();
            NNS_G3dRenderObjRemoveAnmObj(&head->renderObj, headAnimation);
        } else {
            head->render();
        }
    }
    if ((u8)(flags & RENDER_SEPARATE_CAP)) {
        restoreMatrix(MATRIX_CAP);
        cap.render(skip, getFullAnimationFrame(), texPalette, diffuse, ambient, toon);
    }
    if ((u8)(flags & RENDER_SHELL)) {
        restoreMatrix(MATRIX_SHELL);
        shell.render(skip, texPalette, diffuse, ambient, toon);
    }
}
