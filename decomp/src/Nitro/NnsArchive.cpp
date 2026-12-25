#include "Nitro/Fs.hpp"
#include "Nitro/Std.hpp"

#define ARCHIVE_SIGNATURE NNS_FILE_SIGNATURE('N', 'A', 'R', 'C')
#define ARCHIVE_BYTE_ORDER 0xFFFE
#define ARCHIVE_VERSION 0x100

static inline FSArchive* getFsArchive(NNSFndArchive* archive) { return (FSArchive*)archive->fsArchive; }

extern "C" {
BOOL NNSi_FndIsArchive(const NNSBinaryFile* file);

BOOL NNS_FndOpenArchiveFileByIndex(FSFile* file, NNSFndArchive* archive, u32 index)
{
    if (index >= archive->fat->fileCount)
        return false;
    FSFileID id = { getFsArchive(archive), index };
    return FS_OpenFileFast(file, id);
}

void* NNS_FndGetArchiveFileByIndex(NNSFndArchive* archive, u32 index)
{
    if (index >= archive->fat->fileCount)
        return NULL;
    return archive->image + archive->fat->files[index].top;
}

BOOL NNS_FndUnmountArchive(NNSFndArchive* archive)
{
    if (!FS_UnloadArchive(getFsArchive(archive)))
        return false;
    FS_ReleaseArchiveName(getFsArchive(archive));
    return true;
}

BOOL NNS_FndMountArchive(NNSFndArchive* archive, const char* name, void* binary)
{
    NNSBinaryFile* file = (NNSBinaryFile*)binary;
    NNSFndArchiveFat* fat = NULL;
    NNSBinaryBlock* names = NULL;
    NNSBinaryBlock* image = NULL;
    if (!NNSi_FndIsArchive(file))
        return false;
    s32 count = file->blockCount;
    NNSBinaryBlock* block = NNS_GetFirstBinaryBlock(file);
    for (s32 i = 0; i < count; i++) {
        switch (block->kind) {
        case NNS_BINARY_KIND('F', 'A', 'T', 'B'):
            fat = (NNSFndArchiveFat*)block;
            break;
        case NNS_BINARY_KIND('F', 'N', 'T', 'B'):
            names = block;
            break;
        case NNS_BINARY_KIND('F', 'I', 'M', 'G'):
            image = block;
            break;
        }
        block = NNS_GetNextBinaryBlock(block);
    }
    FSArchive* fsArchive = getFsArchive(archive);
    FS_InitArchive(fsArchive);
    archive->binary = file;
    archive->fat = fat;
    archive->image = (u8*)(image + 1);
    if (!FS_RegisterArchiveName(fsArchive, name, strlen(name)))
        return false;
    // The file system takes places from the start of the image, and has no functions of its own to read memory.
    u32 base = (u32)archive->image;
    if (!FS_LoadArchive(fsArchive, base, (u32)fat->files - base, fat->block.size - 12, (u32)(names + 1) - base,
                        names->size - sizeof(NNSBinaryBlock), NULL, NULL)) {
        FS_ReleaseArchiveName(fsArchive);
        return false;
    }
    return true;
}

BOOL NNSi_FndIsArchive(const NNSBinaryFile* file)
{
    return file->signature == ARCHIVE_SIGNATURE && file->byteOrder == ARCHIVE_BYTE_ORDER
        && file->version == ARCHIVE_VERSION;
}

}
