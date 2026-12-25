// ov130
#include "Minigame/GroupMenuScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/LobbyScene.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/FS.hpp"

namespace Minigame {

#define BUTTON_SPEED FX32(32)

// The DS sends the others the program first; on the PC everybody has it.
#ifdef NSMB_PC
#define MODE_CREATE LobbyScene::PARENT
#define MODE_JOIN LobbyScene::CHILD
#else
#define MODE_CREATE LobbyScene::MULTIBOOT_PARENT
#define MODE_JOIN LobbyScene::FAKE_CHILD
#endif

struct ButtonSize {
    u8 halfWidth;
    u8 halfHeight;
};

struct ButtonPosition {
    s16 x;
    s16 y;
};

const u16 groupMenuButtonPictures[] = { MENU_CREATE_GROUP, MENU_JOIN_GROUP };
ButtonSize groupMenuButtonSizes[] = { { 120, 28 }, { 120, 28 } };
ButtonPosition groupMenuButtonPositions[] = { { -128, 44 }, { 384, 116 } };     // outside of the screen

GroupMenuScene::~GroupMenuScene()
{
}

bool GroupMenuButton::isPressed()
{
    bool touched = isTouched(-1);
    if (touched) {
        press();
        enabled = false;
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
    return touched;
}

void GroupMenuButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void GroupMenuButton::setup(s32 index)
{
    const ButtonPosition& position = groupMenuButtonPositions[index];
    const ButtonSize& size = groupMenuButtonSizes[index];
    SlidingSprite::setup(ON_TOUCH, position.x, position.y, size.halfWidth, size.halfHeight);
    picture = groupMenuButtonPictures[index];
}

GroupMenuButton::~GroupMenuButton()
{
}

GroupMenuButton::GroupMenuButton()
{
}

s32 GroupMenuScene::onDestroy()
{
    if (nextSceneID == SCENE_FIRST)
        leaveMultiplayer();
    return 1;
}

s32 GroupMenuScene::onRender()
{
    createButton.show();
    joinButton.show();
    backButton.show();
    return 1;
}

s32 GroupMenuScene::onUpdate()
{
    createButton.advance();
    joinButton.advance();
    backButton.advance();
    if (!currentFader->isFadedIn() || Net::isActive())
        return 1;

    if (!buttonsStarted) {
        createButton.slideTo(Vec2(FX32(128), FX32(44)), BUTTON_SPEED);
        joinButton.slideTo(Vec2(FX32(128), FX32(116)), BUTTON_SPEED);
        buttonsStarted = true;
        backButton.shown = true;
    }
    if (createButton.isPressed()) {
        lobbyScene = SCENE_MULTIPLAYER_MENU;
        switchScene(SCENE_LOBBY, MODE_CREATE, GX_COLOR_WHITE);
    } else if (joinButton.isPressed()) {
        lobbyScene = SCENE_MULTIPLAYER_MENU;
        switchScene(SCENE_LOBBY, MODE_JOIN, GX_COLOR_WHITE);
    } else if (backButton.isPressed(-1)) {
        switchScene(SCENE_FIRST, 0, 0);
    }
    return 1;
}

s32 GroupMenuScene::onCreate()
{
    disableVRAMBanks();
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(true);

    G2_SetBG0Control(GX_BGCNT(0, 0, 3, 6, 0));
    G2_SetBG1Control(GX_BGCNT(0, 0, 2, 2, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 2, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 0, 2, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG3CharPtr());
    void* palette = FS::loadExtFile(FILE_MINIGAME_MENU_PALETTE);
    GX_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::loadFileLZ77(FILE_MENU_TITLE_MESSAGE, G2_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_MENU_TITLE_BOX, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
    G2_SetBG1Priority(0);               // BG0 was probably meant
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    setBG0Offset(0, 0);
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;

    G2S_SetBG3Control(GX_BGCNT(0, 0, 0, 2, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    GXS_LoadBGPltt(palette, 0, PALETTE_SIZE);
    FS::unloadFile(palette);
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    loadSubMenuSprites();
    setSubBG3Offset(0, 0);
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;

    u8* tiles = (u8*)G2_GetBG0CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG0ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    TileText::drawMessage(MESSAGE_CREATE_OR_JOIN, 0, 0, true, 0);
    createButton.setup(GroupMenuButton::CREATE_GROUP);
    joinButton.setup(GroupMenuButton::JOIN_GROUP);
    buttonsStarted = false;
    backButton.setup(232, 170, true, false);
    Game::setFrameLength(1);
    Sound::fadeMusic(70, FX32(-57));
    return 1;
}

Object* createGroupMenuScene()
{
    return new GroupMenuScene;
}

ObjectProfile groupMenuSceneProfile = { createGroupMenuScene, SCENE_GROUP_MENU, SCENE_GROUP_MENU };

}
