// ov053
#include "System/Heap.hpp"
#include "VS/VSStage.hpp"

Heap* VSStage::archiveHeap;
u8 VSStage::archiveMemory[0x2A800];

Heap* VSStage::getArchiveHeap()
{
    return archiveHeap;
}

void VSStage::destroyArchiveHeap()
{
    archiveHeap->destroy();
    archiveHeap = NULL;
}

void VSStage::createArchiveHeap()
{
    archiveHeap = Memory::tryCreateExpandedHeap(archiveMemory, sizeof(archiveMemory));
}
