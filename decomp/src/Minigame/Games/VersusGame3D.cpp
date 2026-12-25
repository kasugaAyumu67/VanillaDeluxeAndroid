// ov129
#include "Minigame/VersusGame.hpp"
#include "Game/Game.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/ShapeFader.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Net/Net.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define LIGHT_DIRECTION FX16(-0.70703125)
#define SPRITE_TILES_OFFSET 0x4000                          // of the common sprites, tile 0x200
#define SPRITE_PALETTE_OFFSET 0x100                         // palette 8
#define SPRITE_PALETTE_SIZE 0x100

// What the 3D engine draws into a bank for the next frame: the whole screen, its own picture with the sprites.
#define CAPTURE_INTO_C 0x80360010
#define CAPTURE_INTO_D 0x80330010

#define CAPTURE_SPRITE_SIZE 64
#define SPRITE_BITMAP 0xC00                                 // no tiles, a color for each pixel
#define SPRITE_BITMAP_ALPHA(alpha) ((alpha) << 12)          // in the place of the palette
#define GX_OBJVRAMMODE_BMP_2D_W256 0x20

Camera* VersusGameDouble3D::lowerCamera;
Camera* VersusGameDouble3D::currentCamera;
u16* VersusGameDouble3D::spritePalette;
void* VersusGameDouble3D::spriteTiles;
Camera* VersusGameDouble3D::upperCamera;
GXOamAttr VersusGameDouble3D::captureSprites[SPRITE_COUNT];

// ---------------------------------------------------------------- VersusGame3D

void VersusGame3D::loadCasinoBackground()
{
    void* tiles = FS::loadExtFile(FILE_CARD_BACKGROUND_TILES);
    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 5, 0));
    MI_UncompressLZ16(tiles, G2S_GetBG3CharPtr());
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_CARD_BACKGROUND_PALETTE);
    GXS_LoadBGPltt(palette, 0x60, 0x1A0);
    FS::unloadFile(palette);
    void* screen = FS::loadExtFile(FILE_CARD_BACKGROUND_LOWER);
    GXS_LoadBG3Scr(screen, 0, 0x800);
    FS::unloadFile(screen);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
}

void VersusGame3D::loadCasinoBackgroundAbove()
{
    void* tiles = FS::loadExtFile(FILE_CARD_BACKGROUND_TILES);
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Control(GX_BGCNT(0, 0, 2, 5, 0));
    MI_UncompressLZ16(tiles, G2_GetBG3CharPtr());
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_CARD_BACKGROUND_PALETTE);
    GX_LoadBGPltt(palette, 0x60, 0x1A0);
    FS::unloadFile(palette);
    void* screen = FS::loadExtFile(FILE_CARD_BACKGROUND_UPPER);
    GX_LoadBG3Scr(screen, 0, 0x800);
    FS::unloadFile(screen);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(1);
}

s32 VersusGame3D::get3DMode()
{
    return SINGLE_3D;
}

void VersusGame3D::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        NNS_G3dGlbLightVector(0, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    }
    VersusGame::postDestroy(state);
}

bool VersusGame3D::preRender()
{
    if (!VersusGame::preRender())
        return false;
    Particle::Handler::renderParticles();
    return true;
}

bool VersusGame3D::preUpdate()
{
    if (!VersusGame::preUpdate())
        return false;
    if (Math::frameCounter & 1)
        particles.updateParticles();
    return true;
}

void VersusGame3D::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        particles.init(0);
    VersusGame::postCreate(state);
}

void VersusGame3D::setupDisplay()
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
    void* tiles = FS::loadExtFile(FILE_VERSUS_SPRITE_TILES);
    MI_UncompressLZ16(tiles, (void*)(GX_VRAM_OBJ + SPRITE_TILES_OFFSET));
    MI_UncompressLZ16(tiles, (void*)(GXS_VRAM_OBJ + SPRITE_TILES_OFFSET));
    FS::unloadFile(tiles);
    void* palette = FS::loadExtFile(FILE_VERSUS_SPRITE_PALETTE);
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

// ---------------------------------------------------------------- the sounds

s32 VersusSound::getPan3D(fx32 x)
{
    return Sound::getPan(x + FX32(128));
}

void VersusSound::playSFX3D(u32 sfxID, fx32 x, s32 pitch)
{
    Sound::playSFX(sfxID, Sound::SET_PITCH | Sound::SET_PAN, 0, pitch, Sound::getPan(x + FX32(128)));
}

const u8 firstVoices[4] = { Sound::VOICE_JUMP_S0, Sound::VOICE_JUMP_S0_L, Sound::VOICE_JUMP_S0_W, Sound::VOICE_JUMP_S0_Y };

