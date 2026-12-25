// ov008
#include "Ending/BowserJr.hpp"
#include "Ending/EndingController.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum { FILE_BOWSER_JR_ANIMATION = 0x432, FILE_BOWSER_JR = 0x57E };
enum { ANIMATION_COMPLAIN, ANIMATION_DRAG };
enum { SFX_DRAG = 0x16D, SFX_COMPLAIN = 0x192 };

#define SPEED FX32(0.32007)
#define COMPLAINS_AT FX32(128)          // the middle of the screen
#define BLEND_FRAMES 4

namespace End {

const Vec3& BowserJr::getPosition()
{
    return EndingController::bowserJrPosition;
}

void BowserJr::setPosition(const Vec3& newPosition)
{
    EndingController::bowserJrPosition = newPosition;
}

void BowserJr::endState()
{
    dragState();
}

bool BowserJr::endTransitState()
{
    if (dragTransitState()) {
        EndingController::cutsceneFlag = true;
        return true;
    }
    return false;
}

void BowserJr::complainState()
{
    if (model.frameController.finished() && switchState(END))
        return;
    if (model.frameController.getFrame() == 49)
        SND::playSFX(SFX_COMPLAIN, &position);
    model.update();
}

bool BowserJr::complainTransitState()
{
    model.pushAnimation(ANIMATION_COMPLAIN, BLEND_FRAMES, FrameCtrl::ONCE, FX32(1), 0);
    model.frameController.setFrame(0);
    EndingController::bowserJrComplained = true;
    return true;
}

void BowserJr::dragState()
{
    if (!EndingController::cutsceneEnded && !model.frameController.passing(45) && model.frameController.passing(10))
        SND::playSFX(SFX_DRAG, &position);

    if (stateID == DRAG && model.frameController.getFrame() == 0 && position.x >= COMPLAINS_AT) {
        EndingController::cutsceneFlag = false;
        switchState(COMPLAIN);
        return;
    }
    position.x += SPEED;
    model.update();
}

bool BowserJr::dragTransitState()
{
    model.pushAnimation(ANIMATION_DRAG, 0, FrameCtrl::LOOPING, FX32(1.5), 0);
    model.frameController.setFrame(0);
    return true;
}

void BowserJr::waitState()
{
    if (EndingController::cutsceneFlag)
        switchState(DRAG);
}

bool BowserJr::waitTransitState()
{
    return true;
}

void BowserJr::callState()
{
    static const StateFunction functions[STATE_COUNT] = {
        &BowserJr::waitState,
        &BowserJr::dragState,
        &BowserJr::complainState,
        &BowserJr::endState
    };
    if (stateID < STATE_COUNT)
        (this->*functions[stateID])();
}

bool BowserJr::switchState(s32 newState)
{
    static const TransitStateFunction functions[STATE_COUNT] = {
        &BowserJr::waitTransitState,
        &BowserJr::dragTransitState,
        &BowserJr::complainTransitState,
        &BowserJr::endTransitState
    };
    if (newState < STATE_COUNT && (this->*functions[newState])()) {
        stateID = newState;
        return true;
    }
    return false;
}

bool BowserJr::destroy()
{
    return true;
}

bool BowserJr::render()
{
    Vec3 scale(FX32(1), FX32(1), FX32(1));
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, -0x4000);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

bool BowserJr::update()
{
    callState();
    setPosition(position);
    return true;
}

bool BowserJr::setup()
{
    model.pushAnimation(ANIMATION_DRAG, 0, FrameCtrl::LOOPING, FX32(1.5), 0);
    model.frameController.setFrame(0);
    position = EndingController::bowserStartPosition;
    return true;
}

bool BowserJr::prepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_BOWSER_JR);
    return model.create(modelFile, FS::Cache::getFile(FILE_BOWSER_JR_ANIMATION), 0, 0, 0);
}

}
