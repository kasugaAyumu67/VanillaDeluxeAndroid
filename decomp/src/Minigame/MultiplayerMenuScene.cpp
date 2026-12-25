// ov130
#include "Minigame/MultiplayerMenuScene.hpp"
#include "Game/Game.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/TileText.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/MenuScreen.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/MessageIDs.hpp"
#include "Minigame/MultiBootScene.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define FILE_TITLE_SCREEN 0xD801

MultiplayerMenuScene::~MultiplayerMenuScene()
{
}

// ---------------------------------------------------------------- MatchModeButton

extern const u8 matchModeButtonY[2] = { 54, 142 };
extern const u8 matchModePictures[4] = { MENU_SHUFFLE, MENU_FREE_PLAY, MENU_SHUFFLE_DISABLED, MENU_FREE_PLAY_DISABLED };
extern const s16 matchModeButtonX[2] = { -126, 382 };       // they come in from both sides

bool MatchModeButton::isPressed()
{
    bool touched = isTouched(0);
    if (touched) {
        press();
        enabled = false;
    }
    return touched;
}

void MatchModeButton::drawMode(s32 index)
{
    drawBottomPicture(menuSprites[matchModePictures[index + (Wifi::isParent() ? 0 : 2)] + pressed], x, y);
}

void MatchModeButton::setup(s32 index)
{
    SlidingSprite::setup(ON_TOUCH, matchModeButtonX[index], matchModeButtonY[index], 80, 30);
    pressFrames = 2;
}

MatchModeButton::~MatchModeButton()
{
}

MatchModeButton::MatchModeButton()
{
}

// ---------------------------------------------------------------- the match

u8 playersByPlace[NET_CONSOLE_COUNT];
u8 playerPlaces[NET_CONSOLE_COUNT];
u8 roundPoints[NET_CONSOLE_COUNT];
u16 matchPoints[NET_CONSOLE_COUNT];

void resetMatch()
{
    for (s32 i = 0; i < NET_CONSOLE_COUNT; i++) {
        matchPoints[i] = 0;
        roundPoints[i] = 0;
        playerPlaces[i] = 0;
        playersByPlace[i] = i;
    }
}

void setPlace(s32 player, u8 place)
{
    if (place >= Net::connectedConsoleCount - 1)
        playerPlaces[player] = 3;
    else
        playerPlaces[player] = place;
}

// ---------------------------------------------------------------- the changing help

u8 helpCount;
u8 helpIndex;
u16 firstHelpMessage;
u16 helpTimer;

void updateHelpMessages()
{
    helpTimer -= Game::vblanksPerFrame;
    if (helpTimer != 0)
        return;
    helpIndex++;
    helpTimer = ROTATING_MESSAGE_FRAMES;
    if (helpIndex >= helpCount)
        helpIndex = 0;
    if (firstHelpMessage == MESSAGE_CHOOSE_GENRE && helpIndex + 1 == helpCount)
        TileText::drawMessage(MESSAGE_ABOUT_RANDOM, 0, 0, true, 0);
    else
        TileText::drawMessage(firstHelpMessage + helpIndex, 0, 0, true, 0);
}

void setHelpMessages(u16 first, u8 count)
{
    firstHelpMessage = first;
    helpCount = count;
    helpTimer = ROTATING_MESSAGE_FRAMES;
    helpIndex = 0;
}

// ---------------------------------------------------------------- MultiplayerMenuScene

s32 MultiplayerMenuScene::onDestroy()
{
    return 1;
}

s32 MultiplayerMenuScene::onRender()
{
    for (s32 i = Net::connectedConsoleCount - 1; i >= 0; i--)
        plates[i].show();
    for (s32 i = 0; i < 2; i++)
        buttons[i].drawMode(i);
    return 1;
}

