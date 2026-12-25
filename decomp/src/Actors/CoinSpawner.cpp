// ov054
#include "Actors/CoinSpawner.hpp"
#include "Actors/Coin.hpp"
#include "Actors/Timer.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_COIN = 0x42 };

const CoinSpawner::StateFunction CoinSpawner::mainFunction = &CoinSpawner::mainState;

const ActorProfile CoinSpawner::profile = { CoinSpawner::construct, 0x5C, 0x77, NULL };

bool CoinSpawner::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 CoinSpawner::onCreate()
{
    u32 bits = settings;
    musicTriggered = bits >> SETTING_MUSIC_SHIFT & 0xF;
    // With an event that is on its coins have come out already.
    bool hasEvents = Stage::eventData[0] != 0 || Stage::eventData[1] != 0;
    if (!musicTriggered && hasEvents && (Stage::spawningEvents & Stage::events) != 0)
        return 0;
    coinsLeft = bits & SETTING_COUNT;
    if (coinsLeft == 0)
        coinsLeft = 1;
    coinCount = coinsLeft;
    coinSpeed = bits >> SETTING_SPEED_SHIFT & 0xF;
    triggerSpawn = false;
    collisionType = COLLISION_UNK1;
    visible = false;
    switchState(mainFunction);
    return 1;
}

bool CoinSpawner::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (musicTriggered) {
            if (SND::bgmVariables[0] > 0)
                triggerSpawn = true;
            if (triggerSpawn) {
                Vec3 place = position;
                place.z = 0;
                Actor::spawnActor(OBJECT_COIN, Coin::TYPE_JUMPING_HIGH, &place, NULL, NULL, NULL);
                countDown(coinsLeft);
                if (coinsLeft == 0) {
                    triggerSpawn = false;
                    coinsLeft = coinCount;
                }
            }
        } else {
            if ((events.first != 0 || events.second != 0) && (Stage::events & eventMask) != 0)
                triggerSpawn = true;
            if (triggerSpawn) {
                Vec3 place(position.x, position.y, 0);
                u32 coinSettings = coinSpeed << Coin::SETTING_SPEED_SHIFT | Coin::TYPE_FALLING;
                Actor::spawnActor(OBJECT_COIN, coinSettings, &place, NULL, NULL, NULL);
                countDown(coinsLeft);
                if (coinsLeft == 0)
                    destroy(true);
            }
        }
    }
    return true;
}

void CoinSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    (this->**updateFunction)();
}

bool CoinSpawner::switchState(const StateFunction& function)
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

Object* CoinSpawner::construct()
{
    return new CoinSpawner;
}
