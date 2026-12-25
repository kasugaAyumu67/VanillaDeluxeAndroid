#include "Host.hpp"
#include "Actors/Bowser.hpp"
#include "Actors/BowserJr.hpp"
#include "Actors/Cheepskipper.hpp"
#include "Actors/Flagpole.hpp"
#include "Actors/HitBlock.hpp"
#include "Actors/Lakithunder.hpp"
#include "Actors/MegaGoomba.hpp"
#include "Actors/Moneybag.hpp"
#include "Actors/MontyTank.hpp"
#include "Actors/Mummipokey.hpp"
#include "Actors/PeteyPiranha.hpp"
#include "Actors/RedCoin.hpp"
#include "Actors/ToadHouseBlock.hpp"
#include "Actors/Toadsworth.hpp"
#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Minigame/Games/BalloonRacing.hpp"
#include "Minigame/Games/SnowballSlalom.hpp"
#include "Minigame/Games/Wanted.hpp"
#include "Minigame/Games/WhackAMonty.hpp"
#include "Minigame/Games/WhichWiggler.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/SoundIDs.hpp"
#include "PC/Achievements.hpp"
#include "PC/Values.hpp"
#include "PC/View.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerModel.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMap.hpp"
#include "WorldMap/WorldmapActor.hpp"

// Sees when an achievement (decomp/include/PC/Achievements.hpp) is earned, from what the game itself keeps. Net::updatePacket calls it
// at the end of every frame.
//
// This unit came after the first save states: decomp/config/pc_layout.txt has it as "added", which puts it behind everything else.
// What it remembers is behind the stacks, and save states have it (pc/host/game_host.cpp: kWatch), so that a state goes on
// with the coins and the room it was saved with. In a state from before there are zeros: then it begins anew.


// ---------------------------------------------------------------- the levels, by their areas' numbers

struct WatchTower { u8 first, last, achievement; };
static const WatchTower watchTowers[] = {
    { 14, 15, PC_ACH_W1_TOWER }, { 37, 39, PC_ACH_W2_TOWER }, { 61, 62, PC_ACH_W3_TOWER }, { 83, 84, PC_ACH_W4_TOWER },
    { 102, 103, PC_ACH_W5_TOWER }, { 122, 123, PC_ACH_W6_TOWER }, { 124, 125, PC_ACH_W6_TOWER_2 }, { 147, 148, PC_ACH_W7_TOWER },
    { 167, 168, PC_ACH_W8_TOWER }, { 169, 170, PC_ACH_W8_TOWER_2 }
};
static const WatchTower watchCastles[] = {
    { 17, 19, PC_ACH_W1_CASTLE }, { 40, 42, PC_ACH_W2_CASTLE }, { 63, 64, PC_ACH_W3_CASTLE }, { 85, 86, PC_ACH_W4_CASTLE },
    { 104, 105, PC_ACH_W5_CASTLE }, { 126, 127, PC_ACH_W6_CASTLE }, { 149, 150, PC_ACH_W7_CASTLE }, { 173, 175, PC_ACH_W8_CASTLE }
};
struct WatchRoom { u8 area, achievement; };
static const WatchRoom watchRooms[] = {
    { 23, PC_ACH_SECRET_2_1 }, { 53, PC_ACH_SECRET_3_A }, { 72, PC_ACH_SECRET_4_4 }, { 92, PC_ACH_SECRET_5_3 },
    { 108, PC_ACH_SECRET_6_1 }, { 155, PC_ACH_SECRET_8_2 }
};

// Where the flagpoles are, with SECRET for the red ones. In 3-A, 5-3 and 6-B the file has two for the same exit.
#define SECRET 0x100
static const u16 watchPoles[8][14] = {
    { 0, 4, 4 | SECRET, 6, 7, 10, 12, 16 | SECRET, 0xFFFF },
    { 22, 24, 26, 26 | SECRET, 28, 28 | SECRET, 31, 32, 35, 36 | SECRET, 0xFFFF },
    { 44, 46, 46 | SECRET, 48, 52, 54, 57, 60, 60 | SECRET, 0xFFFF },
    { 66, 66 | SECRET, 67, 69, 71, 73, 77, 78, 82, 82 | SECRET, 0xFFFF },
    { 88, 89, 89 | SECRET, 91, 93, 94, 96, 96 | SECRET, 97, 101, 101 | SECRET, 0xFFFF },
    { 107, 109, 111, 113, 114, 118, 119, 121, 0xFFFF },
    { 129, 130, 132, 134, 134 | SECRET, 135, 135 | SECRET, 138, 138 | SECRET, 141, 142, 146, 146 | SECRET,
      0xFFFF },
    { 151, 153, 156, 158, 161, 163, 164, 165, 0xFFFF }
};

enum {
    AREA_1_CASTLE = 17, AREA_1_CASTLE_LAST = 19,
    AREA_2_1 = 21, AREA_2_1_LAST = 23,
    AREA_3_A = 51,
    AREA_3_C = 56, AREA_3_C_LAST = 57,
    AREA_4_A = 78,
    AREA_5_2_CAVE = 90,
    AREA_5_TOWER = 102, AREA_5_TOWER_LAST = 103,
    AREA_6_2_SKY = 110,
    AREA_6_CASTLE = 126,
    AREA_7_3 = 133,
    AREA_FINAL_CASTLE = 173, AREA_FINAL_CASTLE_LAST = 175,
    LEVEL_AREAS = 176                   // after them the Toad houses
};

