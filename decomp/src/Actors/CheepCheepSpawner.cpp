// ov025
#include "Actors/CheepCheepSpawner.hpp"
#include "Actors/CheepCheep.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    PAIR_TIME = 31                          // between the two, and from one that is gone to the next
};

#define FISH_Z FX32(128)
#define RUNNING_LEFT FX32(-0.5)             // from this speed on the fish that come from the right are fast

const u8 CheepCheepSpawner::fishTypes[2] = { CheepCheep::TYPE_SPAWNED, CheepCheep::TYPE_SPAWNED_CHASING };
const u16 CheepCheepSpawner::groupTimes[4] = { 56, 24, 40, 8 };
const fx32 CheepCheepSpawner::numberOffsetsY[4] = { FX32(16), 0, 0, FX32(-16) };

const CheepCheepSpawner::StateFunction CheepCheepSpawner::pairFunction = &CheepCheepSpawner::pairState;
const CheepCheepSpawner::StateFunction CheepCheepSpawner::groupFunction = &CheepCheepSpawner::groupState;

const ActorProfile CheepCheepSpawner::profile = { construct, 0x3C, 0x4A, loadResources };

static inline fx32 getRightOfCamera(s32 screen)
{
    return Stage::cameraX[screen] + Stage::cameraWidth[screen] + FX32(8);
}

static inline fx32 getLeftOfCamera(s32 screen)
{
    return Stage::cameraX[screen] - FX32(16);
}

static inline u32 makeFishSettings(u8 type, u32 direction, u32 slow)
{
    return type | direction << CheepCheep::SETTING_DIRECTION_SHIFT | slow << CheepCheep::SETTING_SLOW_SHIFT;
}

// It starts outside of the picture, where another view can be: it belongs to the player's.
static inline void assignPlayerView(StageEntity& fish, Vec3& place, s32 screen)
{
#ifdef NSMB_PC
    place.x = Stage::cameraX[screen] + (Stage::cameraWidth[screen] >> 1);
#else
    place.x = Stage::cameraX[screen] + FX32(128);
#endif
    place.y = -FX32(16) - Stage::cameraY[screen];
    fish.assignView(place);
}

static inline u8 goBack(u8 number, u8 count, u8 step)
{
    number -= step;
    return (s8)number < 0 ? count - 1 : number;
}

// The number, or one before it that isn't in used yet.
static inline u8 findUnused(u8 number, u16 used, u8 count, u8 tries, u8 firstStep)
{
    if ((used & 1 << number) == 0)
        return number;
    number = goBack(number, count, firstStep);
    for (u8 i = 0; i < tries && (used & 1 << number) != 0; i++)
        number = goBack(number, count, 1);
    return number;
}

static inline bool isInTornado(const Player& player)
{
    return player.constrainedMovement == PlayerBase::CONSTRAINED_TORNADO;
}

inline bool CheepCheepSpawner::spawnsRed() const
{
    return fishType != CheepCheep::TYPE_SPAWNED;
}

inline void CheepCheepSpawner::startGroup(Player& player)
{
    if ((groupCount & 7) == 5)
        fishLeft = 2;
    else
        fishLeft = spawnsRed() ? 1 : 3;
    usedColumns = 0;
    usedRows = 0;
    groupTimer = groupTimes[Net::getRandomBelow(4)];
    spawnFish(player);
}

inline void CheepCheepSpawner::track(const Player& player, Vec3& lastPosition)
{
    if (isInZone(player))
        distance += MATH_ABS(lastPosition.x - player.position.x);
    lastPosition.x = player.position.x;
}

s32 CheepCheepSpawner::onUpdate()
{
    updateState();
    destroyOutOfView();
    return true;
}

void CheepCheepSpawner::destroyOutOfView()
{
    if (Game::getPlayerCount() == 1) {
        if (Game::getPlayer(Net::localAid)->viewID != viewID)
            destroy(true);
        return;
    }
    u8 view0 = Game::getPlayer(0)->viewID;
    u8 view1 = Game::getPlayer(1)->viewID;
    if (view0 != viewID && view1 != viewID)
        destroy(true);
}

s32 CheepCheepSpawner::onCreate()
{
    atPlayer = settings & SETTING_AT_PLAYER;
    fishType = fishTypes[settings >> SETTING_KIND_SHIFT & SETTING_KIND];
    zoneID = settings >> SETTING_ZONE_SHIFT;
    fishLeft = 0;
    usedChoices = 0;
    usedColumns = 0;
    usedRows = 0;
    groupParity = 0;
    groupCount = 0;
    lastRow = 0xFF;
    for (s32 i = 0; i < PAIR_COUNT; i++)
        fishGUIDs[i] = 0;
    visible = false;
    collisionType = COLLISION_UNK1;
    if (!spawnsRed())
        switchState(pairFunction);
    else
        switchState(groupFunction);
    return true;
}

