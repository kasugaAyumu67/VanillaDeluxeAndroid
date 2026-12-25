#include "Game/VSLevelArchive.hpp"
#include "System/FS.hpp"
#include "VS/VSMenuScene.hpp"


namespace Game {

extern const u32 vsLevelArchives[5];
const u32 vsLevelArchives[5] = {
    FS::Archive::ARCHIVE_FIELD,
    FS::Archive::ARCHIVE_BASEMENT,
    FS::Archive::ARCHIVE_ICE,
    FS::Archive::ARCHIVE_PIPE,
    FS::Archive::ARCHIVE_FORT
};

void unmountVSLevelArchive()
{
    FS::Archive::unmount(vsLevelArchives[VSMenuScene::getCourse()]);
}

void mountVSLevelArchive()
{
    FS::Archive::mountBack(vsLevelArchives[VSMenuScene::getCourse()], NULL);
}

}