// The places, in pixels from the area's upper left corner.
enum {
    BEACH_LEFT = 2816, BEACH_RIGHT = 3600, BEACH_TOP = 832, BEACH_BOTTOM = 1024,        // 3-A: behind a pipe
    ROOF_LEFT = 32, ROOF_RIGHT = 592, ROOF_Y = 304,                     // 5-2: coins lie on it
    SQUEEZE_LEFT = 1632, SQUEEZE_RIGHT = 2720,                          // 1-Castle: under the spiked lifts that all go together
    SQUEEZE_CYCLE = 64 + 2 * (32 + 5 * 32 + 32) + 96,                   // their pause, way down, pause, way up (SpikedBoxLift)
    PIPE_LEFT = 4552, PIPE_RIGHT = 4616, PIPE_Y = 592,                  // 4-A: the last one, that leads to the flagpole
    BACK_ROOM_LEFT = 4096                                               // 6-Castle
};

enum {
    SHELL_COINS = 50, TOWER_COINS = 85, SKY_COINS = 60, WIGGLER_COINS = 400,
    OBJECT_PLAYER = 0x15, OBJECT_FLAGPOLE = 0x24, OBJECT_MONTY_TANK = 0x2B, OBJECT_RED_COIN = 0x50, OBJECT_MONEYBAG = 0x76,
    OBJECT_PETEY = 0x77, OBJECT_MUMMIPOKEY = 0x80, OBJECT_LAKITHUNDER = 0x81, OBJECT_TOADSWORTH = 0x86, OBJECT_CHEEPSKIPPER = 0x87,
    OBJECT_MEGA_GOOMBA = 0xEF, OBJECT_HIT_BLOCK = 0xF0, OBJECT_TOAD_HOUSE_BLOCK = 0x108,
    NO_GUESS = 0xFF,
    SFX_CURSOR = 0xE5,
    SFX_CORRECT = 0x13C                 // the chime for a right answer
};

enum WatchGrass { GRASS_START, GRASS_OFF, GRASS_TOUCHED };              // 4-A

struct Watch {
    u32 version;
    u32 round;                          // PC_ACHIEVEMENT_ROUND, and
    u32 chimes;                         // PC_ACHIEVEMENT_CHIMES, of the frame before
    u32 earned[3];                      // told already, as many as there were before the minigames'
    u16 poles[8];                       // World by world, a bit for each of watchPoles whose top was reached

    // The file.
    bool inGame;                        // it was the map or a level in the frame before
    u8 coinWorlds;                      // the worlds with all their star coins
    bool allExits;
    bool allSpent;
    u16 worldFlags[8];

    // The run: from a level's start until the player leaves it or loses a life.
    bool inRun;
    bool fromStart;                     // not from the checkpoint
    bool stayedSmall;
    bool stayedMini;
    bool wasMini;
    bool stoodOnLift;
    bool touchedWater;
    bool challenge;
    bool ended;                         // the flagpole
    bool poleBroken;
    bool starFinish;
    bool completed;
    s16 firstArea;
    s16 area;
    s32 coins;
    s32 runCoins;
    s32 areaCoins;
    s32 slideCoins;
    s32 rideCoins;
    s16 starTimer;                      // of the frame before
    bool onLift;                        // what it stood on last moves
    u8 grass;                           // WatchGrass
    bool squeezed;
    u32 squeezeStart;
    bool bossSeen;                      // unbeaten
    bool juniorSeen;
    bool juniorByMini;
    s8 bowserHits;

    // The Toad house.
    u8 guess;
    bool guessed;
};
enum { WATCH_VERSION = 1 << 16 | sizeof(Watch) };       // to be raised when Watch changes
enum { WATCH_MAIN_ACHIEVEMENTS = 96 };

// What came later: zeros in a state from before.
struct WatchPage : Watch {
    u32 moreEarned[(PC_ACHIEVEMENT_COUNT + 31) / 32 - 3];

    // The minigame that is played.
    u16 minigame;                       // its scene, 0: none
    bool minigameRuns;                  // it has begun and isn't over
    u8 wonInRow;
    s32 minigameStep;                   // EndSequence::Step
    s32 minigameCoins;                  // both of the frame before
    s32 minigameStars;
};
extern "C" {
WatchPage PC_watch __attribute__((section(".stacks"), aligned(4096)));
void PC_watchFrame();
}

static void watchEarned(u32 achievement)
{
    u32& earned = achievement < WATCH_MAIN_ACHIEVEMENTS ? PC_watch.earned[achievement >> 5]
                                                        : PC_watch.moreEarned[(achievement - WATCH_MAIN_ACHIEVEMENTS) >> 5];
    if (PC_watch.round == 0 || earned >> (achievement & 31) & 1)
        return;
    earned |= 1 << (achievement & 31);
    PCH_event(PC_EVENT_ACHIEVEMENT, achievement, 0, 0);
}

template <class T>
static T* watchFind(u16 objectID, Base* after = NULL)
{
    Base* object = after;
    do
        object = ProcessManager::getNextObjectByObjectID(objectID, object);
    while (object != NULL && object->state != OBJECT_ACTIVE);
    return static_cast<T*>(object);
}

// ---------------------------------------------------------------- the file

static bool watchWorldCoins(u32 world)
{
    const WorldInfo& info = WorldMap::worlds[world];
    for (u32 i = 0; i < info.nodeCount; i++) {
        if (info.nodes[i].flags & WorldmapNode::NODE_HAS_STAR_COINS
                && (Save::mainSave.nodeFlags[world][i] & MainSave::STAR_COIN_MASK) != MainSave::STAR_COIN_MASK)
            return false;
    }
    return true;
}

