// ov118
#include "Actors/HiddenDoor.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"

const AcConfig HiddenDoor::acConfig = {
    { 0, FX32(20), FX32(10), FX32(20) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, activeCallback
};

const ActorProfile HiddenDoor::profile = { construct, 0x107, 0x106, loadResources };

s32 HiddenDoor::onDestroy()
{
    return true;
}

void HiddenDoor::onCleanupResources()
{
}

bool HiddenDoor::loadResources()
{
    OAM::loadFilesToVRAM(25);
    return true;
}

s32 HiddenDoor::onRender()
{
    if (shown == true) {
        Vec2 size(FX32(1), FX32(1));
        OAM::drawSprite(picture, position.x, position.y, OAM::PRIORITY_1, 0, 5, &size, 0, NULL, OAM::SETTINGS_NONE);
    }
    return true;
}

bool HiddenDoor::updateEvent()
{
    eventOn = (eventMask & Stage::events) != 0;
    if (eventOn != eventWasOn) {
        if (eventOn == true && !shown)
            switchState(&HiddenDoor::appearState, NULL);
        else if (!eventOn && shown == true)
            switchState(&HiddenDoor::disappearState, NULL);
    }
    eventWasOn = eventOn;
    return true;
}

bool HiddenDoor::updateMain()
{
    updateEvent();
    updateState(NULL);
    destroyInactive(0);
    return true;
}

s32 HiddenDoor::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    bool on = (Stage::spawningEvents & Stage::events) != 0;
    eventOn = on;
    eventWasOn = on;
    shown = on;
    switchState(&HiddenDoor::idleState, NULL);
    return true;
}

void HiddenDoor::enter()
{
    u8 entranceID = settings & SETTING_ENTRANCE;
    u8 stageArea = settings >> SETTING_AREA_SHIFT;
    Player* player = activeCollider.getPlayer();
    Entrance::setTargetArea(entranceID, stageArea);
    Entrance::setSpawnEntrance(Entrance::targetEntranceID, player->linkedPlayerID);
    player->doDoorTransition(position);
}

inline void HiddenDoor::puff()
{
    Vec3 middle(position.x, position.y + FX32(24), position.z);
    Particle::Handler::createBigSmokePuff(middle);
}

bool HiddenDoor::disappearState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        puff();
        switchState(&HiddenDoor::idleState, NULL);
        shown = false;
    }
    return true;
}

bool HiddenDoor::appearState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        puff();
        switchState(&HiddenDoor::idleState, NULL);
        shown = true;
    }
    return true;
}

bool HiddenDoor::idleState(void* arg)
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

bool HiddenDoor::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&HiddenDoor::idleState, NULL);
    return (this->*updateFunction)(arg);
}

bool HiddenDoor::switchState(StateFunction function, void* arg)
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

inline void HiddenDoor::letIn(Player& player)
{
    if (player.isMega() || !player.getDoorTrigger())
        return;
    player.tryEnterTransition(true);
    enter();
}

void HiddenDoor::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    HiddenDoor& door = static_cast<HiddenDoor&>(*self.owner);
    if (!door.shown || other.owner->actorType != ACTOR_PLAYER)
        return;
    if (Game::getPlayerCount() == 1) {
        door.letIn(*Game::getLocalPlayer());
        return;
    }
    Player* first = Game::getPlayer(0);
    Player* second = Game::getPlayer(1);
    door.letIn(*first);
    door.letIn(*second);
}

Object* HiddenDoor::construct()
{
    return new HiddenDoor;
}
