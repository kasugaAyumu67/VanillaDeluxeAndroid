// ov130
#include "Minigame/DataFile.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

void* DataFile::load()
{
    return acquire();
}

DataFile::~DataFile()
{
}

DataFile::DataFile(u32 extFileID) : SharedFile(extFileID)
{
}

void* ModelFile::load()
{
    void* data = acquire();
    if (refCount == 1 && data != NULL) {
        NNS_G3dResDefaultSetup(data);
        onSetupDone();
    }
    return data;
}

bool ModelFile::onSetupDone()
{
    return true;
}

ModelFile::~ModelFile()
{
}

ModelFile::ModelFile(u32 extFileID) : SharedFile(extFileID)
{
}

}