// Every way that a stage opens is open (not those that star coins buy), and every cannon was used.
static bool watchAllExits()
{
    if (!(Save::mainSave.worldFlags[7] & MainSave::WORLD_FINISHED))
        return false;
    for (u32 world = 0; world < 8; world++) {
        const WorldInfo& info = WorldMap::worlds[world];
        for (u32 i = 0; i < info.pathCount; i++) {
            if (!(info.paths[i].flags & (WorldmapPath::PATH_BOWSER_JR | WorldmapPath::PATH_DOUBLE | WorldmapPath::PATH_HAS_SIGN))
                    && !(Save::mainSave.pathFlags[world][i] & MainSave::PATH_ACTIVATED))
                return false;
        }
        for (u32 i = 0; i < info.nodeCount; i++) {
            if (info.nodes[i].type == NODE_CANNON && !(Save::mainSave.nodeFlags[world][i] & MainSave::NODE_COMPLETED))
                return false;
        }
    }
    return true;
}

// What changed in it counts only while it is played: loading one earns nothing.
static void watchFile(bool inGame)
{
    static const u8 coinAchievements[8] = {
        PC_ACH_W1_COINS, PC_ACH_W2_COINS, PC_ACH_W3_COINS, PC_ACH_W4_COINS, PC_ACH_W5_COINS, PC_ACH_W6_COINS, PC_ACH_W7_COINS,
        PC_ACH_W8_COINS
    };
    Watch& watch = PC_watch;
    bool counts = inGame && watch.inGame;
    watch.inGame = inGame;

    for (u32 world = 0; world < 8; world++) {
        bool all = watchWorldCoins(world);
        if (counts && all && !(watch.coinWorlds >> world & 1))
            watchEarned(coinAchievements[world]);
        watch.coinWorlds = watch.coinWorlds & ~(1 << world) | all << world;

        // The house that comes for the last digits of the time.
        u16 flags = Save::mainSave.worldFlags[world];
        if (counts && Scene::currentSceneID == SCENE_WORLD_MAP && flags & ~watch.worldFlags[world] & MainSave::TOAD_HOUSE) {
            u8 house = Save::mainSave.nodeFlags[world][0];
            watchEarned(house == WorldmapActor::MODEL_RED_HOUSE ? PC_ACH_RED_HOUSE :
                        house == WorldmapActor::MODEL_GREEN_HOUSE ? PC_ACH_GREEN_HOUSE : PC_ACH_YELLOW_HOUSE);
        }
        watch.worldFlags[world] = flags;
    }

    bool allExits = watchAllExits();
    if (counts && allExits && !watch.allExits)
        watchEarned(PC_ACH_ALL_EXITS);
    watch.allExits = allExits;

    u32 completion = Save::mainSave.completion;
    bool allSpent = completion & MainSave::ALL_STAR_COINS_COLLECTED
        && completion & (MainSave::TRIGGER_ALL_STAR_COINS_SPENT | MainSave::ALL_STAR_COINS_SPENT);
    if (counts && allSpent && !watch.allSpent)
        watchEarned(PC_ACH_ALL_SPENT);
    watch.allSpent = allSpent;
}

// ---------------------------------------------------------------- bosses

// Who is beaten in this frame by mini Mario. It has to have been seen before that: when a boss was beaten once, the fight may
// not come again.
static void watchBoss(bool beaten, bool mini, u32 achievement)
{
    Watch& watch = PC_watch;
    if (!beaten)
        watch.bossSeen = true;
    else if (watch.bossSeen) {
        watch.bossSeen = false;
        if (mini)
            watchEarned(achievement);
    }
}

static void watchBowser(const Player& player, bool mini)
{
    Watch& watch = PC_watch;
    Bowser* bowser = watchFind<Bowser>(Bowser::BOWSER_ID);
    bool isGiant = bowser == NULL;
    if (isGiant)
        bowser = watchFind<Bowser>(Bowser::GIANT_BOWSER_ID);
    if (bowser == NULL)
        return;
    bool beaten = bowser->fallStatus != Bowser::NOT_BEATEN || bowser->hitPoints <= 0;
    if (!beaten) {
        watch.bossSeen = true;
        watch.bowserHits = bowser->hitPoints;
        return;
    }
    if (!watch.bossSeen)
        return;
    watch.bossSeen = false;
    if (bowser->hitPoints <= 0)         // a fireball takes one, a shell more
        watchEarned(watch.bowserHits - bowser->hitPoints == 1 ? PC_ACH_BOWSER_FIRE : PC_ACH_BOWSER_SHELL);
    else if (player.isMega() && Bowser::fightStatus == Bowser::FIGHT_WON)
        watchEarned(PC_ACH_BOWSER_MEGA);
    if (mini && isGiant && watch.juniorByMini)
        watchEarned(PC_ACH_MINI_FINAL);
    if (mini && !isGiant && watch.area >= AREA_1_CASTLE && watch.area <= AREA_1_CASTLE_LAST)
        watchEarned(PC_ACH_MINI_BOWSER);
}

