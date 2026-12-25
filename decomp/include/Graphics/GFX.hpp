#pragma once

#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

class View;
class WindowCtrl;

// What all scenes share of the screens: each frame's beginning and end, the 2D backgrounds, the 3D engine's light.
namespace GFX {

void init();
void onInit();                      // empty, as the next one
void onBeginFrame();
void init3D();
bool beginFrame();                  // of drawing; always true
void resetOAM();
void commitFrame();                 // in the vertical blank: shows the new places of the backgrounds and sprites
void reset3D();                     // empties the geometry engine when it is on
void updateFader();
void updateWindows();
void callFrameHook();

extern void (*frameHook)();         // called at the beginning of every frame; nothing sets one
extern WindowCtrl* activeWindows;   // updated every frame
extern s32 sortMode;                // GXSortMode and GXBufferMode of the frame's 3D picture
extern s32 bufferMode;

// ---------------------------------------------------------------- backgrounds

enum BGMode {                       // two bits for each background, the first in the lowest
    BG_OFF,                         // left alone
    BG_SCROLL,
    BG_AFFINE,                      // only BG2 and BG3
    BG_MODE_MASK = 3
};
#define GFX_BG_MODE(bg, mode) ((mode) << (bg) * 2)

void initBackgrounds();
void updateBackgrounds();

extern u32 bgModes;
extern fx32 bgX[4];                 // the place in the background at the top left of the screen
extern fx32 bgY[4];
extern fx32 bgShakeX[4];            // added
extern fx32 bgShakeY[4];
extern const MtxFx22* bgMatrices[2];    // of BG2 and BG3
extern s16 bgCenterX[2];            // what the matrices leave in place
extern s16 bgCenterY[2];

// ---------------------------------------------------------------- 3D

#define TOON_TABLE_SIZE 32

void setViewMatrix(const MtxFx43& matrix);
void setLighting(u32 type);         // one of the kinds in lightingTable
void setLightVector(s32 light, Vec3 direction);
void updateGlbMaterial();           // hands the colors below to the 3D library
void resetToonTable();
void updateToonTable();             // moves the colors of Starman on

struct Lighting {
    s16 directionX;
    s16 directionY;
    s16 directionZ;
    u16 light;
    u16 diffuse;
    u16 ambient;
    u16 emission;
};
CHECK_SIZEOF(Lighting, 0xE);

enum { LIGHTING_COUNT = 6 };
extern const Lighting lightingTable[LIGHTING_COUNT];

extern View* camera;                // an OrthoView, a PerspView or a FixedOrthoView
extern MtxFx43 cameraRotation;      // turns things towards the camera
extern fx32 cameraScale;            // how much an orthographic camera shows, 1 for a screen

extern u16 lightColors[4];
extern Vec3 lightVectors[4];
extern u16 diffuseColor;            // of the models that have no colors of their own
extern u16 ambientColor;
extern u16 emissionColor;
extern u16 toonTable[TOON_TABLE_SIZE];
extern u32 toonTableTimer;

}
