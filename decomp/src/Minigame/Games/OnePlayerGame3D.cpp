// ov128
#include "Minigame/OnePlayerGame.hpp"
#include "Game/Game.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define LIGHT_DIRECTION FX16(-0.70703125)
#define SPRITE_TILES_OFFSET 0x4000                          // of the common sprites, tile 0x200
#define SPRITE_PALETTE_OFFSET 0x100                         // palette 8
#define SPRITE_PALETTE_SIZE 0x100

// The files of the background of the games with coins.
#define FILE_CASINO_TILES 0xCD00
#define FILE_CASINO_PALETTE 0xCD01
#define FILE_CASINO_SCREEN 0xCD02

// What the 3D engine draws into a bank for the next frame: the whole screen, its own picture with the sprites.
#define CAPTURE_INTO_C 0x80360010
#define CAPTURE_INTO_D 0x80330010

#define CAPTURE_SPRITE_SIZE 64
#define SPRITE_BITMAP 0xC00                                 // no tiles, a color for each pixel
#define SPRITE_BITMAP_ALPHA(alpha) ((alpha) << 12)          // in the place of the palette
#define GX_OBJVRAMMODE_BMP_2D_W256 0x20

Camera* OnePlayerGameDouble3D::lowerCamera;
Camera* OnePlayerGameDouble3D::currentCamera;
u16* OnePlayerGameDouble3D::spritePalette;
void* OnePlayerGameDouble3D::spriteTiles;
Camera* OnePlayerGameDouble3D::upperCamera;
GXOamAttr OnePlayerGameDouble3D::captureSprites[SPRITE_COUNT];

// ---------------------------------------------------------------- OnePlayerGameDouble3D

OnePlayerGameDouble3D::~OnePlayerGameDouble3D()
{
}

void OnePlayerGameDouble3D::closePauseScreen()
{
    GX_SetBankForSubBG(subBGBanks);
    mainSpritesOnly = true;
    OnePlayerGame::closePauseScreen();
    loadCaptureSprites();
    if (screen3D == ON_UPPER) {
        showLowerPicture();
    } else {
        showUpperPicture();
        if (!noSubScreenWindows)
            noSubScreenWindows = true;
    }
}

void OnePlayerGameDouble3D::openPauseScreen()
{
    resetSubScreen();
    mainSpritesOnly = false;
    subBGBanks = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_H);
    OnePlayerGame::openPauseScreen();
}

void OnePlayerGameDouble3D::resume()
{
    OnePlayerGame::resume();
}

void OnePlayerGameDouble3D::pause()
{
    OnePlayerGame::pause();
}

s32 getPan3D(fx32 x)
{
    return Sound::getPan(x + FX32(128));
}

const u8 firstVoices[4] = {
    Sound::VOICE_JUMP_S0, Sound::VOICE_JUMP_S0_L, Sound::VOICE_JUMP_S0_W, Sound::VOICE_JUMP_S0_Y
};

void playVoice3D(s32 player, s32 voiceID, fx32 x)
{
    Sound::playSound(Sound::VOICE_ARCHIVE, voiceID + firstVoices[player], Sound::SET_PAN, 0, 0, getPan3D(x));
}

s32 OnePlayerGameDouble3D::get3DMode()
{
    return DOUBLE_3D;
}

bool OnePlayerGameDouble3D::onVBlank()
{
    return OnePlayerGame::onVBlank();
}

bool OnePlayerGameDouble3D::commitFrame()
{
    if (!OnePlayerGame::commitFrame())
        return false;
    if (isPaused())
        return true;
    if (!swapPending)
        return false;
    screen3D = screen3D == ON_LOWER ? ON_UPPER : ON_LOWER;
    currentCamera = &cameras[screen3D];
    currentCamera->apply();
    if (screen3D == ON_UPPER) {
        showLowerPicture();
    } else {
        showUpperPicture();
        if (!noSubScreenWindows) {
            GXS_SetVisibleWnd(0);
            noSubScreenWindows = true;
        }
    }
    return true;
}

