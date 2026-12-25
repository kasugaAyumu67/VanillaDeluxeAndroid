// ov009
#include "Title/TitleDemo.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/View.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "Title/TitleBirds.hpp"
#include "Title/TitleBowserJr.hpp"
#include "Title/TitleCloud.hpp"
#include "Title/TitleFlower.hpp"
#include "Title/TitleLogoModel.hpp"
#include "Title/TitlePeach.hpp"
#include "Title/TitlePlayer.hpp"
#include "Title/TitleScene.hpp"
#include "Title/TitleShell.hpp"
#include "Title/TitleToads.hpp"

enum File {
    FILE_SKY_TILES = 0x6D,              // the backgrounds of "demo_castle"
    FILE_FAR_TILES = 0x90,
    FILE_NEAR_TILES = 0xB3,
    FILE_SKY_PALETTES = 0x121,
    FILE_FAR_PALETTES = 0x144,
    FILE_NEAR_PALETTES = 0x167,
    FILE_SKY_MAP = 0x1BF,
    FILE_FAR_MAP = 0x1E2,
    FILE_NEAR_MAP = 0x201,
    FILE_LOGO_PALETTE = 0x778           // d_2d_UI_O_menu_title_logo_o_u_ncl.bin
};

enum SpriteFiles { SPRITE_FILES_4 = 4, SPRITE_FILES_5 };

enum ObjectID {
    OBJECT_CLOUD = 0x131,
    OBJECT_BOWSER_JR,
    OBJECT_SHELL,
    OBJECT_PLAYER,
    OBJECT_PEACH,
    OBJECT_TOADS,
    OBJECT_LOGO_MODEL,
    OBJECT_FLOWER,
    OBJECT_BIRDS,
    OBJECT_CAMERA = 0x143
};

#define PLAYER_OPENING 4                // added to the character in the player's settings
#define PLAYER_LUIGI 3                  // the second player's settings

#define SKY_TILE_OFFSET 0x9000          // behind the tiles' first ones
#define NEAR_TILE_OFFSET 0x3000
#define FAR_TILE_OFFSET 0x4000
#define PALETTE_SIZE 0x200              // of 256 colors
#define FIRST_PALETTE 2
#define PALETTES_SIZE 0x2000            // 16 of them

#define MAP_SIZE 64                     // tiles, both ways
#define SCREEN_SIZE 32
#define BACKGROUND_Y FX32(288)

extern const MtxFx22 identityMatrix;
const MtxFx22 identityMatrix = { { { FX32(1), 0 }, { 0, FX32(1) } } };

u16 TitleDemo::backdropColor;
Object* TitleDemo::scene;
TitleDemo* TitleDemo::instance;
TitleDemo* TitleDemo::current;

template<class T> static inline T* spawn(TitleDemo* demo, u16 objectID, u32 settings)
{
    T* actor = (T*)Actor::spawnActor(objectID, settings, NULL, NULL, NULL, NULL);
    actor->demo = demo;
    return actor;
}

static inline void loadPalettes(const u8* palettes, s32 slot)
{
    Game::flushDataCache(palettes, PALETTES_SIZE);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(palettes + FIRST_PALETTE * PALETTE_SIZE, slot * PALETTES_SIZE + FIRST_PALETTE * PALETTE_SIZE,
                     PALETTES_SIZE - FIRST_PALETTE * PALETTE_SIZE);
    GX_EndLoadBGExtPltt();
}

void TitleDemo::spawnActors()
{
    u32 settings = character;
    if (scene->settings != TitleScene::SETTINGS_TITLE)
        settings |= PLAYER_OPENING;
    player = spawn<TitlePlayer>(this, OBJECT_PLAYER, settings);
    if (character == MARIO)
        luigi = spawn<TitlePlayer>(this, OBJECT_PLAYER, PLAYER_LUIGI);
    bowserJr = spawn<TitleBowserJr>(this, OBJECT_BOWSER_JR, scene->settings);
    cloud = spawn<TitleCloud>(this, OBJECT_CLOUD, 0);
    shell = spawn<TitleShell>(this, OBJECT_SHELL, 0);
    peach = spawn<TitlePeach>(this, OBJECT_PEACH, 0);
    toads = spawn<TitleToads>(this, OBJECT_TOADS, 0);
    logoModel = spawn<TitleLogoModel>(this, OBJECT_LOGO_MODEL, 0);
    leftFlower = spawn<TitleFlower>(this, OBJECT_FLOWER, 0);
    rightFlower = spawn<TitleFlower>(this, OBJECT_FLOWER, 1);
    birds = spawn<TitleBirds>(this, OBJECT_BIRDS, 0);
}

void TitleDemo::loadFiles()
{
    fader.create();
    TitleBowserJr::loadResources();
    TitleShell::loadResources();
    TitleLogoModel::loadResources();
    TitlePeach::loadResources();
    TitleCloud::loadResources();
    TitlePlayer::loadResources();
    TitleToads::loadResources();
    TitleFlower::loadResources();
    TitleBirds::loadResources();
    particles.init(Particle::Handler::CUTSCENE);
}

void TitleDemo::loadSprites()
{
    FS::Cache::activeFileCache = 0;
    OAM::setFilesUnloaded();
    OAM::curTileOffset = OAM::prevTileOffset;
    OAM::loadFilesToVRAM(SPRITE_FILES_4);
    OAM::loadFilesToVRAM(SPRITE_FILES_5);
    FS::loadOBJPalette(FILE_LOGO_PALETTE, 0, true);
}

