#include "Game/Game.hpp"
#include "System/FS.hpp"

namespace FS {
namespace Archive {

s8 currentArchiveID = -1;
char path[] = "/ARCHIVE";

// By ArchiveID. The numbers of the files in between two archives aren't used.
Entry archives[ARCHIVE_COUNT] = {
    { NULL, NULL, 0xC000, 0xC01C, "a00", "Dat_2D.narc", NULL },
    { NULL, NULL, 0xC100, 0xC10B, "a01", "Dat_Basement.narc", NULL },
    { NULL, NULL, 0xC200, 0xC20E, "a02", "Dat_Field.narc", NULL },
    { NULL, NULL, 0xC300, 0xC30F, "a03", "Dat_Fort.narc", NULL },
    { NULL, NULL, 0xC400, 0xC40E, "a04", "Dat_Ice.narc", NULL },
    { NULL, NULL, 0xC500, 0xC531, "a05", "Dat_Init.narc", NULL },
    { NULL, NULL, 0xC600, 0xC60E, "a06", "Dat_Pipe.narc", NULL },
    { NULL, NULL, 0xC700, 0xC714, "a07", "Dat_enemy.narc", NULL },
    { NULL, NULL, 0xC800, 0xC80F, "a08", "menu_common.narc", menuCommonBinary },
    { NULL, NULL, 0xC900, 0xC92C, "a09", "menu_title.narc", NULL },
    { NULL, NULL, 0xCA00, 0xCA06, "a0A", "message_common.narc", messageCommonBinary },
    { NULL, NULL, 0xCB00, 0xCB01, "m00", "ARC0.narc", NULL },
    { NULL, NULL, 0xCC00, 0xCC0F, "m01", "bomthrow.narc", NULL },
    { NULL, NULL, 0xCD00, 0xCD15, "m02", "card.narc", NULL },
    { NULL, NULL, 0xCE00, 0xCE01, "m03", "casino.narc", NULL },
    { NULL, NULL, 0xCF00, 0xCF06, "m04", "flower_yoshi.narc", NULL },
    { NULL, NULL, 0xD000, 0xD008, "m05", "hanasagase.narc", NULL },
    { NULL, NULL, 0xD100, 0xD106, "m06", "jump.narc", NULL },
    { NULL, NULL, 0xD200, 0xD210, "m07", "luigi_model_mg.narc", NULL },
    { NULL, NULL, 0xD300, 0xD310, "m08", "mario_model_mg.narc", NULL },
    { NULL, NULL, 0xD400, 0xD406, "m09", "mg_common.narc", NULL },
    { NULL, NULL, 0xD500, 0xD504, "m0A", "mg_entry.narc", NULL },
    { NULL, NULL, 0xD600, 0xD608, "m0B", "mg_flower.narc", NULL },
    { NULL, NULL, 0xD700, 0xD709, "m0C", "mg_luigi.narc", NULL },
    { NULL, NULL, 0xD800, 0xD81C, "m0D", "mg_menu_common.narc", NULL },
    { NULL, NULL, 0xD900, 0xD90A, "m0E", "mg_teresa.narc", NULL },
    { NULL, NULL, 0xDA00, 0xDA06, "m0F", "mg_trampoline.narc", NULL },
    { NULL, NULL, 0xDB00, 0xDB02, "m10", "mgvs_common.narc", NULL },
    { NULL, NULL, 0xDC00, 0xDC02, "m11", "p_heyho.narc", NULL },
    { NULL, NULL, 0xDD00, 0xDD02, "m12", "pachinko.narc", NULL },
    { NULL, NULL, 0xDE00, 0xDE08, "m13", "pazzle_panel.narc", NULL },
    { NULL, NULL, 0xDF00, 0xDF06, "m14", "snowball.narc", NULL },
    { NULL, NULL, 0xE000, 0xE00C, "m15", "snowwar.narc", NULL },
    { NULL, NULL, 0xE100, 0xE102, "m16", "tranpu.narc", NULL },
    { NULL, NULL, 0xE200, 0xE206, "m17", "vs_amida.narc", NULL },
    { NULL, NULL, 0xE300, 0xE30F, "m18", "vs_balloon_fight.narc", NULL },
    { NULL, NULL, 0xE400, 0xE40A, "m19", "vs_escape.narc", NULL },
    { NULL, NULL, 0xE500, 0xE502, "m1A", "vs_flower.narc", NULL },
    { NULL, NULL, 0xE600, 0xE609, "m1B", "vs_mogura.narc", NULL },
    { NULL, NULL, 0xE700, 0xE708, "m1C", "vs_pachinko.narc", NULL },
    { NULL, NULL, 0xE800, 0xE80C, "m1D", "vs_riversi.narc", NULL },
    { NULL, NULL, 0xE900, 0xE906, "m1E", "vs_snowball.narc", NULL },
    { NULL, NULL, 0xEA00, 0xEA07, "m1F", "vs_step_on.narc", NULL },
    { NULL, NULL, 0xEB00, 0xEB09, "m20", "vs_tamaire.narc", NULL },
    { NULL, NULL, 0xEC00, 0xEC02, "m21", "vs_teresa.narc", NULL },
    { NULL, NULL, 0xED00, 0xED07, "m22", "vs_wrecking_crew.narc", NULL },
    { NULL, NULL, 0xEE00, 0xEE06, "m23", "wrecking_crew.narc", NULL },
    { NULL, NULL, 0xEE07, 0xEE07, "mff", "archive_end", NULL },
};
void unmountCurrent()
{
    if (currentArchiveID < 0)
        return;
    unmount(currentArchiveID);
    currentArchiveID = -1;
}

bool unmountAndMountLists(const u32* mountIDs, const u32* unmountIDs, bool allocFront, Heap* heap)
{
    while (*mountIDs != ARCHIVE_END && *unmountIDs != ARCHIVE_END && *mountIDs == *unmountIDs) {
        mountIDs++;
        unmountIDs++;
    }
    unmountList(unmountIDs);
    return mountList(mountIDs, allocFront, heap);
}

void unmountAll()
{
    for (u32 i = 0; i < ARCHIVE_COUNT; i++) {
        Entry& entry = archives[i];
        if (entry.binary == NULL && entry.archive != NULL) {
            unmount(entry.archive, entry.heap);
            entry.archive = NULL;
        }
    }
}

void unmountList(const u32* list)
{
    for (; *list != ARCHIVE_END; list++)
        unmount(*list);
}

void unmount(u32 id)
{
    Entry& entry = archives[id];
    if (entry.archive == NULL)
        return;
    unmount(entry.archive, entry.heap);
    entry.archive = NULL;
    entry.heap = NULL;
}

bool mountList(const u32* list, bool allocFront, Heap* heap)
{
    for (; *list != ARCHIVE_END; list++) {
        if (!mount(*list, allocFront, heap))
            return false;
    }
    return true;
}

bool mountFront(u32 id, Heap* heap)
{
    return mount(id, true, heap);
}

bool mountBack(u32 id, Heap* heap)
{
    return mount(id, false, heap);
}

bool mount(u32 id, bool allocFront, Heap* heap)
{
    Entry& entry = archives[id];
    if (heap == NULL)
        heap = Memory::rootHeapPtr;
    if (entry.binary != NULL) {
        entry.heap = heap;
        NNSFndArchive* archive = (NNSFndArchive*)Memory::allocate(entry.heap, sizeof(NNSFndArchive), 16);
        if (!NNS_FndMountArchive(archive, entry.arcName, (void*)entry.binary)) {
            Memory::deallocate(entry.heap, archive);
            entry.heap = NULL;
            return false;
        }
        entry.archive = archive;
        return true;
    }
    if (entry.archive == NULL) {
        entry.heap = heap;
        FS_ChangeDir(path);
        entry.archive = mount(entry.arcName, entry.fileName, entry.heap, allocFront ? 16 : -16);
    }
    return entry.archive != NULL;
}

void unmount(NNSFndArchive* archive, Heap* heap)
{
    NNS_FndUnmountArchive(archive);
    Memory::deallocate(heap, archive);
}

NNSFndArchive* mount(const char* arcName, const char* fileName, Heap* heap, s32 align)
{
    FSFile file;
    FS_InitFile(&file);
    Internal::openFile(&file, fileName);
    u32 size = FS_GetLength(&file);
    u32 allocatedSize = (size + 15) & ~15;
    NNSFndArchive* archive = (NNSFndArchive*)Memory::allocate(heap, allocatedSize + sizeof(NNSFndArchive), align);
    void* data = archive + 1;
    Game::flushDataCache(data, allocatedSize);
    if ((s32)size != Internal::readFile(&file, data, size) || !NNS_FndMountArchive(archive, arcName, data)) {
        Memory::deallocate(heap, archive);
        archive = NULL;
    }
    FS_CloseFile(&file);
    return archive;
}

}
}
