// What the matches between several consoles need on the PC only (decomp/include/PC/Link.hpp).
#include "PC/Link.hpp"
#include "PC/Achievements.hpp"
#include "Host.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageFX.hpp"
#include "Net/Net.hpp"
#include "PC/View.hpp"
#include "Entity/Scene.hpp"
#include "Minigame/GameInfo.hpp"
#include "Minigame/LobbyScene.hpp"
#include "Minigame/Message.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Wm.hpp"
#include "System/App.hpp"

#define NARROWEST 256
#define WIDEST 768

// The DS has the three pointers in a row, and its table of a match's sprite files counts on that.
GXOamAttr* PC_headPictures[3];

void PC_setupHeadPictures()
{
    PC_headPictures[0] = MessagePictures::marioHead;
    PC_headPictures[1] = MessagePictures::luigiHead;
    PC_headPictures[2] = MessagePictures::times;
}

PCMatchOptions PC_matchOptions;
fx32 PC_playerViewWidths[Game::PLAYER_MAX];

const u8* PC_getMatchOptions(u8 controls, u8 soundMode)
{
    PC_matchOptions.controls = controls;
    PC_matchOptions.soundMode = soundMode;
    PC_matchOptions.viewWidth = PC_viewWidth() >> 12;
    return (const u8*)&PC_matchOptions;
}

void PC_setMatchOptions(u32 aid, const void* options)
{
    if (aid < Game::PLAYER_MAX)
        PC_playerViewWidths[aid] = FX32(PC_clamp(((const PCMatchOptions*)options)->viewWidth, NARROWEST, WIDEST));
}

fx32 PC_playerViewWidth(s32 playerID)
{
    if (Game::isVS() && PC_playerViewWidths[playerID] != 0)
        return PC_playerViewWidths[playerID];
    return PC_viewWidth();
}

PCMatchHud PC_matchHud;
u32 PC_message;

bool PC_asking;

void PC_openLobby(Minigame::LobbyScene* lobby, BOOL& started)
{
    using Minigame::LobbyScene;
    PC_message = 0;
    if (lobby->mode == LobbyScene::PARENT) {
        Net::ggid = Minigame::getGgid();
        started = Net::Core::startParentBroadcast();
        PC_message = started ? PC_MESSAGE_GATHERING : 0;
        lobby->step = LobbyScene::GATHERING;
    } else if (lobby->mode == LobbyScene::CHILD) {
        started = Minigame::startChildScan();
        lobby->step = LobbyScene::CHOOSE_PARENT;
    }
}

bool PC_isOnline() { return PCH_event(PC_EVENT_LINK, PC_LINK_ONLINE, 0, 0); }

// The players' names: a DS has its owner's, here they are the characters', or the players' numbers.
void PC_writeName(MBUserInfo* user, u32 aid)
{
    char number[] = "Player 1";
    number[7] += aid;
    const char* name = App::bootTarget == App::BOOT_MINIGAMES ? number : aid == 0 ? "Mario" : "Luigi";
    MI_CpuClear8(user->name, sizeof(user->name));
    for (user->nameLength = 0; name[user->nameLength] != 0; user->nameLength++)
        user->name[user->nameLength] = name[user->nameLength];
}

PCLinkAnswer PC_askWay(PCLinkFor what) { return (PCLinkAnswer)PCH_event(PC_EVENT_LINK, PC_LINK_ASK, what, 0); }

u32 PC_matchSum;
u32 PC_matchPartCount;
PCMatchPart PC_matchParts[PC_MATCH_PART_COUNT];

static inline u32 mix(u32 sum, u32 value) { return (sum ^ value) * 0x01000193; }

void PC_sumMatch()
{
    PC_matchSum = 0;
    PC_matchPartCount = 0;
    if (App::bootTarget == App::BOOT_MINIGAMES) {
        // (they have only the numbers by chance in common,
        // from when the game has made them the same)
        static u32 frames;
        const Minigame::Scene* scene = Minigame::Scene::currentScene;
        frames = scene != NULL && scene->id >= Minigame::SCENE_VS_WHICH_WIGGLER ? frames + 1 : 0;
        if (frames > 30)
            PC_matchSum = mix(mix(0x811C9DC5, Net::random.value), Net::randomCallCount) | 1;
        return;
    }
    if (Scene::currentSceneID != SCENE_STAGE || !Game::isVS())
        return;
    u32 sum = mix(mix(0x811C9DC5, Net::random.value), Net::randomCallCount);
    for (Base* object = ProcessManager::getNextObjectByType(OBJECT_ACTOR, NULL); object != NULL;
            object = ProcessManager::getNextObjectByType(OBJECT_ACTOR, object)) {
        const Actor* actor = (const Actor*)object;
        if (actor->id == OBJECT_STAGE_FX)           // (who has won, in each player's own words)
            continue;
        sum += mix(mix(mix(mix(0x811C9DC5, actor->guid), actor->id), actor->position.x), actor->position.y);
        if (PC_matchPartCount == PC_MATCH_PART_COUNT)
            continue;
        PCMatchPart& part = PC_matchParts[PC_matchPartCount++];
        part.guid = actor->guid;
        part.id = actor->id;
        part.x = actor->position.x;
        part.y = actor->position.y;
    }
    PC_matchSum = sum | 1;
}