// The next group comes when its time is up, or earlier when the players have gone far.
bool CheepCheepSpawner::groupState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldown = 8;
        distance = 0;
        groupTimer = 0;
        return true;
    }
    if (updateStep == -1)
        return true;

    bool waits = false;
    Player* player0;
    Player* player1;
    if (Game::getPlayerCount() == 1) {
        player0 = Game::getLocalPlayer();
    } else {
        player0 = Game::getPlayer(0);
        player1 = Game::getPlayer(1);
    }
    if (fishLeft != 0) {
        if (fishLeft == 1 && groupTimer != 0) {
            groupTimer--;
            waits = true;
        }
        if (!waits)
            spawnFish(*player0);
    }

    if (player0->position.x - lastPosition0.x >= 0) {
        updateDistance();
    } else {                                // to the left it takes longer
        cooldown++;
        lastPosition0.x = player0->position.x;
        if (Game::getPlayerCount() != 1)
            lastPosition1.x = player1->position.x;
    }

    fx32 neededDistance = spawnsRed() ? FX32(128) : FX32(192);
    countDown(cooldown);
    if (cooldown != 0 && distance <= neededDistance)
        return true;
    bool timeIsUp = false;
    if (cooldown == 0)
        timeIsUp = true;
    if (spawnsRed())
        cooldown = (getRandom() >> 16 & 0x3F) + 320;
    else
        cooldown = (getRandom() >> 16 & 0x1F) + 576;
    distance = 0;

    if (Game::getPlayerCount() == 1) {
        Player& player = *Game::getLocalPlayer();
        if ((!isInTornado(player) || timeIsUp) && isInZone(player))
            startGroup(player);
        return true;
    }

    Player& first = *Game::getPlayer(0);
    Player& second = *Game::getPlayer(1);
    u8 players = 0;                         // that get some: a bit for each
    if (isInZone(first))
        players |= 1;
    if (isInZone(second))
        players |= 2;
    if (!timeIsUp) {
        if (isInTornado(first))
            players &= ~1;
        if (isInTornado(second))
            players &= ~2;
    }
    if (players == 3) {
        u8 number = getRandom() >> 18 & 2;
        spawnForPlayer(first, second, number);
        spawnForPlayer(second, first, number + 1);
    } else if (players != 0) {
        startGroup(players == 2 ? second : first);
    }
    return true;
}

void CheepCheepSpawner::updateDistance()
{
    if (Game::getPlayerCount() == 1) {
        track(*Game::getLocalPlayer(), lastPosition0);
        return;
    }
    Player& player0 = *Game::getPlayer(0);
    Player& player1 = *Game::getPlayer(1);
    track(player0, lastPosition0);
    track(player1, lastPosition1);
}

// It comes from behind the player, and not where the other one would see it appear.
void CheepCheepSpawner::spawnForPlayer(Player& player, Player& other, u8 number)
{
    Vec3 place(0, 0, FISH_Z);
    u32 fishDirection = RIGHT;
    u8 playerDirection = player.direction;
    s32 screen = player.linkedPlayerID;
    s32 otherScreen = other.linkedPlayerID;
    if (playerDirection != RIGHT) {
        place.x = getLeftOfCamera(screen);
    } else {
        fishDirection = LEFT;
        place.x = getRightOfCamera(screen);
    }
    if (atPlayer)
        place.y = player.getCenterY();
    else
        place.y = (((getRandom() >> 18 & 0x7F) + 32) << 12) - Stage::cameraY[screen];
    place.y += numberOffsetsY[number];

    FxRect box = getBoxAround(renderSize);
    if (!Stage::isOutsideCamera(place, box, otherScreen)) {
        if (playerDirection != RIGHT)
            place.x = getLeftOfCamera(otherScreen);
        else
            place.x = getRightOfCamera(otherScreen);
    }
    StageEntity* fish = (StageEntity*)spawnActor(CheepCheep::CHEEP_CHEEP, makeFishSettings(fishType, fishDirection, 0),
        &place, NULL, NULL, NULL);
    if (fish != NULL)
        assignPlayerView(*fish, place, screen);
}

