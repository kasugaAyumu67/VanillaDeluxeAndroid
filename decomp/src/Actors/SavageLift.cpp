// ov118
#include "Actors/SavageLift.hpp"
#include "Game/Game.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum { FILE_MODEL = 0x5D3 };

enum {
    SWING_SPEED = 0x100,
    SWING_ANGLE = 0x2000,
    SWING_BOB_SPEED = 0x800,
    BOB_SPEED = 0x200,
    BOB_TIME = 64                           // at its lowest height
};

#define HALF_WIDTH FX32(64)
#define LOUD_SPEED FX32(2)
#define SWING_BOB_HEIGHT FX32(10)
#define MIN_BOB_HEIGHT FX32(3)
#define DIP_SPEED FX32(-0.5)

#define MOVE(speed, distance) ((s32)((speed) * 16) << MOVE_SPEED_SHIFT | (distance))

const SavageLift::Step SavageLift::script[SCRIPT_LENGTH] = {
    { STATE_WAIT_FOR_PLAYER, 0 },
    { STATE_DIP, 0 },
    { STATE_MOVE, MOVE(0.5, 8) },
    { STATE_BRAKE, 0 },
    { STATE_MOVE, MOVE(0.5, 8) },
    { STATE_SWING, 8 },
    { STATE_PAUSE, 8 },
    { STATE_MOVE, MOVE(1, 16) },
    { STATE_BRAKE, 0 },
    { STATE_MOVE, MOVE_DOWN | MOVE(4.5, 24) },
    { STATE_BRAKE, MOVE_DOWN },             // it doesn't look at this
    { STATE_MOVE, MOVE(4, 64) },
    { STATE_BRAKE, 0 },
    { STATE_STAY, 0 }
};

const ActorProfile SavageLift::profile = { construct, 0xD7, 0x107, loadResources };

s32 SavageLift::onDestroy()
{
    platform.unlink();
    return true;
}

s32 SavageLift::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

void SavageLift::clearPlatformFlags(u32 flags)
{
    platform.flags &= ~flags;
}

void SavageLift::setPlatformFlags(u32 flags)
{
    platform.flags |= flags;
}

void SavageLift::setPlatformAngle(s16 angle)
{
    platform.angle = angle;
}

void SavageLift::initPlatform()
{
    platform.init(this, 0, FX32(8), 0, HALF_WIDTH, -HALF_WIDTH, 0, 0, &scale);
    platform.carryMode = Platform::CARRY_BY_STEP;
    platform.flags &= ~Platform::MOVE_SIDEWAYS_ONLY;
    platform.flags |= Platform::ONLY_WHEN_FASTER;
    platform.flags |= Platform::CATCH_DEEP;
    platform.link();
}

s32 SavageLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.y -= (settings & 0xF) << 12;   // pixels
    startY = position.y;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    initPlatform();
    activeSize.x = 256;
    activeSize.y = 192;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 256;
    renderSize.y = 192;
    scriptStep = -1;
    nextStep();
    return true;
}

bool SavageLift::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    return true;
}

bool SavageLift::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

void SavageLift::updateState()
{
    if (isSet(updateFunction))
        (this->*updateFunction)(script[scriptStep].arg);
}

bool SavageLift::updateMain()
{
    updateState();
    applyMovement();
    platform.follow();
    destroyInactive(0);
    return true;
}

bool SavageLift::stayState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = 0;
        isPlayerOnIt();
        updateStep++;
    } else if (updateStep != -1) {
        isPlayerOnIt();
    }
    return true;
}

bool SavageLift::pauseState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = 0;
        timer = arg;
        updateStep++;
    } else if (updateStep != -1) {
        timer--;
        if (timer < 0)
            nextStep();
    }
    return true;
}

bool SavageLift::swingState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = 0;
        startY = position.y;
        bobPhase = 0;
        swingsLeft = arg;
        if (arg & SWING_LEFT_FIRST)
            turnSpeed = SWING_SPEED;
        else
            turnSpeed = -SWING_SPEED;
        updateStep++;
    } else if (updateStep == -1) {
        position.y = startY;
    } else {
        s32 wave = FX_SinIdx(bobPhase);
        if (wave >= 0)
            wave = -wave;
        position.y = startY + FX_Mul(wave, SWING_BOB_HEIGHT);
        bobPhase = bobPhase + SWING_BOB_SPEED & 0xFFFF;
        SND::playSFXContinuous(SFX_SWING, &position);

        rotation.z += turnSpeed;
        if (rotation.z <= -SWING_ANGLE) {
            rotation.z = -SWING_ANGLE;
            turnSpeed = -turnSpeed;
            swingsLeft--;
        } else if (rotation.z >= SWING_ANGLE) {
            rotation.z = SWING_ANGLE;
            turnSpeed = -turnSpeed;
            swingsLeft--;
        } else if (rotation.z == 0) {
            if (arg & SWING_BACK_WHEN_LEVEL)
                turnSpeed = -turnSpeed;
            swingsLeft--;
        }
        setPlatformAngle(rotation.z);
        if (swingsLeft == 0)
            nextStep();
    }
    return true;
}

