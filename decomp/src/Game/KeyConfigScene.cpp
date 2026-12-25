// ov007
#include "Game/KeyConfigScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/Input.hpp"

#define LEAVE_KEYS (PAD_BUTTON_SELECT | PAD_BUTTON_START)
#define ALL_KEYS (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_L | PAD_BUTTON_R)

const ObjectProfile KeyConfigScene::profile = { KeyConfigScene::construct, SCENE_KEY_CONFIG, 0x18 };

const u16 KeyConfigScene::keys[KEY_COUNT] = {
    PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_BUTTON_L, PAD_BUTTON_R
};
// unk0, jumpKeys, unk14, runKeys, lKey, rKey
const s32 KeyConfigScene::mappingIndices[ACTION_COUNT] = { 0, 1, 10, 11, 9, 8 };

static inline u16& getMappedKeys(s32 action)
{
    return ((u16*)Input::playerMapping)[KeyConfigScene::mappingIndices[action]];
}

// KEY_COUNT: none of them, or several.
static inline s32 findKey(u16 key)
{
    s32 i;
    for (i = 0; i < KeyConfigScene::KEY_COUNT; i++) {
        if (key == KeyConfigScene::keys[i])
            break;
    }
    return i;
}

s32 KeyConfigScene::onUpdate()
{
    if (!Game::fader.fadedIn())
        return 1;
    if ((Input::getHeldKeys(Input::localConsoleID) & LEAVE_KEYS) == LEAVE_KEYS) {
        for (s32 i = 0; i < ACTION_COUNT; i++)
            getMappedKeys(i) = keys[keyIndices[i]];
        switchScene(SCENE_STAGE_SELECT, 0);
    }
    Input::updateVerticalSelectionIterator(&action, ACTION_COUNT);
    Input::updateHorizontalSelectionIterator(&keyIndices[action], KEY_COUNT);
    u16 pressed = Input::getPressedKeys(Input::localConsoleID);
    if (pressed & ALL_KEYS) {
        s32 index = findKey(pressed);
        if (index < KEY_COUNT)
            keyIndices[action] = index;
    }
    return 1;
}

s32 KeyConfigScene::onRender()
{
    return 1;
}

void KeyConfigScene::onCleanupResources()
{
}

s32 KeyConfigScene::onDestroy()
{
    return 1;
}

s32 KeyConfigScene::onCreate()
{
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
    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForBG(GX_VRAM_C);
    GX_SetBankForOBJ(GX_VRAM_F | GX_VRAM_G);
    GX_SetBankForLCDC(GX_VRAM_D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_3D);
    Game::visiblePlaneMain = GX_PLANE_BG1 | GX_PLANE_OBJ;
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    G2_SetBG1Priority(0);
    G2_SetBG1Control(GX_BGCNT(0, 0, 8, 4, 1));
    G2_BG1Mosaic(false);
    G2_SetBG1Offset(0, 0);
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    action = 0;
    for (s32 i = 0; i < ACTION_COUNT; i++) {
        s32 index = findKey(getMappedKeys(i));
        keyIndices[i] = index != KEY_COUNT ? index : 0;
    }
    return 1;
}

Object* KeyConfigScene::construct()
{
    return new KeyConfigScene;
}
