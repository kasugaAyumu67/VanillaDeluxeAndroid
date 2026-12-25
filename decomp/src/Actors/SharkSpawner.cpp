// ov078
#include "Actors/SharkSpawner.hpp"
#include "Actors/Coin.hpp"
#include "Actors/Shark.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

enum { OBJECT_COIN = 0x42 };

enum {
    FIRST_SHARK = Shark::TYPE_SPAWNED | 1 << Shark::SETTING_DIRECTION_SHIFT,
    SHARK_FAST = Shark::RUSH_FAST << Shark::SETTING_RUSH_KIND_SHIFT,
    SHARK_ON_ITS_SIDE = Shark::RUSH_ON_ITS_SIDE << Shark::SETTING_RUSH_KIND_SHIFT
};

const fx32 SharkSpawner::secondOffsetsY[LANE_COUNT] = { FX32(-96), FX32(96), FX32(96) };
const fx32 SharkSpawner::coinOffsetsY[COIN_COUNT] = { FX32(-40), FX32(56), FX32(56) };
const fx32 SharkSpawner::coinOffsetsX[COIN_COUNT] = { FX32(64), FX32(48), FX32(32) };
const fx32 SharkSpawner::lanesY[LANE_COUNT] = { FX32(-64), FX32(-176), FX32(-128) };
const u16 SharkSpawner::spawnIntervals[INTERVAL_COUNT] = { 240, 240, 180, 240, 240, 240, 240, 120 };
const SharkSpawner::StateFunction SharkSpawner::spawnFunction = &SharkSpawner::spawnState;
const ActorProfile SharkSpawner::profile = { construct, 0x3D, 0x4B, loadResources };

s32 SharkSpawner::onUpdate()
{
    updateState();
    spawnCoin();
    destroyWithoutPlayer();
    return true;
}

void SharkSpawner::destroyWithoutPlayer()
{
    if (Game::getPlayerCount() == 1) {
        if (Game::getPlayer(Net::localAid)->viewID != viewID)
            destroy(true);
    } else {
        u8 firstViewID = Game::getPlayer(0)->viewID;
        u8 secondViewID = Game::getPlayer(1)->viewID;
        if (firstViewID != viewID && secondViewID != viewID)
            destroy(true);
    }
}

s32 SharkSpawner::onCreate()
{
    zoneID = settings >> SETTING_ZONE_SHIFT;
    visible = false;
    collisionType = COLLISION_UNK1;
    coinCount = 0;
    coinRow = 0;
    coinDirection = 0;
    lane = 0;
    switchState(spawnFunction);
    return true;
}

bool SharkSpawner::spawnState()
{
    if (updateStep == 0) {
        updateStep++;
        spawnTimers[0] = 0;
        spawnTimers[1] = 0;
        spawnCount = 0;
        unk410 = 0;
        unk414 = 0;
    } else if (updateStep != -1) {
        if (Game::getPlayerCount() == 1) {
            Player* player = Game::getLocalPlayer();
            if (isInZone(*player))
                updateTimer(*player, 0);
        } else {
            Player* mario = Game::getPlayer(0);
            Player* luigi = Game::getPlayer(1);
            if (!separateTimers) {
                bool marioInZone = mario != NULL && isInZone(*mario);
                bool luigiInZone = luigi != NULL && isInZone(*luigi);
                if (marioInZone && luigiInZone) {
                    if (mario->position.x > luigi->position.x)
                        updateTimer(*mario, 0);
                    else
                        updateTimer(*luigi, 0);
                } else if (marioInZone) {
                    updateTimer(*mario, 0);
                } else if (luigiInZone) {
                    updateTimer(*luigi, 0);
                }
            } else {
                if (isInZone(*mario))
                    updateTimer(*mario, 0);
                if (isInZone(*luigi))
                    updateTimer(*luigi, 1);
            }
        }
    }
    return true;
}

void SharkSpawner::updateTimer(const Player& player, s32 timer)
{
    u16& spawnTimer = spawnTimers[timer == 0 ? 0 : 1];
    if (spawnTimer != 0) {
        spawnTimer--;
    } else {
        spawnSharks(player);
        spawnTimer = spawnIntervals[spawnCount % INTERVAL_COUNT];
        spawnCount++;
    }
}

Actor* SharkSpawner::spawnSharks(const Player& player)
{
    s8 playerID = player.linkedPlayerID;
    lane = Net::getRandomBelow(LANE_COUNT);
    fx32 x = Stage::cameraX[playerID] + Stage::cameraWidth[playerID] + FX32(48);
    Vec3 place;
    place.x = x;
    place.z = FX32(128);
    place.y = lanesY[lane] - Stage::cameraY[playerID];
    fx32 secondY = place.y + secondOffsetsY[lane];

    u32 firstSettings = FIRST_SHARK;
    if (Net::getRandomBelow(7) == 4)
        firstSettings |= SHARK_ON_ITS_SIDE;
    Actor* first = Actor::spawnActor(Shark::SHARK, firstSettings, &place, NULL, NULL, NULL);
    place.x = x + FX32(16);
    place.y = secondY;
    Actor::spawnActor(Shark::SHARK, FIRST_SHARK | SHARK_FAST, &place, NULL, NULL, NULL);
    return first;
}

void SharkSpawner::spawnCoin()
{
    if (coinCount == 0)
        return;
    Vec3 place(coinPosition);
    place.x += coinOffsetsX[coinCount - 1];
    place.y += coinOffsetsY[coinRow];
    Actor::spawnActor(OBJECT_COIN, coinDirection << Coin::SETTING_DIRECTION_SHIFT | Coin::TYPE_FLOATING, &place, NULL,
                      NULL, NULL);
    coinCount--;
}

bool SharkSpawner::isInZone(const Player& player) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    fx32 right = zone.x + zone.width;
    fx32 bottom = zone.y - zone.height;
    return player.position.x >= zone.x && player.position.x <= right && player.position.y <= zone.y
        && player.position.y >= bottom;
}

bool SharkSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(spawnFunction);
    return (this->**updateFunction)();
}

bool SharkSpawner::switchState(const StateFunction& function)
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

bool SharkSpawner::loadResources()
{
    Shark::loadResources();
    return true;
}

Object* SharkSpawner::construct()
{
    return new SharkSpawner;
}
