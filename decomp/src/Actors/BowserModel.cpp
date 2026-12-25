// ov013
#include "Actors/Bowser.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

// Bowser's models: drawing, animations, where the parts of its body are and how it holds its head.

enum BowserAnimation {                      // of the first and the giant Bowser
    ANIM_WAIT,
    ANIM_WALK,
    ANIM_DASH,
    ANIM_DASH_START,
    ANIM_DASH_END,
    ANIM_FIRE1,
    ANIM_FIRE2,
    ANIM_FIRE3,
    ANIM_JUMP_START,
    ANIM_JUMP_END,
    ANIM_DEATH1,
    ANIM_DEATH2,
    ANIM_DEATH3,
    ANIM_DAMAGE,
    ANIM_KNOCK,
    ANIM_ROAR,
    ANIM_ROAR2,
    ANIM_ROAR3
};

enum DryBowserAnimation {
    DRY_ANIM_WAIT,
    DRY_ANIM_WALK,
    DRY_ANIM_DASH,
    DRY_ANIM_DASH_START,
    DRY_ANIM_DASH_END,
    DRY_ANIM_FIRE1,
    DRY_ANIM_FIRE2,
    DRY_ANIM_JUMP_START,
    DRY_ANIM_JUMP_END,
    DRY_ANIM_DEATH1,
    DRY_ANIM_DEATH2,
    DRY_ANIM_DEATH3,
    DRY_ANIM_DAMAGE,
    DRY_ANIM_DAMAGE2,
    DRY_ANIM_KNOCK,
    DRY_ANIM_ROAR,
    DRY_ANIM_THROW
};

enum Node {                                 // of the models; the skeleton has the same
    NODE_LEFT_ANKLE = 3,
    NODE_RIGHT_ANKLE = 6,
    NODE_HAND = 10,
    NODE_FACE = 14,
    NODE_MOUTH = 15
};

enum { LEAP_START_FRAME = 34 };

#define ANIM_SPEED FX32(0.5)
#define HEAD_SPEED 0x400                    // a frame
#define HEAD_DASH_ANGLE -0x800
#define HEAD_RAISED_ANGLE -0x2000
#define HEAD_MAX_ANGLE 0x2000
#define HEAD_REST_ANGLE 0x4200              // Math::atan2's when the head is level
#define PIECE_SPIN 0x300

bool Bowser::skipRender()
{
    return false;
}

void Bowser::updateAnimation()
{
    model.update();
}

void Bowser::Piece::render(Model* models)
{
    if (modelID < 0 || modelID >= BONE_MODEL_COUNT)
        return;
    Vec3 unscaled(FX32(1), FX32(1), FX32(1));
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    models[modelID].drawAt(Game::modelMatrix, &unscaled);
}

void Bowser::Piece::moveTo(const Vec3& place)
{
    position = place;
    rotation.z += spin;
}

void Bowser::Piece::init(const Vec3& place, s8 modelID_)
{
    s32 step = Net::getRandomBelow(0x7FFF) & 0xF;
    modelID = modelID_;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = step * 0x1000 - 0x8000;
    spin = PIECE_SPIN;
    position = place;
}

// Where the first particles of an emitter are, for the pieces that go with them.
void Bowser::getParticlePlaces(Vec3* places, u32 emitterID, u32 count)
{
    SPLEmitter* emitter = Particle::Handler::getSPLEmitter(emitterID);
    if (emitter == NULL)
        return;
    SPLParticle* particle = emitter->particles.first;
    for (u32 i = 0; particle != NULL; particle = particle->next) {
        places->x = particle->position.x + particle->emitterPosition.x;
        places->y = particle->position.y + particle->emitterPosition.y;
        places->z = particle->position.z + particle->emitterPosition.z;
        i++;
        places++;
        if (i >= count)
            return;
    }
}

fx32 Bowser::getBackX()
{
    static const fx32 offsets[SIZE_COUNT][2] = { { FX32(-24), FX32(24) }, { FX32(-32), FX32(32) } };
    return position.x + offsets[size][rotation.y < 0];
}

fx32 Bowser::getFrontX()
{
    static const fx32 offsets[SIZE_COUNT][2] = { { FX32(48), FX32(-48) }, { FX32(56), FX32(-56) } };
    return position.x + offsets[size][rotation.y < 0];
}

void Bowser::startDamage()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DAMAGE, DRY_ANIM_DAMAGE, ANIM_DAMAGE };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, FX32(1), 0);
}

