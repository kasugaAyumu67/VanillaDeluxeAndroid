#include "Graphics/BMGReader.hpp"
#include "Graphics/FontCache.hpp"
#include "Nitro/Mi.hpp"

#define BMG_ENTRY_SIZE 4
#define BMG_INFO_ENTRIES 0x10       // where they are in the info section
#define BMG_DATA_CHARACTERS 8

bool BMGReader::processBMGString(FontCache* cache)
{
    return cache->processString((u16*)(getDataSection() + BMG_DATA_CHARACTERS + datOffset));
}

bool BMGReader::parseBMGString()
{
    bool last = infIndex == (u32)infoHeader.messageCount - 1;
    u32 offsets[2];                 // of this message and the next
    MI_CpuCopy8(getInfoSection() + BMG_INFO_ENTRIES + infIndex * BMG_ENTRY_SIZE, offsets, last ? 4 : 8);
    datOffset = Util::dereference(&offsets[0]);
    if (last)
        stringLength = dataHeader.sectionSize - (datOffset + BMG_DATA_CHARACTERS);
    else
        stringLength = Util::dereference(&offsets[1]) - datOffset;
    currentDatOffset = datOffset;
    return true;
}

bool BMGReader::parseBMGData()
{
    MI_CpuCopy8(getDataSection(), &dataHeader, sizeof(dataHeader));
    dataHeader.magic = Util::reverse(&dataHeader.magic);
    dataHeader.sectionSize = Util::dereference(&dataHeader.sectionSize);
    return dataHeader.magic == BMG_TAG('D', 'A', 'T', '1');
}

bool BMGReader::parseBMGInfo()
{
    MI_CpuCopy8(getInfoSection(), &infoHeader, sizeof(infoHeader));
    infoHeader.magic = Util::reverse(&infoHeader.magic);
    infoHeader.sectionSize = Util::dereference(&infoHeader.sectionSize);
    infoHeader.messageCount = Util::dereference(&infoHeader.messageCount);
    infoHeader.entrySize = Util::dereference(&infoHeader.entrySize);
    infoHeader.groupID = Util::dereference(&infoHeader.groupID);
    infoHeader.defaultColor = Util::dereference(&infoHeader.defaultColor);
    return infoHeader.magic == BMG_TAG('I', 'N', 'F', '1') && (s32)infIndex < infoHeader.messageCount
        && infoHeader.entrySize == BMG_ENTRY_SIZE && infoHeader.groupID == 0;
}

bool BMGReader::parseBMGHeader()
{
    MI_CpuCopy8(bmgFile, &header, sizeof(header));
    header.magic = Util::reverse(&header.magic);
    header.version = Util::reverse(&header.version);
    header.fileSize = Util::dereference(&header.fileSize);
    header.sectionCount = Util::dereference(&header.sectionCount);
    header.encoding = Util::dereference(&header.encoding);
    header.unk1C = Util::dereference(&header.unk1C);
    return header.magic == BMG_TAG('M', 'E', 'S', 'G') && header.version == BMG_TAG('b', 'm', 'g', '1')
        && header.fileSize != 0 && header.sectionCount == 2;
}