static void watchBosses(const Player& player)
{
    Watch& watch = PC_watch;
    bool mini = player.isMini() || watch.wasMini;
    watch.wasMini = player.isMini();

    if (BowserJr* junior = watchFind<BowserJr>(BowserJr::BOWSER_JR)) {
        if (!junior->beaten)
            watch.juniorSeen = true;
        else if (watch.juniorSeen) {
            watch.juniorSeen = false;
            if (watch.area >= AREA_FINAL_CASTLE && watch.area <= AREA_FINAL_CASTLE_LAST)
                watch.juniorByMini = mini;
            for (u32 i = 0; i < sizeof(watchTowers) / sizeof(watchTowers[0]); i++) {
                const WatchTower& tower = watchTowers[i];
                if (watch.firstArea == tower.first && watch.area <= tower.last && watch.fromStart && watch.stayedSmall)
                    watchEarned(tower.achievement);
            }
        }
    }
    watchBowser(player, mini);
    if (Bowser* bowser = watchFind<Bowser>(Bowser::DRY_BOWSER_ID))
        watchBoss(bowser->fallStatus != Bowser::NOT_BEATEN, mini, PC_ACH_MINI_DRY_BOWSER);
    if (Mummipokey* boss = watchFind<Mummipokey>(OBJECT_MUMMIPOKEY))
        watchBoss(boss->damage >= Mummipokey::DAMAGE_MAX, mini, PC_ACH_MINI_MUMMIPOKEY);
    if (Cheepskipper* boss = watchFind<Cheepskipper>(OBJECT_CHEEPSKIPPER))
        watchBoss(boss->damage >= Cheepskipper::DAMAGE_MAX, mini, PC_ACH_MINI_CHEEPSKIPPER);
    if (MegaGoomba* boss = watchFind<MegaGoomba>(OBJECT_MEGA_GOOMBA))
        watchBoss(boss->damageTaken >= MegaGoomba::DAMAGE_MAX, mini, PC_ACH_MINI_MEGA_GOOMBA);
    if (PeteyPiranha* boss = watchFind<PeteyPiranha>(OBJECT_PETEY))
        watchBoss(boss->damage >= PeteyPiranha::DAMAGE_MAX, mini, PC_ACH_MINI_PETEY);
    if (MontyTank* boss = watchFind<MontyTank>(OBJECT_MONTY_TANK))
        watchBoss(boss->beaten, mini, PC_ACH_MINI_MONTY_TANK);
    if (Lakithunder* boss = watchFind<Lakithunder>(OBJECT_LAKITHUNDER))
        watchBoss(boss->damage >= Lakithunder::DAMAGE_MAX, mini, PC_ACH_MINI_LAKITHUNDER);
}

// ---------------------------------------------------------------- places and coins

// It stands on one of the level's own tiles, not on a block or a pipe that all levels have.
static bool watchOnGrass(s32 x, s32 y)
{
    for (s32 side = -5; side <= 5; side += 5) {
        if (Stage::stageLayout->getTile(x + side, y + 2) >= StageLayout::TILESET_FIRST)
            return true;
    }
    return false;
}

static void watchPlaces(const Player& player, s32 taken)
{
    Watch& watch = PC_watch;
    s32 x = player.position.x >> 12;
    s32 y = -player.position.y >> 12;
    u32 touches = player.collisionFlag;
    bool stands = touches & Player::TOUCHES_GROUND;
    if (stands) {
        watch.onLift = touches & Player::TOUCHES_COLLIDER_GROUND;
        if (watch.onLift)
            watch.stoodOnLift = true;
    }

    watch.slideCoins = player.getShellState() == SHELL_SLIDING ? watch.slideCoins + taken : 0;
    switch (watch.area) {
    case AREA_1_CASTLE:
        if (x < SQUEEZE_LEFT) {
            watch.squeezed = true;
            watch.squeezeStart = Game::actorTimer;
        } else if (x >= SQUEEZE_RIGHT) {
            if (watch.squeezed && Game::actorTimer - watch.squeezeStart <= SQUEEZE_CYCLE)
                watchEarned(PC_ACH_SQUEEZE);
            watch.squeezed = false;
        }
        break;
    case AREA_3_A:
        if (taken > 0 && x >= BEACH_LEFT && x < BEACH_RIGHT && y >= BEACH_TOP && y < BEACH_BOTTOM)
            watchEarned(PC_ACH_BEACH);
        break;
    case AREA_4_A:
        if (watch.grass == GRASS_START) {
            if (!stands)
                watch.grass = GRASS_OFF;
        } else if (watch.grass == GRASS_OFF && stands && !watch.onLift) {
            if (watchOnGrass(x, y))
                watch.grass = GRASS_TOUCHED;
            else if (watch.fromStart && x >= PIPE_LEFT && x < PIPE_RIGHT && y >= PIPE_Y - 4 && y <= PIPE_Y + 4)
                watchEarned(PC_ACH_OFF_THE_GRASS);
        }
        break;
    case AREA_5_2_CAVE:
        if (taken > 0 && x >= ROOF_LEFT && x < ROOF_RIGHT && y <= ROOF_Y + 4)
            watchEarned(PC_ACH_CEILING);
        break;
    case AREA_6_2_SKY:
        if (watch.areaCoins >= SKY_COINS)
            watchEarned(PC_ACH_SKY_COINS);
        break;
    case AREA_6_CASTLE:
        if (player.isMini())
            watch.stoodOnLift = true;
        if (x >= BACK_ROOM_LEFT && watch.fromStart && !watch.stoodOnLift)
            watchEarned(PC_ACH_BACK_ROOM);
        break;
    case AREA_7_3:
        if (watch.onLift)
            watch.rideCoins += taken;
        if (watch.rideCoins >= WIGGLER_COINS)
            watchEarned(PC_ACH_WIGGLER_COINS);
        break;
    }
    if (watch.area >= AREA_2_1 && watch.area <= AREA_2_1_LAST && watch.slideCoins >= SHELL_COINS)
        watchEarned(PC_ACH_SHELL_COINS);
    if (watch.area >= AREA_5_TOWER && watch.area <= AREA_5_TOWER_LAST && watch.runCoins >= TOWER_COINS)
        watchEarned(PC_ACH_TOWER_COINS);
}

