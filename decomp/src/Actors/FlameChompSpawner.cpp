// ov070
#include "Actors/FlameChomp.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Player/Player.hpp"

enum { COOLDOWN = 270 };

const ActorProfile FlameChompSpawner::profile = { construct, 0x6B, 0x7B, loadResources };

s32 FlameChompSpawner::onUpdate()
{
    updateState();
    return true;
}

s32 FlameChompSpawner::onCreate()
{
    zoneID = (settings & SETTING_ZONE) >> 8;
    visible = false;
    collisionType = COLLISION_UNK1;
    updateFunction = NULL;
    switchState(&FlameChompSpawner::spawnState, NULL);
    return true;
}

bool FlameChompSpawner::spawnState(void* arg)
{
    if (updateStep == 0) {
        chompGUID = 0;
        updateStep++;
    } else if (updateStep != -1) {
        Player* player = Game::getLocalPlayer();
        if (player == NULL) {
            destroy(false);
            return true;
        }
        if (viewID != player->viewID) {
            destroy(false);
            return true;
        }
        if (isPlayerInZone(*player, zoneID)) {
            if (chompGUID == 0) {
                if (cooldown != 0) {
                    cooldown--;
                } else {
                    chompGUID = spawnChomp(*player);
                    cooldown = COOLDOWN;
                }
            } else if (ProcessManager::getObjectByID(chompGUID) == NULL) {
                chompGUID = 0;
            }
        } else if (chompGUID != 0) {
            FlameChomp* chomp = static_cast<FlameChomp*>(ProcessManager::getObjectByID(chompGUID));
            if (chomp != NULL) {
                chomp->inactiveDestroyFlag = true;
            } else {
                chompGUID = 0;
                cooldown = 0;
            }
        }
    }
    return true;
}

u32 FlameChompSpawner::spawnChomp(const Player& player)
{
    Vec3 place;
    place.x = Stage::cameraX[player.linkedPlayerID];
    place.x += Stage::cameraWidth[player.linkedPlayerID];
    place.x += FX32(16);
    place.y = position.y;
    place.z = FX32(128);
    Actor* chomp = Actor::spawnActor(FlameChomp::FLAME_CHOMP, 0, &place, NULL, NULL, NULL);
    return chomp != NULL ? chomp->guid : 0;
}

bool FlameChompSpawner::updateState()
{
    return (this->*updateFunction)(NULL);
}

bool FlameChompSpawner::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool FlameChompSpawner::loadResources()
{
    return FlameChomp::loadResources();
}

Object* FlameChompSpawner::construct()
{
    return new FlameChompSpawner;
}
