// ov088
#include "Actors/ArchLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_WHEEL_MODEL = 0x5FD,
    FILE_BLOCK_TEXTURES = 0x5AA
};

// Points of the picture are in units of 64 pixels.
#define BAR_TOP (-FX32(8) >> 6)
#define BAR_BOTTOM (-FX32(24) >> 6)

#define TEXEL(s, t) ((u32)(u16)(s) | (u32)(u16)(t) << 16)       // for G3_DirectTexCoord: 1/16 texels
#define BLOCK_TEXELS (16 << 4)

enum {
    MIN_WIDTH = 4,              // tiles
    MIN_LEG_HEIGHT = 3,
    TURN_TIME = 8
};

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

const s16 ArchLift::wheelSpeeds[2][SPEED_COUNT] = {
    { -0x800, -0xC00, -0x1000, -0x1800 },
    { 0x800, 0xC00, 0x1000, 0x1800 }
};

const s16 ArchLift::lineSpeeds[2][SPEED_COUNT] = {
    { FX32(1), FX32(1.5), FX32(2), FX32(3) },
    { FX32(-1), FX32(-1.5), FX32(-2), FX32(-3) }
};

const ActorProfile ArchLift::profile = { ArchLift::construct, 0xD1, 0x113, ArchLift::loadResources };

void ArchPicture::render(const Vec3& position)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    draw();
}

void ArchPicture::setup(s32 width, s32 legHeight)
{
    setTexCoords(width, legHeight);
    setSize(width, legHeight);
    TextureHelper::setupTexture(texture, info, GX_TEXREPEAT_S | GX_TEXREPEAT_T, 0, 0);
}

bool ArchPicture::load()
{
    return texture.load(FS::Cache::getFile(FILE_BLOCK_TEXTURES));
}

void* ArchPicture::loadFile()
{
    return FS::Cache::loadFile(FILE_BLOCK_TEXTURES, false);
}

void ArchPicture::draw()
{
    TextureHelper::bindTexture(info);
    G3_Begin(GX_BEGIN_QUADS);
    G3_DirectTexCoord(TEXEL(0, 0));
    G3_Vtx(left, BAR_TOP, 0);
    G3_DirectTexCoord(TEXEL(0, BLOCK_TEXELS));
    G3_VtxXY(left, BAR_BOTTOM);
    G3_DirectTexCoord(barEndBottom);
    G3_VtxXY(right, BAR_BOTTOM);
    G3_DirectTexCoord(barEndTop);
    G3_VtxXY(right, BAR_TOP);

    G3_DirectTexCoord(TEXEL(0, 0));
    G3_VtxXY(left, BAR_BOTTOM);
    G3_DirectTexCoord(legBottomLeft);
    G3_VtxXY(left, legBottom);
    G3_DirectTexCoord(legBottomRight);
    G3_VtxXY(leftLegRight, legBottom);
    G3_DirectTexCoord(TEXEL(BLOCK_TEXELS, 0));
    G3_VtxXY(leftLegRight, BAR_BOTTOM);

    G3_DirectTexCoord(TEXEL(0, 0));
    G3_VtxXY(rightLegLeft, BAR_BOTTOM);
    G3_DirectTexCoord(legBottomLeft);
    G3_VtxXY(rightLegLeft, legBottom);
    G3_DirectTexCoord(legBottomRight);
    G3_VtxXY(right, legBottom);
    G3_DirectTexCoord(TEXEL(BLOCK_TEXELS, 0));
    G3_VtxXY(right, BAR_BOTTOM);
    G3_End();
}

void ArchPicture::setSize(s32 width, s32 legHeight)
{
    s32 halfWidth = width * (FX32(8) >> 6);
    s32 innerLeft = -halfWidth + (FX32(16) >> 6);
    right = halfWidth;
    left = -halfWidth;
    leftLegRight = innerLeft;
    rightLegLeft = -innerLeft;
    legBottom = -legHeight * (FX32(16) >> 6) + BAR_BOTTOM;
}

