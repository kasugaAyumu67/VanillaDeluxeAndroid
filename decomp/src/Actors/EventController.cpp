// ov054
#include "Actors/EventController.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

enum {
    OBJECT_EVENT = 0x14,
    OBJECT_ALL_EVENTS = 0x89,
    OBJECT_ANY_EVENT = 0x8A,
    OBJECT_RANDOM_EVENT = 0x8B,
    OBJECT_EVENT_DELAY = 0x8C,
    OBJECT_CONDITIONS = 0x8D,
    OBJECT_EVENT_ROW = 0x8E
};

#define PROPERTY_NOT_COUNTED 0x2000         // ObjectInfo::properties: no enemy

const u16 EventController::powerups[6] = {
    POWERUP_SMALL, POWERUP_SUPER, POWERUP_FIRE, POWERUP_MEGA, POWERUP_MINI, POWERUP_SHELL
};

const EventController::StateFunction EventController::anyEventFunction = &EventController::anyEventState;
const EventController::StateFunction EventController::allEventsFunction = &EventController::allEventsState;
const EventController::StateFunction EventController::randomFunction = &EventController::randomState;
const EventController::StateFunction EventController::idleFunction = &EventController::idleState;
const EventController::StateFunction EventController::rowFunction = &EventController::rowState;
const EventController::StateFunction EventController::conditionsFunction = &EventController::conditionsState;
const EventController::StateFunction EventController::delayFunction = &EventController::delayState;

const ActorProfile AnyEventController::profile = { AnyEventController::construct, OBJECT_ANY_EVENT, 0x72, NULL };
const ActorProfile RandomEventController::profile = { RandomEventController::construct, OBJECT_RANDOM_EVENT, 0x73, NULL };
const ActorProfile EventRowController::profile = { EventRowController::construct, OBJECT_EVENT_ROW, 0x76, NULL };
const ActorProfile EventDelayController::profile = { EventDelayController::construct, OBJECT_EVENT_DELAY, 0x74, NULL };
const ActorProfile EventController::profile = { EventController::construct, OBJECT_EVENT, 0x1B, NULL };
const ActorProfile AllEventsController::profile = { AllEventsController::construct, OBJECT_ALL_EVENTS, 0x71, NULL };
const ActorProfile ConditionsController::profile = { ConditionsController::construct, OBJECT_CONDITIONS, 0x75, NULL };

static inline bool isEventOn(u32 eventID)
{
    return (Stage::events & (u64)1 << eventID) != 0;
}

static inline bool isInside(const Rectangle<fx32>& zone, fx32 x, fx32 y)
{
    return zone.x <= x && x <= zone.x + zone.width && zone.y >= y && y >= zone.y - zone.height;
}

s32 EventController::onDestroy()
{
    return 1;
}

void EventController::onCleanupResources()
{
}

bool EventController::updateMain()
{
    updateState();
    destroyOutOfView();
    return true;
}

void EventController::destroyOutOfView()
{
    if (Game::getPlayerCount() == 1) {
        if (Game::getPlayer(Net::localAid)->viewID != viewID)
            destroy(false);
        return;
    }
    u8 view0 = Game::getPlayer(0)->viewID;
    u8 view1 = Game::getPlayer(1)->viewID;
    if (view0 != viewID && view1 != viewID)
        destroy(false);
}

inline void EventController::addEvents()
{
    if (Stage::eventData[1] != 0)
        addEvent(Stage::eventData[1] - 1);
    if ((u8)((u32)options >> 24) != 0)
        addEvent((u8)((u32)options >> 24) - 1);
    if ((u8)((u32)options >> 16) != 0)
        addEvent((u8)((u32)options >> 16) - 1);
    if ((u8)((u32)options >> 8) != 0)
        addEvent((u8)((u32)options >> 8) - 1);
}

