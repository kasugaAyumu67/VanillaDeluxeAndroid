// ov127
#include "Minigame/CasinoToad.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_TOAD_MODEL 0xD200
#define FILE_TOAD_SHADOW_MODEL 0xCB00
#define FILE_TOAD_WAIT_ANIMATION 0xD201
#define FILE_TOAD_WALK_ANIMATION 0xD202

#define NODE_HEAD 6
#define SPEED FX32(0.104)
#define ANIMATION_SPEED FX32(0.5)
#define MAX_HEAD_ANGLE 0x3000
#define PATH_COUNT 4

const VecFx32 kPlayerPlace = { 0, FX32(8), FX32(256) };

const VecFx32 toadStraightRight[] = {
    { FX32(-39), 0, FX32(-17) }, { FX32(12), 0, FX32(-17) }, { FX32(39), 0, FX32(-17) }
};
const VecFx32 toadStraightLeft[] = {
    { FX32(39), 0, FX32(-17) }, { FX32(12), 0, FX32(-17) }, { FX32(-39), 0, FX32(-17) }
};
const VecFx32 toadForward[] = {
    { FX32(39), 0, FX32(-52) }, { FX32(12), 0, FX32(-52) }, { FX32(-4), 0, FX32(-17) }, { FX32(-39), 0, FX32(-17) }
};
const VecFx32 toadBackward[] = {
    { FX32(-39), 0, FX32(-17) }, { FX32(-4), 0, FX32(-17) }, { FX32(12), 0, FX32(-52) }, { FX32(39), 0, FX32(-52) }
};

const CasinoToad::Path toadPaths[PATH_COUNT] = {
    { 4, toadForward }, { 4, toadBackward }, { 3, toadStraightLeft }, { 3, toadStraightRight }
};

static inline void turnToPoint(CasinoToad* toad)
{
    toad->direction = Vec3::sub(toad->position, toad->path->points[toad->point]);
    if (!toad->direction.normalizeSafe()) {
        toad->direction.x = FX32(0.70703125);
        toad->direction.y = FX32(0.70703125);
        toad->direction.z = 0;
    }
    toad->targetAngle = Math::angleXZ(toad->position, Vec3(toad->path->points[toad->point]));
}

void CasinoToad::updateWait()
{
    if (!Math::step<s16>(timer, 0, 1))
        return;
    model.pushAnimation(walkFile.data, 0, 0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    timer = ((s32)(Net::getRandom12() * 600) >> 12) + 600;
    looksAtPlayer = false;
    updateFunction = &CasinoToad::updateWalk;
}

void CasinoToad::startWaiting()
{
    model.pushAnimation(waitFile.data, 0, 8, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    timer = 120;
    looksAtPlayer = true;
    updateFunction = &CasinoToad::updateWait;
}

void CasinoToad::updateWalk()
{
    Math::lerp(rotation.y, targetAngle, 8, 0x100);
    fx32 speedX = FX_Mul(MATH_ABS(direction.x), SPEED);
    fx32 speedZ = FX_Mul(MATH_ABS(direction.z), SPEED);
    bool thereX = Math::stepFx(position.x, path->points[point].x, speedX);
    bool thereZ = Math::stepFx(position.z, path->points[point].z, speedZ);
    if (thereX && thereZ) {
        if (point < path->pointCount - 1) {
            point++;
            turnToPoint(this);
        } else {
            startPath();
        }
        return;
    }
    if (Math::step<s16>(timer, 0, 1) && model.frameController.passing(0))
        startWaiting();
}

void CasinoToad::startPath()
{
    model.pushAnimation(walkFile.data, 0, 0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    if (pathID < PATH_COUNT - 1)
        pathID++;
    else
        pathID = 0;
    path = &toadPaths[pathID];
    point = 0;
    position = path->points[point];
    point++;
    turnToPoint(this);
    updateFunction = &CasinoToad::updateWalk;
}

void CasinoToad::updateMatrix()
{
    model.callNull();
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

void CasinoToad::drawShadow()
{
    shadow.renderShadow(&model.matrix, FX32(60), FX32(20), FX32(60), 12);
}

void CasinoToad::draw()
{
    updateMatrix();
    model.draw(NULL);
}

void CasinoToad::update()
{
    (this->*updateFunction)();
    model.update();
    if (!looksAtPlayer) {
        Math::lerp(headAngle, 0, 8, 0x200);
        return;
    }
    s16 angle = Math::angleXZ(position, Vec3(kPlayerPlace));
    s16 side = angle - rotation.y;
    if (side < -MAX_HEAD_ANGLE)
        side = -MAX_HEAD_ANGLE;
    else if (side > MAX_HEAD_ANGLE)
        side = MAX_HEAD_ANGLE;
    Math::lerp(headAngle, side, 8, 0x200);
    if (!isInState(&CasinoToad::updateWalk))
        Math::lerp(rotation.y, angle - side, 8, 0x200);     // the body turns when the head can't turn that far
}

void CasinoToad::create()
{
    void* modelData = modelFile.load();
    void* shadowData = shadowFile.load();
    void* animation = waitFile.load();
    walkFile.load();
    model.create(modelData, animation, 0, 0, 0);
    model.pushAnimation(waitFile.data, 0, 0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    model.renderObj.ptrUser = this;
    model.setCommandCallback(onNodeDrawn, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
    NNS_G3dMdlSetMdlPolygonIDAll(model.data, 1);
    shadow.create(shadowData, 0, NULL);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position = zeroVec3;
    rotation = zeroVec3s;
    startPath();
}

void CasinoToad::turnHead(NNSG3dRS* rs)
{
    if (NNS_G3dRSGetCurrentNodeID(rs) != NODE_HEAD)
        return;
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    MtxFx33 turn;
    MTX_RotX33_(&turn, FX_Sin(headAngle), FX_Cos(headAngle));
    MTX_Concat33(&turn, &joint->rot, &joint->rot);
}

void CasinoToad::onNodeDrawn(NNSG3dRS* rs)
{
    ((CasinoToad*)rs->pRenderObj->ptrUser)->turnHead(rs);
}

CasinoToad::Shadow::~Shadow()
{
}

CasinoToad::~CasinoToad()
{
    modelFile.release();
    shadowFile.release();
    walkFile.release();
    waitFile.release();
}

CasinoToad::CasinoToad()
    : modelFile(FILE_TOAD_MODEL),
      shadowFile(FILE_TOAD_SHADOW_MODEL),
      waitFile(FILE_TOAD_WAIT_ANIMATION),
      walkFile(FILE_TOAD_WALK_ANIMATION)
{
    pathID = 0;
    headAngle = 0;
    looksAtPlayer = false;
}

}