s32 MultiplayerMenuScene::onUpdate()
{
    Net::getRandom();
    for (s32 i = 0; i < 2; i++)
        buttons[i].advance();

    switch (step) {
    case FADE_IN:
        if (currentFader->isFadedIn()) {
            timer = 18;
            step = WAIT;
        }
        break;
    case WAIT:
        timer--;
        if (timer == 0) {
            buttons[0].slideTo(Vec2(FX32(126), FX32(54)), FX32(24));
            buttons[1].slideTo(Vec2(FX32(126), FX32(142)), FX32(24));
            step = CHOOSE;
        }
        break;
    case CHOOSE:
        if (Wifi::isParent())
            updateHelpMessages();
        for (s32 i = 0; i < 2; i++) {
            if (buttons[i].isPressed()) {
                setMatchMode(i + 1);
                Sound::playSFX(Sound::SFX_SYS_VSMODE_SELECT);
            }
        }
        if (getMatchMode() != MATCH_NONE) {
            if (getMatchMode() == MATCH_FREE_PLAY) {
                setRound(0);
                lobbyScene = SCENE_FREE_PLAY;
                switchScene(SCENE_FREE_PLAY, 0, GX_COLOR_WHITE);
            } else {
                switchScene(SCENE_SHUFFLE_SETTINGS, 0, GX_COLOR_WHITE);
            }
            step = DONE;
        }
        break;
    }
    return 1;
}

s32 MultiplayerMenuScene::onCreate()
{
    initMenuDisplay();
    G2_SetBG1Control(GX_BGCNT(0, 0, 2, 6, 0));
    G2_SetBG2Control(GX_BGCNT(0, 0, 1, 4, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 0, 4, 0));
    u8* tiles = (u8*)G2_GetBG1CharPtr();
    TileText::setupScreen(tiles, 0, 15, (u16*)G2_GetBG1ScrPtr(), SCREEN_ENTRY(4, 19), 24, 4);
    if (Wifi::isParent()) {
        TileText::drawMessage(MESSAGE_CHOOSE_MODE, 0, 0, true, 0);
        setHelpMessages(MESSAGE_CHOOSE_MODE, 5);
    } else {
        TileText::nicknameAid = 0;
        TileText::drawMessage(MESSAGE_CHOOSING_MODE, 0, 0, true, 0);
    }
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2_GetBG2CharPtr());
    loadBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_TITLE_SCREEN, G2_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2_GetBG3ScrPtr());
    loadMenuSprites();

    G2S_SetBG3Control(GX_BGCNT(0, 0, 0, 4, 0));
    FS::loadFileLZ77(FILE_MINIGAME_MENU_TILES, G2S_GetBG3CharPtr());
    loadSubBGPalette(FILE_MINIGAME_MENU_PALETTE);
    FS::loadFileLZ77(FILE_MENU_PATTERN, G2S_GetBG3ScrPtr());
    loadSubMenuSprites();

    setMatchMode(MATCH_NONE);
    unk228 = 0;
    unk224 = unk228;
    setBG1Offset(0, 0);
    setBG2Offset(0, 0);
    setBG3Offset(0, 0);
    setSubBG3Offset(0, 0);
    visiblePlanes = GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    resetMatch();
    setChooser(0);
    step = FADE_IN;
    for (s32 i = 0; i < Net::connectedConsoleCount; i++)
        plates[i].setup(i, TOP_SCREEN, false);
    for (s32 i = 0; i < 2; i++)
        buttons[i].setup(i);
    Game::setFrameLength(1);
    if (Sound::currentMusic != Sound::BGM_VS_SELECT)
        Sound::playMusic(Sound::BGM_VS_SELECT);
    return 1;
}

ObjectProfile multiplayerMenuSceneProfile = {
    createMultiplayerMenuScene, SCENE_MULTIPLAYER_MENU, SCENE_MULTIPLAYER_MENU
};

Object* createMultiplayerMenuScene()
{
    return new MultiplayerMenuScene;
}

}
