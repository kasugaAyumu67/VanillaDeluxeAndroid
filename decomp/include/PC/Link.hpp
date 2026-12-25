#pragma once

// Other consoles, for Mario vs. Luigi and the minigames for several players: what src/Net/Wifi.cpp asks the program for in place of
// the DS's wireless (pc/net/link.h). Each is an event, PC_EVENT_LINK, with one of these and up to two values or addresses.
enum PCLinkCall {
    PC_LINK_HOST,               // PCLinkGame*: others can join from now on; 0: the network can't be used
    PC_LINK_LOOK,               // the game's number: looks for hosts; 0: the network can't be used
    PC_LINK_HOSTS,              // PCLinkHost[PC_LINK_HOST_COUNT] to fill in: those there are
    PC_LINK_CONNECT,            // which of them; to be called again until it isn't 0: 1 joined, 2 failed
    PC_LINK_CLOSE_ENTRY,        // no one else can join
    PC_LINK_STEP,               // this console's packet, WIFI_CONSOLE_COUNT to fill in: a bit for each that came; 0: not yet
    PC_LINK_END,
    PC_LINK_NUMBER,             // this console's
    PC_LINK_FAILED,             // 1: the others are gone
    PC_LINK_QUALITY,            // 0 to 3
    PC_LINK_ONLINE,             // 1: what the player has answered
    PC_LINK_ASK                 // PCLinkFor: the player is asked how; to be called again until it isn't 0: PCLinkAnswer
};

enum PCLinkFor { PC_LINK_FOR_MARIO_VS_LUIGI, PC_LINK_FOR_MINIGAMES };
enum PCLinkAnswer { PC_LINK_WAITING, PC_LINK_CHOSEN, PC_LINK_BACK };

#define PC_LINK_HOST_COUNT 4
#define PC_LINK_INFO_SIZE 0x70

struct PCLinkGame {
    unsigned int game;          // only the same find each other
    unsigned int most;          // how many can join
    unsigned int size;
    unsigned char info[PC_LINK_INFO_SIZE];
};

struct PCLinkHost {
    unsigned int size;          // of what it tells of itself, 0: there is none
    unsigned char id[8];
    unsigned char info[PC_LINK_INFO_SIZE];
};

// For the game only (the program has this file too).
#ifdef NSMB_PC
#include "Nitro/Gx.hpp"

extern GXOamAttr* PC_headPictures[3];
void PC_setupHeadPictures();

// All consoles have to come to the same, and each knows where the others' cameras are. So all know how wide each one's view is.
struct PCMatchOptions {
    u8 controls;                // as MultiBootScene::Options
    u8 soundMode;
    u16 viewWidth;              // pixels
};
extern PCMatchOptions PC_matchOptions;
const u8* PC_getMatchOptions(u8 controls, u8 soundMode);
void PC_setMatchOptions(u32 aid, const void* options);

void PC_sumMatch();
extern struct PCMatchHud PC_matchHud;

// What the screens for connecting say: the text's number (VSConnectScene.cpp: TextID), PC_MESSAGE_INTERRUPTED, 0: nothing.
extern u32 PC_message;
PCLinkAnswer PC_askWay(PCLinkFor what);
extern bool PC_asking;          // the minigames' menu waits for that
namespace Minigame { class LobbyScene; }
void PC_openLobby(Minigame::LobbyScene* lobby, BOOL& started);      // for others to join, or to join one
bool PC_isOnline();             // the player has chosen that
void PC_writeName(struct MBUserInfo* user, u32 aid);
#endif

// What all consoles have to have the same: PC_matchSum, 0 when there is nothing to compare. Each thing in the level has a part.
struct PCMatchPart {
    unsigned int guid, id;
    int x, y;
};
#define PC_MATCH_PART_COUNT 256

#define PC_MESSAGE_INTERRUPTED 0x100
#define PC_MESSAGE_WON 0x102            // the end of a match
#define PC_MESSAGE_LOST 0x103
#define PC_MESSAGE_GATHERING 0x101      // (the minigames) others can join

// PC_matchHud: what the HUD of Mario vs. Luigi shows. Of the pairs the first is Mario's.
struct PCMatchHud {
    int stars[2][6];            // the size of each, fx32, 0: not there: the large one, which stands for five, then the small ones
    int starMoves[2][6];        // how far aside they are while they run into one, pixels
    unsigned int lives[2];      // a bit for each head
    int endless;                // nobody runs out of them
    int coins;
    int players[2];             // where on the strip, fx32 from 0 to 1; -1: not there
    int bigStars[20];           // the same; the first is the one everybody looks for, the others were lost
    int bigStarSize;            // the first one's, fx32
    int away;                   // how far the strip and the item have left after a game, fx32 from 0 to 1
};
