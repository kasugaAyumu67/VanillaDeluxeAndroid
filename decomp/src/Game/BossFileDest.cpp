// ov055
#include "Game/SceneOverlay.hpp"
#include "System/Cache.hpp"

u8 Game::bossFileDest[0x19000];

void Game::setupBossFileDest()
{
    FS::Cache::overlayFileDest = bossFileDest;
    FS::Cache::overlayFileSize = sizeof(bossFileDest);
}
