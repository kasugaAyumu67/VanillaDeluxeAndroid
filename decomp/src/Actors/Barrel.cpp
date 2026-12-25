// ov096
#include "Actors/Barrel.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x4B6 };

enum { ROLL_TIME = 20 };

#define PLATFORM_Y FX32(16)
#define PLATFORM_HEIGHT FX32(4)
#define PLATFORM_HALF_WIDTH FX32(28)
#define DEPTH FX32(96)

#define SPEED_MAX FX32(2)
#define SINK_ACCELERATION FX32(0.0625)
#define RISE_ACCELERATION FX32(-0.0625)
#define BOB_ACCELERATION FX32(0.03125)
#define DIP_DEPTH FX32(4)
#define SLOW_DEPTH FX32(20)
#define DROP_DEPTH FX32(64)                 // there the player falls through it
#define DROP_DEPTH_MEGA FX32(128)

const ActorProfile Barrel::profile = { Barrel::construct, 0xD0, 0xFF, Barrel::loadResources };

s32 Barrel::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 Barrel::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.matrix = Game::modelMatrix;
    model.draw(&scale);
    return 1;
}

s32 Barrel::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    stays = (settings & SETTING_STAYS) != 0;
    rollTimer = 0;
    slowRollTimer = 0;
    rollSpeed = 0;
    slowRollSpeed = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.x = 0x4000;
    rotation.z = 0x4000;
    position.z = DEPTH;
    surface = Stage::liquidPosition[Game::localPlayerID];
    platform.init(this, 0, PLATFORM_Y, PLATFORM_HEIGHT, PLATFORM_HALF_WIDTH, -PLATFORM_HALF_WIDTH, 0, 0, NULL);
    platform.flags = Platform::CATCH_FALLEN_THROUGH | Platform::ONLY_WHEN_FASTER;
    platform.link();
    switchState(&Barrel::floatState, NULL);
    return 1;
}

inline void Barrel::updateRoll()
{
    if (rollTimer != 0) {
        rollTimer--;
        rotation.x += 0x400;
        if (rollTimer == 0) {
            rollSpeed = 0x401;
            rollsBack = false;
        }
    } else if (rollSpeed != 0) {
        rotation.x += rollSpeed;
        if (rollSpeed >= 0x200) {
            rollSpeed -= 0x30;
        } else if (!rollsBack) {
            if (rollSpeed >= -0x200) {
                rollSpeed -= 0x20;
            } else if (rollSpeed >= -0x400) {
                rollSpeed -= 0x10;
            } else {
                rollsBack = true;
                rollSpeed += 0x10;
            }
        } else {
            if (rollSpeed >= -0x100)
                rollSpeed += 4;
            else
                rollSpeed += 8;
            if (rollSpeed >= 0)
                rollSpeed = 0;
        }
    }

    if (slowRollTimer != 0) {
        slowRollTimer--;
        rotation.x += 0x200;
        if (rollTimer == 0) {               // the other timer: so this happens in every frame, not only in the last one
            slowRollSpeed = 0x301;
            slowRollsBack = false;
        }
    } else if (slowRollSpeed != 0) {
        rotation.x += slowRollSpeed;
        if (slowRollSpeed >= 0x200) {
            slowRollSpeed -= 0x30;
        } else if (!slowRollsBack) {
            if (slowRollSpeed >= -0x100) {
                slowRollSpeed -= 0x20;
            } else if (slowRollSpeed >= -0x200) {
                slowRollSpeed -= 0x10;
            } else {
                slowRollsBack = true;
                slowRollSpeed += 0x10;
            }
        } else {
            if (slowRollSpeed >= -0x100)
                slowRollSpeed += 4;
            else
                slowRollSpeed += 8;
            if (slowRollSpeed >= 0)
                slowRollSpeed = 0;
        }
    }
}

bool Barrel::updateMain()
{
    surface = Stage::liquidPosition[Game::localPlayerID];
    (this->*updateFunction)(NULL);
    updateRoll();
    platform.follow();
    applyMovement();
    if (!stays)
        destroyInactive(0);
    return true;
}

inline void Barrel::splash()
{
    SND::playSFX(SFX_SPLASH, &position);
    Liquid::addRipple(position.x, 2);
}

bool Barrel::bobState(void*)
{
    if (updateStep == 0) {
        if (velocity.y >= FX32(1.5))
            bobHeight = 4;
        else if (velocity.y >= FX32(1))
            bobHeight = 3;
        else if (velocity.y > FX32(0.8125))
            bobHeight = 2;
        else
            bobHeight = 1;
        velocity.y >>= 2;
        acceleration = -acceleration;
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerOn() && powerup != POWERUP_MINI) {
            switchState(&Barrel::sinkState, NULL);
        } else {
            velocity.y -= acceleration;
            if (acceleration > 0) {
                if (position.y < surface - FX32(bobHeight)) {
                    acceleration = -acceleration;
                    velocity.y >>= 1;
                    bobHeight >>= 2;
                }
            } else if (position.y > surface) {
                acceleration = -acceleration;
                velocity.y >>= 2;
                if (bobHeight == 0) {
                    position.y = surface;
                    switchState(&Barrel::floatState, NULL);
                }
            }
        }
    }
    return true;
}

bool Barrel::riseWithPlayerState(void*)
{
    if (updateStep == 0) {
        acceleration = RISE_ACCELERATION;
        slowedDown = false;
        updateStep++;
    } else if (updateStep != -1) {
        if (velocity.y < SPEED_MAX)
            velocity.y -= acceleration;
        if (position.y >= surface - FX32(16)) {
            acceleration = BOB_ACCELERATION;
            switchState(&Barrel::sinkState, NULL);
        }
        if (position.y > surface) {
            switchState(&Barrel::bobState, NULL);
            splash();
        }
    }
    return true;
}

