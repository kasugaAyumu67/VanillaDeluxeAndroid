#pragma once

#include "Ending/Bowser.hpp"
#include "Ending/BowserJr.hpp"
#include "Ending/Slideshow.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"

// Object 0x13A: all that is on the ending's upper screen, and which pictures there are.
class EndingController : public Actor {
public:
    End::Bowser bowser;
    End::BowserJr bowserJr;
    End::Slideshow slideshow;

    EndingController() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~EndingController();

    static Object* construct();

    // The whole screen with the material's texture, without the model. The offsets are added to its place in the video
    // memory.
    static void renderModelTexture(fx32 z, NNSG3dResMdl* mdl, u32 texOfs, u32 palOfs);
    static void loadModelTexture(NNSG3dResMdl* mdl, const char* name, void* texData, u32 texSize, void* palData,
                                 u32 palSize);

    // Only slides of completed stages count. -1: there is none.
    static s32 getFirstSlideID();
    static s32 getNextSlideID(s32 slideID);
    static bool getAlternatedSlideFlag(s32 slideID);        // it is the second, fourth... of them
    static void processSlidesCount();
    static void setSlideshowConstants(u32 count);

    static void markSlideStageCompleted(s32 slide);
    static void markSlideStage(s32 slide, bool completed);
    static bool slideStageBeaten(s32 slide);

    static bool loadResources();
    static bool loadBowserJrResources();
    static bool loadBowserResources();
    static bool loadSlideshowResources();

    static const ActorProfile profile;

    static bool cutsceneFlag;           // first: the slides are over, then: Bowser Jr. goes on after complaining
    static bool cutsceneEnded;
    static bool bowserJrComplained;
    static Vec3 bowserJrPosition;
    static Vec3 bowserStartPosition;
    static u32 slidesCount;
    static u32 slideDuration;           // frames, without the turn to the next
};
CHECK_SIZEOF(EndingController, 0xA5C);