static void watchObjects()
{
    for (HitBlock* block = watchFind<HitBlock>(OBJECT_HIT_BLOCK); block != NULL; block = watchFind<HitBlock>(OBJECT_HIT_BLOCK, block)) {
        if (block->multiCoinUsedUp || block->item == ITEM_MULTI_COIN_MUSHROOM)
            watchEarned(PC_ACH_COIN_BLOCK);
    }
    for (RedCoin* coin = watchFind<RedCoin>(OBJECT_RED_COIN); coin != NULL; coin = watchFind<RedCoin>(OBJECT_RED_COIN, coin)) {
        if (coin->number >= RedCoin::COIN_COUNT)
            watchEarned(PC_ACH_RED_COINS);
    }
    // It bursts, with a 1-Up in it, and is gone within the frame of the last hit: also those that end now.
    for (Base* bag = ProcessManager::getNextObjectByObjectID(OBJECT_MONEYBAG, NULL); bag != NULL;
            bag = ProcessManager::getNextObjectByObjectID(OBJECT_MONEYBAG, bag)) {
        if (static_cast<Moneybag*>(bag)->stompCount >= Moneybag::STOMPS
                || static_cast<Moneybag*>(bag)->fireballHits >= Moneybag::FIREBALL_HITS)
            watchEarned(PC_ACH_MONEYBAG);
    }
}

// ---------------------------------------------------------------- a level's end

static bool watchHasAllPoles(u32 world)
{
    u32 count = 0;
    while (watchPoles[world][count] != 0xFFFF)
        count++;
    return PC_watch.poles[world] == (1 << count) - 1;
}

static void watchPole(u32 pole)
{
    static const u8 poleAchievements[8] = {
        PC_ACH_W1_POLES, PC_ACH_W2_POLES, PC_ACH_W3_POLES, PC_ACH_W4_POLES, PC_ACH_W5_POLES, PC_ACH_W6_POLES, PC_ACH_W7_POLES,
        PC_ACH_W8_POLES
    };
    for (u32 world = 0; world < 8; world++) {
        for (u32 i = 0; watchPoles[world][i] != 0xFFFF; i++) {
            if (watchPoles[world][i] == pole)
                PC_watch.poles[world] |= 1 << i;
        }
        if (watchHasAllPoles(world))
            watchEarned(poleAchievements[world]);
    }
}

static void watchEnd()
{
    Watch& watch = PC_watch;
    s16 starTimer = watch.starTimer;
    watch.starTimer = Game::playerStarmanTimer[0];
    if (!watch.ended && Stage::endFlags & Stage::END_PLAYER_0) {
        Flagpole* pole = watchFind<Flagpole>(OBJECT_FLAGPOLE);
        while (pole != NULL && pole->points == Flagpole::POINTS_NONE)
            pole = watchFind<Flagpole>(OBJECT_FLAGPOLE, pole);
        watch.ended = true;
        if (pole != NULL) {
            watch.poleBroken = pole->isBroken;
            watch.starFinish = starTimer > 0 || Game::playerStarmanTimer[0] > 0;
            if (pole->points == Flagpole::POINTS_ONE_UP)
                watchPole(watch.area | (pole->isSecretExit ? SECRET : 0));
        }
    }

    bool completed = Game::mapFlags & Game::MAP_STAGE_COMPLETED;
    if (!completed || watch.completed)
        return;
    watch.completed = true;
    for (u32 i = 0; i < sizeof(watchCastles) / sizeof(watchCastles[0]); i++) {
        if (watch.area >= watchCastles[i].first && watch.area <= watchCastles[i].last)
            watchEarned(watchCastles[i].achievement);
    }
    if (Game::getPlayerCharacter(0) == 1)
        watchEarned(PC_ACH_LUIGI);
    if (watch.challenge)
        watchEarned(PC_ACH_CHALLENGE);
    if (watch.poleBroken)
        watchEarned(PC_ACH_POLE_BROKEN);
    if (watch.starFinish)
        watchEarned(PC_ACH_STAR_FINISH);
    if (watch.area >= AREA_3_C && watch.area <= AREA_3_C_LAST && watch.fromStart && watch.stayedMini && !watch.touchedWater
            && watch.runCoins == 0)
        watchEarned(PC_ACH_DRY_FEET);
}

// ---------------------------------------------------------------- Toad houses

