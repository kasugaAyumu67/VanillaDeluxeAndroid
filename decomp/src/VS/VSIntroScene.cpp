// ov052
#include "VS/VSIntroScene.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Game/VSLevelArchive.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/SpriteList.hpp"
#include "Graphics/UI.hpp"
#include "Net/Net.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"

GXOamAttr VSIntroScene::readyPicture[] = {
    SPRITE(-48, -8, SPRITE_32X16, 8, 0),
    SPRITE(-16, -8, SPRITE_32X16, 10, 0),
    LAST_SPRITE(16, -8, SPRITE_32X16, 12, 0)
};

GXOamAttr VSIntroScene::marioPicture[] = {
    SPRITE(-16, -16, SPRITE_16X16, 0, 1),
    SPRITE(0, -16, SPRITE_8X16, 1, 1),
    SPRITE(-16, 0, SPRITE_16X8, 2, 1),
    LAST_SPRITE(0, 0, SPRITE_8X8, 3, 1)
};

GXOamAttr VSIntroScene::luigiPicture[] = {
    SPRITE(-16, -16, SPRITE_16X16, 4, 1),
    SPRITE(0, -16, SPRITE_8X16, 5, 1),
    SPRITE(-16, 0, SPRITE_16X8, 6, 1),
    LAST_SPRITE(0, 0, SPRITE_8X8, 7, 1)
};

#define FILE_TILES 0xC009078D
#define FILE_LAYOUT 0xC00A078E
#define FILE_PALETTE 0xC015075E

#define LEAST_FRAMES 112            // it is shown for, however fast the files are there
#define FADE_FRAMES 16
#define TASK_TIMEOUT 10             // seconds
#define MARKER_READY 0

enum LayoutObject { OBJECT_MARIO, OBJECT_LUIGI, OBJECT_READY };

u16 VSIntroScene::backdropColor;

s32 VSIntroScene::onUpdate()
{
    if (timer < LEAST_FRAMES)
        timer++;
    if (Net::isTaskDone(NET_TASK_ALL) && timer >= LEAST_FRAMES)
        Net::setMarker(MARKER_READY);
    if (Net::checkMarker(MARKER_READY))
        switchScene(SCENE_STAGE, settings);
    return 1;
}

s32 VSIntroScene::onRender()
{
    if (vsCharacters[Net::localAid] == MARIO)
        UI::draw(OBJECT_MARIO, marioPicture, 0, 0, 0);
    else
        UI::draw(OBJECT_LUIGI, luigiPicture, 0, 0, 0);
    UI::draw(OBJECT_READY, readyPicture, 0, 0, 0);
    return 1;
}

void VSIntroScene::onCleanupResources()
{
}

s32 VSIntroScene::onDestroy()
{
    FS::Cache::Internal::clear(FS::Cache::fileCache1, CACHE_SIZE);
    Game::fader.enableSubScreenFading();
    Net::clearMarker(MARKER_READY);
    Entrance::switchVSMusic();
    return 1;
}

s32 VSIntroScene::onCreate()
{
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetDispSelect(true);
    GX_SetVisiblePlane(GX_PLANE_OBJ);
    Game::visiblePlaneMain = GX_PLANE_OBJ;
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(2);
    GX_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));
    GXS_LoadBGPltt(&backdropColor, 0, sizeof(backdropColor));

    FS::Cache::activeFileCache = 1;
    UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false);
    FS::loadFileLZ77(FILE_TILES, (void*)GX_VRAM_OBJ);
    FS::loadOBJPalette(FILE_PALETTE, 0, true);

    GX_SetBankForSubOBJ(GX_VRAM_I);
    GXS_SetGraphicsMode(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetVisiblePlane(GX_PLANE_OBJ);
    Game::visiblePlaneSub = GX_PLANE_OBJ;
    Game::fader.enableSubScreenFading();
    timer = 0;
    Fader::fadeFrames = FADE_FRAMES;
    Net::scheduleTask((Net::TaskFunction)Game::mountVSLevelArchive, NULL, TASK_TIMEOUT, Net::FAST_TRANSFER_UNORDERED);
    return 1;
}

VSIntroScene::~VSIntroScene()
{
}

VSIntroScene::VSIntroScene()
{
}

Object* VSIntroScene::construct()
{
    return new VSIntroScene;
}

const ObjectProfile VSIntroScene::profile = { construct, SCENE_VS_INTRO, 22 };
