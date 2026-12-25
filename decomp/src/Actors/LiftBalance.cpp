// ov106
#include "Actors/LiftBalance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/G3d.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_LINE_TEXTURE = 0x597,
    FILE_PULLEY = 0x5CA
};

enum { OBJECT_BALANCE_LIFT = 0xB0 };
enum { LIFT_TILES = 3 };

enum { SFX_BALANCE = 9 };
enum { SCORE_1000 = 4 };                    // for getScorePointsRegular()

enum { WEIGH_TIME = 4, BREAK_TIME = 16 };

#define ACCEL 0x55
#define FRICTION FX32(0.078125)
#define MAX_SPEED FX32(1.5)

#define HANG_HEIGHT FX32(8)                 // from a lift up to the end of its line
#define PULLEY_RADIUS FX32(4)
#define TURNS_PER_PIXEL 0xA2F98C7           // of a pulley: 1 / (2 * pi * 4), with 32 binary places

const ActorProfile LiftBalance::profile = { LiftBalance::construct, 0xAC, 0xD3, LiftBalance::loadResources };

static inline fx32 toWholePixels(fx32 value) { return value & ~0xFFF; }

void BalanceLinePicture::render(const Vec3& position, fx32 length, u16 angle)
{
    G3_Translate(position.x, position.y, position.z);
    TextureHelper::rotateZ(angle);
    G3_Scale(FX32(64), length << 6, FX32(64));
    TextureHelper::setDefaultColor();
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    TextureHelper::setTextureIndentity();
    TextureHelper::bindTexture(info);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(FX32(-1) >> 6, 0, 0);
    G3_TexCoord(0, FX32(1));
    G3_VtxXY(FX32(-1) >> 6, FX32(1) >> 6);
    G3_TexCoord(FX32(2), FX32(1));
    G3_VtxXY(FX32(1) >> 6, FX32(1) >> 6);
    G3_TexCoord(FX32(2), 0);
    G3_VtxXY(FX32(1) >> 6, 0);
    G3_End();
}

bool BalanceLinePicture::load()
{
    return texture.load(FS::Cache::getFile(FILE_LINE_TEXTURE));
}

void* BalanceLinePicture::loadFile()
{
    return FS::Cache::loadFile(FILE_LINE_TEXTURE, false);
}

inline bool LiftBalance::isTurnedOff() const
{
    return needsEvent && !(Stage::events & eventMask);
}

s32 LiftBalance::onDestroy()
{
    destroyLifts();
    return 1;
}

s32 LiftBalance::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool LiftBalance::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    pulleyAngle += FX_MulFx64c(speed, TURNS_PER_PIXEL) << 4;
    return true;
}

s32 LiftBalance::onCreate()
{
    clearLifts();
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    line.setup();
    width = (settings & SETTING_WIDTH) * TILE_SIZE;
    startLength = FX32(((settings & SETTING_LEFT_LENGTH) >> 8) * 16 - 8);
    totalLength = startLength + FX32((settings & SETTING_RIGHT_LENGTH) - 8);
    updateFunction = NULL;
    needsEvent = settings & SETTING_EVENT;
    if (needsEvent) {
        switchState(&LiftBalance::hiddenState, NULL);
    } else {
        leftLength = startLength;
        spawnLifts();
        placeLifts();
        switchState(&LiftBalance::restState, NULL);
    }
    return 1;
}

bool LiftBalance::fallenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        dropLifts();
    } else if (updateStep != -1) {
        if (isTurnedOff())
            switchState(&LiftBalance::hiddenState, NULL);
    }
    return true;
}

bool LiftBalance::breakState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        timer = BREAK_TIME;
        swingLifts();
    } else if (updateStep == -1) {
        if (scorePlayerID >= 0)
            getScorePointsRegular(SCORE_1000, scoreOffset.x, scoreOffset.y, scorePlayerID);
    } else {
        if (isTurnedOff()) {
            destroyLifts();
            switchState(&LiftBalance::hiddenState, NULL);
        }
        timer--;
        if (timer == 0)
            switchState(&LiftBalance::fallenState, NULL);
    }
    return true;
}