void OnePlayerGameDouble3D::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        NNS_G3dGlbLightVector(0, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
        NNS_G3dGlbLightVector(1, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        NNS_G3dGlbLightColor(1, GX_COLOR_WHITE);
        showAllSprites();
        FS::unloadFile(spriteTiles);
        FS::unloadFile(spritePalette);
    }
    noSubScreenWindows = false;
    OnePlayerGame::postDestroy(state);
}

void OnePlayerGameDouble3D::postRender(BaseReturnState state)
{
    // Too late for this frame's vertical blank: into the next one.
    s32 line = REG_VCOUNT;
    if (line >= GX_LCD_HEIGHT - 6 && line <= GX_LCD_HEIGHT) {
        while (REG_VCOUNT < GX_LCD_HEIGHT)
            ;
    }
    Scene::postRender(state);
}

bool OnePlayerGameDouble3D::preRender()
{
    if (!OnePlayerGame::preRender())
        return false;
    Particle::Handler::renderParticles();
    return true;
}

bool OnePlayerGameDouble3D::preUpdate()
{
    if (!OnePlayerGame::preUpdate())
        return false;
    if (Math::frameCounter & 1)
        particles.updateParticles();
    return true;
}

void OnePlayerGameDouble3D::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        particles.init(0);
    OnePlayerGame::postCreate(state);
}

bool OnePlayerGameDouble3D::preCreate()
{
    if (!OnePlayerGame::preCreate())
        return false;
    unk2EA8 = 0;
    return true;
}

void OnePlayerGameDouble3D::showAllSprites()
{
    mainSpritesOnly = false;
}

void OnePlayerGameDouble3D::setupDisplay()
{
    GXS_DispOn();
    visiblePlanes = GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_OBJ;
    resetBackgroundOffsets();
    Minigame::disableVRAMBanks();
    mainSpritesOnly = true;
    Scene::disableVRAMBanks();
    GX_SetBankForTex(GX_VRAM_A);
    GX_SetBankForTexPltt(GX_VRAM_G);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetBankForBGExtPltt(0);
    GX_SetBankForOBJ(GX_VRAM_E);
    GX_SetBankForBG(GX_VRAM_B);
    spriteTiles = FS::loadExtFile(FILE_GAME_SPRITE_TILES);
    MI_UncompressLZ16(spriteTiles, (void*)(GX_VRAM_OBJ + SPRITE_TILES_OFFSET));
    spritePalette = (u16*)FS::loadExtFile(FILE_GAME_SPRITE_PALETTE);
    GX_LoadOBJPltt(spritePalette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    GXS_LoadOBJPltt(spritePalette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    initTextureMemory();
    initBanners();
    setupCaptureSprites();
    Game::setFrameLength(1);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(5);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    currentCamera = &cameras[ON_LOWER];
    lowerCamera = &cameras[ON_LOWER];
    upperCamera = &cameras[ON_UPPER];
}

void OnePlayerGameDouble3D::onDisplaySetup()
{
    subBGBanks = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubBG(subBGBanks);
}

void OnePlayerGameDouble3D::resetSubScreen()
{
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetBankForSubBG(GX_VRAM_C);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
}

void OnePlayerGameDouble3D::loadCaptureSprites()
{
    GXS_LoadOAM(captureSprites, 0, sizeof(captureSprites));
}

void OnePlayerGameDouble3D::setupCaptureSprites()
{
    GXS_SetOBJVRamModeBmp(GX_OBJVRAMMODE_BMP_2D_W256);
    for (s32 i = 0; i < SPRITE_COUNT; i++) {
        captureSprites[i].attr01 = 0;
        captureSprites[i].attr23 = 0;
    }

    // Bitmaps of 64 x 64 pixels, side by side in a picture that is 256 pixels wide; places in it count in 8 pixels.
    s32 count = 0;
    for (s32 row = 0; row < GX_LCD_HEIGHT / CAPTURE_SPRITE_SIZE; row++) {
        for (s32 column = 0; column < GX_LCD_WIDTH / CAPTURE_SPRITE_SIZE; column++) {
            GXOamAttr* sprite = &captureSprites[count++];
            sprite->attr01 = SPRITE_64X64 | SPRITE_BITMAP | (column * CAPTURE_SPRITE_SIZE) << 16
                | (row * CAPTURE_SPRITE_SIZE);
            sprite->attr2 = SPRITE_BITMAP_ALPHA(15) | (row * 8 * 32 + column * 8);
        }
    }
    Game::flushDataCache(captureSprites, sizeof(captureSprites));
    GXS_LoadOAM(captureSprites, 0, sizeof(captureSprites));
}

// The upper screen shows the sprites, with what was captured into D.
void OnePlayerGameDouble3D::showLowerPicture()
{
    GX_SetDispSelect(false);
    GX_ResetBankForSubBG();
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetBankForLCDC(GX_VRAM_C);
    REG_DISPCAPCNT = CAPTURE_INTO_C;
    GXS_SetGraphicsMode(5);
    visiblePlanesSub |= GX_PLANE_OBJ;
    visiblePlanesSub &= ~GX_PLANE_BG2;
    GXS_SetVisiblePlane(visiblePlanesSub);
}

// The lower screen shows background 2, a bitmap in C.
void OnePlayerGameDouble3D::showUpperPicture()
{
    GX_SetDispSelect(true);
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForLCDC(GX_VRAM_D);
    REG_DISPCAPCNT = CAPTURE_INTO_D;
    visiblePlanesSub &= ~GX_PLANE_OBJ;
    visiblePlanesSub |= GX_PLANE_BG2;
    GXS_SetVisiblePlane(visiblePlanesSub);
    G2S_SetBG2Control(GX_BGCNT(1, GX_BGCNT_256_COLORS, 2, 1, 0));      // 256 x 256 pixels, a color in each
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
}

// ---------------------------------------------------------------- OnePlayerGame3D

OnePlayerGame3D::~OnePlayerGame3D()
{
}

void OnePlayerGame3D::loadCasinoBackground()
{
    void* tiles = FS::loadExtFile(FILE_CASINO_TILES);
    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 5, 0));
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_CASINO_PALETTE);
    GXS_LoadBGPltt(palette, 0x60, 0x1A0);
    FS::unloadFile(palette);
    void* screen = FS::loadExtFile(FILE_CASINO_SCREEN);
    GXS_LoadBG3Scr(screen, 0, 0x800);
    FS::unloadFile(screen);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
}

