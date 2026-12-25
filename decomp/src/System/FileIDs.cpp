// ov001
#include "System/FS.hpp"

#define FILE_COUNT 0x7A5
#define FIRST_FILE "/BUILDTIME"             // number 1 of the game's own files

void FS::setupFileIDs()
{
    setFileCount(FILE_COUNT);
    u16 firstFileID = getFileID(FIRST_FILE);
    setFileIDOffset(1, firstFileID);
    // Once every file could have its own number; what is left of that only cares for the one above.
    for (u32 i = 0; i < FILE_COUNT; i++)
        setFileIDOffset(i, i + (firstFileID - 1));
}