void VersusSound::playVoice3D(s32 player, s32 voiceID, fx32 x)
{
    Sound::playSound(Sound::VOICE_ARCHIVE, voiceID + firstVoices[player], Sound::SET_PAN, 0, 0, getPan3D(x));
}

void VersusSound::playSFX3D(u32 sfxID, fx32 x)
{
    Sound::playSFXAt(sfxID, x + FX32(128));
}

// ---------------------------------------------------------------- VersusGameDouble3D

VersusGameDouble3D::VersusGameDouble3D()
{
}

VersusGameDouble3D::~VersusGameDouble3D()
{
}

s32 VersusGameDouble3D::get3DMode()
{
    return DOUBLE_3D;
}

bool VersusGameDouble3D::onVBlank()
{
    return VersusGame::onVBlank();
}

bool VersusGameDouble3D::commitFrame()
{
    if (!VersusGame::commitFrame())
        return false;
    if (isPaused())
        return true;
    if (!swapPending)
        return false;
    if (screen3D == ON_LOWER) {
        screen3D = ON_UPPER;
        currentCamera = upperCamera;
    } else {
        screen3D = ON_LOWER;
        currentCamera = lowerCamera;
    }
    currentCamera->apply();
    if (screen3D == ON_UPPER) {
        showLowerPicture();
    } else {
        showUpperPicture();
        if (!pictureCaptured) {
            pictureCaptured = true;
            visiblePlanesSub &= ~GX_PLANE_BG2;
        }
        if (!noSubScreenWindows) {
            GXS_SetVisibleWnd(0);
            noSubScreenWindows = true;
        }
    }
    return true;
}

void VersusGameDouble3D::postDestroy(BaseReturnState state)
{
    if (state == STATE_SUCCESS) {
        G3_LightVector(0, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        G3_LightColor(0, GX_COLOR_WHITE);
        G3_LightVector(1, 0, LIGHT_DIRECTION, LIGHT_DIRECTION);
        G3_LightColor(1, GX_COLOR_WHITE);
        showAllSprites();
        FS::unloadFile(spriteTiles);
        FS::unloadFile(spritePalette);
    }
    noSubScreenWindows = false;
    VersusGame::postDestroy(state);
}

void VersusGameDouble3D::postRender(BaseReturnState state)
{
    // Too late for this frame's vertical blank: into the next one.
    s32 line = REG_VCOUNT;
    if (line >= GX_LCD_HEIGHT - 6 && line <= GX_LCD_HEIGHT) {
        while (REG_VCOUNT < GX_LCD_HEIGHT)
            ;
    }
    Scene::postRender(state);
}

bool VersusGameDouble3D::preRender()
{
    if (!VersusGame::preRender())
        return false;
    Particle::Handler::renderParticles();
    return true;
}

bool VersusGameDouble3D::preUpdate()
{
    if (!VersusGame::preUpdate())
        return false;
    if (Math::frameCounter & 1)
        particles.updateParticles();
    return true;
}

void VersusGameDouble3D::postCreate(BaseReturnState state)
{
    if (state == STATE_SUCCESS)
        particles.init(0);
    pictureCaptured = false;
    VersusGame::postCreate(state);
}

bool VersusGameDouble3D::preCreate()
{
    if (!VersusGame::preCreate())
        return false;
    unkEFC = 0;
    return true;
}

void VersusGameDouble3D::showAllSprites()
{
    mainSpritesOnly = false;
}

void VersusGameDouble3D::setupDisplay()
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
    spriteTiles = FS::loadExtFile(FILE_VERSUS_SPRITE_TILES);
    MI_UncompressLZ16(spriteTiles, (void*)(GX_VRAM_OBJ + SPRITE_TILES_OFFSET));
    spritePalette = (u16*)FS::loadExtFile(FILE_VERSUS_SPRITE_PALETTE);
    GX_LoadOBJPltt(spritePalette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    GXS_LoadOBJPltt(spritePalette, SPRITE_PALETTE_OFFSET, SPRITE_PALETTE_SIZE);
    initTextureMemory();
    initBanners();
    setupCaptureSprites();
    Game::setFrameLength(1);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(5);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    if (Net::localAid != 0xFF)
        lowerCamera = &((VersusGameDouble3D*)current)->cameras[Net::localAid][ON_LOWER];
    if (Net::localAid != 0xFF)
        upperCamera = &((VersusGameDouble3D*)current)->cameras[Net::localAid][ON_UPPER];
    currentCamera = lowerCamera;
}

void VersusGameDouble3D::setupCaptureSprites()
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
void VersusGameDouble3D::showLowerPicture()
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
void VersusGameDouble3D::showUpperPicture()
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

}