s32 OnePlayerGame3D::get3DMode()
{
    return SINGLE_3D;
}

void OnePlayerGame3D::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        NNS_G3dGlbLightVector(0, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    }
    OnePlayerGame::postDestroy(state);
}

bool OnePlayerGame3D::preRender()
{
    if (!OnePlayerGame::preRender())
        return false;
    Particle::Handler::renderParticles();
    return true;
}

bool OnePlayerGame3D::preUpdate()
{
    if (!OnePlayerGame::preUpdate())
        return false;
    if (Math::frameCounter & 1)
        particles.updateParticles();
    return true;
}

void OnePlayerGame3D::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        particles.init(0);
    OnePlayerGame::postCreate(state);
}

void OnePlayerGame3D::setupDisplay()
{
    GXS_DispOn();
    screenGap = 0;
    resetBackgroundOffsets();
    Minigame::disableVRAMBanks();
    visiblePlanes = GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_OBJ;
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetBankForBG(GX_VRAM_B);
    GX_SetBankForOBJ(GX_VRAM_E);
    GX_SetBankForTex(GX_VRAM_A);
    GX_SetBankForTexPltt(GX_VRAM_F);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    void* tiles = FS::loadExtFile(FILE_GAME_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)(GX_VRAM_OBJ + SPRITE_TILES_OFFSET));
    MI_UncompressLZ16(tiles, (void*)(GXS_VRAM_OBJ + SPRITE_TILES_OFFSET));
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_GAME_SPRITE_PALETTE);
    Game::flushDataCache(palette, SPRITE_PALETTE_SIZE);
    GX_LoadOBJPltt(palette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    GXS_LoadOBJPltt(palette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    FS::unloadFile(palette);
    initBanners();
    Game::setFrameLength(1);
    G3X_SetFog(false, 0, 2, FX32(1));
    initTextureMemory();
    removeBanners(Banner::ALL_KINDS);
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_LightColor(1, GX_COLOR_WHITE);
}

}