void ArchPicture::setTexCoords(s32 width, s32 legHeight)
{
    s16 barEnd = width * BLOCK_TEXELS;
    s16 legEnd = legHeight * BLOCK_TEXELS;
    barEndBottom = TEXEL(barEnd, BLOCK_TEXELS);
    barEndTop = TEXEL(barEnd, 0);
    legBottomLeft = TEXEL(0, legEnd);
    legBottomRight = TEXEL(BLOCK_TEXELS, legEnd);
}

void ArchLift::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    wheel.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

// Turns the wheel, before the node's matrix is made.
void ArchLift::modelCallback(NNSG3dRS* rs)
{
    u8 node = rs->c[1];                 // what NODEDESC is for
    ArchLift* lift = (ArchLift*)rs->pRenderObj->ptrUser;
    if (node != WHEEL_NODE)
        return;
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationZ(Game::modelMatrix, lift->wheelAngle);
    MTX::rotateY(Game::modelMatrix, 0);
    MTX::rotateX(Game::modelMatrix, 0);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void ArchLift::setModelOwner(void* owner)
{
    wheel.setOwner(owner);
}

s32 ArchLift::onDestroy()
{
    barCollider.unlink();
    leftLegCollider.unlink();
    rightLegCollider.unlink();
    return 1;
}

s32 ArchLift::onRender()
{
    Vec3 wheelPlace(position);
    wheelPlace.x = toWholePixels(wheelPlace.x);
    wheelPlace.y = toWholePixels(wheelPlace.y);
    wheelPlace.z += FX32(0.25);
    MTX::setTranslation(Game::modelMatrix, wheelPlace.x, wheelPlace.y, wheelPlace.z);
    wheel.drawAt(Game::modelMatrix, &scale);

    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place(position);
    place.x = toWholePixels(place.x);
    place.y = toWholePixels(place.y);
    picture.render(place);
    return 1;
}

bool ArchLift::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    movePlayers();
    barCollider.updatePosition();
    leftLegCollider.updatePosition();
    rightLegCollider.updatePosition();
    playersTouch[0] = false;
    playersTouch[1] = false;
    movedFrom.x = position.x;
    movedFrom.y = position.y;
    movedFrom.z = position.z;
    return true;
}

s32 ArchLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    playersTouch[0] = false;
    playersTouch[1] = false;
    u32 width = (settings & SETTING_WIDTH) + MIN_WIDTH;
    u32 legHeight = ((settings & SETTING_LEG_HEIGHT) >> 12) + MIN_LEG_HEIGHT;
    u32 speed = (settings & SETTING_SPEED) >> 24;
    u32 leftwards = (settings & SETTING_LEFTWARDS) >> 16;
    u32 waits = (settings & SETTING_WAITS) >> 20;
    setModelCallback(modelCallback);
    setModelOwner(this);
    picture.setup(width, legHeight);
    wheelSpeed = wheelSpeeds[leftwards][speed];
    wheelAngle = 0;
    turnTimer = 0;

    // The legs begin where the bar ends, a pixel higher than in the picture.
    fx32 halfWidth = width * (TILE_SIZE / 2);
    barCollider.initEx(this, -halfWidth, FX32(-8), halfWidth, FX32(-23), topCallback, bottomCallback, barSideCallback, 0, 0,
                       NULL);
    barCollider.link();
    fx32 inner = halfWidth - TILE_SIZE;
    fx32 bottom = -legHeight * TILE_SIZE - FX32(24);
    leftLegCollider.initEx(this, -halfWidth, FX32(-23), -inner, bottom, NULL, bottomCallback, leftLegSideCallback, 0, 0,
                           NULL);
    leftLegCollider.updateFlag = Collider::SKIP_TOP;
    leftLegCollider.link();
    rightLegCollider.initEx(this, inner, FX32(-23), halfWidth, bottom, NULL, bottomCallback, rightLegSideCallback, 0, 0,
                            NULL);
    rightLegCollider.updateFlag = Collider::SKIP_TOP;
    rightLegCollider.link();

    line.create(Vec2(position.x, position.y), lineSpeeds[leftwards][speed], false);
    line.start();
    movedFrom.x = position.x;
    movedFrom.y = position.y;
    movedFrom.z = position.z;
    updateFunction = NULL;
    if (waits)
        switchState(&ArchLift::waitState, NULL);
    else
        switchState(&ArchLift::moveState, NULL);
    return 1;
}

