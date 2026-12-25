#include "System/SharedFile.hpp"
#include "System/Heap.hpp"

SharedFile::LoadFunction SharedFile::loadFunction;
u32 SharedFile::lastFileID;

#define MAX_REFERENCES 255

void SharedFile::release()
{
    lastFileID = fileID;
    if (refCount == 0)
        return;
    refCount--;
    if (refCount == 0)
        unload();
}

void* SharedFile::acquire()
{
    lastFileID = fileID;
    if (refCount == 0 && load() == NULL)
        return NULL;
    if (refCount >= MAX_REFERENCES)
        return NULL;
    refCount++;
    return data;
}

void SharedFile::unload()
{
    lastFileID = fileID;
    Memory::deallocate(data);
    data = NULL;
}

void* SharedFile::load()
{
    lastFileID = fileID;
    if (loadFunction == NULL)
        return NULL;
    data = loadFunction(fileID);
    return data;
}

void SharedFile::init(u16 fileID)
{
    data = NULL;
    refCount = 0;
    unk3 = 0;
    this->fileID = fileID;
}

SharedFile::~SharedFile()
{
    lastFileID = fileID;
}