static void watchHouse()
{
    Watch& watch = PC_watch;
    Toadsworth* toadsworth = watchFind<Toadsworth>(OBJECT_TOADSWORTH);
    if (toadsworth == NULL)
        return;
    if (toadsworth->house == Toadsworth::HOUSE_ROULETTE) {
        // The last of the four buttons before the block is hit.
        u16 keys = Input::playerKeysPressed[0];
        if (!watch.guessed)
            watch.guess = keys & PAD_BUTTON_L ? 0 : keys & PAD_BUTTON_R ? 1 : keys & PAD_KEY_DOWN ? 2 : keys & PAD_KEY_UP ? 3 : watch.guess;
        ToadHouseBlock* block = watchFind<ToadHouseBlock>(OBJECT_TOAD_HOUSE_BLOCK);
        if (block != NULL && !watch.guessed && block->updateFunction != NULL && block->updateFunction != &ToadHouseBlock::prizeFunction
                && block->updateFunction != &ToadHouseBlock::prizeIntroFunction) {
            watch.guessed = true;
            if (block->rouletteFrame == watch.guess)
                watchEarned(PC_ACH_GUESS);
        }
    } else if (toadsworth->house == Toadsworth::HOUSE_CARDS) {
        // Once the game is over, the blocks that are left open by themselves. The music is for a game that was won.
        u32 others = ((1 << Toadsworth::CARD_COUNT) - 1) & ~(1 << toadsworth->bowserBlock);
        if (toadsworth->gameOver && !watch.guessed) {
            watch.guessed = true;
            if (toadsworth->playsSpecialMusic && (toadsworth->unk500 & others) == others)
                watchEarned(PC_ACH_CARDS);
        }
    }
}

// ---------------------------------------------------------------- every frame

static void watchLevel()
{
    Watch& watch = PC_watch;
    Player* player = watchFind<Player>(OBJECT_PLAYER);
    s32 area = Stage::loadedAreaID;
    if (Scene::currentSceneID != SCENE_STAGE || Game::isVS() || area < 0) {
        watch.inRun = false;
        return;
    }
    if (player == NULL)
        return;                         // between two areas
    if (!watch.inRun) {
        u8* run = (u8*)&watch.inRun;
        for (u32 i = 0; i < sizeof(Watch) - (run - (u8*)&watch); i++)
            run[i] = 0;
        watch.inRun = true;
        watch.fromStart = !Game::checkpointCollected;
        watch.stayedSmall = true;
        watch.stayedMini = true;
        watch.completed = Game::mapFlags & Game::MAP_STAGE_COMPLETED;
        watch.firstArea = area;
        watch.area = -1;
        watch.coins = Game::playerCoins[0];
        watch.guess = NO_GUESS;
    }
    if (area != watch.area) {
        watch.area = area;
        watch.areaCoins = 0;
        watch.rideCoins = 0;
        watch.bossSeen = false;
        watch.juniorSeen = false;
        watch.squeezed = false;
        if (area != AREA_4_A)
            watch.grass = GRASS_TOUCHED;
        for (u32 i = 0; i < sizeof(watchRooms) / sizeof(watchRooms[0]); i++) {
            if (watchRooms[i].area == area)
                watchEarned(watchRooms[i].achievement);
        }
    }
    if (area >= LEVEL_AREAS) {
        watchHouse();
        return;
    }

    s32 taken = Game::playerCoins[0] - watch.coins;
    if (taken < 0)
        taken += 100;                   // they begin at 0 again
    watch.coins = Game::playerCoins[0];
    watch.runCoins += taken;
    watch.areaCoins += taken;
    if (player->currentPowerup != POWERUP_SMALL)
        watch.stayedSmall = false;
    if (!player->isMini())
        watch.stayedMini = false;
    if (player->collisionFlag & (Player::TOUCHES_WATER | Player::TOUCHES_LIQUID))
        watch.touchedWater = true;
    if (Stage::challengeMode != CHALLENGE_NONE && !(Stage::challengeMode & CHALLENGE_DISABLED))
        watch.challenge = true;
    if (Game::playerMegaDestructionScore[0] >= Game::MEGA_DESTRUCTION_SCORE_MAX)
        watchEarned(PC_ACH_MEGA_METER);

    watchPlaces(*player, taken);
    watchObjects();
    watchBosses(*player);
    watchEnd();
}

// ---------------------------------------------------------------- the minigames

struct WatchPoints { u16 game, achievement; u32 points; };
static const WatchPoints watchPoints[] = {              // points, or in the games with levels how many are cleared
    { Minigame::SCENE_LAKITU_LAUNCH, PC_ACH_LAKITU_11, 11 }, { Minigame::SCENE_LAKITU_LAUNCH, PC_ACH_LAKITU_22, 22 },
    { Minigame::SCENE_DANGER_BOB_OMB, PC_ACH_DANGER_1111, 1111 }, { Minigame::SCENE_DANGER_BOB_OMB, PC_ACH_DANGER_4444, 4444 },
    { Minigame::SCENE_WANTED, PC_ACH_WANTED_30, 30 }, { Minigame::SCENE_WHICH_WIGGLER, PC_ACH_WIGGLER_20, 20 },
    { Minigame::SCENE_HIDE_AND_BOO_SEEK, PC_ACH_BOO_5, 5 }, { Minigame::SCENE_HIDE_AND_BOO_SEEK, PC_ACH_BOO_11, 11 },
    { Minigame::SCENE_PUZZLE_PANEL, PC_ACH_PANEL_11, 11 }, { Minigame::SCENE_PUZZLE_PANEL, PC_ACH_PANEL_22, 22 },
    { Minigame::SCENE_MARIOS_SLIDES, PC_ACH_SLIDES_10, 10 }, { Minigame::SCENE_MARIOS_SLIDES, PC_ACH_SLIDES_30, 30 },
    { Minigame::SCENE_SORT_OR_SPLODE, PC_ACH_SORT_40, 40 }, { Minigame::SCENE_SORT_OR_SPLODE, PC_ACH_SORT_120, 120 },
    { Minigame::SCENE_BOUNCE_AND_TROUNCE, PC_ACH_BOUNCE_30, 30 }, { Minigame::SCENE_BOUNCE_AND_TROUNCE, PC_ACH_BOUNCE_80, 80 },
    { Minigame::SCENE_BOB_OMB_SQUAD, PC_ACH_SQUAD_20000, 20000 }, { Minigame::SCENE_BOB_OMB_SQUAD, PC_ACH_SQUAD_50000, 50000 },
    { Minigame::SCENE_TRAMPOLINE_TIME, PC_ACH_TRAMPOLINE_10, 10 }, { Minigame::SCENE_TRAMPOLINE_TIME, PC_ACH_TRAMPOLINE_40, 40 }
};
static const WatchPoints watchCoins[] = {               // when they get more: the save may have so many already
    { Minigame::SCENE_COINCENTRATION, PC_ACH_COINCENTRATION_22, 22 }, { Minigame::SCENE_COINCENTRATION, PC_ACH_COINCENTRATION_33, 33 },
    { Minigame::SCENE_MEMORY_MATCH, PC_ACH_MEMORY_55, 55 },
    { Minigame::SCENE_PICTURE_POKER, PC_ACH_POKER_44, 44 }, { Minigame::SCENE_PICTURE_POKER, PC_ACH_POKER_444, 444 },
    { Minigame::SCENE_PAIR_A_GONE, PC_ACH_PAIR_99, 99 }
};
enum { MEMORY_LEVEL = 15, CLOCK_SECONDS = 50, WINS_IN_ROW = 3 };

