// ov010
#include "Game/Effect.hpp"

void EffectHandler::destroy(s8 slot)
{
    for (s8 i = 0; i < effectCount; i++) {
        if (slots[i] != slot)
            continue;
        effects[slots[i]].disable();
        if (effects[slots[i]].id == Effects::EFFECT_BLOCK_PIECES)
            Effect::decrementBrickCounter();
        for (s8 next = i + 1; next < effectCount; i++, next++)
            slots[i] = slots[next];
        effectCount--;
        break;
    }
}

void EffectHandler::update()
{
    for (s8 i = 0; i < effectCount; i++)
        effects[slots[i]].update();
}

void EffectHandler::render()
{
    for (s8 i = 0; i < effectCount; i++)
        effects[slots[i]].render();
}

bool EffectHandler::spawn(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type)
{
    if (effectCount >= EFFECT_COUNT)
        destroy(slots[0]);
    for (s8 i = 0; i < EFFECT_COUNT; i++) {
        if (effects[i].active)
            continue;
        effects[i].create(id, position, settingA, settingB, playerID, type);
        if (id == Effects::EFFECT_BLOCK_PIECES)
            Effect::incrementBrickCounter();
        slots[effectCount] = i;
        effectCount++;
        return true;
    }
    return false;
}

bool EffectHandler::init()
{
    return true;
}

EffectHandler::~EffectHandler()
{
    Effects::effectHandler = NULL;
}

EffectHandler::EffectHandler()
{
    Effects::effectHandler = this;
    effectCount = 0;
    for (s8 i = 0; i < EFFECT_COUNT; i++)
        effects[i].slot = i;
}
