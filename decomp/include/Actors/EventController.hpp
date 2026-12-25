#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

class Player;

// Things nobody sees that turn events of the stage on and off. This one, object 0x14, does it once when the player comes
// near; the others below wait for something. It isn't there while no player is in its view.
class EventController : public StageEntity {
public:
    enum {
        SETTING_TURNS_OFF = 1,              // the event, instead of on
        SETTING_MODE_SHIFT = 4,             // Mode; events in a row: whether they go off again
        SETTING_ONCE_ON = 0x10              // of object 0x14: on, for the time in the highest 8 bits
    };

    enum Mode {
        MODE_ONCE,
        MODE_AGAIN,                         // every time
        MODE_BACK                           // and the other way when it isn't so any more
    };

    typedef bool (EventController::*StateFunction)();

    // The first of the object's two events is the one that is changed; the second and up to three in the settings are
    // for what follows. Numbers from 0.
    struct Conditions {
        u8 zoneID;                          // the player is in it; 0xFF: anywhere
        u8 enemyZoneID;                     // no enemies are left in it; 0xFF: it doesn't matter
        u8 powerup;                         // of the player, POWERUP_SMALL + 1 and so on or CONDITION_STARMAN; 0: any
        u8 playerState;                     // PlayerCondition
    };
    struct Delay {
        u8 eventID;                         // that it waits for
        u8 changesAtOnce;                   // and changes back when the time is up
        u8 waitsForOff;
    };
    struct Row {
        u8 delay;                           // 10 frames
        u8 goesOff;
    };
    enum { CONDITION_STARMAN = 7 };
    enum PlayerCondition { PLAYER_ANYWHERE, PLAYER_ON_GROUND, PLAYER_IN_AIR, PLAYER_CLIMBS };
    enum { NO_ID = 0xFF, RANDOM_COUNT = 4 };

    enum RowStep { ROW_WAITS_FOR_ON, ROW_GOES_ON, ROW_WAITS_FOR_OFF, ROW_GOES_OFF };

    const StateFunction* updateFunction;
    EventMask events;                       // that it looks at
    EventMask lastEvents;                   // which of them were on
    s32 options;                            // a copy of the settings
    u16 timer;                              // frames; of a Delay: how long the event stays changed, in 10 frames
    u16 rowInterval;
    u16 unk410;
    u8 rowStep;                             // RowStep
    u8 nextEventID;                         // in the row
    u8 eventID;                             // that it changes; of a row the last one
    union {
        Conditions conditions;
        Delay delay;
        Row row;
        u8 randomEventIDs[RANDOM_COUNT];    // or NO_ID
    };
    union {
        u8 playerNumber;                    // of the conditions, from 1; 0: any player
        u8 triggerEventID;                  // the row begins behind it
    };
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual ~EventController() {}
    virtual bool updateMain();

    void destroyOutOfView();

    bool rowState();
    bool conditionsState();
    bool areEnemiesGone();
    bool delayState();
    bool randomState();
    bool anyEventState();
    bool allEventsState();
    bool idleState();

    void updateState();
    bool switchState(const StateFunction& function);

    static Object* construct();

    static const u16 powerups[6];           // PowerupState, by Conditions::powerup - 1
    static const StateFunction rowFunction;
    static const StateFunction conditionsFunction;
    static const StateFunction delayFunction;
    static const StateFunction randomFunction;
    static const StateFunction anyEventFunction;
    static const StateFunction allEventsFunction;
    static const StateFunction idleFunction;
    static const ActorProfile profile;

private:
    void addEvent(s32 id) { events |= (EventMask)1 << id; }
    void addEvents();
    void changeEvent(bool on) { setTimedEvent(eventID, 0, on, false, false); }

    s32 findPlayers(Player** players) const;
    s32 findTwoPlayers(Player** players) const;
    bool isAnyPlayerInZone() const;
    bool hasPowerup() const;
    bool isPlayerInState() const;
};
CHECK_SIZEOF(EventController, 0x41C);

// When all of up to four events are on: object 0x89.
class AllEventsController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};

// When one of up to four events comes on: object 0x8A.
class AnyEventController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};

// One of up to four events, when another one comes on: object 0x8B.
class RandomEventController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};

// Some time after another event: object 0x8C.
class EventDelayController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};

// When the player is where and what it should be: object 0x8D.
class ConditionsController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};

// The events between its two, one after the other: object 0x8E.
class EventRowController : public EventController {
public:
    static Object* construct();
    static const ActorProfile profile;
};