void TitleDemo::loadBackgrounds()
{
    GX_SetBGScrOffset(1);
    GX_SetBGCharOffset(0);
    G2_SetBG1Control(GX_BGCNT(3, GX_BGCNT_256_COLORS, 24, 2, 1));
    G2_SetBG2Control(GX_BGCNT(2, 0, 16, 0, 1));
    G2_SetBG3Control(GX_BGCNT(2, 0, 20, 2, 1));
    FS::loadFileLZ77(FILE_SKY_TILES, (u8*)G2_GetBG1CharPtr() + SKY_TILE_OFFSET);
    FS::loadFileLZ77(FILE_NEAR_TILES, (u8*)G2_GetBG2CharPtr() + NEAR_TILE_OFFSET);
    FS::loadFileLZ77(FILE_FAR_TILES, (u8*)G2_GetBG3CharPtr() + FAR_TILE_OFFSET);

    u8* palettes = (u8*)G2_GetBG2ScrPtr();              // the map isn't there yet
    FS::loadFileLZ77(FILE_SKY_PALETTES, palettes + 10 * PALETTE_SIZE);
    FS::loadFileLZ77(FILE_NEAR_PALETTES, palettes + 2 * PALETTE_SIZE);
    FS::loadFileLZ77(FILE_FAR_PALETTES, palettes + 8 * PALETTE_SIZE);
    loadPalettes(palettes, 2);
    loadPalettes(palettes, 3);

    // The hardware has the map in four squares.
    u16* map = (u16*)Memory::rootHeapPtr->allocate(MAP_SIZE * MAP_SIZE * sizeof(u16), -4);
    FS::loadFileLZ77(FILE_SKY_MAP, map);
    u16* dest = (u16*)G2_GetBG1ScrPtr();
    for (s32 y = 0; y < SCREEN_SIZE; y++) {
        const u16* top = map + y * MAP_SIZE;
        const u16* bottom = map + (SCREEN_SIZE + y) * MAP_SIZE;
        const s32 rowSize = SCREEN_SIZE * sizeof(u16);
        MIi_CpuCopy16(top, dest, rowSize);
        MIi_CpuCopy16(top + SCREEN_SIZE, dest + SCREEN_SIZE * SCREEN_SIZE, rowSize);
        MIi_CpuCopy16(bottom, dest + 2 * SCREEN_SIZE * SCREEN_SIZE, rowSize);
        MIi_CpuCopy16(bottom + SCREEN_SIZE, dest + 3 * SCREEN_SIZE * SCREEN_SIZE, rowSize);
        dest += SCREEN_SIZE;
    }
    FS::loadFileLZ77(FILE_NEAR_MAP, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_FAR_MAP, G2_GetBG3ScrPtr());
    Memory::deallocate(Memory::rootHeapPtr, map);

    GFX::bgModes = GFX_BG_MODE(1, GFX::BG_SCROLL) | GFX_BG_MODE(2, GFX::BG_AFFINE) | GFX_BG_MODE(3, GFX::BG_AFFINE);
    GFX::bgX[1] = 0;
    GFX::bgY[1] = BACKGROUND_Y;
    GFX::bgMatrices[0] = &identityMatrix;
    GFX::bgMatrices[1] = &identityMatrix;
    GFX::bgCenterX[0] = GX_LCD_WIDTH / 2;
    GFX::bgCenterX[1] = GX_LCD_WIDTH / 2;
    GFX::bgCenterY[0] = GX_LCD_HEIGHT / 2;
    GFX::bgCenterY[1] = GX_LCD_HEIGHT / 2;
    GFX::bgX[2] = 0;
    GFX::bgY[2] = BACKGROUND_Y;
    GFX::bgX[3] = 0;
    GFX::bgY[3] = BACKGROUND_Y;
}

void TitleDemo::create(Object* titleScene)
{
    windows.attach();
    scene = titleScene;
    instance = this;
    current = this;
    Stage::cameraX[0] = 0;
    Stage::cameraY[0] = 0;
    Stage::cameraZoom[0] = FX32(1);

    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetOBJVRamModeBmp(0x20);
    NNS_GfdInitFrmTexVramManager(2, true);
    NNS_GfdInitFrmPlttVramManager(0x10000, true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, true);
    GX_SetDispSelect(true);
    GX_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));
    Game::visiblePlaneMain = GX_PLANE_ALL;

    character = MARIO;
    if (scene->settings != TitleScene::SETTINGS_TITLE)
        character = Game::luigiMode;
    planes.setActorsInFront();
    loadSprites();
    loadBackgrounds();
    loadFiles();
    logo.loadLayout();
    GFX::setLighting(0);
    GFX::camera = (View*)Object::spawnObject(OBJECT_CAMERA, scene, 0, OBJECT_OTHER);
    spawnActors();
    sky.create();
    luigiComes = false;
    if (scene->settings == TitleScene::SETTINGS_TITLE)
        showLogo();
    else
        restart();
    updateScroll();
}

TitleDemo::~TitleDemo()
{
    GFX::bgModes = 0;
    GFX::bgMatrices[0] = NULL;
    GFX::bgMatrices[1] = NULL;
}

TitleDemo::TitleDemo()
{
}
