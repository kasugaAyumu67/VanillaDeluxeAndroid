#include "Graphics/FontBase.hpp"

namespace Util {

u8 dereference(u8* p, u32 offset)
{
    return p[offset];
}

u8 dereference(u8* p)
{
    return *p;
}

u16 dereference(u16* p)
{
    return *p;
}

u32 dereference(u32* p)
{
    return *p;
}

u32 reverse(u32* value)
{
    u32 result;
    const u8* from = (const u8*)(value + 1);
    for (u8* to = (u8*)&result; from != (const u8*)value; to++)
        *to = *--from;
    return result;
}

}