bool LiftBalance::moveState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isTurnedOff()) {
            destroyLifts();
            switchState(&LiftBalance::hiddenState, NULL);
            return true;
        }

        s32 inUse = getLiftsInUse();
        s32 atPulley = 0;
        fx32 newSpeed;
        if (inUse == RIGHT_BIT) {
            newSpeed = speed - ACCEL;
        } else if (inUse == LEFT_BIT) {
            newSpeed = speed + ACCEL;
        } else if (speed < 0) {
            newSpeed = speed + FRICTION;
            if (newSpeed > 0)
                newSpeed = 0;
        } else {
            newSpeed = speed - FRICTION;
            if (newSpeed < 0)
                newSpeed = 0;
        }
        if (newSpeed < -MAX_SPEED)
            newSpeed = -MAX_SPEED;
        else if (newSpeed > MAX_SPEED)
            newSpeed = MAX_SPEED;
        if ((newSpeed > 0 && speed < 0) || (newSpeed < 0 && speed > 0))
            newSpeed = 0;

        leftLength += newSpeed;
        if (leftLength > totalLength) {
            leftLength = totalLength;
            atPulley = inUse & LEFT_BIT;
            newSpeed = 0;
        } else if (leftLength < 0) {
            leftLength = 0;
            atPulley = inUse & RIGHT_BIT;
            newSpeed = 0;
        }
        if (newSpeed != 0) {
            Vec3 middle(position);
            middle.x += width >> 1;
            SND::playSFXContinuous(SFX_BALANCE, &middle);
        }
        speed = newSpeed;
        placeLifts();

        if (atPulley != 0) {
            scoreOffset.x = 0;
            scoreOffset.y = 0;
            scoreOffset.z = 0;
            scorePlayerID = -1;
            for (BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++) {
                for (u32 playerID = 0; playerID < 2; playerID++) {
                    if (lift->isPlayerOn(playerID)) {
                        const Vec3* liftPosition = lift->getPosition();
                        if (liftPosition != NULL) {
                            scoreOffset = *liftPosition;
                            scoreOffset -= position;
                        }
                        scorePlayerID = playerID;
                        break;
                    }
                }
                if (scorePlayerID >= 0)
                    break;
            }
            switchState(&LiftBalance::breakState, NULL);
        } else if (speed == 0 && inUse == 0) {
            switchState(&LiftBalance::restState, NULL);
        }
    }
    return true;
}

bool LiftBalance::weighState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        timer = WEIGH_TIME;
    } else if (updateStep != -1) {
        if (isTurnedOff()) {
            destroyLifts();
            switchState(&LiftBalance::hiddenState, NULL);
            return true;
        }
        placeLifts();
        if (getLiftsInUse() != 0) {
            timer--;
            if (timer == 0)
                switchState(&LiftBalance::moveState, NULL);
        } else {
            switchState(&LiftBalance::restState, NULL);
        }
    }
    return true;
}

bool LiftBalance::restState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        speed = 0;
        renderFunction = &LiftBalance::render;
    } else if (updateStep != -1) {
        if (isTurnedOff()) {
            destroyLifts();
            switchState(&LiftBalance::hiddenState, NULL);
            return true;
        }
        placeLifts();
        s32 inUse = getLiftsInUse();
        if (inUse != 0) {
            BalanceLiftHandle* lift = lifts + LIFT_COUNT;
            do {
                lift--;
                if (inUse & 1)
                    lift->startSwing();
                inUse = (u32)inUse >> 1;
            } while (lift > lifts);
            switchState(&LiftBalance::weighState, NULL);
        }
    }
    return true;
}

