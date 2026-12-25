// ov096
#include "Actors/ClimbingVine.hpp"

const ActorProfile ClimbingVine::profile = { ClimbingVine::construct, 0xC5, 0xF3, ClimbingVine::loadResources };

void ClimbingVine::drawStrip(const Vec3& position, s32 nodeCount)
{
    vineStrip.draw(position, length, nodeCount);
}

void ClimbingVine::setNodeLength(fx32 length, s32 index)
{
    vineStrip.nodeLengths[index] = length;
}

void ClimbingVine::setNode(const Vec2& node, s32 index)
{
    vineStrip.nodes[index].x = node.x;
    vineStrip.nodes[index].y = node.y;
}

void ClimbingVine::setupStrip()
{
    vineStrip.setup();
}

bool ClimbingVine::onPrepareResources()
{
    return vineStrip.strip.load();
}

bool ClimbingVine::loadResources()
{
    VineStrip::loadFile();
    return true;
}

Object* ClimbingVine::construct()
{
    return new ClimbingVine;
}
