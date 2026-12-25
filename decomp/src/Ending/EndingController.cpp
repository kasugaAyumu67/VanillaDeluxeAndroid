// ov008
#include "Ending/EndingController.hpp"
#include "Ending/Graphics.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/Gx.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

enum {
    FILE_BOWSER_ANIMATION = 0x430,
    FILE_BOWSER = 0x431,
    FILE_BOWSER_JR_ANIMATION = 0x432,
    FILE_SLIDESHOW_ANIMATION = 0x433,
    FILE_SLIDESHOW_FRONT = 0x434,
    FILE_SLIDESHOW_TEXTURE_ANIMATION = 0x435,
    FILE_SLIDESHOW_BACK = 0x49F,
    FILE_BOWSER_JR = 0x57E
};

#define HEAP_SIZE 0x200
#define TOTAL_FRAMES 16200              // of all pictures
#define TURN_FRAMES 65                  // from one to the next
#define LAST_SLIDE (End::SLIDE_COUNT - 1)       // shown twice as long

using End::SLIDE_COUNT;
using End::slides;

const ActorProfile EndingController::profile = { EndingController::construct, 0x13A, 0x131, NULL };

u32 EndingController::slidesCount = SLIDE_COUNT;
u32 EndingController::slideDuration = 1;

bool EndingController::cutsceneEnded;
bool EndingController::bowserJrComplained;
bool EndingController::cutsceneFlag;
Vec3 EndingController::bowserStartPosition(FX32(60), FX32(-176), FX32(-100));
Vec3 EndingController::bowserJrPosition;

EndingController::~EndingController()
{
}

s32 EndingController::onDestroy()
{
    slideshow.destroy();
    bowser.destroy();
    bowserJr.destroy();
    return 1;
}

s32 EndingController::onRender()
{
    slideshow.render();
    bowserJr.render();
    bowser.render();
    return 1;
}

s32 EndingController::onUpdate()
{
    slideshow.update();
    bowserJr.update();
    bowser.update();
    return 1;
}

s32 EndingController::onCreate()
{
    if (!prepareResourcesSafe(HEAP_SIZE, Memory::gameHeapPtr))
        return 0;
    cutsceneFlag = false;
    processSlidesCount();
    slideshow.setup();
    bowserJr.setup();
    bowser.setup();
    return 1;
}

bool EndingController::onPrepareResources()
{
    if (!slideshow.prepareResources())
        return false;
    if (!bowserJr.prepareResources())
        return false;
    return bowser.prepareResources();
}

void EndingController::renderModelTexture(fx32 z, NNSG3dResMdl* mdl, u32 texOfs, u32 palOfs)
{
    NNS_G3dGeFlushBuffer();
    const NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(mdl), 0);
    G3_TexImageParam(mat->texImageParam + (texOfs >> 3));
    G3_TexPlttBase(mat->texPlttBase + (palOfs >> 4));

    // 8 x 6 units for 256 x 192 pixels, around the middle of the screen.
    MtxFx43 view;
    MTX::setTranslation(Game::modelMatrix, FX32(128), FX32(-96), z);
    MTX::scale(Game::modelMatrix, FX32(32), FX32(32), FX32(32));
    MTX_Concat43(&Game::modelMatrix, &Game::viewMatrix, &view);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(&view);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);

    G3_PolygonAttr(1, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    G3_Normal(0, 0, FX16(1) - 1);
    G3_TexCoord(0, 0);
    G3_Vtx(FX16(-4), FX16(3), 0);
    G3_TexCoord(0, FX32(192));
    G3_Vtx(FX16(-4), FX16(-3), 0);
    G3_TexCoord(FX32(256), 0);
    G3_Vtx(FX16(4), FX16(3), 0);
    G3_TexCoord(FX32(256), FX32(192));
    G3_Vtx(FX16(4), FX16(-3), 0);
    G3_End();
    G3_PopMtx(1);
}

void EndingController::loadModelTexture(NNSG3dResMdl* mdl, const char* name, void* texData, u32 texSize, void* palData,
                                        u32 palSize)
{
    NNSG3dResMatData* mat = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(mdl), End::Graphics::getResourceIndex(mdl, name));
    u32 texAddress = End::Graphics::getTextureAddress(mat);
    u32 palAddress = End::Graphics::getPaletteAddress(mat);

    Game::flushDataCache(texData, texSize);
    GX_BeginLoadTex();
    GX_LoadTex(texData, texAddress, texSize);
    GX_EndLoadTex();

    Game::flushDataCache(palData, palSize);
    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(palData, palAddress, palSize);
    GX_EndLoadTexPltt();
}

