// ov058
#include "Actors/SpikeBassSpawner.hpp"
#include "Actors/SpikeBass.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"

enum { STAGE_OBJECT_SPIKE_BASS = 258 };

enum { SPAWN_COOLDOWN = 128 };

const ActorProfile SpikeBassSpawner::profile = {
    SpikeBassSpawner::construct, 0x9D, 0xB7, SpikeBassSpawner::loadResources
};

s32 SpikeBassSpawner::onUpdate()
{
    updateState();
    return 1;
}

s32 SpikeBassSpawner::onCreate()
{
    zoneID = settings >> SETTING_ZONE_SHIFT;
    visible = false;
    collisionType = COLLISION_UNK1;
    switchState(&SpikeBassSpawner::mainState);
    return 1;
}

bool SpikeBassSpawner::mainState()
{
    if (updateStep == 0) {
        cooldownA = 0;
        spikeBassGUID = 0;
        updateStep++;
    } else if (updateStep != -1) {
        Player* player = Game::getLocalPlayer();
        if (player == NULL || player->viewID != viewID) {
            destroy(false);
            return true;
        }
        if (isPlayerInZone(*player, zoneID)) {
            if (spikeBassGUID == 0) {
                // One that goes away sets cooldownA, too.
                if (spawnCooldown != 0)
                    spawnCooldown--;
                else if (cooldownA == 0)
                    spikeBassGUID = spawn(*player);
            } else if (ProcessManager::getObjectByID(spikeBassGUID) == NULL) {
                spikeBassGUID = 0;
                spawnCooldown = SPAWN_COOLDOWN;
            }
        } else if (spikeBassGUID != 0) {
            SpikeBass* spikeBass = (SpikeBass*)ProcessManager::getObjectByID(spikeBassGUID);
            if (spikeBass != NULL) {
                spikeBass->inactiveDestroyFlag = true;
            } else {
                spikeBassGUID = 0;
                spawnCooldown = SPAWN_COOLDOWN;
            }
        }
    }
    return true;
}

u32 SpikeBassSpawner::spawn(const Player& player)
{
    s8 playerID = player.linkedPlayerID;
    fx32 halfWidth = Stage::cameraWidth[playerID] >> 1;
    Vec3 place;
    place.x = Stage::cameraX[playerID] + halfWidth;
    place.x += unitDirection[getDirectionOf(Stage::cameraSpeed[playerID].x)] * (halfWidth + FX32(32));
    place.y = position.y;
    place.z = FX32(128);
    SpikeBass* spikeBass = (SpikeBass*)Stage::spawnStageObject(STAGE_OBJECT_SPIKE_BASS, SpikeBass::SETTING_SPAWNED, &place);
    if (spikeBass == NULL)
        return 0;
    spikeBass->spawnerGUID = guid;
    return spikeBass->guid;
}

void SpikeBassSpawner::updateState()
{
    (this->*updateFunction)();
}

bool SpikeBassSpawner::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool SpikeBassSpawner::loadResources()
{
    SpikeBass::loadResources();
    return true;
}

Object* SpikeBassSpawner::construct()
{
    return new SpikeBassSpawner;
}