s32 EventController::onCreate()
{
    options = settings;
    events = 0;
    lastEvents = 0;
    eventID = Stage::eventData[0] - 1;
    collisionType = COLLISION_UNK1;
    switch (id) {
    case OBJECT_ALL_EVENTS:
        addEvents();
        switchState(allEventsFunction);
        break;
    case OBJECT_ANY_EVENT:
        addEvents();
        switchState(anyEventFunction);
        break;
    case OBJECT_RANDOM_EVENT:
        // Here the first event starts it.
        randomEventIDs[0] = randomEventIDs[1] = randomEventIDs[2] = randomEventIDs[3] = NO_ID;
        if (Stage::eventData[1] != 0)
            randomEventIDs[0] = Stage::eventData[1] - 1;
        if ((u8)((u32)options >> 24) != 0)
            randomEventIDs[1] = (u8)((u32)options >> 24) - 1;
        if ((u8)((u32)options >> 16) != 0)
            randomEventIDs[2] = (u8)((u32)options >> 16) - 1;
        if ((u8)((u32)options >> 8) != 0)
            randomEventIDs[3] = (u8)((u32)options >> 8) - 1;
        addEvent(eventID);
        switchState(randomFunction);
        break;
    case OBJECT_EVENT_DELAY:
        timer = (u8)((u32)options >> 24);
        delay.waitsForOff = (u32)options >> 16 & 0xF;
        delay.changesAtOnce = (u32)options >> 20 & 0xF;
        delay.eventID = Stage::eventData[1] - 1;
        addEvent(delay.eventID);
        switchState(delayFunction);
        break;
    case OBJECT_CONDITIONS:
        playerNumber = Stage::eventData[1];
        conditions.zoneID = (u32)options >> 24;
        conditions.enemyZoneID = (u32)options >> 16;
        conditions.powerup = (u32)options >> 12 & 0xF;
        conditions.playerState = (u32)options >> 8 & 0xF;
        addEvent(eventID);
        switchState(conditionsFunction);
        break;
    case OBJECT_EVENT_ROW:
        triggerEventID = Stage::eventData[1] - 1;
        row.delay = (u32)options >> 24;
        nextEventID = triggerEventID;
        row.goesOff = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        rowInterval = row.delay * 10;
        switchState(rowFunction);
        break;
    default:
        if (!(options & SETTING_TURNS_OFF)) {
            u8 time = 0;
            bool on = false;
            if (options & SETTING_ONCE_ON) {
                on = true;
                time = settings >> 24;
            }
            if (Stage::eventData[0] != 0)
                setTimedEvent(Stage::eventData[0] - 1, time, on, false, false);
            if (Stage::eventData[1] != 0)
                setTimedEvent(Stage::eventData[1] - 1, time, on, false, false);
        }
        Base::destroy();
        break;
    }
    return 1;
}

bool EventController::rowState()
{
    if (updateStep == 0) {
        updateStep++;
        rowStep = ROW_WAITS_FOR_ON;
    }
    else if (updateStep != -1) {
        countDown(timer);
        switch (rowStep) {
        case ROW_WAITS_FOR_ON:
            if (isEventOn(triggerEventID)) {
                rowStep = ROW_GOES_ON;
                timer = rowInterval;
                nextEventID = triggerEventID + 1;
            }
            break;
        case ROW_GOES_ON:
            if (timer == 0) {
                timer = rowInterval;
                setTimedEvent(nextEventID, 0, true, false, false);
                nextEventID++;
                if (nextEventID > eventID) {
                    if (row.goesOff != 0)
                        rowStep = ROW_WAITS_FOR_OFF;
                    else
                        Base::destroy();
                }
            }
            break;
        case ROW_WAITS_FOR_OFF:
            if (!isEventOn(triggerEventID)) {
                rowStep = ROW_GOES_OFF;
                timer = rowInterval;
                nextEventID = triggerEventID + 1;
            }
            break;
        default:
            if (timer == 0) {
                timer = rowInterval;
                setTimedEvent(nextEventID, 0, false, false, false);
                nextEventID++;
                if (nextEventID > eventID)
                    rowStep = ROW_WAITS_FOR_ON;
            }
            break;
        }
    }
    return true;
}

