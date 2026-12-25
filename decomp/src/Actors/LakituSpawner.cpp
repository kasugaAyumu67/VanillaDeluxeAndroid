// ov066
#include "Actors/LakituSpawner.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

enum { STAGE_OBJECT_LAKITU = 40 };

enum { SPAWN_COOLDOWN = 128 };

const LakituSpawner::StateFunction LakituSpawner::mainFunction = &LakituSpawner::mainState;

const ActorProfile LakituSpawner::profile = { construct, 0x3B, 0x49, loadResources };

LakituSpawner::~LakituSpawner()
{
}

s32 LakituSpawner::onUpdate()
{
    callState();
    updateDestroy();
    return true;
}

void LakituSpawner::updateDestroy()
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

s32 LakituSpawner::onCreate()
{
    multiTarget = settings & SETTING_MULTI_TARGET;
    spinyType = (settings & SETTING_SPINY_TYPE) >> SETTING_SPINY_TYPE_SHIFT;
    zoneID = settings >> SETTING_ZONE_SHIFT;
    visible = false;
    collisionType = COLLISION_UNK1;
    switchState(mainFunction);
    return true;
}

bool LakituSpawner::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        spawnCooldowns[0] = 0;
        spawnCooldowns[1] = 0;
        cooldownA = 0;
        lakituGUIDs[0] = 0;
        lakituGUIDs[1] = 0;
    } else if (updateStep != -1) {
        lakitus[0] = (Lakitu*)ProcessManager::getObjectByID(lakituGUIDs[0]);
        if (Game::getPlayerCount() == 1) {
            Player* player = Game::getLocalPlayer();
            if (targetAvailable(player))
                updateSpawner(player, 0);
            else
                dismissLakitu(lakitus[0]);
            return true;
        }
        lakitus[1] = (Lakitu*)ProcessManager::getObjectByID(lakituGUIDs[1]);
        Player* player0 = Game::getPlayer(0);
        Player* player1 = Game::getPlayer(1);
        if (multiTarget) {
            if (targetAvailable(player0))
                updateSpawner(player0, 0);
            else
                dismissLakitu(lakitus[0]);
            if (targetAvailable(player1))
                updateSpawner(player1, 1);
            else
                dismissLakitu(lakitus[1]);
            return true;
        }
        bool available0 = player0 != NULL && targetAvailable(player0);
        bool available1 = player1 != NULL && targetAvailable(player1);
        if (available0 && available1)
            updateSpawner(player0->position.x > player1->position.x ? player0 : player1, 0);
        else if (available0)
            updateSpawner(player0, 0);
        else if (available1)
            updateSpawner(player1, 0);
        else
            dismissLakitu(lakitus[0]);
    }
    return true;
}

void LakituSpawner::dismissLakitu(Lakitu* lakitu)
{
    if (lakitu != NULL)
        lakitu->inactiveDestroyFlag = true;
}

// A Lakitu that goes away sets cooldownA, too.
void LakituSpawner::updateSpawner(Player* player, u32 lakituID)
{
    if (cooldownA != 0)
        return;
    u32 index = lakituID == 0 ? 0 : 1;
    if (lakitus[index] != NULL)
        return;
    if (spawnCooldowns[index] != 0) {
        spawnCooldowns[index]--;
        return;
    }
    lakituGUIDs[index] = spawnLakitu(player)->guid;
    spawnCooldowns[index] = SPAWN_COOLDOWN;
}

Lakitu* LakituSpawner::spawnLakitu(Player* player)
{
    s8 playerID = player->linkedPlayerID;
    u32 lakituSettings = spinyType | Lakitu::SETTING_SPAWNED | Lakitu::SETTING_APPEARS;
    if (multiTarget)
        lakituSettings |= playerID << Lakitu::SETTING_TARGET_SHIFT;
    else
        lakituSettings |= Lakitu::TARGET_CLOSEST << Lakitu::SETTING_TARGET_SHIFT;
    Vec3 place(Stage::cameraX[playerID] + Stage::cameraWidth[playerID] + FX32(8), position.y, FX32(128));
    Lakitu* lakitu = (Lakitu*)Stage::spawnStageObject(STAGE_OBJECT_LAKITU, lakituSettings, &place);
    if (lakitu != NULL)
        lakitu->spawnerGUID = guid;
    return lakitu;
}

bool LakituSpawner::targetAvailable(Player* player)
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    const Vec3& place = player->position;
    return zone.x <= place.x && place.x <= zone.x + zone.width
        && zone.y >= place.y && place.y >= zone.y - zone.height;
}

void LakituSpawner::callState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    (this->**updateFunction)();
}

bool LakituSpawner::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool LakituSpawner::loadResources()
{
    Lakitu::loadResources();
    return true;
}

Object* LakituSpawner::construct()
{
    return new LakituSpawner;
}