bool ArchLift::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        line.update();
        Vec2 place = line.getPosition();
        position.x = place.x;
        position.y = place.y;
        if (line.reachedEnd & 1) {
            line.reachedEnd &= ~1;
            line.stopped = true;
            wheelSpeed = -wheelSpeed;
            turnTimer = TURN_TIME;
        }
        if (turnTimer == 0) {
            wheelAngle += wheelSpeed;
        } else {
            turnTimer--;
            if (turnTimer == 0)
                line.stopped = false;
        }
    }
    return true;
}

bool ArchLift::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        touched = false;
    } else if (updateStep != -1) {
        if (touched)
            switchState(&ArchLift::moveState, NULL);
    }
    return true;
}

void ArchLift::movePlayers()
{
    fx32 step = position.x - movedFrom.x;
    for (s32 i = 0; i < 2; i++) {
        if (!playersTouch[i])
            continue;
        Player* player = Game::getPlayer(i);
        if (player != NULL)
            player->position.x += step;
    }
}

void ArchLift::rightLegSideCallback(StageActor& self, StageActor& other)
{
    ArchLift& lift = (ArchLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    lift.pushSideways(other, lift.rightLegCollider);
}

void ArchLift::leftLegSideCallback(StageActor& self, StageActor& other)
{
    ArchLift& lift = (ArchLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    lift.pushSideways(other, lift.leftLegCollider);
}

void ArchLift::barSideCallback(StageActor& self, StageActor& other)
{
    ArchLift& lift = (ArchLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    lift.pushSideways(other, lift.barCollider);
}

void ArchLift::pushSideways(StageActor& other, const Collider& collider)
{
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        if (other.position.x < position.x + ((collider.originPoint.x + collider.endPoint.x) >> 1))
            other.sidesPushed |= PUSHED_FROM_RIGHT;
        else
            other.sidesPushed |= PUSHED_FROM_LEFT;
        return;
    }
    noteTouch(other);
    if (other.actorType != ACTOR_PLAYER)
        return;
    if (other.position.x < position.x + ((collider.originPoint.x + collider.endPoint.x) >> 1)) {
        if (lastStep.x < 0)
            ((Player&)other).sidesPushed |= Player::PUSHED_LEFT;
    } else {
        if (lastStep.x > 0)
            ((Player&)other).sidesPushed |= Player::PUSHED_RIGHT;
    }
}

void ArchLift::bottomCallback(StageActor& self, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= PUSHED_FROM_ABOVE;
    } else if (self.lastStep.y < 0) {
        if (other.actorType == ACTOR_PLAYER)
            ((Player&)other).sidesPushed |= Player::PUSHED_DOWN;
    }
}

void ArchLift::topCallback(StageActor& self, StageActor& other)
{
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= PUSHED_FROM_BELOW;
    } else if (self.lastStep.y > 0) {
        if (other.actorType == ACTOR_PLAYER)
            ((Player&)other).sidesPushed |= Player::PUSHED_UP;
    }
}

void ArchLift::noteTouch(StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    touched = true;
    setPlayerTouches(other.linkedPlayerID);
}

void ArchLift::setPlayerTouches(s8 playerID)
{
    if ((u32)playerID < 2)
        playersTouch[playerID] = true;
}

bool ArchLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool ArchLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool ArchLift::onPrepareResources()
{
    if (!wheel.create(FS::Cache::getFile(FILE_WHEEL_MODEL), 0, 0))
        return false;
    return picture.load();
}

bool ArchLift::loadResources()
{
    FS::Cache::loadFile(FILE_WHEEL_MODEL, false);
    ArchPicture::loadFile();
    return true;
}

Object* ArchLift::construct()
{
    return new ArchLift;
}
