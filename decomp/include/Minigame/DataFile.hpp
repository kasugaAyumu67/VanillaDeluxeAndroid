#pragma once

#include "System/SharedFile.hpp"

namespace Minigame {

// A file of the minigames, usually a global variable: load() gives its contents, release() frees it with the last user.
class DataFile : public SharedFile {
public:
    DataFile(u32 extFileID);
    ~DataFile();
    void* load();
};
CHECK_SIZEOF(DataFile, 8);

// One for G3D: models with their textures, or animations. The first load() also brings the textures into the video memory.
class ModelFile : public SharedFile {
public:
    ModelFile(u32 extFileID);
    ~ModelFile();
    void* load();
    bool onSetupDone();                 // always true
};
CHECK_SIZEOF(ModelFile, 8);

}
