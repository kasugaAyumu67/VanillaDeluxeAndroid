#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// Lets Goombas or Bob-ombs out of a pipe, one after the other: object 0x40. It isn't drawn.
class PipeEnemySpawner : public StageEntity {
public:
    typedef bool (PipeEnemySpawner::*StateFunction)();

    enum EnemyType {
        ENEMY_GOOMBA,
        ENEMY_BOB_OMB
    };

    enum PipeDirection {                    // the way they come out
        PIPE_UP,
        PIPE_DOWN,
        PIPE_LEFT,
        PIPE_RIGHT,
        PIPE_DIRECTION_COUNT
    };

    enum Setting {
        SETTING_DIRECTION = 0xF,            // PipeDirection
        SETTING_ENEMY_SHIFT = 4             // EnemyType
    };

    enum { GOOMBA_COOLDOWN_COUNT = 3 };

    const StateFunction* updateFunction;
    EnemyType enemyType;
    u16 spawnTimer;
    u16 goombaCount;                        // which of the cooldowns is next
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~PipeEnemySpawner() {}

    bool mainState();
    void spawnBobOmb();
    void spawnGoomba();
    void updateState();
    bool switchState(const StateFunction& function);

    static bool loadResources();
    static Object* construct();

    static const StateFunction sMain;
    static const u16 goombaCooldowns[GOOMBA_COOLDOWN_COUNT];
    // From its position, by direction.
    static const fx32 goombaOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 goombaOffsetsY[PIPE_DIRECTION_COUNT];
    static const fx32 bobOmbOffsetsX[PIPE_DIRECTION_COUNT];
    static const fx32 bobOmbOffsetsY[PIPE_DIRECTION_COUNT];
    static const ActorProfile profile;

private:
    bool isBlocked() const;                 // by a player at the opening
};
CHECK_SIZEOF(PipeEnemySpawner, 0x404);