bool EndingController::loadResources()
{
    bool slideshowLoaded = loadSlideshowResources();
    bool bowserLoaded = loadBowserResources();
    bool bowserJrLoaded = loadBowserJrResources();
    return slideshowLoaded && bowserLoaded && bowserJrLoaded;
}

bool EndingController::loadBowserJrResources()
{
    bool modelLoaded = FS::Cache::loadFile(FILE_BOWSER_JR, false) != NULL;
    bool animationLoaded = FS::Cache::loadFile(FILE_BOWSER_JR_ANIMATION, false) != NULL;
    return modelLoaded && animationLoaded;
}

bool EndingController::loadBowserResources()
{
    bool modelLoaded = FS::Cache::loadFile(FILE_BOWSER, false) != NULL;
    bool animationLoaded = FS::Cache::loadFile(FILE_BOWSER_ANIMATION, false) != NULL;
    return modelLoaded && animationLoaded;
}

bool EndingController::loadSlideshowResources()
{
    bool frontLoaded = FS::Cache::loadFile(FILE_SLIDESHOW_FRONT, false) != NULL;
    bool backLoaded = FS::Cache::loadFile(FILE_SLIDESHOW_BACK, false) != NULL;
    bool animationLoaded = FS::Cache::loadFile(FILE_SLIDESHOW_ANIMATION, false) != NULL;
    bool textureAnimationLoaded = FS::Cache::loadFile(FILE_SLIDESHOW_TEXTURE_ANIMATION, false) != NULL;
    return frontLoaded && backLoaded && animationLoaded && textureAnimationLoaded;
}

s32 EndingController::getNextSlideID(s32 slideID)
{
    for (s32 i = slideID + 1; (u32)i < SLIDE_COUNT; i++) {
        if (slideStageBeaten(i))
            return i;
    }
    return End::Slideshow::NO_SLIDE;
}

bool EndingController::getAlternatedSlideFlag(s32 slideID)
{
    s32 count = 0;
    for (s16 i = 0; i < SLIDE_COUNT; i++) {
        if (slideStageBeaten(i)) {
            if (i == slideID)
                return count & 1;
            count++;
        }
    }
    return false;
}

s32 EndingController::getFirstSlideID()
{
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        if (slideStageBeaten(i))
            return i;
    }
    return End::Slideshow::NO_SLIDE;
}

void EndingController::processSlidesCount()
{
    s32 count = 0;
    for (s32 i = 0; i < SLIDE_COUNT; i++) {
        if (slideStageBeaten(i))
            count++;
    }
    if (slideStageBeaten(LAST_SLIDE))
        count++;
    if (count == 0) {
        markSlideStageCompleted(0);
        count = 1;
    }
    setSlideshowConstants(count);
}

void EndingController::setSlideshowConstants(u32 count)
{
    slidesCount = count;
    slideDuration = TOTAL_FRAMES / count - TURN_FRAMES;
}

void EndingController::markSlideStageCompleted(s32 slide)
{
    markSlideStage(slide, true);
}

void EndingController::markSlideStage(s32 slide, bool completed)
{
    if (slide < 0 || slide >= SLIDE_COUNT)
        return;
    u8& flags = Save::mainSave.nodeFlags[slides[slide].world][slides[slide].node];
    if (slides[slide].needsStandardExit) {
        if (completed)
            flags |= MainSave::STANDARD_EXIT;
        else
            flags &= ~MainSave::STANDARD_EXIT;
    }
    else {
        if (completed)
            flags |= MainSave::NODE_COMPLETED;
        else
            flags &= ~MainSave::NODE_COMPLETED;
    }
}

bool EndingController::slideStageBeaten(s32 slide)
{
    if (slide < 0 || slide >= SLIDE_COUNT)
        return false;
    u8 flags = Save::mainSave.nodeFlags[slides[slide].world][slides[slide].node];
    if (slides[slide].needsStandardExit)
        return (flags & MainSave::STANDARD_EXIT) != 0;
    return (flags & MainSave::NODE_COMPLETED) != 0;
}

Object* EndingController::construct()
{
    return new EndingController;
}
