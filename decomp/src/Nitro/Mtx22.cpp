#include "Nitro/Fx.hpp"

void MTX_Identity22_(MtxFx22* m)
{
    m->m[0][0] = FX32(1);
    m->m[0][1] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = FX32(1);
}
