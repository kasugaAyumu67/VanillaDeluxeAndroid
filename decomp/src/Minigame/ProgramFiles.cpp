#include "Graphics/Particle.hpp"
#include "Minigame/Program.hpp"

namespace Minigame {

#define FIRST_PUZZLE_OBJECT 0x166
#define LAST_PUZZLE_OBJECT 0x180
#define FIRST_ACTION_OBJECT 0x154
#define LAST_ACTION_OBJECT 0x165

u32 allocatePalette(u32 size, bool is4Pltt)
{
    return allocatePaletteMemory(size, is4Pltt);
}

u32 allocateTexture(u32 size, bool)
{
    u32 address;
    allocateTextureMemory(&address, size);
    return address;
}

SPLArcHdr* getGameParticleFile()
{
    return Particle::Handler::pMainGameSPA;
}

void setGameParticleFile(SPLArcHdr* file)
{
    Particle::Handler::pMainGameSPA = file;
}

SPLArcHdr* getParticleFile()
{
    return Particle::Handler::pMiniGamesSPA;
}

void setParticleFile(SPLArcHdr* file)
{
    Particle::Handler::pMiniGamesSPA = file;
}

bool isPuzzleObject(u32 objectID)
{
    return objectID >= FIRST_PUZZLE_OBJECT && objectID <= LAST_PUZZLE_OBJECT;
}

bool isActionObject(u32 objectID)
{
    return objectID >= FIRST_ACTION_OBJECT && objectID <= LAST_ACTION_OBJECT;
}

bool isLoaded()
{
    return loaded;
}

}
