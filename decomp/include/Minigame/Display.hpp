#pragma once

#include "Nitro/Gx.hpp"

// What the minigames show on the two screens; the game itself has GFX and OAM for it.
namespace Minigame {

class FaderBase;

// Takes part in every frame. Without one all that is below happens.
class FrameHook {
public:
    virtual bool beginFrame();          // false: the sprites and the 3D picture stay
    virtual bool endFrame();            // after the scenes and actors have run
    virtual bool commitFrame();         // in the vertical blank; false: nothing else is done there
    virtual bool onVBlank();            // also when the frame isn't ready
};

extern FrameHook* frameHook;
extern FaderBase* resetFader;           // on the way to the start, after a soft reset
extern FaderBase* extraFader;           // never set
extern FaderBase* sceneFader;

void beginFrame();
void endFrame();
void commitFrame();
void onVBlank();
void initDisplay();
void onFrameBegun();                    // these two are empty
void onDisplayInitialized();
void updateResetFader();
void updateExtraFader();
void updateSceneFader();

// ---------------------------------------------------------------- backgrounds

extern u8 visiblePlanes;                // of the main screen, GX_PLANE_..., from the next frame on
extern u8 visiblePlanesSub;
extern u8 visibleWindows;              // only for the games: what they have again after a pause, bits
extern u8 visibleWindowsSub;

extern s16 bg0X, bg0Y;
extern s16 bg1X, bg1Y;
extern s16 bg2X, bg2Y;
extern s16 bg3X, bg3Y;
extern s16 subBG0X, subBG0Y;
extern s16 subBG1X, subBG1Y;
extern s16 subBG2X, subBG2Y;
extern s16 subBG3X, subBG3Y;

// The part of the background at the top left of the screen, also from the next frame on.
void setBG0Offset(s32 x, s32 y);
void setBG1Offset(s32 x, s32 y);
void setBG2Offset(s32 x, s32 y);
void setBG3Offset(s32 x, s32 y);
void setSubBG0Offset(s32 x, s32 y);
void setSubBG1Offset(s32 x, s32 y);
void setSubBG2Offset(s32 x, s32 y);
void setSubBG3Offset(s32 x, s32 y);

// ---------------------------------------------------------------- 3D

extern bool enabled3D;
extern bool swapPending;                // the frame's 3D picture is finished, but not shown yet

void init3D();                          // and the camera
void setup3D(s32 clearAlpha);
void beginFrame3D();
void endFrame3D();
void enable3D();
void disable3D();

// ---------------------------------------------------------------- sprites

enum Screen { TOP_SCREEN, BOTTOM_SCREEN };

#define SPRITE_COUNT 128
#define SPRITE_SIZE_MASK 0xC000C000     // GXOamAttr::attr01: shape and size

extern GXOamAttr* topSprites;
extern GXOamAttr* bottomSprites;
extern s32 topSpriteCount;
extern s32 bottomSpriteCount;
extern s32 topMatrixCount;
extern s32 bottomMatrixCount;
extern bool mainSpritesOnly;            // the other screen's are left alone

extern const u8 spriteWidths[3][4];     // by shape and size
extern const u8 spriteHeights[3][4];

void initSprites();
void clearSprites();
void drawSprite(s32 screen, s32 x, s32 y, s32 tile, s32 palette, u32 shapeSize, s32 priority);      // around x and y
u8 getSpriteWidth(s32 shape, s32 size);
u8 getSpriteHeight(s32 shape, s32 size);
void flushSprites();
void loadSprites();

}
