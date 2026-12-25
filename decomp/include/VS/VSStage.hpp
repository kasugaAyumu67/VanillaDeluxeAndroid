#pragma once

#include "Types.hpp"

class Heap;
class StageScene;

// What a stage of Mario vs. Luigi needs. Unlike in a normal game, most of it stays loaded from one stage to the next.
namespace VSStage {

void loadFiles();                       // once, before the first menu
void unloadFiles();
extern BOOL filesLoaded;

// What the archives with the pictures and the enemies are loaded into (ov053).
void createArchiveHeap();
void destroyArchiveHeap();
Heap* getArchiveHeap();
extern Heap* archiveHeap;
extern u8 archiveMemory[0x2A800];

void openArea(StageScene* scene);       // loads the area the scene was told, and makes what is always there
void closeArea();

}
