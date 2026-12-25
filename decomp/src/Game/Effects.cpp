// ov010
#include "Game/Effect.hpp"

namespace Effects {

s16 activeBricks;
EffectHandler* effectHandler;

void destroy(s8 slot)
{
    effectHandler->destroy(slot);
}

void update()
{
    effectHandler->update();
}

void render()
{
    effectHandler->render();
}

bool spawn(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type)
{
    return effectHandler->spawn(id, position, settingA, settingB, playerID, type);
}

bool spawn(s8 id, const Vec3& position, s8 playerID)
{
    return effectHandler->spawn(id, position, 0, 0, playerID, 0);
}

bool init()
{
    return effectHandler->init();
}

}
