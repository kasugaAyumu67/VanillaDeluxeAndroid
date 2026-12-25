// ov038
#include "Actors/CrowberSpawner.hpp"
#include "Actors/Crowber.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"

enum { OBJECT_CROWBER = 0x94 };

enum { SPAWN_COOLDOWN = 128 };

const ActorProfile CrowberSpawner::profile = { CrowberSpawner::construct, 0x9A, 0xB3, CrowberSpawner::loadResources };

s32 CrowberSpawner::onUpdate()
{
    updateState();
    return 1;
}

s32 CrowberSpawner::onCreate()
{
    zoneID = settings >> SETTING_ZONE_SHIFT;
    visible = false;
    collisionType = COLLISION_UNK1;
    switchState(&CrowberSpawner::mainState);
    return 1;
}

bool CrowberSpawner::mainState()
{
    if (updateStep == 0) {
        crowberGUID = 0;
        updateStep++;
    } else if (updateStep != -1) {
        Player* player = Game::getLocalPlayer();
        if (player == NULL || player->viewID != viewID) {
            destroy(false);
            return true;
        }
        if (isPlayerInZone(*player, zoneID)) {
            if (crowberGUID == 0) {
                if (spawnCooldown != 0) {
                    spawnCooldown--;
                } else {
                    crowberGUID = spawn(*player);
                    spawnCooldown = SPAWN_COOLDOWN;
                }
            } else if (ProcessManager::getObjectByID(crowberGUID) == NULL) {
                crowberGUID = 0;
            }
        } else if (crowberGUID != 0) {
            Crowber* crowber = (Crowber*)ProcessManager::getObjectByID(crowberGUID);
            if (crowber != NULL) {
                crowber->inactiveDestroyFlag = true;
            } else {
                crowberGUID = 0;
                spawnCooldown = 0;
            }
        }
    }
    return true;
}

u32 CrowberSpawner::spawn(const Player& player)
{
    s8 playerID = player.linkedPlayerID;
    fx32 halfWidth = Stage::cameraWidth[playerID] >> 1;
    Vec3 place;
    place.x = Stage::cameraX[playerID] + halfWidth;
    place.x += unitDirection[getDirectionOf(Stage::cameraSpeed[playerID].x)] * (halfWidth + FX32(32));
    place.y = position.y;
    place.z = FX32(128);
    Crowber* crowber = (Crowber*)spawnActor(OBJECT_CROWBER, 0, &place, NULL, NULL, NULL);
    if (crowber == NULL)
        return 0;
    crowber->activeSize.x = 48;
    crowber->activeSize.y = 48;
    crowber->viewOffset.x = 0;
    crowber->viewOffset.y = 0;
    crowber->renderSize.x = 48;
    crowber->renderSize.y = 48;
    return crowber->guid;
}

bool CrowberSpawner::updateState()
{
    return (this->*updateFunction)();
}

bool CrowberSpawner::switchState(StateFunction function)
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

bool CrowberSpawner::loadResources()
{
    Crowber::loadResources();
    return true;
}

Object* CrowberSpawner::construct()
{
    return new CrowberSpawner;
}