void CheepCheepSpawner::spawnFish(Player& player)
{
    bool runsLeft = false;
    Vec3 place(0, 0, FISH_Z);
    s32 screen = player.linkedPlayerID;
    u8 playerDirection = player.direction;
    fx32 playerVelocity = player.velH;
    u8 column = findUnused(Net::getRandomBelow(COLUMN_COUNT), usedColumns, COLUMN_COUNT, COLUMN_COUNT, 1);
    u8 row = findUnused(Net::getRandomBelow(ROW_COUNT), usedRows, ROW_COUNT, ROW_COUNT - 1, 1);

    u32 fishDirection;
    if (spawnsRed()) {
        if (playerDirection != RIGHT) {
            fishDirection = RIGHT;
            place.x = getLeftOfCamera(screen) - (column << 16);
        } else {
            fishDirection = LEFT;
            place.x = getRightOfCamera(screen) + (column << 16);
        }
    } else {
        if (playerVelocity <= RUNNING_LEFT)
            runsLeft = true;
        fishDirection = LEFT;
        place.x = getRightOfCamera(screen) + (column << 16);
    }

    u8 choice = Net::getRandomBelow(CHOICE_COUNT);
    u32 slow;
    if (runsLeft) {
        slow = false;
    } else {
        if (fishLeft == 1)
            slow = false;
        else if (fishLeft == 2)
            slow = Net::getRandomBelow(2);
        else
            slow = true;
        choice = findUnused(choice, usedChoices, CHOICE_COUNT, CHOICE_COUNT, 2);
    }
    usedColumns |= 1 << column;
    usedRows |= 1 << row;
    usedChoices |= 1 << choice;

    place.y = -FX32(32) - (Stage::cameraY[screen] + (row << 16));
    StageEntity* fish = (StageEntity*)spawnActor(CheepCheep::CHEEP_CHEEP,
        makeFishSettings(fishType, fishDirection, slow), &place, NULL, NULL, NULL);
    if (fish != NULL)
        assignPlayerView(*fish, place, screen);

    countDown(fishLeft);
    if (fishLeft == 0) {
        groupParity = (groupParity + 1) & 1;
        groupCount++;
        if (groupParity == 0)
            usedChoices = 0;
    }
}

bool CheepCheepSpawner::pairState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldown = 8;
    } else if (updateStep != -1) {
        Player& player = *Game::getLocalPlayer();
        if (isInZone(player)) {
            countDown(cooldown);
            if (cooldown == 0) {
                cooldown = PAIR_TIME;
                s32 slot = findFreeSlot();
                if (slot < PAIR_COUNT)
                    spawnPairFish(player, slot);
            }
        }
    }
    return true;
}

s32 CheepCheepSpawner::findFreeSlot()
{
    s32 slot;
    for (slot = 0; slot < PAIR_COUNT; slot++) {
        if (fishGUIDs[slot] == 0)
            break;
        if (ProcessManager::getObjectByID(fishGUIDs[slot]) == NULL) {
            fishGUIDs[slot] = 0;
            break;
        }
    }
    return slot;
}

void CheepCheepSpawner::spawnPairFish(Player& player, s32 slot)
{
    bool runsLeft = false;
    Vec3 place(0, 0, FISH_Z);
    if (player.velH <= RUNNING_LEFT)
        runsLeft = true;
    s32 screen = player.linkedPlayerID;
    place.x = getRightOfCamera(screen);
    u32 slow = runsLeft ? 0 : Net::getRandomBelow(2);
    u8 row = Net::getRandomBelow(PAIR_ROW_COUNT);
    if (lastRow == row)
        row = (row + 2) & (PAIR_ROW_COUNT - 1);
    lastRow = row;
    place.y = -FX32(32) - (Stage::cameraY[screen] + (row << 16));
    StageEntity* fish = (StageEntity*)spawnActor(CheepCheep::CHEEP_CHEEP, makeFishSettings(fishType, LEFT, slow),
        &place, NULL, NULL, NULL);
    if (fish != NULL) {
        fishGUIDs[slot] = fish->guid;
        assignPlayerView(*fish, place, screen);
    }
}

bool CheepCheepSpawner::isInZone(const Player& player) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    const Vec3& place = player.position;
    return zone.x <= place.x && place.x <= zone.x + zone.width
        && zone.y >= place.y && place.y >= zone.y - zone.height;
}

bool CheepCheepSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(groupFunction);
    return (this->**updateFunction)();
}

bool CheepCheepSpawner::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool CheepCheepSpawner::loadResources()
{
    CheepCheep::loadResources();
    return true;
}

Object* CheepCheepSpawner::construct()
{
    return new CheepCheepSpawner;
}
