// ov127
#include "Minigame/CasinoLuigi.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/SoundIDs.hpp"

namespace Minigame {

#define FILE_LUIGI_MODEL 0xD203
#define FILE_CASINO_MODEL 0xCE00
#define FILE_LUIGI_WAIT 0xD20C
#define FILE_LUIGI_SHUFFLE_START 0xD20B
#define FILE_LUIGI_SHUFFLE 0xD20A
#define FILE_LUIGI_DEAL_START 0xD207
#define FILE_LUIGI_DEAL 0xD204
#define FILE_LUIGI_DEAL_END 0xD205
#define FILE_LUIGI_DEAL_END_2 0xD206
#define FILE_LUIGI_DEAL_WAIT 0xD208
#define FILE_LUIGI_WIN_START 0xD20F
#define FILE_LUIGI_WIN 0xD20D
#define FILE_LUIGI_WIN_END 0xD20E
#define FILE_LUIGI_LOSE 0xD209

#define LAMP_COUNT 3
#define LAST_LAMP_PATTERN 7
#define LAMP_ON 31
#define LAMP_OFF 20
#define SHUFFLE_CYCLE 5
#define ALMOST_ONE 0xFF8                // the light vectors' numbers have only 10 bits

const s16 lampTimes[LAST_LAMP_PATTERN + 1] = { 120, 30, 30, 120, 30, 30, 180, 120 };

// The casino's materials.
const NNSG3dResName kBoardName = { { "mat_board" } };
const NNSG3dResName kLightName = { { "mat_light" } };
const NNSG3dResName kSlotName = { { "mat_slot" } };

static inline s32 getMaterialIndex(const Model& model, const NNSG3dResName* name)
{
    return NNS_G3dGetResDictIdxByName(&NNS_G3dGetMat(model.data)->dict, name);
}

void CasinoLuigi::setupCamera(Camera* camera)
{
    camera->target.x = FX32(0.125);
    camera->target.y = FX32(9.375);
    camera->target.z = FX32(-34.9375);
    camera->position.x = FX32(-0.0625);
    camera->position.y = FX32(16.3125);
    camera->position.z = FX32(30.875);
    camera->halfFieldOfView = 0xBB0;
    camera->apply();
}

void CasinoLuigi::resetMatrices()
{
    MtxFx43 identity = { { { FX32(1), 0 }, { 0, FX32(1), 0 }, { 0, 0, FX32(1) }, { 0 } } };
    model.matrix = identity;
    casino.matrix = identity;
}

// ---------------------------------------------------------------- the end of a game

void CasinoLuigi::updateWin()
{
    if (isPlaying(winStartFile) && model.finished()) {
        playAnimation(winFile, FrameCtrl::LOOPING);
        return;
    }
    if (isPlaying(winFile) && model.frameController.passing(0)) {
        if (--repeats == 0) {
            playAnimation(winEndFile, FrameCtrl::ONCE);
            return;
        }
    }
    if (isPlaying(winEndFile) && model.finished())
        wait();
}

void CasinoLuigi::win()
{
    Sound::playGameSFX(Sound::SFX_MGM_L_CLAP);
    playAnimation(winStartFile, FrameCtrl::ONCE);
    repeats = 5;
    updateFunction = &CasinoLuigi::updateWin;
}

void CasinoLuigi::updateLose()
{
    if (!model.finished())
        return;
    if (isPlaying(loseFile)) {
        wait();
        return;
    }
    // His hands are off the table now.
    Sound::playGameSFX(Sound::SFX_MGM_L_LOSE);
    afterDeal = INVITE;
    playAnimation(loseFile, FrameCtrl::ONCE);
}

void CasinoLuigi::lose()
{
    if (afterDeal == WAIT_FOR_PLAYER) {
        playAnimation(dealEndFile, FrameCtrl::ONCE);
    } else {
        Sound::playGameSFX(Sound::SFX_MGM_L_LOSE);
        playAnimation(loseFile, FrameCtrl::ONCE);
    }
    updateFunction = &CasinoLuigi::updateLose;
}

// ---------------------------------------------------------------- the cards

static inline void sayPrompt(CasinoLuigi* luigi)
{
    if (!luigi->dealVoicePlayed) {
        Sound::playGameSFX(Sound::SFX_MGM_L_PROMPT);
        luigi->dealVoicePlayed = true;
    }
}

static inline void endDeal(CasinoLuigi* luigi)
{
    if (luigi->afterDeal == CasinoLuigi::INVITE) {
        luigi->playAnimation(luigi->dealEndFile, FrameCtrl::ONCE);
        sayPrompt(luigi);
    } else if (luigi->afterDeal == CasinoLuigi::INVITE_2) {
        luigi->playAnimation(luigi->dealEnd2File, FrameCtrl::ONCE);
        sayPrompt(luigi);
    } else {
        luigi->wait();
    }
}

static inline void countCard(CasinoLuigi* luigi)
{
    if (luigi->dealtCards != NULL && luigi->model.frameController.passing(5)) {
        Sound::playGameSFX(Sound::SFX_MGM_C_KUBARU);
        ++*luigi->dealtCards;
    }
}

bool CasinoLuigi::isDealing() const
{
    return isInState(&CasinoLuigi::updateDeal) || isInState(&CasinoLuigi::updateDealMore);
}

void CasinoLuigi::updateDealMore()
{
    if (isPlaying(dealFile)) {
        if (model.frameController.passing(0) && cardsToDeal-- <= 0) {
            dealtCards = NULL;
            endDeal(this);
        } else {
            countCard(this);
        }
        return;
    }
    if ((isPlaying(dealEndFile) || isPlaying(dealEnd2File)) && model.finished())
        wait();
}

void CasinoLuigi::dealMore(s16 cards, s16* counter)
{
    cardsToDeal = cards;
    dealtCards = counter;
    model.pushAnimation(dealFile.data, 0, 8, FrameCtrl::LOOPING, FX32(0.5), 0);
    updateFunction = &CasinoLuigi::updateDealMore;
}

void CasinoLuigi::updateDeal()
{
    if (isPlaying(dealStartFile) && model.finished())
        playAnimation(dealFile, FrameCtrl::LOOPING);

    if (isPlaying(dealEndFile) || isPlaying(dealEnd2File)) {
        if (model.finished()) {
            dealtCards = NULL;
            wait();
        }
        return;
    }
    if (isPlaying(dealFile)) {
        if (model.frameController.passing(0) && cardsToDeal-- <= 0)
            endDeal(this);
        else
            countCard(this);
        return;
    }
    if (isPlaying(shuffleStartFile) && model.finished())
        playAnimation(dealStartFile, FrameCtrl::ONCE);
}

void CasinoLuigi::deal(s16 cards, s16* counter)
{
    cardsToDeal = cards;
    dealtCards = counter;
    if (isWaiting() && !isPlaying(dealWaitFile))
        playAnimation(shuffleStartFile, FrameCtrl::ONCE);
    else
        playAnimation(dealStartFile, FrameCtrl::ONCE);      // his hands are on the table already
    updateFunction = &CasinoLuigi::updateDeal;
}

void CasinoLuigi::updateShuffle()
{
    if (!shuffleVoicePlayed) {
        Sound::playGameSFX(Sound::SFX_MGM_L_START);
        shuffleVoicePlayed = true;
    }
    if (isPlaying(shuffleStartFile)) {
        if (model.finished())
            playAnimation(shuffleFile, FrameCtrl::LOOPING);
        return;
    }
    if (model.frameController.passing(0) && repeats-- <= 0) {
        deal(cardsToDeal, dealtCards);
        return;
    }
    if (model.frameController.passing(4)) {
        Sound::playGameSFX(Sound::SFX_MGM_C_SHUFFLE);
        if (repeats == notifyAt && currentGame != NULL)
            currentGame->onShuffle();
    }
}

void CasinoLuigi::shuffle(s32 unused, s16 cards, s16* counter)
{
    if (shuffleCount == 0) {
        repeats = 4;
        notifyAt = 3;
    } else {
        repeats = 1;
        notifyAt = 1;
    }
    if (Math::step<s16>(shuffleCount, SHUFFLE_CYCLE, 1))
        shuffleCount = 0;
    dealVoicePlayed = false;
    cardsToDeal = cards;
    dealtCards = counter;
    playAnimation(shuffleStartFile, FrameCtrl::ONCE);
    updateFunction = &CasinoLuigi::updateShuffle;
}

// ---------------------------------------------------------------- waiting

bool CasinoLuigi::isWaitingAfterDeal() const
{
    return isInState(&CasinoLuigi::updateWait) && isPlaying(waitFile);
}

bool CasinoLuigi::isWaiting() const
{
    return isInState(&CasinoLuigi::updateWait);
}

void CasinoLuigi::updateWait()
{
}

void CasinoLuigi::wait()
{
    if (afterDeal == WAIT_FOR_PLAYER) {
        playAnimation(dealWaitFile, FrameCtrl::LOOPING);
        sayPrompt(this);
    } else {
        playAnimation(waitFile, FrameCtrl::LOOPING);
    }
    updateFunction = &CasinoLuigi::updateWait;
}

// ---------------------------------------------------------------- for the game

void CasinoLuigi::draw()
{
    if (!(visiblePlanes & GX_PLANE_BG0))
        return;

    Vec3 light(0, 0, -ALMOST_ONE);
    Vec3 slotLight(0, 0, -ALMOST_ONE);
    light.applyRotYZ(-0x1000);
    light.applyRotXZ(0x1000);
    slotLight.applyRotXZ(lightAngle);
    G3_LightVector(0, light.x, light.y, light.z);
    G3_LightVector(1, slotLight.x, slotLight.y, slotLight.z);
    NNS_G3dGlbLightColor(0, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightColor(1, GX_RGB(31, 31, 31));
    NNS_G3dGlbLightVector(0, light.x, light.y, light.z);
    NNS_G3dGlbLightVector(1, slotLight.x, slotLight.y, slotLight.z);
    NNS_G3dMdlSetMdlDiffAll(model.data, GX_RGB(31, 31, 31));
    NNS_G3dMdlSetMdlAmbAll(model.data, GX_RGB(16, 16, 16));

    u8 lamps[LAMP_COUNT];
    for (s32 i = 0; i < LAMP_COUNT; i++)
        lamps[i] = lampPattern >> i & 1 ? LAMP_ON : LAMP_OFF;
    NNSi_G3dModifyMatFlag(casino.data, true, NNS_G3D_MATFLAG_EMISSION);
    s32 board = getMaterialIndex(casino, &kBoardName);
    getMaterialIndex(casino, &kLightName);
    s32 slot = getMaterialIndex(casino, &kSlotName);
    NNS_G3dMdlSetMdlEmi(casino.data, board, GX_RGB(lamps[0], lamps[1], lamps[2]));
    NNS_G3dMdlSetMdlEmi(casino.data, slot, GX_RGB(lamps[1], lamps[2], lamps[0]));

    model.draw(NULL);
    toad.draw();
    casino.draw(NULL);
    toad.drawShadow();
}

void CasinoLuigi::update()
{
    if (isSet(updateFunction))
        (this->*updateFunction)();
    model.update();
    if (Math::step<s16>(lampTimer, 0, 1)) {
        lampPattern++;
        if (lampPattern > LAST_LAMP_PATTERN)
            lampPattern = 1;
        lampTimer = lampTimes[lampPattern];
    }
    lightAngle += 0x400;
    toad.update();
}

bool CasinoLuigi::create()
{
    modelData = modelFile.load();
    void* animation = waitFile.load();
    shuffleStartFile.load();
    shuffleFile.load();
    dealStartFile.load();
    dealFile.load();
    dealEndFile.load();
    dealEnd2File.load();
    dealWaitFile.load();
    winStartFile.load();
    winFile.load();
    winEndFile.load();
    loseFile.load();

    model.create(modelData, animation, 0, 0, 0);
    model.renderObj.ptrUser = this;
    model.setCommandCallback(onNode, NULL, NNS_G3D_SBC_NODE, NNS_G3D_SBC_CALLBACK_TIMING_B);
    playAnimation(waitFile, FrameCtrl::LOOPING);
    resetMatrices();
    position = zeroVec3;
    rotation = zeroVec3s;
    dealtCards = NULL;
    visibleNodes &= ~(1 << 1);
    wait();

    casinoData = casinoFile.load();
    casino.create(casinoData, 0, 0);
    NNSi_G3dModifyPolygonAttrMask(casino.data, true, 0xF);
    s32 board = getMaterialIndex(casino, &kBoardName);
    s32 light = getMaterialIndex(casino, &kLightName);
    s32 slot = getMaterialIndex(casino, &kSlotName);
    NNS_G3dMdlSetMdlLightEnableFlag(casino.data, board, 1);
    NNS_G3dMdlSetMdlLightEnableFlag(casino.data, slot, 1);
    NNS_G3dMdlSetMdlLightEnableFlag(casino.data, light, 2);
    NNS_G3dMdlSetMdlDiff(casino.data, board, 0);
    NNS_G3dMdlSetMdlAmb(casino.data, board, 0);
    NNS_G3dMdlSetMdlDiff(casino.data, slot, 0);
    NNS_G3dMdlSetMdlAmb(casino.data, slot, 0);
    NNS_G3dMdlSetMdlEmi(casino.data, light, GX_RGB(12, 12, 12));

    toad.create();
    lampTimer = 0;
    lampPattern = 1;
    lightAngle = 0;
    return true;
}

void CasinoLuigi::hideNode(NNSG3dRS* rs)
{
    if (!(visibleNodes & 1 << NNS_G3dRSGetCurrentVisNodeID(rs)))
        rs->pVisAnmResult->isVisible = false;
}

void CasinoLuigi::onNode(NNSG3dRS* rs)
{
    ((CasinoLuigi*)rs->pRenderObj->ptrUser)->hideNode(rs);
}

CasinoLuigi::~CasinoLuigi()
{
    modelFile.release();
    casinoFile.release();
    waitFile.release();
    shuffleStartFile.release();
    shuffleFile.release();
    dealStartFile.release();
    dealFile.release();
    dealEndFile.release();
    dealEnd2File.release();
    dealWaitFile.release();
    winStartFile.release();
    winFile.release();
    winEndFile.release();
    loseFile.release();
}

CasinoLuigi::CasinoLuigi()
    : afterDeal(INVITE),
      shuffleCount(0),
      unk2EA(0),
      modelFile(FILE_LUIGI_MODEL),
      casinoFile(FILE_CASINO_MODEL),
      waitFile(FILE_LUIGI_WAIT),
      shuffleStartFile(FILE_LUIGI_SHUFFLE_START),
      shuffleFile(FILE_LUIGI_SHUFFLE),
      dealStartFile(FILE_LUIGI_DEAL_START),
      dealFile(FILE_LUIGI_DEAL),
      dealEndFile(FILE_LUIGI_DEAL_END),
      dealEnd2File(FILE_LUIGI_DEAL_END_2),
      dealWaitFile(FILE_LUIGI_DEAL_WAIT),
      winStartFile(FILE_LUIGI_WIN_START),
      winFile(FILE_LUIGI_WIN),
      winEndFile(FILE_LUIGI_WIN_END),
      loseFile(FILE_LUIGI_LOSE)
{
    modelData = NULL;
    casinoData = NULL;
    shuffleVoicePlayed = false;
    dealVoicePlayed = false;
    visibleNodes = -1;
}

}