inline s32 EventController::findTwoPlayers(Player** players) const
{
    players[0] = Game::getPlayer(0);
    players[1] = Game::getPlayer(1);
    if (playerNumber == 0)
        return 2;
    u8 wanted = playerNumber - 1;
    if (wanted == players[1]->linkedPlayerID) {
        players[0] = players[1];
        return 1;
    }
    return wanted == players[0]->linkedPlayerID ? 1 : 0;
}

// Those that the conditions are about.
inline s32 EventController::findPlayers(Player** players) const
{
    if (Game::getPlayerCount() == 2)
        return findTwoPlayers(players);
    players[0] = Game::getLocalPlayer();
    return playerNumber == 0 || (u8)(playerNumber - 1) == players[0]->linkedPlayerID ? 1 : 0;
}

inline bool EventController::isAnyPlayerInZone() const
{
    Rectangle<fx32> zone;
    StageZone::get(conditions.zoneID, &zone);
    Player* players[2];
    s32 count = findPlayers(players);
    for (s32 i = 0; i < count; i++) {
        if (isInside(zone, players[i]->position.x, players[i]->position.y))
            return true;
    }
    return false;
}

inline bool EventController::hasPowerup() const
{
    Player* players[2];
    s32 count;
    if (Game::getPlayerCount() == 2) {
        count = findTwoPlayers(players);                        // CONDITION_STARMAN isn't for two players
    }
    else {
        players[0] = Game::getLocalPlayer();
        if (conditions.powerup >= CONDITION_STARMAN)
            return Game::playerStarmanTimer[players[0]->linkedPlayerID] != 0;
        count = playerNumber == 0 || (u8)(playerNumber - 1) == players[0]->linkedPlayerID ? 1 : 0;
    }
    for (s32 i = 0; i < count; i++) {
        if (players[i]->currentPowerup == powerups[conditions.powerup - 1])
            return true;
    }
    return false;
}

inline bool EventController::isPlayerInState() const
{
    Player* players[2];
    s32 count = findPlayers(players);
    for (s32 i = 0; i < count; i++) {
        const Player& player = *players[i];
        bool met = false;
        switch (conditions.playerState) {
        case PLAYER_ON_GROUND:
            met = (player.collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) != 0;
            break;
        case PLAYER_IN_AIR:
            met = (player.collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) == 0;
            break;
        case PLAYER_CLIMBS:
            met = (player.actionFlag & Player::ACTION_CLIMBING) != 0;
            break;
        }
        if (met)
            return true;
    }
    return false;
}

bool EventController::conditionsState()
{
    enum { IN_ZONE = 1, NO_ENEMIES = 2, HAS_POWERUP = 4, IN_STATE = 8, ALL = 0xF };

    if (updateStep == 0) {
        updateStep++;
    }
    else if (updateStep != -1) {
        u8 met = 0;
        if (conditions.zoneID == NO_ID || isAnyPlayerInZone())
            met |= IN_ZONE;
        if (conditions.enemyZoneID == NO_ID || areEnemiesGone())
            met |= NO_ENEMIES;
        if (conditions.powerup == 0 || hasPowerup())
            met |= HAS_POWERUP;
        if (conditions.playerState == PLAYER_ANYWHERE || isPlayerInState())
            met |= IN_STATE;

        bool on = (events & Stage::events) != 0;                // the event that it changes
        u32 mode = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        bool changed = false;
        if (met == ALL) {
            if (options & SETTING_TURNS_OFF) {
                if (on) {
                    changeEvent(false);
                    changed = true;
                }
            }
            else if (!on) {
                changeEvent(true);
                changed = true;
            }
            if (mode == MODE_ONCE && changed)
                Base::destroy();
        }
        else if (mode == MODE_BACK) {
            if (options & SETTING_TURNS_OFF) {
                if (!on)
                    changeEvent(true);
            }
            else if (on) {
                changeEvent(false);
            }
        }
    }
    return true;
}

bool EventController::areEnemiesGone()
{
    const StageObject* object = Stage::stageBlocks.objects;
    const u8* flags = Stage::spawnFlags;
    Rectangle<fx32> zone;
    StageZone::get(conditions.enemyZoneID, &zone);
    for (; object->id != 0xFFFF; object++, flags++) {
        fx32 x = object->x << 16;
        fx32 y = -(object->y << 16);
        if (!(Stage::objectInfos[object->id].properties & PROPERTY_NOT_COUNTED) && isInside(zone, x, y)
            && !(*flags & Stage::OBJECT_DESTROYED))
            return false;
    }
    return true;
}

