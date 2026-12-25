// ov008
#include "Ending/Bowser.hpp"
#include "Ending/BowserJr.hpp"
#include "Ending/EndingController.hpp"
#include "Ending/MainScreen.hpp"
#include "Ending/SubScreen.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Save.hpp"

enum { FILE_BOWSER_ANIMATION = 0x430, FILE_BOWSER = 0x431 };
enum { ANIMATION_REST, ANIMATION_DRAGGED };
enum { SFX_FADE = 0x19B };

#define FADES_AT FX32(180)
#define FADE_FRAMES 75
#define END_FRAMES 60                   // the picture stays dark
#define BLEND_FRAMES 4

namespace End {

void Bowser::endState()
{
    position = BowserJr::getPosition();
    model.update();
    if (position.x < FADES_AT)
        return;

    if (!startedFading) {
        fader.fadingTarget[Game::localPlayerID] |= Fader::MAIN_SCREEN;
        fader.fadingTarget[Game::localPlayerID] &= ~Fader::SUB_SCREEN;
        fader.setupSceneFading(Fader::FADE_MASK, false, false);
        fader.fadingTarget[0] |= Fader::MAIN_SCREEN;
        fader.fadingTarget[0] &= ~Fader::SUB_SCREEN;
        fader.updateFadeOut(FADE_FRAMES, 0);
        startedFading = true;
        fader.fadingMode = FadeMask::MODE_ENDING;

        // The pictures aren't new any more.
        s32 slideID = EndingController::getFirstSlideID();
        while (slideID != Slideshow::NO_SLIDE) {
            u32 slide = (u32)slideID % SLIDE_COUNT;
            if (slide < 128)
                Save::mainSave.seenLevelImages[slide >> 5] |= 1 << (slide & 31);
            slideID = EndingController::getNextSlideID((s16)slideID);
        }
        SubScreen::enableBGFade();
        SND::playSFX(SFX_FADE, NULL);
    }

    if (!startedFading || fader.fadingState[0] & Fader::FADING_OUT || endTimer == END_FRAMES)
        return;
    if (endTimer == 0)
        EndingController::cutsceneEnded = true;
    if (endTimer < END_FRAMES) {
        endTimer++;
        if (endTimer == END_FRAMES) {
            MainScreen::setStoryCompleted();
            EndingController::cutsceneFlag = false;
            cutsceneEnd = true;
        }
    }
}

bool Bowser::endTransitState()
{
    model.pushAnimation(ANIMATION_DRAGGED, BLEND_FRAMES, FrameCtrl::LOOPING, FX32(1.5), 0);
    model.frameController.setFrame(0);
    return true;
}

void Bowser::complainState()
{
    if (EndingController::cutsceneFlag && switchState(END))
        return;
    model.update();
}

bool Bowser::complainTransitState()
{
    model.pushAnimation(ANIMATION_REST, BLEND_FRAMES, FrameCtrl::ONCE, FX32(1), 0);
    model.frameController.setFrame(0);
    return true;
}

void Bowser::draggedState()
{
    position = BowserJr::getPosition();
    if (!EndingController::cutsceneFlag && switchState(COMPLAIN))
        return;
    model.update();
}

bool Bowser::draggedTransitState()
{
    model.pushAnimation(ANIMATION_DRAGGED, 0, FrameCtrl::LOOPING, FX32(1.5), 0);
    model.frameController.setFrame(0);
    return true;
}

void Bowser::waitState()
{
    if (EndingController::cutsceneFlag)
        switchState(DRAGGED);
}

bool Bowser::waitTransitState()
{
    return true;
}

void Bowser::callState()
{
    static const StateFunction functions[STATE_COUNT] = {
        &Bowser::waitState,
        &Bowser::draggedState,
        &Bowser::complainState,
        &Bowser::endState
    };
    if (stateID < STATE_COUNT)
        (this->*functions[stateID])();
}

bool Bowser::switchState(s32 newState)
{
    static const TransitStateFunction functions[STATE_COUNT] = {
        &Bowser::waitTransitState,
        &Bowser::draggedTransitState,
        &Bowser::complainTransitState,
        &Bowser::endTransitState
    };
    if (newState < STATE_COUNT && (this->*functions[newState])()) {
        stateID = newState;
        return true;
    }
    return false;
}

bool Bowser::destroy()
{
    return true;
}

bool Bowser::render()
{
    Vec3 scale(FX32(1), FX32(1), FX32(1));
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, -0x4000);
    model.drawAt(Game::modelMatrix, &scale);
    if (startedFading && !cutsceneEnd)
        fader.update();
    return true;
}

bool Bowser::update()
{
    callState();
    return true;
}

bool Bowser::setup()
{
    model.pushAnimation(ANIMATION_DRAGGED, 0, FrameCtrl::LOOPING, FX32(1.5), 0);
    model.frameController.setFrame(0);
    position = EndingController::bowserStartPosition;
    return true;
}

bool Bowser::prepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_BOWSER);
    return model.create(modelFile, FS::Cache::getFile(FILE_BOWSER_ANIMATION), 0, 0, 0);
}

}
