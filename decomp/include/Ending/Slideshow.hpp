#pragma once

#include "Graphics/Animation.hpp"

namespace End {

// A picture of a stage; there are two for towers and castles.
struct Slide {
    u32 fileID;
    char stage[20];
    bool needsStandardExit;         // MainSave::STANDARD_EXIT, not NODE_COMPLETED
    u8 world;
    u8 node;
};
CHECK_SIZEOF(Slide, 0x1C);

enum { SLIDE_COUNT = 105 };

extern const Slide slides[SLIDE_COUNT];

// Shows the pictures of all completed stages one after the other, as long as the music plays. Two models turn from one
// to the next; the texture has room for two pictures.
class Slideshow {
public:
    typedef void (Slideshow::*StateFunction)();
    typedef bool (Slideshow::*TransitStateFunction)();

    enum State { INIT, SLIDE, END, STATE_COUNT };
    enum { NO_SLIDE = -1, TEXTURE_SIZE = 0x10000, PALETTE_SIZE = 0x200 };

    ModelAnm frontModel;
    ModelAnm backModel;
    AnimationCtrl textureAnimation;
    u16 slideTimer;
    s16 currentSlide;
    u16 textureDelayTimer;          // frames that the slide has waited for its picture
    u8 unk182;
    bool setupNextSlide;            // the next picture is on its way to the video memory
    bool lastSlide;                 // the one that turns now has nothing behind it
    bool finished;
    bool loadingSlide;              // the models don't turn yet
    void* slide;
    void* newOverlay;
    u16 longSlides;                 // the first ones, shown one frame longer
    u16 shownSlides;
    u8 useSecondTexture;            // 0 or 1: which half of the texture is in front
    s32 stateID;                    // State

    Slideshow() {}
    ~Slideshow() {}

    bool setup();
    bool update();
    bool render();
    bool destroy();
    bool prepareResources();

    void loadSlide(u32 fileID);
    void unloadSlide();
    void* getSlide();
    void* getSlidePalette() { return (u8*)getSlide() + TEXTURE_SIZE; }

    void loadNewOverlay();          // the word "New", for pictures nobody has seen
    void unloadNewOverlay();
    void applyNewOverlay();

    bool switchState(s32 newState);
    void callState();
    void initState();
    void slideState();
    void endState();
    bool initTransitState();
    bool slideTransitState();
    bool endTransitState();

    static const u32 cacheTextureOffsets[2];
    static const u32 cachePaletteOffsets[2];
    static const char materialName[];
};
CHECK_SIZEOF(Slideshow, 0x19C);

}
