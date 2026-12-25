// ov010
#include "Actors/SpinBlock.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_SPIN_BLOCK_MODEL = 0xC70D05D6 };

enum { BOARD_NODE = 1 };                    // of the model

#define BOARD_TOP FX32(29)
#define BOARD_LOWEST -0x6D36
#define SPIN_SPEED_MAX 0xC00
#define SPIN_SPEED_SLOWEST 0x3AA            // slowing down
#define SPIN_SPEED_ALONE 0x2AA              // as question blocks turn

const SpinBlock::StateFunction SpinBlock::mainFunction = &SpinBlock::mainState;

const ActorProfile SpinBlock255::profile = { SpinBlock255::construct, 0xFF, 0x5C, NULL };
const ActorProfile SpinBlock::profile = { SpinBlock::construct, 0xFE, 0x5B, SpinBlock::loadResources };
const ActorProfile SpinBlock256::profile = { SpinBlock256::construct, 0x100, 0x5D, NULL };

static inline bool isEventOn(u8 eventID) { return (Stage::events & 1ULL << (eventID - 1)) != 0; }

s32 SpinBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

bool SpinBlock::updateMain()
{
    bool isThere = true;
    countDown(playerTimers[0]);
    countDown(playerTimers[1]);
    if (events.first != 0) {
        if (isEventOn(events.first)) {
            collider.link();
            visible = true;
        } else {
            isThere = false;
            visible = false;
            collider.unlink();
        }
    }
    if (isThere) {
        updateState();
        collider.updatePosition();
    }
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    destroyInactive(0);
    return true;
}

s32 SpinBlock::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(model.data, true, NNS_G3D_MATFLAG_EMISSION);
    setModelCallback(modelCallback);
    setModelOwner(this);
    position.y -= FX32(12);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    boardTranslation.x = 0;
    boardTranslation.y = 0;
    boardTranslation.z = 0;
    colliderScale = scale;
    colliderInfo.left = FX32(-12);
    colliderInfo.right = FX32(12);
    colliderInfo.top = BOARD_TOP;
    colliderInfo.bottom = FX32(12);
    colliderInfo.topCallback = topCallback;
    colliderInfo.bottomCallback = bottomCallback;
    colliderInfo.sideCallback = NULL;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
    if (Stage::eventData[0] != 0) {
        if (isEventOn(Stage::eventData[0])) {
            collider.link();
            visible = true;
        } else {
            visible = false;
            collider.unlink();
        }
    }
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playerTimers[0] = 0;
    playerTimers[1] = 0;
    spinSpeed = 0;
    spinsFast = false;
    boardY = 0;
    scoreCombo = 1;
    collisionType = COLLISION_UNK1;
    spinAccel = 0;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(8);
    renderOffset.x = 0;
    renderOffset.y = FX32(16);
    alpha = 255;
    fogFlag = false;
    switchState(&mainFunction);
    return 1;
}

bool SpinBlock::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_SPIN_BLOCK_MODEL), 0, 0);
}

void SpinBlock::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

// Puts the upper part where boardTranslation says, before the node's matrix is made.
void SpinBlock::modelCallback(NNSG3dRS* rs)
{
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    SpinBlock* block = (SpinBlock*)rs->pRenderObj->ptrUser;
    s32 node = NNS_G3dRSGetCurrentNodeID(rs);
    if (block == NULL || node != BOARD_NODE)
        return;
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO;
    joint->trans = block->boardTranslation;
}

void SpinBlock::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool SpinBlock::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updatePlayers();
        updateSpin();
        updateBoardPosition();
    }
    return true;
}

void SpinBlock::updateBoardPosition()
{
    if (isPressed()) {
        boardY -= FX32(1);
        if (boardY <= BOARD_LOWEST)
            boardY = BOARD_LOWEST;
        fx32 top = position.y + (BOARD_TOP - MATH_ABS(boardY));
        for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
            if (playersOnTop[i] == -1)
                continue;
            Game::getPlayer(playersOnTop[i])->position.y = top;
        }
    } else {
        boardY += FX32(3);
        if (boardY >= 0)
            boardY = 0;
    }
    boardTranslation.y = boardY;
    colliderInfo.top = BOARD_TOP - MATH_ABS(boardY);
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
}

void SpinBlock::updateSpin()
{
    if (hasPlayer()) {
        spinAccel++;
        if ((s32)spinAccel >= 0x40)
            spinAccel = 0x40;
        rotation.y += spinSpeed;
        spinSpeed += spinAccel;
        if (spinSpeed >= SPIN_SPEED_MAX)
            spinSpeed = SPIN_SPEED_MAX;
        spinsFast = true;
    } else if (spinsFast) {
        bool isSlow = false;
        spinSpeed -= 0x40;
        if (spinSpeed <= SPIN_SPEED_SLOWEST || (s32)spinSpeed < 0) {
            isSlow = true;
            spinSpeed = SPIN_SPEED_SLOWEST;
        }
        if (isSlow) {
            // On until it stands as the question blocks do.
            if (stepRotation(rotation.y, AnimatedTiles::questionBlockRotation.y, spinSpeed))
                spinsFast = false;
        } else {
            rotation.y += spinSpeed;
        }
    } else {
        spinAccel = 0;
        spinSpeed = AnimatedTiles::questionBlockFrame != 0 ? SPIN_SPEED_ALONE : 0;
        rotation.y = AnimatedTiles::questionBlockRotation.y;
    }
}

bool SpinBlock::stepRotation(s16& angle, s16 target, s16 step)
{
    if ((s16)(angle - target) > 0) {
        angle += step;
        return false;
    }
    angle += step;
    if ((s16)(angle - target) * step >= 0) {
        angle = target;
        return true;
    }
    return false;
}

// Moves the player around the block's middle.
inline void SpinBlock::turnPlayer(s8 playerID)
{
    if (playerID < 0)
        return;
    Player* player = Game::getPlayer(playerID);
    Vec3 place = player->position;
    fx32 x = place.x - position.x;
    s16 angle;
    if (spinSpeed != 0)
        angle = x < 0 ? 0x9000 : 0x1000;
    else
        angle = x < 0 ? 0x8000 : 0;
    if (player->linkedActor == NULL)
        player->setSpinBlock(position.x + FX_Mul(MATH_ABS(x), FX_Cos(angle)), spinSpeed + 0x600);
}

void SpinBlock::updatePlayers()
{
    turnPlayer(playersOnTop[0]);
    turnPlayer(playersOnTop[1]);
}

void SpinBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(&mainFunction);
    (this->**updateFunction)();
}

bool SpinBlock::switchState(const StateFunction* function)
{
    if (updateFunction == function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool SpinBlock::loadResources()
{
    FS::Cache::loadFile(FILE_SPIN_BLOCK_MODEL, false);
    return true;
}

void SpinBlock::bottomCallback(StageActor&, StageActor&)
{
}

void SpinBlock::topCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    SpinBlock& block = (SpinBlock&)self;
    s8 playerID = other.linkedPlayerID;
    block.playerTimers[playerID] = 8;
    block.playersOnTop[playerID] = playerID;
}

Object* SpinBlock256::construct()
{
    return new SpinBlock256;
}

Object* SpinBlock255::construct()
{
    return new SpinBlock255;
}

Object* SpinBlock::construct()
{
    return new SpinBlock;
}
