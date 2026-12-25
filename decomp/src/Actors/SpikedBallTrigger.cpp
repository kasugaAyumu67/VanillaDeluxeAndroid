// ov121
#include "Actors/SpikedBallTrigger.hpp"
#include "Actors/SpikedBall.hpp"

const ActorProfile SpikedBallTrigger::profile = { SpikedBallTrigger::construct, 0x68, 0xE1, NULL };

s32 SpikedBallTrigger::onDestroy()
{
    return 1;
}

void SpikedBallTrigger::onCleanupResources()
{
}

bool SpikedBallTrigger::updateMain()
{
    if (CollisionMgr::getTileType(position.x, position.y) & TILE_SOLID) {
        for (Base* object = ProcessManager::getNextObjectByObjectID(SpikedBall::SPIKED_BALL, NULL); object != NULL;
             object = ProcessManager::getNextObjectByObjectID(SpikedBall::SPIKED_BALL, object)) {
            SpikedBall* ball = (SpikedBall*)object;
            if (ball->spikedBallID == spikedBallID) {
                ball->triggered = true;
                destroy(false);
                return true;
            }
        }
    }
    destroyInactive(0);
    return true;
}

s32 SpikedBallTrigger::onCreate()
{
    spikedBallID = settings & SETTING_ID;
    visible = false;
    return 1;
}

Object* SpikedBallTrigger::construct()
{
    return new SpikedBallTrigger;
}
