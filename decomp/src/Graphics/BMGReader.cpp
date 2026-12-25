#include "Graphics/BMGReader.hpp"
#include "Graphics/FontCache.hpp"
#include "Nitro/Mi.hpp"

bool BMGReader::renderCleared(FontCache* cache, void* bmg, const u32& stringIndex)
{
    cache->clear();
    return render(cache, bmg, stringIndex);
}

void BMGReader::reset(void* bmg, const u32& stringIndex)
{
    infIndex = stringIndex;
    MI_CpuClear8(&currentDatOffset, sizeof(currentDatOffset));
    datOffset = 0;
    stringLength = 0;
    MI_CpuClear8(&header, sizeof(header));
    MI_CpuClear8(&infoHeader, sizeof(infoHeader));
    MI_CpuClear8(&dataHeader, sizeof(dataHeader));
    bmgFile = bmg;
}

bool BMGReader::render(FontCache* cache, void* bmg, const u32& stringIndex)
{
    reset(bmg, stringIndex);
    return parseBMGHeader() && parseBMGInfo() && parseBMGData() && parseBMGString() && processBMGString(cache);
}

BMGReader::~BMGReader()
{
}

BMGReader::BMGReader()
    : infIndex(-1), datOffset(0), stringLength(0), bmgFile(NULL)
{
    MI_CpuClear8(&currentDatOffset, sizeof(currentDatOffset));
    MI_CpuClear8(&header, sizeof(header));
    MI_CpuClear8(&infoHeader, sizeof(infoHeader));
    MI_CpuClear8(&dataHeader, sizeof(dataHeader));
}