static inline void watchWin(bool won, u32 achievement)
{
    PC_watch.wonInRow = won ? PC_watch.wonInRow + 1 : 0;
    PC_watch.minigameRuns = false;
    if (PC_watch.wonInRow == WINS_IN_ROW)
        watchEarned(achievement);
}

static void watchMinigame()
{
    WatchPage& watch = PC_watch;
    Minigame::OnePlayerGame* game = Minigame::OnePlayerGame::current;
    if (game == NULL || game->state != OBJECT_ACTIVE) {
        if (watch.minigameRuns)                         // left before its end
            watch.wonInRow = 0;
        watch.minigame = 0;
        watch.minigameRuns = false;
        return;
    }
    bool isNew = watch.minigame != game->id;
    if (isNew) {
        watch.minigame = game->id;
        watch.wonInRow = 0;
    }
    s32 step = game->endSequence.step;
    bool ends = !isNew && step != watch.minigameStep;
    s32 coins = game->coins;
    s32 stars = game->stars;

    for (u32 i = 0; i < sizeof(watchPoints) / sizeof(watchPoints[0]); i++) {
        if (watchPoints[i].game == game->id && game->points >= watchPoints[i].points)
            watchEarned(watchPoints[i].achievement);
    }
    for (u32 i = 0; i < sizeof(watchCoins) / sizeof(watchCoins[0]); i++) {
        if (watchCoins[i].game == game->id && !isNew && coins > watch.minigameCoins && coins >= (s32)watchCoins[i].points)
            watchEarned(watchCoins[i].achievement);
    }
    switch (game->id) {
    case Minigame::SCENE_SNOWBALL_SLALOM: {
        s32 state = static_cast<Minigame::SnowballSlalom*>(game)->state;
        if (state == Minigame::SnowballSlalom::ROLL)
            watch.minigameRuns = true;
        else if (watch.minigameRuns && state == Minigame::SnowballSlalom::GOAL) {
            watchEarned(PC_ACH_SLALOM_GOAL);
            watchWin(true, PC_ACH_SLALOM_ROW);
        } else if (watch.minigameRuns && state == Minigame::SnowballSlalom::TIME_UP)
            watchWin(false, PC_ACH_SLALOM_ROW);
        break;
    }
    case Minigame::SCENE_PAIR_A_GONE:
        if (ends && step == Minigame::EndSequence::WIN)
            watchWin(true, PC_ACH_PAIR_ROW);
        else if (ends && step == Minigame::EndSequence::LOSE)
            watchWin(false, PC_ACH_PAIR_ROW);
        else if (step == Minigame::EndSequence::NONE)
            watch.minigameRuns = true;
        break;
    case Minigame::SCENE_BALLOON_RACING:
        if (static_cast<Minigame::BalloonRacing*>(game)->inGoal != 0)
            watchEarned(PC_ACH_BALLOON_GOAL);
        break;
    case Minigame::SCENE_WHACK_A_MONTY: {
        s32 score = static_cast<Minigame::WhackAMonty*>(game)->score;
        if (score >= 44)
            watchEarned(PC_ACH_MONTY_44);
        if (score >= 77)
            watchEarned(PC_ACH_MONTY_77);
        break;
    }
    case Minigame::SCENE_WANTED:
        if (static_cast<Minigame::Wanted*>(game)->time >= CLOCK_SECONDS)
            watchEarned(PC_ACH_WANTED_TIME);
        break;
    case Minigame::SCENE_WHICH_WIGGLER:
        if (static_cast<Minigame::WhichWiggler*>(game)->secondsLeft >= CLOCK_SECONDS)
            watchEarned(PC_ACH_WIGGLER_TIME);
        break;
    case Minigame::SCENE_MEMORY_MATCH:                  // a star for each level
        if (!isNew && stars > watch.minigameStars && stars >= MEMORY_LEVEL)
            watchEarned(PC_ACH_MEMORY_15);
        break;
    }
    watch.minigameStep = step;
    watch.minigameCoins = coins;
    watch.minigameStars = stars;
}