// The jump's end, for the moment it leaves the ground at once.
void Bowser::startLeap()
{
    static const u16 animations[KIND_COUNT] = { ANIM_JUMP_START, DRY_ANIM_JUMP_START, ANIM_JUMP_START };
    model.pushAnimation(animations[kind], 0, FrameCtrl::ONCE, ANIM_SPEED, LEAP_START_FRAME);
}

void Bowser::startKnockBack()
{
    static const u16 animations[KIND_COUNT] = { ANIM_KNOCK, DRY_ANIM_KNOCK, ANIM_KNOCK };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startRoar()
{
    static const u16 animations[KIND_COUNT] = { ANIM_ROAR, DRY_ANIM_ROAR, ANIM_ROAR2 };
    model.pushAnimation(animations[kind], 0, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startUnusedDamage()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DAMAGE, DRY_ANIM_DAMAGE, ANIM_DAMAGE };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startLavaFlailing()
{
    if (kind == BOWSER)
        model.pushAnimation(ANIM_DEATH3, 4, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

void Bowser::startFalling()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DEATH2, DRY_ANIM_DEATH2, ANIM_DEATH2 };
    model.pushAnimation(animations[kind], 4, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

void Bowser::startFlailing()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DEATH1, DRY_ANIM_DEATH1, ANIM_DEATH1 };
    model.pushAnimation(animations[kind], 10, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

void Bowser::startLanding()
{
    static const u16 animations[KIND_COUNT] = { ANIM_JUMP_END, DRY_ANIM_JUMP_END, ANIM_JUMP_END };
    model.pushAnimation(animations[kind], 4, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startJump()
{
    static const u16 animations[KIND_COUNT] = { ANIM_JUMP_START, DRY_ANIM_JUMP_START, ANIM_JUMP_START };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startDashEnd()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DASH_END, DRY_ANIM_DASH_END, ANIM_DASH_END };
    model.pushAnimation(animations[kind], 4, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startDash()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DASH, DRY_ANIM_DASH, ANIM_DASH };
    model.pushAnimation(animations[kind], 4, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

void Bowser::startDashStart()
{
    static const u16 animations[KIND_COUNT] = { ANIM_DASH_START, DRY_ANIM_DASH_START, ANIM_DASH_START };
    model.pushAnimation(animations[kind], 4, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startHopFire()
{
    static const u16 animations[KIND_COUNT] = { ANIM_FIRE2, DRY_ANIM_FIRE2, ANIM_FIRE2 };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startThrow()
{
    if (kind == DRY_BOWSER)
        model.pushAnimation(DRY_ANIM_THROW, 10, FrameCtrl::ONCE, FX32(0.75), 0);
}

void Bowser::startFire()
{
    static const u16 animations[KIND_COUNT] = { ANIM_FIRE1, DRY_ANIM_FIRE1, ANIM_FIRE1 };
    model.pushAnimation(animations[kind], 10, FrameCtrl::ONCE, ANIM_SPEED, 0);
}

void Bowser::startWalkBackwards()
{
    static const u16 animations[KIND_COUNT] = { ANIM_WALK, DRY_ANIM_WALK, ANIM_WALK };
    static const u16 speeds[KIND_COUNT] = { FX32(0.5), FX32(0.75), FX32(0.5) };
    model.pushAnimation(animations[kind], 10, FrameCtrl::LOOPING, -speeds[kind],
                        model.frameController.getFrameCount() - 1);
}

void Bowser::startWalk()
{
    static const u16 animations[KIND_COUNT] = { ANIM_WALK, DRY_ANIM_WALK, ANIM_WALK };
    static const u16 speeds[KIND_COUNT] = { FX32(0.5), FX32(0.75), FX32(0.5) };
    model.pushAnimation(animations[kind], 10, FrameCtrl::LOOPING, speeds[kind], 0);
}

void Bowser::startTurn()
{
    static const u16 animations[KIND_COUNT] = { ANIM_WALK, DRY_ANIM_WALK, ANIM_WALK };
    model.pushAnimation(animations[kind], 4, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

void Bowser::startIdle()
{
    static const u16 animations[KIND_COUNT] = { ANIM_WAIT, DRY_ANIM_WAIT, ANIM_WAIT };
    model.pushAnimation(animations[kind], 10, FrameCtrl::LOOPING, ANIM_SPEED, 0);
}

// Turns the head, after the animation.
void Bowser::modelCallback(NNSG3dRS* rs)
{
    s32 node = NNS_G3dRSGetCurrentNodeID(rs);
    Bowser* bowser = (Bowser*)rs->pRenderObj->ptrUser;
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    if (!bowser->turnsHead || node != NODE_FACE)
        return;
    s16 angle = bowser->headAngle;
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MtxFx43 rotation;
    MtxFx43 turn;
    MTX_Copy33To43_(&joint->rot, &rotation);
    MTX_RotX43_(&turn, FX_Sin(0), FX_Cos(0));
    MTX_Concat43(&rotation, &turn, &rotation);
    MTX_RotY43_(&turn, FX_Sin(0), FX_Cos(0));
    MTX_Concat43(&rotation, &turn, &rotation);
    MTX_RotZ43_(&turn, FX_Sin(angle), FX_Cos(angle));
    MTX_Concat43(&rotation, &turn, &rotation);
    MTX::getRotation(rotation, joint->rot);
}

void Bowser::renderPieces()
{
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].render(boneModels);
}

void Bowser::initPieces(const Vec3& place, const s8* modelIDs, s32 count)
{
    for (s32 i = 0; i < PIECE_COUNT; i++)
        pieces[i].init(place, i < count ? modelIDs[i] : NO_BONE);
}

inline void Bowser::beginModelMatrix()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
}

inline void Bowser::renderModel()
{
    beginModelMatrix();
    model.matrix = Game::modelMatrix;
    if (flashing) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&scale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&scale);
    }
    findMouth();
}

void Bowser::renderGiantBowser()
{
    renderModel();
    if (wantedNodes & WANTS_LEFT_FOOT)
        findLeftFoot();
    if (wantedNodes & WANTS_RIGHT_FOOT)
        findRightFoot();
}

void Bowser::renderDryBowser()
{
    renderModel();
    if (wantedNodes & WANTS_HAND)
        findHand();
    if (wantedNodes & WANTS_LEFT_FOOT)
        findLeftFoot();
    if (wantedNodes & WANTS_RIGHT_FOOT)
        findRightFoot();
}

void Bowser::renderSkeleton()
{
    beginModelMatrix();
    skeleton.drawAt(Game::modelMatrix, &scale);
}

void Bowser::renderBowser()
{
    renderModel();
    if (wantedNodes & WANTS_LEFT_FOOT)
        findLeftFoot();
    if (wantedNodes & WANTS_RIGHT_FOOT)
        findRightFoot();
}

s32 Bowser::onRender()
{
    if (isSet(renderFunction))
        (this->*renderFunction)();
    return 1;
}

void Bowser::raiseHeadAfterDash()
{
    Math::stepFx<fx16>(headAngle, HEAD_DASH_ANGLE, HEAD_SPEED);
}

void Bowser::raiseHeadToHighPlayer()
{
    Vec3 head = Game::getPlayer(0)->getHeadPosition();
    if (head.y - FX32(16) >= mouth.y)
        Math::stepFx<fx16>(headAngle, HEAD_RAISED_ANGLE, HEAD_SPEED);
    else
        Math::stepFx<fx16>(headAngle, 0, HEAD_SPEED);
}

void Bowser::levelHeadTurning()
{
    Math::stepFx<fx16>(headAngle, 0, HEAD_SPEED);
}

void Bowser::levelHeadThrowing()
{
    Math::stepFx<fx16>(headAngle, 0, HEAD_SPEED);
}

void Bowser::levelHeadBreathing()
{
    Math::stepFx<fx16>(headAngle, 0, HEAD_SPEED);
}

void Bowser::lookAtPlayer()
{
    Vec3 head = Game::getPlayer(0)->getHeadPosition();
    s16 angle = Math::atan2(head.x - mouth.x, -(head.y - mouth.y));
    angle = rotation.y < 0 ? angle + HEAD_REST_ANGLE : HEAD_REST_ANGLE - angle;
    Math::stepFx<fx16>(headAngle, angle, HEAD_SPEED);
    if (headAngle < -HEAD_MAX_ANGLE)
        headAngle = -HEAD_MAX_ANGLE;
    else if (headAngle > HEAD_MAX_ANGLE)
        headAngle = HEAD_MAX_ANGLE;
}

inline void Bowser::findNode(u32 node, Vec3& place)
{
    MtxFx43 matrix;
    model.getNodeMatrix(node, &matrix);
    VecFx32 origin = { 0, 0, 0 };
    MTX_MultVec43(&origin, &matrix, &place);
}

void Bowser::findRightFoot()
{
    findNode(NODE_RIGHT_ANKLE, rightFoot);
}

void Bowser::findLeftFoot()
{
    findNode(NODE_LEFT_ANKLE, leftFoot);
}

void Bowser::findHand()
{
    findNode(NODE_HAND, hand);
}

void Bowser::findMouth()
{
    findNode(NODE_MOUTH, mouth);
}
