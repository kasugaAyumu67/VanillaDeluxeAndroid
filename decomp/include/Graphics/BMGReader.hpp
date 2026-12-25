#pragma once

#include "Types.hpp"

class FontCache;

#define BMG_TAG(a, b, c, d) ((u32)(a) << 24 | (b) << 16 | (c) << 8 | (d))

// The parts of a message file. The tags are the wrong way around, the other numbers aren't.
struct BMGHeader {
    u32 magic;                      // MESG
    u32 version;                    // bmg1
    u32 fileSize;
    u32 sectionCount;
    u8 encoding;
    u8 pad[11];
    u32 unk1C;
};
CHECK_SIZEOF(BMGHeader, 0x20);

struct BMGInfoHeader {              // then the offsets of the messages in the data section
    u32 magic;                      // INF1
    u32 sectionSize;
    u16 messageCount;
    u16 entrySize;                  // bytes
    u16 groupID;
    u8 defaultColor;
    u8 pad;
    u32 firstOffset;
};
CHECK_SIZEOF(BMGInfoHeader, 0x14);

struct BMGDataHeader {              // then the messages
    u32 magic;                      // DAT1
    u32 sectionSize;
    u32 firstCharacters;
};
CHECK_SIZEOF(BMGDataHeader, 0xC);

// Takes messages out of a message file (.bmg).
class BMGReader {
public:
    u32 infIndex;                   // the message
    u32 currentDatOffset;
    u32 datOffset;                  // in the data section, without its header
    u32 stringLength;               // bytes
    BMGHeader header;
    BMGInfoHeader infoHeader;
    BMGDataHeader dataHeader;
    void* bmgFile;

    BMGReader();
    virtual ~BMGReader();

    // Put a message into a cache; false when the file or the number is wrong, or the message is too long.
    bool renderCleared(FontCache* cache, void* bmg, const u32& stringIndex);    // and clear the cache first
    bool render(FontCache* cache, void* bmg, const u32& stringIndex);

    u8* getInfoSection() { return (u8*)bmgFile + sizeof(BMGHeader); }
    u8* getDataSection() { return getInfoSection() + infoHeader.sectionSize; }

    void reset(void* bmg, const u32& stringIndex);
    bool parseBMGHeader();
    bool parseBMGInfo();
    bool parseBMGData();
    bool parseBMGString();
    bool processBMGString(FontCache* cache);
};
CHECK_SIZEOF(BMGReader, 0x58);