bool SavageLift::moveState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = (u8)(arg >> MOVE_SPEED_SHIFT) << 8;
        if (arg & MOVE_DOWN_MASK) {
            velocity.y = -velocity.y;
            setPlatformFlags(Platform::MOVE_SIDEWAYS_ONLY);
        }
        startY = position.y;
        updateStep++;
    } else if (updateStep == -1) {
        clearPlatformFlags(Platform::MOVE_SIDEWAYS_ONLY);
    } else {
        if (velocity.y > LOUD_SPEED)
            SND::playSFXContinuous(SFX_RISE, &position);
        else if (velocity.y < -LOUD_SPEED)
            SND::playSFXContinuous(SFX_FALL, &position);
        fx32 distance = position.y - startY;
        if (distance < 0)
            distance = -distance;
        fx32 way = (arg & MOVE_DISTANCE) << 16;
        if (distance >= way)
            nextStep();
    }
    return true;
}

// Returns whether the speed has got to 0 or past it.
inline bool SavageLift::accelerate()
{
    fx32 speed = velocity.y;
    velocity.y = speed + acceleration;
    return (velocity.y ^ speed) < 0;
}

inline void SavageLift::bob()
{
    position.y = startY + FX_Mul(bobHeight, FX_SinIdx(bobPhase));
    bobPhase = bobPhase + bobPhaseSpeed & 0xFFFF;
}

// It stops, and bobs up and down for a while.
bool SavageLift::brakeState(s32 arg)
{
    if (updateStep == 0) {
        startY = position.y;
        acceleration = -(velocity.y / 10);
        bobPhase = 0;
        if (velocity.y > 0)
            bobPhaseSpeed = BOB_SPEED;
        else
            bobPhaseSpeed = -BOB_SPEED;
        updateStep++;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        if (accelerate()) {
            velocity.y = 0;
            bobHeight = position.y - startY;
            if (bobHeight < 0)
                bobHeight = -bobHeight;
            bobHeight >>= 2;
            if (bobHeight < MIN_BOB_HEIGHT)
                bobHeight = MIN_BOB_HEIGHT - FX32(0.0625);
            bobDecay = bobHeight >> 7;
            startY = position.y;
            updateStep++;
        }
    } else if (updateStep == 2) {
        bob();
        bobHeight -= bobDecay;
        if (bobHeight >> 12 < 2) {
            timer = BOB_TIME;
            updateStep++;
        }
    } else if (updateStep == 3) {
        bob();
        timer--;
        if (timer < 0)
            nextStep();
    }
    return true;
}

// Down a little and back up.
bool SavageLift::dipState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = DIP_SPEED;
        acceleration = -(velocity.y >> 4);
        startY = position.y;
        updateStep++;
    } else if (updateStep != -1) {
        if (accelerate()) {
            velocity.y = 0;
            acceleration = -acceleration;
        }
        if (position.y >= startY)
            nextStep();
    }
    return true;
}

bool SavageLift::waitForPlayerState(s32 arg)
{
    if (updateStep == 0) {
        velocity.y = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerOnIt()) {
            SND::playSFX(SFX_START, &position);
            nextStep();
        }
    }
    return true;
}

bool SavageLift::isPlayerOnIt()
{
    for (PlatformMgr* rider = platform.managers; rider != NULL; rider = rider->next) {
        if (rider->owner->actorType == ACTOR_PLAYER) {
            Game::getPlayer(activeCollider.collidedPlayerID);       // for nothing
            return true;
        }
    }
    return false;
}

void SavageLift::switchState(StateFunction function, s32 arg)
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

void SavageLift::nextStep()
{
    static const StateFunction stateFunctions[STATE_COUNT] = {
        &SavageLift::stayState, &SavageLift::waitForPlayerState, &SavageLift::moveState, &SavageLift::swingState,
        &SavageLift::brakeState, &SavageLift::dipState, &SavageLift::pauseState
    };

    scriptStep++;
    const Step& step = script[scriptStep];
    switchState(stateFunctions[step.state], step.arg);
}

Object* SavageLift::construct()
{
    return new SavageLift;
}
