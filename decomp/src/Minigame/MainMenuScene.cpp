// ov130
#include "Minigame/MainMenuScene.hpp"
#include "Game/Game.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Message.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/SoftReset.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#endif

namespace Minigame {

#define FILE_TITLE_TILES 0xD501             // of the archive mg_entry
#define FILE_TITLE_PALETTE 0xD502
#define FILE_TITLE_SCREEN 0xD503
#define TITLE_PALETTE_SLOT 0x6000           // of BG3
#define FLAG_SCORES_WRITTEN 0x40000000      // MinigameSave::flags: a new file has the default ones

#define BUTTON_SPEED FX32(32)
#define ARROW_STEP_FRAMES 2
#define ARROW_RANGE 8
#define ARROW_Y 176
#define MUSIC_FADE_FRAMES 30

struct ButtonSize {
    u8 halfWidth;
    u8 halfHeight;
};

struct ButtonPosition {
    s16 x;
    s16 y;
};

const ButtonSize mainMenuButtonSizes[] = { { 96, 40 }, { 80, 40 } };
const u16 mainMenuButtonPictures[] = { MENU_VS_BATTLE, MENU_1_PLAYER };
const ButtonPosition mainMenuButtonPositions[] = { { -136, 52 }, { 344, 140 } };        // outside of the screen

bool savesRead;

MainMenuScene::~MainMenuScene()
{
}

void TapToSelect::draw()
{
    if (!visible)
        return;
    stepTimer--;
    if (stepTimer == 0) {
        stepTimer = ARROW_STEP_FRAMES;
        if (!movingUp) {
            arrowOffset++;
            if (arrowOffset >= ARROW_RANGE)
                movingUp ^= 1;
        } else {
            arrowOffset--;
            if (arrowOffset == 0)
                movingUp ^= 1;
        }
    }
    drawTopPicture(menuSprites[MENU_TAP_TO_SELECT], x, y);
    drawTopPicture(menuSprites[MENU_ARROW_DOWN], 12, ARROW_Y + arrowOffset);
    drawTopPicture(menuSprites[MENU_ARROW_DOWN], 244, ARROW_Y + arrowOffset);
}

void TapToSelect::setup()
{
    SlidingSprite::setup(NEVER, 128, 176, 0, 0);
    movingUp = false;
    arrowOffset = 0;
    stepTimer = ARROW_STEP_FRAMES;
    visible = false;
}

TapToSelect::~TapToSelect()
{
}

TapToSelect::TapToSelect()
{
}

bool MainMenuButton::isPressed()
{
    bool touched = isTouched(-1);
    if (touched) {
        press();
        enabled = false;
        Sound::playSFX(Sound::SFX_SYS_TITLE_BUTTON);
    }
    return touched;
}

void MainMenuButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void MainMenuButton::setup(s32 index)
{
    picture = mainMenuButtonPictures[index];
    const ButtonPosition& position = mainMenuButtonPositions[index];
    const ButtonSize& size = mainMenuButtonSizes[index];
    SlidingSprite::setup(ON_TOUCH, position.x, position.y, size.halfWidth, size.halfHeight);
}

MainMenuButton::~MainMenuButton()
{
}

MainMenuButton::MainMenuButton()
{
}

s32 MainMenuScene::onDestroy()
{
    FS::Archive::unloadMinigameArchives();
    frameHook = NULL;
    return 1;
}

s32 MainMenuScene::onRender()
{
    vsButton.show();
    singleButton.show();
    backButton.show();
    hint.show();
    return 1;
}

s32 MainMenuScene::onUpdate()
{
    vsButton.advance();
    singleButton.advance();
    backButton.advance();
    if (!currentFader->isFadedIn())
        return 1;

    if (step == FADE_IN) {
        vsButton.slideTo(Vec2(FX32(108), FX32(52)), BUTTON_SPEED);
        singleButton.slideTo(Vec2(FX32(124), FX32(140)), BUTTON_SPEED);
        step = BUTTONS_COMING;
    } else if (step == BUTTONS_COMING && !vsButton.isSliding() && !singleButton.isSliding()) {
        backButton.shown = true;
        step = READY;
        return 1;
    }

#ifdef NSMB_PC
    bool chosen = false;
    if (PC_asking) {                    // how to play with others: on the local network or online
        PCLinkAnswer answer = PC_askWay(PC_LINK_FOR_MINIGAMES);
        if (answer == PC_LINK_WAITING)
            return 1;
        PC_asking = false;
        chosen = answer == PC_LINK_CHOSEN;
        if (!chosen) {
            vsButton.pressed = false;
            vsButton.enable();
            Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
            return 1;
        }
    }
#endif
    if (step == READY && !backButton.isSliding()) {
        hint.visible = true;
#ifdef NSMB_PC
        if (!chosen && vsButton.isPressed()) {
            PC_asking = true;
        } else if (chosen) {
#else
        if (vsButton.isPressed()) {
#endif
            switchScene(SCENE_GROUP_MENU, 0, GX_COLOR_WHITE);
            setPlayMode(PLAY_MULTIPLAYER);
            Sound::fadeMusic(70, FX32(-3.8));
            if (Net::isActive())
                Net::stopConnection();
        } else if (singleButton.isPressed()) {
            switchScene(SCENE_SINGLE_PLAYER_MENU, 0, GX_COLOR_WHITE);
            setPlayMode(PLAY_SINGLE);
            Sound::stopMusic(MUSIC_FADE_FRAMES);
            menuMusicPlaying = false;
        } else if (backButton.isPressed(-1) || (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_B)) {
            switchScene(SCENE_RESET, 0, 0);
        }
    }
    return 1;
}

s32 MainMenuScene::onCreate()
{
    setNetHandlers();
    GX_SetBankForBG(GX_VRAM_A);
    GX_SetBankForOBJ(GX_VRAM_B);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(true);
    FS::Archive::loadMinigameArchives();

    G2_SetBG3Control(GX_BGCNT(0, GX_BGCNT_256_COLORS, 0, 2, 0));
    FS::loadFileLZ77(FILE_TITLE_TILES, G2_GetBG3CharPtr());
    void* palette = FS::loadExtFile(FILE_TITLE_PALETTE);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(palette, TITLE_PALETTE_SLOT, PALETTE_SIZE);
    GX_EndLoadBGExtPltt();
    FS::unloadFile(palette);
    MIi_CpuClear16(0, (void*)GX_PLTT, sizeof(u16));
    MIi_CpuClear16(0, (void*)GXS_PLTT, sizeof(u16));
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG3ScrPtr());
    loadMenuSprites();
    G2_BG3Mosaic(false);
    setBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_BG3 | GX_PLANE_OBJ;

    G2S_SetBG0Control(GX_BGCNT(0, 0, 8, 6, 0));
    G2S_SetBG1Control(GX_BGCNT(0, 0, 2, 4, 0));
    G2S_SetBG3Control(GX_BGCNT(0, 0, 0, 4, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    MIi_CpuClear16(0, (void*)GXS_PLTT, sizeof(u16));
    FS::loadFileLZ77(FILE_MINIGAME_MESSAGE_BOX, G2S_GetBG1ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    loadSubMenuSprites();
    G2S_SetBG2Priority(3);              // BG3 was probably meant
    G2S_BG3Mosaic(false);
    setSubBG3Offset(0, 0);
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;

    vsButton.setup(MainMenuButton::VS_BATTLE);
    singleButton.setup(MainMenuButton::SINGLE_PLAYER);
    backButton.setup(229, 167, true, false);
    hint.setup();
    setPlayMode(PLAY_NONE);
    Game::setFrameLength(1);
    step = FADE_IN;
    if (!savesRead) {
        Save::ReturnCode minigames = Save::readMGSave(&Save::minigameSave);
        Save::ReturnCode options = Save::readOptionSave(&Save::optionSave);
        if (minigames != Save::SUCCESS || options != Save::SUCCESS) {
            stopWithMessage(MESSAGE_READ_ERROR, 0, true);
        } else {
            savesRead = true;
            if (!(Save::minigameSave.flags & FLAG_SCORES_WRITTEN)) {
                writeDefaultScores();
                Save::minigameSave.flags |= FLAG_SCORES_WRITTEN;
            }
        }
    }
    setSoundMode((u8)Save::optionSave.soundMode);
    if (!menuMusicPlaying) {
        Sound::loadGroup(Sound::GROUP_TITLE);
        Sound::playMusic(Sound::BGM_VS_TITLE_W);
        menuMusicPlaying = true;
    } else {
        Sound::fadeMusic(FULL_VOLUME, FX32(3.8));
    }
    SoftReset::disabled = false;
    Memory::rootHeapPtr->test();
    return 1;
}

Object* createMainMenuScene()
{
    return new MainMenuScene;
}

ObjectProfile mainMenuSceneProfile = { createMainMenuScene, SCENE_FIRST, SCENE_FIRST };

}