void PC_watchFrame()
{
    Watch& watch = PC_watch;
    bool inMinigames = App::getBootTarget() == App::BOOT_MINIGAMES;
    if (watch.version != WATCH_VERSION) {
        for (u32 i = 0; i < sizeof(Watch); i++)
            ((u8*)&watch)[i] = 0;
        watch.version = WATCH_VERSION;
    }
    u32 chimes = PC_shared.values[PC_ACHIEVEMENT_CHIMES];
    if (watch.round != PC_shared.values[PC_ACHIEVEMENT_ROUND]) {
        watch.round = PC_shared.values[PC_ACHIEVEMENT_ROUND];
        for (u32 i = 0; i < sizeof(watch.earned) / sizeof(watch.earned[0]); i++)
            watch.earned[i] = 0;
        for (u32 i = 0; i < sizeof(PC_watch.moreEarned) / sizeof(PC_watch.moreEarned[0]); i++)
            PC_watch.moreEarned[i] = 0;
    } else if (watch.chimes != chimes) {
        if (inMinigames)
            Minigame::Sound::playSFX(Minigame::Sound::SFX_SYS_CORRECT_CHIME);
        else
            SND::playSFX(SFX_CORRECT);
    }
    watch.chimes = chimes;
    if (PC_shared.values[PC_CURSOR_MOVED] && !inMinigames)
        SND::playSFX(SFX_CURSOR);
    if (inMinigames) {
        watchMinigame();
        return;
    }
    u32 scene = Scene::currentSceneID;
    watchFile(scene == SCENE_WORLD_MAP || scene == SCENE_STAGE || scene == SCENE_STAGE_INTRO || scene == SCENE_ENDING);
    watchLevel();
}

// Where the mouth of the pipe is that the player goes into or comes out of (PlayerPipes.cpp: entrancePosition is where that ends).
static u32 pipeLook(const Player& player)
{
    const Player::StateFunction state = player.transitionState;
    if (!player.transitioningFlag)
        return 0;
    const Vec3& end = player.entrancePosition;
    const bool mini = player.currentPowerup == POWERUP_MINI;
    const fx32 inside = player.pipeType & USE_MINI_PIPE ? FX32(8) : FX32(16);
    const fx32 outside = mini ? FX32(4) : FX32(8);
    u32 side;
    fx32 mouth;
    if (state == &Player::enterPipeDownTransitState) {
        side = PC_PIPE_BELOW;
        mouth = end.y + inside * 2;
    } else if (state == &Player::crawlPipeDownTransitState || state == &Player::exitPipeUpTransitState
               || state == &Player::vsPipeTransitState) {
        side = PC_PIPE_BELOW;
        mouth = end.y;
    } else if (state == &Player::enterPipeUpTransitState || state == &Player::crawlPipeUpTransitState) {
        side = PC_PIPE_ABOVE;
        mouth = end.y;
    } else if (state == &Player::exitPipeDownTransitState) {
        side = PC_PIPE_ABOVE;
        mouth = end.y + (mini ? FX32(12) : player.currentPowerup == POWERUP_SMALL ? FX32(20) : player.constants->bodyHeight);
    } else if (state == &Player::enterPipeRightTransitState || state == &Player::crawlPipeRightTransitState) {
        side = PC_PIPE_RIGHT;
        mouth = end.x - inside;
    } else if (state == &Player::exitPipeLeftTransitState) {
        side = PC_PIPE_RIGHT;
        mouth = end.x + outside;
    } else if (state == &Player::enterPipeLeftTransitState || state == &Player::crawlPipeLeftTransitState) {
        side = PC_PIPE_LEFT;
        mouth = end.x + inside;
    } else if (state == &Player::exitPipeRightTransitState) {
        side = PC_PIPE_LEFT;
        mouth = end.x - outside;
    } else {
        return 0;
    }
    fx32 distance = mouth - (side == PC_PIPE_BELOW || side == PC_PIPE_ABOVE ? player.position.y : player.position.x);
    if (distance < -FX32(100) || distance > FX32(100))
        return 0;
    return PC_LOOK_PIPE | side << 24 | ((distance >> 8) & 0xFFFF) << 4;
}

// By the palette of the body (PlayerModel::render). 0: as always, or another model.
u32 PC_playerLook(const NNSG3dResMdl* model)
{
    const NNSG3dResMat* materials = NNS_G3dGetMat(model);
    if (model->info.numNode != 16 || materials->dict.numEntry != 1)
        return 0;
    u32 pipe = 0;
    if (Scene::currentSceneID == SCENE_STAGE)
        for (s32 i = 0; i < 2; i++) {
            Player* player = Game::getPlayer(i);
            if (player != NULL && player->model.getBody()->renderObj.resMdl == model)
                pipe = pipeLook(*player);
        }
    u32 palette = NNS_G3dGetMatDataByIdx((NNSG3dResMat*)materials, 0)->texPlttBase;
    for (u32 i = 0; i < 4; i++) {
        u32 own = Game::getPlayerPaletteParams(PlayerModel::bodyPaletteSlots[i >> 1][i & 1]);
        for (u32 look = 1; look < 4; look++)
            if (own != 0 && palette == own + PlayerModel::bodyPaletteOffsets[look])
                return look | pipe;
    }
    return pipe;
}
