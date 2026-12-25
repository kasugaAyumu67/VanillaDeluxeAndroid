#include "Nitro/FsInternal.hpp"

extern "C" {
s32 FSi_ReadFileCore(FSFile* file, void* to, s32 size, BOOL async);
BOOL FSi_FindPath(FSFile* walk, const char* path, FSFileID* id, FSDirPos* dir);

BOOL FSi_IsInitialized;
}

BOOL FS_ChangeDir(const char* path)
{
    FSFile walk;
    FSDirPos dir;
    FS_InitFile(&walk);
    if (!FSi_FindPath(&walk, path, NULL, &dir))
        return false;
    FSi_CurrentDir = dir;
    return true;
}

// A place outside of the file becomes the nearest one in it.
BOOL FS_SeekFile(FSFile* file, s32 offset, FSSeek from)
{
    s32 pos;
    switch (from) {
    case FS_SEEK_SET:
        pos = offset + file->top;
        break;
    case FS_SEEK_CUR:
        pos = offset + file->pos;
        break;
    case FS_SEEK_END:
        pos = offset + file->bottom;
        break;
    default:
        return false;
    }
    if (pos < (s32)file->top)
        pos = file->top;
    if (pos > (s32)file->bottom)
        pos = file->bottom;
    file->pos = pos;
    return true;
}

s32 FS_ReadFile(FSFile* file, void* to, s32 size)
{
    return FSi_ReadFileCore(file, to, size, false);
}

s32 FS_ReadFileAsync(FSFile* file, void* to, s32 size)
{
    return FSi_ReadFileCore(file, to, size, true);
}

// A command that hasn't started yet is done here, when it is its turn.
BOOL FS_WaitAsync(FSFile* file)
{
    bool isOurs = false;
    u32 state = OS_DisableInterrupts();
    if (file->stat & FS_FILE_STAT_BUSY) {
        isOurs = !(file->stat & (FS_FILE_STAT_SYNC | FS_FILE_STAT_OPERATING));
        if (isOurs) {
            file->stat |= FS_FILE_STAT_SYNC;
            do
                OS_SleepThread(&file->queue);
            while (!(file->stat & FS_FILE_STAT_OPERATING));
        } else {
            do
                OS_SleepThread(&file->queue);
            while (file->stat & FS_FILE_STAT_BUSY);
        }
    }
    OS_RestoreInterrupts(state);
    if (isOurs)
        return FSi_ExecuteSyncCommand(file);
    return file->error == FS_RESULT_SUCCESS;
}

BOOL FS_CloseFile(FSFile* file)
{
    if (!FSi_SendCommand(file, FS_COMMAND_CLOSEFILE))
        return false;
    file->arc = NULL;
    file->command = FS_COMMAND_INVALID;
    file->stat &= ~(FS_FILE_STAT_IS_FILE | FS_FILE_STAT_IS_DIR);
    return true;
}

BOOL FS_OpenFile(FSFile* file, const char* path)
{
    FSFileID id;
    return FS_ConvertPathToFileID(&id, path) && FS_OpenFileFast(file, id);
}

BOOL FS_OpenFileFast(FSFile* file, FSFileID id)
{
    if (id.arc == NULL)
        return false;
    file->arc = id.arc;
    FSi_GetArgs<FSFileID>(file) = id;
    if (!FSi_SendCommand(file, FS_COMMAND_OPENFILEFAST))
        return false;
    file->stat |= FS_FILE_STAT_IS_FILE;
    file->stat &= ~FS_FILE_STAT_IS_DIR;
    return true;
}

BOOL FS_OpenFileDirect(FSFile* file, FSArchive* archive, u32 top, u32 bottom, u32 index)
{
    FSOpenDirectArgs& args = FSi_GetArgs<FSOpenDirectArgs>(file);
    file->arc = archive;
    args.index = index;
    args.top = top;
    args.bottom = bottom;
    if (!FSi_SendCommand(file, FS_COMMAND_OPENFILEDIRECT))
        return false;
    file->stat |= FS_FILE_STAT_IS_FILE;
    file->stat &= ~FS_FILE_STAT_IS_DIR;
    return true;
}

BOOL FS_ConvertPathToFileID(FSFileID* id, const char* path)
{
    FSFile walk;
    FS_InitFile(&walk);
    return FSi_FindPath(&walk, path, id, NULL) != 0;
}

// Gives how much was read; when it doesn't wait, how much it will be.
s32 FSi_ReadFileCore(FSFile* file, void* to, s32 size, BOOL async)
{
    u32 start = file->pos;
    s32 readSize = size;
    if (readSize > (s32)(file->bottom - start))
        readSize = file->bottom - start;
    if (readSize < 0)
        readSize = 0;
    file->readTo = (u8*)to;
    file->readAsked = size;
    file->readSize = readSize;
    if (!async)
        file->stat |= FS_FILE_STAT_SYNC;
    FSi_SendCommand(file, FS_COMMAND_READFILE);
    if (!async)
        readSize = FS_WaitAsync(file) ? file->pos - start : -1;
    return readSize;
}

static inline bool isSeparator(char c)
{
    return c == '/' || c == '\\';
}

static inline FSDirPos getRoot(FSArchive* archive)
{
    FSDirPos root;
    root.arc = archive;
    root.own_id = 0;
    root.index = 0;
    root.pos = 0;
    return root;
}

// From the current directory, unless the path starts with a separator or an archive's name and ':'. Finds a directory when
// dir isn't NULL, else a file.
BOOL FSi_FindPath(FSFile* walk, const char* path, FSFileID* id, FSDirPos* dir)
{
    FSDirPos start = FSi_CurrentDir;
    if (isSeparator(path[0])) {
        start = getRoot(FSi_CurrentDir.arc);
        path++;
    } else {
        for (s32 i = 0; i <= 3; i++) {
            if (path[i] == '\0' || isSeparator(path[i]))
                break;
            if (path[i] == ':') {
                FSArchive* archive = FS_FindArchive(path, i);
                if (archive == NULL || !(archive->flags & FS_ARCHIVE_LOADED))
                    return false;
                start = getRoot(archive);
                path += i + 1;
                if (isSeparator(path[0]))
                    path++;
                break;
            }
        }
    }
    FSFindPathArgs& args = FSi_GetArgs<FSFindPathArgs>(walk);
    walk->arc = start.arc;
    args.path = path;
    args.start = start;
    args.isDir = dir != NULL;
    args.result = dir != NULL ? (void*)dir : (void*)id;
    return FSi_SendCommand(walk, FS_COMMAND_FINDPATH);
}

void FS_InitFile(FSFile* file)
{
    file->prev = NULL;
    file->next = NULL;
    OS_InitThreadQueue(&file->queue);
    file->arc = NULL;
    file->command = FS_COMMAND_INVALID;
    file->stat = 0;
}

void FS_Init(u32 dmaChannel)
{
    if (FSi_IsInitialized)
        return;
    FSi_IsInitialized = true;
    FSi_InitRom(dmaChannel);
}