bool LiftBalance::hiddenState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        renderFunction = &LiftBalance::renderNothing;
    } else if (updateStep != -1) {
        if (Stage::events & eventMask) {
            leftLength = startLength;
            spawnLifts();
            placeLifts();
            switchState(&LiftBalance::restState, NULL);
        }
    }
    return true;
}

s32 LiftBalance::getLiftsInUse() const
{
    s32 inUse = 0;
    for (const BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++) {
        inUse <<= 1;
        inUse |= lift->isAnyPlayerOn();
    }
    return inUse;
}

void LiftBalance::dropLifts()
{
    for (BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++)
        lift->drop();
}

void LiftBalance::swingLifts()
{
    for (BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++)
        lift->startSwing();
}

void LiftBalance::placeLifts()
{
    lifts[LEFT_LIFT].setY(position.y - leftLength - HANG_HEIGHT);
    lifts[RIGHT_LIFT].setY(position.y - totalLength + leftLength - HANG_HEIGHT);
}

void LiftBalance::destroyLifts()
{
    for (BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++)
        lift->destroy();
}

void LiftBalance::spawnLifts()
{
    Vec3 place(position);
    place.y = position.y - leftLength - HANG_HEIGHT;
    lifts[LEFT_LIFT].set(spawnActor(OBJECT_BALANCE_LIFT, LIFT_TILES, &place, NULL, NULL, NULL));
    place.x += width;
    place.y = position.y - totalLength + leftLength - HANG_HEIGHT;
    lifts[RIGHT_LIFT].set(spawnActor(OBJECT_BALANCE_LIFT, LIFT_TILES, &place, NULL, NULL, NULL));
}

void LiftBalance::clearLifts()
{
    for (BalanceLiftHandle* lift = lifts; lift < lifts + LIFT_COUNT; lift++)
        lift->set(NULL);
}

bool LiftBalance::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool LiftBalance::switchState(StateFunction function, void* arg)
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

void LiftBalance::render()
{
    renderPulleys();
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    fx32 left = position.x;
    fx32 right = left + width;
    fx32 top = position.y;
    fx32 lineTop = top + PULLEY_RADIUS;
    fx32 rightLiftY = top - totalLength + leftLength;
    fx32 z = position.z - FX32(0.5);

    G3_PushMtx();
    line.render(Vec3(toWholePixels(left), toWholePixels(lineTop), z), toWholePixels(-(leftLength + PULLEY_RADIUS)), 0);
    G3_PopMtx(1);

    G3_PushMtx();
    line.render(Vec3(toWholePixels(right), toWholePixels(lineTop), z), toWholePixels(rightLiftY - lineTop), 0);
    G3_PopMtx(1);

    // Between the pulleys.
    left += PULLEY_RADIUS;
    right -= PULLEY_RADIUS;
    G3_PushMtx();
    line.render(Vec3(toWholePixels(left), toWholePixels(top + 2 * PULLEY_RADIUS), z), toWholePixels(right - left), 0xC000);
    G3_PopMtx(1);
}

void LiftBalance::renderNothing()
{
}

void LiftBalance::renderPulleys()
{
    Vec3 place(position);
    place.y += PULLEY_RADIUS;
    place.z -= FX32(0.25);

    place.x = position.x + PULLEY_RADIUS;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, pulleyAngle);
    pulley.drawAt(Game::modelMatrix, &scale);

    place.x = position.x + width - PULLEY_RADIUS;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, pulleyAngle);
    pulley.drawAt(Game::modelMatrix, &scale);
}

bool LiftBalance::onPrepareResources()
{
    if (!pulley.create(FS::Cache::getFile(FILE_PULLEY), 0, 0))
        return false;
    return line.load();
}

bool LiftBalance::loadResources()
{
    FS::Cache::loadFile(FILE_PULLEY, false);
    BalanceLinePicture::loadFile();
    BalanceLift::loadResources();
    return LiftBase::resetDepth();
}

Object* LiftBalance::construct()
{
    return new LiftBalance;
}
