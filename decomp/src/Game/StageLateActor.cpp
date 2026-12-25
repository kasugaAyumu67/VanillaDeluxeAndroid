// ov010
#include "Game/StageLateActor.hpp"
#include "Game/Effect.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/ActiveCollider.hpp"

const ActorProfile StageLateActor::profile = { StageLateActor::construct, 0x145, 0x133, NULL };

StageLateActor::~StageLateActor()
{
}

s32 StageLateActor::onUpdate()
{
    ActiveCollider::processAll();
    return true;
}

s32 StageLateActor::onRender()
{
    Effects::render();
    NNS_G3dGeFlushBuffer();
    return true;
}

Object* StageLateActor::construct()
{
    return new StageLateActor;
}
