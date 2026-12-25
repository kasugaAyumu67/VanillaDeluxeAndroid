// ov008
#include "Ending/Slideshow.hpp"
#include "Ending/EndingController.hpp"
#include "Ending/Graphics.hpp"
#include "Ending/SubScreen.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Save.hpp"

enum {
    FILE_ANIMATION = 0x433,
    FILE_FRONT_MODEL = 0x434,
    FILE_TEXTURE_ANIMATION = 0x435,
    FILE_BACK_MODEL = 0x49F,
    FILE_COVER = 0x4A0,                 // the first picture
    FILE_NEW_OVERLAY = 0x4A1
};

#define TOTAL_FRAMES 16200
#define TURN_FRAMES 65
#define TEXTURE_DELAY 5

#define PICTURE_WIDTH 256
#define OVERLAY_SIZE 64                 // width and height
#define OVERLAY_X 182
#define OVERLAY_Y 128
#define OVERLAY_COLORS 4

namespace End {

const u32 Slideshow::cacheTextureOffsets[2] = { 0, TEXTURE_SIZE };
const u32 Slideshow::cachePaletteOffsets[2] = { 0, PALETTE_SIZE };
const char Slideshow::materialName[] = "mat_s_roll";

void Slideshow::endState()
{
}

bool Slideshow::endTransitState()
{
    return true;
}

void Slideshow::slideState()
{
    u32 slideID = currentSlide;
    if (!setupNextSlide && slideID < SLIDE_COUNT) {
        u32 index = slideID % SLIDE_COUNT;
        loadSlide(slides[index].fileID);
        s32 half = (EndingController::getAlternatedSlideFlag(currentSlide) + 1) & 1;
        void* texture = getSlide();
        void* palette = getSlidePalette();
        if (Save::mainSave.completion & MainSave::STORY_COMPLETED
            && !(Save::mainSave.seenLevelImages[index >> 5] >> (index & 31) & 1))
            applyNewOverlay();
        if (Graphics::cacheModelTexture(frontModel.data, materialName, texture, TEXTURE_SIZE, palette, PALETTE_SIZE,
                                        cacheTextureOffsets[half], cachePaletteOffsets[half]))
            setupNextSlide = true;
    }

    if (frontModel.finished()) {
        if (currentSlide == NO_SLIDE && switchState(END)) {
            finished = true;
            return;
        }
        unloadSlide();
        if (slideTimer != 0)
            slideTimer--;
        if (slideTimer == 0) {
            s16 lastSlideID = currentSlide;
            currentSlide = EndingController::getNextSlideID(lastSlideID);
            if (switchState(SLIDE)) {
                if (currentSlide == NO_SLIDE)
                    lastSlide = true;
                return;
            }
            currentSlide = lastSlideID;
        }
    }

    if (!Graphics::hasCachedData() && textureDelayTimer >= TEXTURE_DELAY) {
        if (lastSlide)
            EndingController::cutsceneFlag = true;
        loadingSlide = false;
        frontModel.update();
        backModel.update();
    }
    else {
        textureDelayTimer++;
    }
}

bool Slideshow::slideTransitState()
{
    loadingSlide = true;
    if (currentSlide == NO_SLIDE)
        useSecondTexture = (useSecondTexture + 1) & 1;
    else
        useSecondTexture = EndingController::getAlternatedSlideFlag(currentSlide);

    frontModel.init(0, FrameCtrl::ONCE, FX32(1), 0);
    backModel.init(0, FrameCtrl::ONCE, FX32(1), 0);
    frontModel.setFrame(0);
    backModel.setFrame(0);
    textureAnimation.init(0, FrameCtrl::ONCE, 0, 1);
    textureAnimation.setFrame(useSecondTexture);

    if (shownSlides < longSlides)
        slideTimer = EndingController::slideDuration + 1;
    else
        slideTimer = EndingController::slideDuration;
    if (currentSlide == SLIDE_COUNT - 1)
        slideTimer *= 2;
    setupNextSlide = false;
    textureDelayTimer = 0;
    shownSlides++;
    return true;
}

void Slideshow::initState()
{
    if (SubScreen::shownFirstPage())
        switchState(SLIDE);
}

bool Slideshow::initTransitState()
{
    loadingSlide = true;
    shownSlides = 0;
    longSlides = TOTAL_FRAMES - (EndingController::slideDuration + TURN_FRAMES) * EndingController::slidesCount;
    loadSlide(FILE_COVER);
    void* texture = getSlide();
    EndingController::loadModelTexture(frontModel.data, materialName, texture, TEXTURE_SIZE, getSlidePalette(),
                                       PALETTE_SIZE);
    unloadSlide();
    currentSlide = EndingController::getFirstSlideID();
    return true;
}

void Slideshow::callState()
{
    static const StateFunction functions[STATE_COUNT] = {
        &Slideshow::initState,
        &Slideshow::slideState,
        &Slideshow::endState
    };
    if (stateID < STATE_COUNT)
        (this->*functions[stateID])();
}

bool Slideshow::switchState(s32 newState)
{
    static const TransitStateFunction functions[STATE_COUNT] = {
        &Slideshow::initTransitState,
        &Slideshow::slideTransitState,
        &Slideshow::endTransitState
    };
    if (newState < STATE_COUNT && (this->*functions[newState])()) {
        stateID = newState;
        return true;
    }
    return false;
}

void Slideshow::applyNewOverlay()
{
    const u8* overlay = (const u8*)newOverlay;
    if (overlay == NULL)
        return;

    // Its colors take the place of the picture's first ones; color 0 is transparent.
    const u16* colors = (const u16*)(overlay + OVERLAY_SIZE * OVERLAY_SIZE);
    u16* palette = (u16*)getSlidePalette();
    for (u32 i = 1; i <= OVERLAY_COLORS; i++)
        palette[i - 1] = colors[i];

    u8* picture = (u8*)getSlide();
    for (u32 x = 0; x < OVERLAY_SIZE; x++) {
        for (u32 y = 0; y < OVERLAY_SIZE; y++) {
            u8 color = overlay[y * OVERLAY_SIZE + x];
            if (color != 0)
                picture[(y + OVERLAY_Y) * PICTURE_WIDTH + OVERLAY_X + x] = color - 1;
        }
    }
}

void Slideshow::unloadNewOverlay()
{
    if (newOverlay != NULL) {
        FS::unloadFile(newOverlay);
        newOverlay = NULL;
    }
}

void Slideshow::loadNewOverlay()
{
    if (newOverlay == NULL)
        newOverlay = FS::loadFileLZ77(FILE_NEW_OVERLAY);
}

void* Slideshow::getSlide()
{
    if (slide != NULL)
        return slide;
    return NULL;
}

void Slideshow::unloadSlide()
{
    if (slide != NULL) {
        FS::unloadFile(slide);
        slide = NULL;
    }
}

void Slideshow::loadSlide(u32 fileID)
{
    if (slide == NULL)
        slide = FS::loadFileLZ77(fileID);
}

bool Slideshow::destroy()
{
    Graphics::clearCache();
    unloadSlide();
    unloadNewOverlay();
    return true;
}

bool Slideshow::render()
{
    if (!finished) {
        if (loadingSlide) {
            EndingController::renderModelTexture(0, frontModel.data, cacheTextureOffsets[useSecondTexture],
                                                 cachePaletteOffsets[useSecondTexture]);
        }
        else {
            static const Vec3 frontPosition(FX32(128), FX32(-96), 0);
            static const Vec3 backPosition(FX32(128), FX32(-96), FX32(4));
            Vec3 scale(FX32(1), FX32(1), FX32(1));
            MTX::setTranslation(Game::modelMatrix, frontPosition.x, frontPosition.y, frontPosition.z);
            frontModel.drawAt(Game::modelMatrix, &scale);
            MTX::setTranslation(Game::modelMatrix, backPosition.x, backPosition.y, backPosition.z);
            backModel.drawAt(Game::modelMatrix, &scale);
        }
    }
    if (!lastSlide) {
        u8 half = (useSecondTexture + 1) & 1;
        EndingController::renderModelTexture(FX32(-1), frontModel.data, cacheTextureOffsets[half],
                                             cachePaletteOffsets[half]);
    }
    return true;
}

bool Slideshow::update()
{
    callState();
    return true;
}

bool Slideshow::setup()
{
    slide = NULL;
    loadNewOverlay();
    switchState(INIT);
    return true;
}

bool Slideshow::prepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_FRONT_MODEL);
    if (!frontModel.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    modelFile = FS::Cache::getFile(FILE_BACK_MODEL);
    if (!backModel.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return textureAnimation.createCtrl(&frontModel.renderObj, FS::Cache::getFile(FILE_TEXTURE_ANIMATION), 0,
                                       frontModel.texture);
}

}
