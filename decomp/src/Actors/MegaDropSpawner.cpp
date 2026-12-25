// ov054
#include "Actors/MegaDropSpawner.hpp"
#include "Actors/Coin.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

enum { OBJECT_COIN = 0x42, OBJECT_GOOMBA = 0x53 };
enum { STAGE_OBJECT_GOOMBA = 0x94 };        // the same object, by its number in the areas' files
enum { GOOMBA_FALLING = 1 };                // its settings

enum { ONCE_ACTIVE_MAX = 6 };

#define DROP_Z FX32(128)
#define ABOVE_SCREEN FX32(16)

#define MEGA_POUND_0 (COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0)
#define MEGA_POUND_1 (COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1)

const MegaDropSpawner::StateFunction MegaDropSpawner::onceFunction = &MegaDropSpawner::onceState;
const MegaDropSpawner::StateFunction MegaDropSpawner::zoneFunction = &MegaDropSpawner::zoneState;

const u16 MegaDropSpawner::zoneObjectIDs[2] = { OBJECT_GOOMBA, OBJECT_COIN };
const u16 MegaDropSpawner::onceObjectIDs[2] = { OBJECT_COIN, OBJECT_GOOMBA };
const fx32 MegaDropSpawner::randomOffsets[3] = { FX32(-16), 0, FX32(16) };
const fx32 MegaDropSpawner::dropOffsets[DROP_COUNT] = { FX32(-64), FX32(-32), 0, FX32(32), FX32(64) };
const ActorProfile MegaDropSpawner::profile = {
    MegaDropSpawner::construct, 0x3E, 0x4C, MegaDropSpawner::loadResources
};

s32 MegaDropSpawner::onUpdate()
{
    updateState();
    if (!once)
        destroyOutOfView();
    return 1;
}

void MegaDropSpawner::destroyOutOfView()
{
    if (Game::getPlayerCount() == 1) {
        if (Game::getPlayer(Net::localAid)->viewID != viewID)
            destroy(true);
    } else {
        u8 view0 = Game::getPlayer(0)->viewID;
        u8 view1 = Game::getPlayer(1)->viewID;
        if (view0 != viewID && view1 != viewID)
            destroy(true);
    }
}

s32 MegaDropSpawner::onCreate()
{
    u32 bits = settings;
    zoneID = bits >> SETTING_ZONE_SHIFT;
    once = bits >> SETTING_ONCE_SHIFT & 0xF;
    dropsLeft[0] = 0;
    dropsLeft[1] = 0;
    visible = false;
    collisionType = COLLISION_UNK1;
    for (s32 i = 0; i < ACTIVE_MAX; i++)
        dropGUIDs[i] = 0;
    if (!once) {
        switchState(zoneFunction);
    } else {
        kind = bits >> SETTING_KIND_SHIFT & 0xF;
        switchState(onceFunction);
    }
    return 1;
}

bool MegaDropSpawner::onceState()
{
    if (updateStep == 0) {
        updateStep++;
        Player* player = Game::getLocalPlayer();
        dropsLeft[0] = DROP_COUNT;
        players[0] = player;
        dropObjectIDs[0] = onceObjectIDs[kind];
    } else if (updateStep != -1) {
        if (dropsLeft[0] != 0) {
            s8 playerID = players[0]->linkedPlayerID;
            Vec3 place(0, ABOVE_SCREEN - Stage::cameraY[playerID], DROP_Z);
            fx32 middle = Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1);
            if ((s32)getActorCount(dropObjectIDs[0]) < ONCE_ACTIVE_MAX) {
                place.x = middle + dropOffsets[dropsLeft[0] - 1] + randomOffsets[Net::getRandomBelow(3)];
                if (dropObjectIDs[0] == OBJECT_COIN)
                    Actor::spawnActor(dropObjectIDs[0], Coin::TYPE_FALLING, &place, NULL, NULL, NULL);
                if (dropObjectIDs[0] == OBJECT_GOOMBA)
                    Stage::spawnStageObject(STAGE_OBJECT_GOOMBA, GOOMBA_FALLING, &place);
            }
            dropsLeft[0]--;
        } else {
            Base::destroy();
        }
    }
    return true;
}

inline void MegaDropSpawner::startInZone(Player& player)
{
    if (isInZone(player))
        start(player);
}

bool MegaDropSpawner::zoneState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (Game::getPlayerCount() == 1) {
            if (Stage::globalCollisionTrigger & (MEGA_POUND_0 | MEGA_POUND_1))
                startInZone(*Game::getLocalPlayer());
        } else {
            if (Stage::globalCollisionTrigger & MEGA_POUND_0)
                startInZone(*Game::getPlayer(0));
            if (Stage::globalCollisionTrigger & MEGA_POUND_1)
                startInZone(*Game::getPlayer(1));
        }
        for (s32 i = 0; i < ACTIVE_MAX; i++) {
            if (dropGUIDs[i] != 0 && ProcessManager::getObjectByID(dropGUIDs[i]) == NULL)
                dropGUIDs[i] = 0;
        }
        for (s32 playerID = 0; playerID < Game::PLAYER_MAX; playerID++) {
            if (dropsLeft[playerID] != 0) {
                drop(playerID);
                dropsLeft[playerID]--;
            }
        }
    }
    return true;
}

void MegaDropSpawner::start(Player& player)
{
    s8 playerID = player.linkedPlayerID;
    if (dropsLeft[playerID] != 0)
        return;
    dropsLeft[playerID] = DROP_COUNT;
    players[playerID] = &player;
    dropObjectIDs[playerID] = zoneObjectIDs[Net::getRandomBelow(2)];
}

void MegaDropSpawner::drop(s8 playerID)
{
    u32 dropSettings = 0;
    Vec3 place(0, ABOVE_SCREEN - Stage::cameraY[playerID], DROP_Z);
    fx32 middle = Stage::cameraX[playerID] + (Stage::cameraWidth[playerID] >> 1);
    if (dropObjectIDs[playerID] == OBJECT_COIN)
        dropSettings = Coin::TYPE_FALLING;
    if (dropObjectIDs[playerID] == OBJECT_GOOMBA)
        dropSettings = GOOMBA_FALLING;
    s32 slot = findFreeSlot();
    if (slot == -1)
        return;
    place.x = middle + dropOffsets[dropsLeft[playerID] - 1] + randomOffsets[Net::getRandomBelow(3)];
    Actor* dropped = Actor::spawnActor(dropObjectIDs[playerID], dropSettings, &place, NULL, NULL, NULL);
    if (dropped != NULL)
        dropGUIDs[slot] = dropped->guid;
}

s32 MegaDropSpawner::findFreeSlot() const
{
    for (s32 i = 0; i < ACTIVE_MAX; i++) {
        if (dropGUIDs[i] == 0)
            return i;
    }
    return -1;
}

bool MegaDropSpawner::isInZone(const Player& player) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    fx32 right = zone.x + zone.width;
    fx32 bottom = zone.y - zone.height;
    return zone.x <= player.position.x && player.position.x <= right
        && zone.y >= player.position.y && player.position.y >= bottom;
}

bool MegaDropSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(zoneFunction);
    return (this->**updateFunction)();
}

bool MegaDropSpawner::switchState(const StateFunction& function)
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

bool MegaDropSpawner::loadResources()
{
    return true;
}

Object* MegaDropSpawner::construct()
{
    return new MegaDropSpawner;
}