bool Barrel::riseState(void*)
{
    if (updateStep == 0) {
        acceleration = RISE_ACCELERATION;
        slowedDown = false;
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerOn() && powerup != POWERUP_MINI) {
            platform.flags &= ~Platform::MOVE_SIDEWAYS_ONLY;
            switchState(&Barrel::riseWithPlayerState, NULL);
        } else {
            if (velocity.y < SPEED_MAX)
                velocity.y -= acceleration;
            if (position.y > surface) {
                switchState(&Barrel::bobState, NULL);
                splash();
            }
        }
    }
    return true;
}

bool Barrel::dropPlayerState(void*)
{
    if (updateStep == 0) {
        timer = 0;
        slowedDown = false;
        updateStep++;
    } else if (updateStep != -1) {
        velocity.y -= acceleration;
        timer++;
        if (timer >= 2) {
            slowRollTimer = ROLL_TIME;
            acceleration = RISE_ACCELERATION;
            switchState(&Barrel::riseState, NULL);
        }
    }
    return true;
}

bool Barrel::sinkState(void*)
{
    if (updateStep == 0) {
        acceleration = SINK_ACCELERATION;
        slowedDown = false;
        updateStep++;
    } else if (updateStep != -1) {
        if (!isPlayerOn()) {
            rollTimer = ROLL_TIME;
            acceleration = RISE_ACCELERATION;
            switchState(&Barrel::riseState, NULL);
        } else {
            if (velocity.y >= -SPEED_MAX)
                velocity.y -= acceleration;
            if (position.y > surface - SLOW_DEPTH && !slowedDown) {
                velocity.y >>= 1;
                slowedDown = true;
            } else if (velocity.y < 0) {
                fx32 depth = powerup == POWERUP_MEGA ? DROP_DEPTH_MEGA : DROP_DEPTH;
                if (position.y >= surface - depth) {
                    platform.flags &= ~Platform::MOVE_SIDEWAYS_ONLY;
                } else {
                    platform.flags |= Platform::MOVE_SIDEWAYS_ONLY;
                    Game::getPlayer(0)->doJump(FX32(1), 0, false, false, 1);
                    switchState(&Barrel::dropPlayerState, NULL);
                }
            }
        }
    }
    return true;
}

bool Barrel::comeBackState(void*)
{
    if (updateStep == 0) {
        if (powerup == POWERUP_MINI)
            push = FX32(0.03125);
        else if (powerup == POWERUP_SMALL)
            push = FX32(0.5);
        else
            push = FX32(1);
        velocity.y = 0;
        updateStep++;
    } else if (updateStep == -1) {
        push = 0;
    } else {
        if (!isPlayerOn()) {
            velocity.y += push;
            if (position.y > surface) {
                position.y = surface;
                if (powerup == POWERUP_MINI) {
                    slowRollTimer = ROLL_TIME;
                    switchState(&Barrel::carryMiniState, NULL);
                } else {
                    rollTimer = ROLL_TIME;
                    switchState(&Barrel::floatState, NULL);
                }
            }
        } else if (powerup == POWERUP_MINI) {
            velocity.y += push;
            if (position.y > surface) {
                position.y = surface;
                switchState(&Barrel::carryMiniState, NULL);
            }
        } else {
            switchState(&Barrel::dipState, NULL);
        }
    }
    return true;
}

bool Barrel::dipState(void*)
{
    if (updateStep == 0) {
        if (powerup == POWERUP_MINI)
            push = FX32(0.125);
        else
            push = FX32(0.046875);
        velocity.y = 0;
        updateStep++;
    } else if (updateStep == -1) {
        push = 0;
    } else {
        if (isPlayerOn()) {
            velocity.y -= push;
            if (position.y < surface - DIP_DEPTH) {
                if (powerup == POWERUP_MINI) {
                    switchState(&Barrel::comeBackState, NULL);
                } else {
                    position.y = surface - DIP_DEPTH;
                    velocity.y = 0;
                    acceleration = BOB_ACCELERATION;
                    splash();
                    switchState(&Barrel::sinkState, NULL);
                }
            }
        } else {
            if (powerup == POWERUP_MINI)
                slowRollTimer = ROLL_TIME;
            else
                rollTimer = ROLL_TIME;
            switchState(&Barrel::comeBackState, NULL);
        }
    }
    return true;
}

bool Barrel::carryMiniState(void*)
{
    if (updateStep == 0) {
        velocity.y = 0;
        push = 0;
        acceleration = 0;
        position.y = surface;
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerOn()) {
            if (powerup == POWERUP_MINI) {
                if (!isPlayerOn())
                    switchState(&Barrel::floatState, NULL);
            } else {
                switchState(&Barrel::floatState, NULL);
            }
        } else {
            slowRollTimer = ROLL_TIME;
            switchState(&Barrel::floatState, NULL);
        }
    }
    return true;
}

bool Barrel::floatState(void*)
{
    if (updateStep == 0) {
        velocity.y = 0;
        push = 0;
        acceleration = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (!isPlayerOn())
            position.y = surface;
        else
            switchState(&Barrel::dipState, NULL);
    }
    return true;
}

bool Barrel::isPlayerOn()
{
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType == ACTOR_PLAYER) {
            powerup = Game::getPlayer(activeCollider.collidedPlayerID)->currentPowerup;
            return true;
        }
    }
    return false;
}

void Barrel::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
}

bool Barrel::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool Barrel::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* Barrel::construct()
{
    return new Barrel;
}
