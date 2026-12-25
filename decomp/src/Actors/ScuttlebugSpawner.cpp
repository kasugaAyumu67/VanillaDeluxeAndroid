// ov080
#include "Actors/ScuttlebugSpawner.hpp"
#include "Actors/Scuttlebug.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

enum { OBJECT_SCUTTLEBUG = 0x75, SCUTTLEBUG_MAX = 6 };

// One that lets go of a thread of 9 tiles.
#define SCUTTLEBUG_SETTINGS (1 << Scuttlebug::SETTING_RANGE_SHIFT | 4 << Scuttlebug::SETTING_LENGTH_SHIFT | 1)
#define SCUTTLEBUG_Z FX32(128)
#define RIGHT_DISTANCE FX32(128)            // from the player
#define LEFT_DISTANCE FX32(64)
#define LOW_PLACE FX32(-616)                // below it the left one comes down on the player

const fx32 ScuttlebugSpawner::leftPlacesY[PLACE_COUNT] = { FX32(32), FX32(32), FX32(24), FX32(16) };
const fx32 ScuttlebugSpawner::rightPlacesY[PLACE_COUNT] = { FX32(32), FX32(16), FX32(32), FX32(32) };
const u16 ScuttlebugSpawner::times[TIME_COUNT] = { 240, 300, 240, 300, 240, 180, 240, 300 };
const ActorProfile ScuttlebugSpawner::profile = { construct, 0x3F, 0x4D, loadResources };
const ScuttlebugSpawner::StateFunction ScuttlebugSpawner::spawnFunction = &ScuttlebugSpawner::spawnState;

s32 ScuttlebugSpawner::onUpdate()
{
    updateState();
    destroyOutOfView();
    return 1;
}

void ScuttlebugSpawner::destroyOutOfView()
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

s32 ScuttlebugSpawner::onCreate()
{
    zoneID = settings >> SETTING_ZONE_SHIFT;
    visible = false;
    collisionType = COLLISION_UNK1;
    switchState(&spawnFunction);
    return 1;
}

bool ScuttlebugSpawner::spawnState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = 0;
        secondTimer = 0;
        spawnCount = 0;
        return true;
    }
    if (updateStep == -1)
        return true;
    if (Game::getPlayerCount() == 1) {
        Player* player = Game::getLocalPlayer();
        if (isInZone(*player))
            updateTimer(*player, false);
        return true;
    }

    Player* player0 = Game::getPlayer(0);
    Player* player1 = Game::getPlayer(1);
    if (separateTimers) {
        if (isInZone(*player0))
            updateTimer(*player0, false);
        if (isInZone(*player1))
            updateTimer(*player1, true);
        return true;
    }
    bool inZone0 = player0 != NULL && isInZone(*player0);
    bool inZone1 = player1 != NULL && isInZone(*player1);
    if (inZone0 && inZone1) {
        if (player0->position.x > player1->position.x)
            updateTimer(*player0, false);
        else
            updateTimer(*player1, false);
    } else if (inZone0) {
        updateTimer(*player0, false);
    } else if (inZone1) {
        updateTimer(*player1, false);
    }
    return true;
}

void ScuttlebugSpawner::updateTimer(Player& player, bool second)
{
    u16& left = second ? secondTimer : timer;
    if (left != 0) {
        left--;
        return;
    }
    spawnScuttlebugs(player);
    left = times[spawnCount % TIME_COUNT];
    spawnCount++;
}

void ScuttlebugSpawner::spawnScuttlebugs(Player& player)
{
    s32 count = getActorCount(OBJECT_SCUTTLEBUG);
    if (count >= SCUTTLEBUG_MAX)
        return;
    fx32 top = -Stage::cameraY[player.linkedPlayerID];
    fx32 leftX = player.position.y < LOW_PLACE ? player.position.x : player.position.x - LEFT_DISTANCE;
    fx32 leftY = top + leftPlacesY[spawnCount % PLACE_COUNT];
    Vec3 place(player.position.x + RIGHT_DISTANCE, top + rightPlacesY[spawnCount % PLACE_COUNT], SCUTTLEBUG_Z);
    spawnActor(OBJECT_SCUTTLEBUG, SCUTTLEBUG_SETTINGS, &place, NULL, NULL, NULL);
    place.x = leftX;
    place.y = leftY;
    spawnActor(OBJECT_SCUTTLEBUG, SCUTTLEBUG_SETTINGS, &place, NULL, NULL, NULL);
}

bool ScuttlebugSpawner::isInZone(const Player& player) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    const Vec3& place = player.position;
    return zone.x <= place.x && place.x <= zone.x + zone.width
        && zone.y >= place.y && place.y >= zone.y - zone.height;
}

bool ScuttlebugSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(&spawnFunction);
    return (this->**updateFunction)();
}

bool ScuttlebugSpawner::switchState(const StateFunction* function)
{
    if (updateFunction != function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool ScuttlebugSpawner::loadResources()
{
    Scuttlebug::loadResources();
    return true;
}

Object* ScuttlebugSpawner::construct()
{
    return new ScuttlebugSpawner;
}