bool EventController::delayState()
{
    if (updateStep == 0) {
        updateStep++;
    }
    else if (updateStep != -1) {
        u32 mode = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        EventMask current = events & Stage::events;
        u8 atEnd = delay.changesAtOnce ^ 1;
        bool on = isEventOn(delay.eventID);
        if (delay.waitsForOff == 0 ? on : !on) {
            if (lastEvents != current) {
                lastEvents = current;
                setTimedEvent(eventID, (u8)timer, !(options & SETTING_TURNS_OFF), atEnd, false);
                if (mode == MODE_ONCE)
                    Base::destroy();
            }
        }
        else {
            if (mode == MODE_BACK && lastEvents != current)
                setTimedEvent(eventID, (u8)timer, options & SETTING_TURNS_OFF, atEnd, false);
            lastEvents = current;
        }
    }
    return true;
}

bool EventController::randomState()
{
    if (updateStep == 0) {
        updateStep++;
    }
    else if (updateStep != -1) {
        u32 mode = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        EventMask current = events & Stage::events;
        if (isEventOn(eventID)) {
            if (lastEvents != current) {
                lastEvents = current;
                u32 random = getRandom() >> 16 & (RANDOM_COUNT - 1);
                // The last one there is, when the random one isn't.
                s32 chosenID;
                for (s32 i = 0; i < RANDOM_COUNT; i++) {
                    if (randomEventIDs[i] != NO_ID)
                        chosenID = randomEventIDs[i];
                }
                if (randomEventIDs[random] != NO_ID)
                    chosenID = randomEventIDs[random];
                setTimedEvent(chosenID, 0, !(options & SETTING_TURNS_OFF), false, false);
                if (mode == MODE_ONCE)
                    Base::destroy();
            }
        }
        else {
            lastEvents = current;
        }
    }
    return true;
}

bool EventController::anyEventState()
{
    if (updateStep == 0) {
        updateStep++;
    }
    else if (updateStep != -1) {
        EventMask current = events & Stage::events;
        u32 mode = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        if (current != 0) {
            if (lastEvents != current) {
                lastEvents = current;
                changeEvent(!(options & SETTING_TURNS_OFF));
                if (mode == MODE_ONCE)
                    Base::destroy();
            }
        }
        else {
            if (mode == MODE_BACK && lastEvents != current)
                changeEvent(options & SETTING_TURNS_OFF);
            lastEvents = current;
        }
    }
    return true;
}

bool EventController::allEventsState()
{
    if (updateStep == 0) {
        updateStep++;
    }
    else if (updateStep != -1) {
        EventMask current = events & Stage::events;
        u32 mode = (u32)options >> SETTING_MODE_SHIFT & 0xF;
        if (current == events) {
            if (lastEvents != current) {
                lastEvents = current;
                changeEvent(!(options & SETTING_TURNS_OFF));
                if (mode == MODE_ONCE)
                    Base::destroy();
            }
        }
        else {
            if (mode == MODE_BACK && lastEvents != current)
                changeEvent(options & SETTING_TURNS_OFF);
            lastEvents = current;
        }
    }
    return true;
}

bool EventController::idleState()
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

void EventController::updateState()
{
    if (updateFunction == NULL)
        switchState(idleFunction);
    (this->**updateFunction)();
}

bool EventController::switchState(const StateFunction& function)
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

Object* EventRowController::construct()
{
    return new EventRowController;
}

Object* ConditionsController::construct()
{
    return new ConditionsController;
}

Object* EventDelayController::construct()
{
    return new EventDelayController;
}

Object* RandomEventController::construct()
{
    return new RandomEventController;
}

Object* AnyEventController::construct()
{
    return new AnyEventController;
}

Object* AllEventsController::construct()
{
    return new AllEventsController;
}

Object* EventController::construct()
{
    return new EventController;
}
