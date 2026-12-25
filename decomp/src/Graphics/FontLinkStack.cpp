#include "Graphics/FontBase.hpp"

#define LINK_COUNT 3

FontLinkStack::FontLinkStack()
    : linkCount(0)
{
    for (u32 i = 0; i < LINK_COUNT; i++)
        fontLinks[i] = NULL;
}

FontLinkStack::~FontLinkStack()
{
}

bool FontLinkStack::empty()
{
    return linkCount == 0;
}

void FontLinkStack::push(u16** link)
{
    if (linkCount < LINK_COUNT)
        fontLinks[linkCount++] = *link;
}

u16** FontLinkStack::peek()
{
    return &fontLinks[linkCount - 1];
}

void FontLinkStack::pop()
{
    if (linkCount != 0)
        fontLinks[--linkCount] = NULL;
}

void FontLinkStack::clear()
{
    while (!empty())
        pop();
}
