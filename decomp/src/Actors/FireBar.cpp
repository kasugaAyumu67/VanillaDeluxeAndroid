// ov024
#include "Actors/FireBar.hpp"
#include "Game/Game.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/LoopView.hpp"
#endif

enum {
    FILE_MODEL = 0x503,
    FILE_TEXTURES = 0x504
};

#define MIDDLE_SCALE FX32(0.5625)
#define CENTER_Y FX32(8)                    // from its position to the ball in the middle
#define OTHER_SIDE 0x8000

// One at this place of a stage that loops goes away once the player has passed two of the loop's traps.
#define LOOP_STAGE_X FX32(2168)
#define LOOP_STAGE_TRAPS 2

const AcConfig FireBar::acConfig = {
    { 0, FX32(8), FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};

const FireBar::StateFunction FireBar::sMain = &FireBar::mainState;

const ActorProfile FireBar::profile = { construct, 0x41, 0x4F, loadResources };

inline void FireBar::placeBall(u32 index, s32 distance, s16 angle)
{
    fireballPositions[index].x = distance * FX_Cos(angle);
    fireballPositions[index].y = distance * FX_Sin(angle);
}

inline void FireBar::updateBallCollider(u32 index)
{
    fireballColliders[index].config.rect.x = fireballPositions[index].x;
    fireballColliders[index].config.rect.y = fireballPositions[index].y + CENTER_Y;
}

inline void FireBar::drawBall(const Vec3& place, const VecFx32& size)
{
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.drawAt(Game::modelMatrix, &size);
}

s32 FireBar::onDestroy()
{
    for (u8 i = 0; i < MAX_BALLS; i++)
        fireballColliders[i].unlink();
    return true;
}

void FireBar::onCleanupResources()
{
}

s32 FireBar::onRender()
{
#ifdef NSMB_PC
    if (position.x != LOOP_STAGE_X && PC_behindLoop(position.x))        // (that one stands for the one at the part's start)
        return true;
#endif
    VecFx32 middleSize = scale;
    middleSize.x = MIDDLE_SCALE;
    middleSize.y = MIDDLE_SCALE;
    middleSize.z = MIDDLE_SCALE;
    Vec3 place(0, 0, 0);
    place = position;
    place.y += CENTER_Y;
    drawBall(place, middleSize);
    for (u8 i = 0; i < length; i++) {
        place = position;
        place.x += fireballPositions[i].x;
        place.y += fireballPositions[i].y + CENTER_Y;
        drawBall(place, scale);
        if (doubleSided == 1) {
            place = position;
            place.x += fireballPositions[i + length].x;
            place.y += fireballPositions[i + length].y + CENTER_Y;
            drawBall(place, scale);
        }
    }
    return true;
}

s32 FireBar::onUpdate()
{
    if (StageLayout::currentLoops[0] != 0 && position.x == LOOP_STAGE_X
        && StageLayout::loopTrapsPassed[0] >= LOOP_STAGE_TRAPS) {
        destroy(false);
        return true;
    }
    updateState();
    destroyInactive(0);
    return true;
}

s32 FireBar::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    position.z = FX32(128);
    spinRotation = 0;
    doubleSided = settings >> SETTING_DOUBLE_SIDED_SHIFT & 0xF;
    faster = settings >> SETTING_FASTER_SHIFT & 0xF;
    clockwise = (settings & SETTING_CLOCKWISE) != 0;
    length = settings & SETTING_LENGTH;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    u16 count = length;
    if (doubleSided == 1)
        count *= 2;
    activeCollider.init(this, acConfig, 0);
    activeCollider.config.rect.x = 0;
    activeCollider.config.rect.y = CENTER_Y;
    activeCollider.config.rect.halfWidth = FX32(8);
    activeCollider.config.rect.halfHeight = FX32(8);
    activeCollider.link();
    for (u8 i = 0; i < count; i++) {
        fireballColliders[i].init(this, acConfig, 0);
        fireballColliders[i].link();
    }
    s32 distance = BALL_DISTANCE;
    for (u8 i = 0; i < length; i++) {
        placeBall(i, distance, spinRotation);
        if (doubleSided == 1)
            placeBall(i + length, distance, spinRotation + OTHER_SIDE);
        distance += BALL_DISTANCE;
    }
    switchState(sMain);
    return true;
}

bool FireBar::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    if (!textureAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_TEXTURES), 0, model.texture))
        return false;
    return true;
}

bool FireBar::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        textureAnimation.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    } else if (updateStep != -1) {
        s16 step = faster ? 0x100 : 0xC0;
        if (clockwise)
            spinRotation -= step;
        else
            spinRotation += step;
        s32 distance = BALL_DISTANCE;
        for (u8 i = 0; i < length; i++) {
            fireballColliders[i].collidedGroups = 0;
            placeBall(i, distance, spinRotation);
            updateBallCollider(i);
            if (doubleSided == 1) {
                fireballColliders[i + length].collidedGroups = 0;
                placeBall(i + length, distance, spinRotation + OTHER_SIDE);
                updateBallCollider(i + length);
            }
            distance += BALL_DISTANCE;
        }
        textureAnimation.update();
        rotation.z += 0xA3D;
    }
    return true;
}

void FireBar::onBlueShellHit()
{
}

void FireBar::damagePlayer(ActiveCollider& self, Player& player)
{
    if (player.getShellState() != SHELL_IDLE)
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

void FireBar::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool FireBar::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool FireBar::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_TEXTURES, false);
    return true;
}

Object* FireBar::construct()
{
    return new FireBar;
}
