// ov054
#include "Actors/EventBlock.hpp"
#include "Actors/JumpingBlock.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/OAM.hpp"

#define DOWN_GRAVITY FX32(0.28125)
#define DOWN_SCALE_STEP FX32(0.0546875)

const EventBlock::StateFunction EventBlock::downFunction = &EventBlock::downState;
const EventBlock::StateFunction EventBlock::upFunction = &EventBlock::upState;
const EventBlock::StateFunction EventBlock::waitFunction = &EventBlock::waitState;

const u8 EventBlock::pictures[2] = { 7, 6 };
const ActorProfile EventBlock::profile = { EventBlock::construct, 0x56, 0x6D, NULL };
const ColliderInfo EventBlock::colliderInfo = {
    FX32(-9), FX32(16), FX32(8), 0,
    HitBlockBase::topKnockCallback, HitBlockBase::bottomKnockCallback, NULL
};

s32 EventBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 EventBlock::onRender()
{
    OAM::drawSprite(Stage::anmTilesOamTable[pictures[pressed & 1]], position.x, position.y + spriteScale.y * 8,
                    OAM::PRIORITY_2, 0, 0, &spriteScale, 0, NULL, OAM::SETTINGS_NONE);
    return 1;
}

s32 EventBlock::onUpdate()
{
    updateState();
    collider.updatePosition();
    forgetHits(*this);
    return 1;
}

inline void EventBlock::updateEventOn()
{
    eventOn = (switchedEvent & Stage::events) != 0;
}

s32 EventBlock::onCreate()
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale.x = scale.x;
    colliderScale.y = scale.y;
    colliderScale.z = scale.z;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
    scoreCombo = 1;
    restY = position.y;
    reset();
    switchState(waitFunction);
    switchedEvent = 0;
    if (Stage::eventData[0] != 0) {
        eventID = Stage::eventData[0] - 1;
        switchedEvent = (EventMask)1 << eventID;
        updateEventOn();
    } else {
        eventOn = false;
    }
    pressed = false;
    EventBlock::onRender();
    return 1;
}

inline void EventBlock::finish()
{
    restBlock(*this);
    switchState(waitFunction);
    pressed = false;
}

bool EventBlock::downState()
{
    if (updateStep == 0) {
        toggleEvent();
        velocity.y = -BLOCK_JUMP_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        velocity.y += DOWN_GRAVITY;
        if (velocity.y >= BLOCK_JUMP_SPEED)
            velocity.y = BLOCK_JUMP_SPEED;
        bool goesDown = velocity.y < 0;
        if (!goesDown)
            knocksOff = false;
        stretchBlock(*this, goesDown, DOWN_SCALE_STEP);
        applyVelocity();
        if (position.y >= restY)
            finish();
    }
    return true;
}

bool EventBlock::upState()
{
    if (updateStep == 0) {
        toggleEvent();
        velocity.y = BLOCK_JUMP_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        moveBlockUp(*this);
        if (position.y <= restY)
            finish();
    }
    return true;
}

void EventBlock::toggleEvent()
{
    unk4AA = 0;
    pressed = true;
    updateEventOn();
    eventOn ^= 1;
    if (events.first != 0)
        setTimedEvent(eventID, 0, eventOn != 0, false, false);
}

bool EventBlock::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateHits();
        updateEventOn();
    }
    return true;
}

bool EventBlock::updateHits()
{
    if (knocksOff && updateFunction == &waitFunction) {
        switchState(upFunction);
        return true;
    }
    if (hit == HIT_GROUND_POUND && updateFunction == &waitFunction) {
        switchState(downFunction);
        return true;
    }
    if (hit == HIT_FROM_BELOW)
        bumpPlayers();
    return false;
}

bool EventBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool EventBlock::switchState(const StateFunction& function)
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

Object* EventBlock::construct()
{
    return new EventBlock;
}
