#include "Nitro/FsInternal.hpp"

// What the library does for each command, when the archive's own function doesn't.

extern "C" {
s32 FSi_CloseFileCommand(FSFile* file);
s32 FSi_OpenFileDirectCommand(FSFile* file);
s32 FSi_OpenFileFastCommand(FSFile* file);
s32 FSi_GetPathCommand(FSFile* file);
s32 FSi_FindPathCommand(FSFile* file);
s32 FSi_ReadDirCommand(FSFile* file);
s32 FSi_SeekDirCommand(FSFile* file);
s32 FSi_WriteFileCommand(FSFile* file);
s32 FSi_ReadFileCommand(FSFile* file);

extern s32 (*const FSi_Commands[])(FSFile* file);
}

s32 (*const FSi_Commands[])(FSFile* file) = {
    FSi_ReadFileCommand,
    FSi_WriteFileCommand,
    FSi_SeekDirCommand,
    FSi_ReadDirCommand,
    FSi_FindPathCommand,
    FSi_GetPathCommand,
    FSi_OpenFileFastCommand,
    FSi_OpenFileDirectCommand,
    FSi_CloseFileCommand,
};

static inline void waitUntilSyncIsOver(FSArchive* archive)
{
    while (archive->flags & FS_ARCHIVE_IS_SYNC)
        OS_SleepThread(&archive->syncQueue);
}

s32 FSi_TranslateCommand(FSFile* file, s32 command)
{
    FSArchive* archive = file->arc;
    u32 bit = FS_COMMAND_BIT(command);
    archive->flags |= file->stat & FS_FILE_STAT_SYNC ? FS_ARCHIVE_IS_SYNC : FS_ARCHIVE_IS_ASYNC;

    s32 result = FS_RESULT_PROC_DEFAULT;
    if (archive->procFlags & bit) {
        result = archive->proc(file, command);
        switch (result) {
        case FS_RESULT_SUCCESS:
        case FS_RESULT_FAILURE:
        case FS_RESULT_UNSUPPORTED:
            file->error = result;
            break;
        case FS_RESULT_PROC_UNKNOWN:            // it isn't asked again
            archive->procFlags &= ~bit;
            result = FS_RESULT_PROC_DEFAULT;
            break;
        }
    }
    if (result == FS_RESULT_PROC_DEFAULT)
        result = FSi_Commands[command](file);

    if (result == FS_RESULT_PROC_ASYNC) {
        if (file->stat & FS_FILE_STAT_SYNC) {
            u32 state = OS_DisableInterrupts();
            waitUntilSyncIsOver(archive);
            result = file->error;
            OS_RestoreInterrupts(state);
        }
    } else if (file->stat & FS_FILE_STAT_SYNC) {
        archive->flags &= ~FS_ARCHIVE_IS_SYNC;
        file->error = result;
    } else {
        archive->flags &= ~FS_ARCHIVE_IS_ASYNC;
        FSi_ReleaseCommand(file, result);
    }
    return result;
}

void FSi_ReleaseCommand(FSFile* file, s32 result)
{
    FSFile* previous = file->prev;
    u32 state = OS_DisableInterrupts();
    FSFile* next = file->next;
    if (previous != NULL)
        previous->next = next;
    if (next != NULL)
        next->prev = previous;
    file->prev = NULL;
    file->next = NULL;
    file->stat &= ~(FS_FILE_STAT_BUSY | FS_FILE_STAT_CANCEL | FS_FILE_STAT_SYNC | FS_FILE_STAT_ASYNC | FS_FILE_STAT_OPERATING);
    file->error = result;
    OS_WakeupThread(&file->queue);
    OS_RestoreInterrupts(state);
}

s32 FSi_CloseFileCommand(FSFile*)
{
    return FS_RESULT_SUCCESS;
}

s32 FSi_OpenFileDirectCommand(FSFile* file)
{
    const FSOpenDirectArgs& args = FSi_GetArgs<FSOpenDirectArgs>(file);
    file->top = args.top;
    file->pos = args.top;
    file->bottom = args.bottom;
    file->own_id = args.index;
    return FS_RESULT_SUCCESS;
}

s32 FSi_OpenFileFastCommand(FSFile* file)
{
    struct Place {
        u32 top;
        u32 bottom;
    } place;
    FSArchive* archive = file->arc;
    u32 index = FSi_GetArgs<FSFileID>(file).file_id;
    u32 offset = index * sizeof(Place);
    if (offset >= archive->fatSize)
        return FS_RESULT_FAILURE;
    FSTableReader reader;
    reader.arc = archive;
    reader.pos = archive->fat + offset;
    FSi_ReadTable(&reader, &place, sizeof(place));
    FSOpenDirectArgs& args = FSi_GetArgs<FSOpenDirectArgs>(file);
    args.top = place.top;
    args.bottom = place.bottom;
    args.index = index;
    return FSi_TranslateCommand(file, FS_COMMAND_OPENFILEDIRECT);
}

// ---------------------------------------------------------------- paths

#define NO_ID 0x10000

static inline void setReadDirArgs(FSFile* dir, FSDirEntry* entry, BOOL skipName)
{
    FSReadDirArgs& args = FSi_GetArgs<FSReadDirArgs>(dir);
    args.entry = entry;
    args.skipName = skipName;
}

static inline u32 getArchiveNameLength(const FSArchive* archive)
{
    return archive->name <= 0xFF ? 1 : archive->name <= 0xFF00 ? 2 : 3;
}

// The next of these from the current position on; false: there are no more.
static inline bool findFile(FSFile* dir, FSDirEntry* entry, u32 id)
{
    while (FSi_TranslateCommand(dir, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
        if (!entry->isDirectory && entry->id.file.file_id == id)
            return true;
    }
    return false;
}

static inline bool findDirectory(FSFile* dir, FSDirEntry* entry, u32 id)
{
    while (FSi_TranslateCommand(dir, FS_COMMAND_READDIR) == FS_RESULT_SUCCESS) {
        if (entry->isDirectory && entry->id.dir.own_id == id)
            return true;
    }
    return false;
}

// The path of a file or directory, with the archive's name. It is put together from its end.
s32 FSi_GetPathCommand(FSFile* file)
{
    FSArchive* archive = file->arc;
    FSGetPathArgs& args = FSi_GetArgs<FSGetPathArgs>(file);
    FSDirEntry entry;
    FSFile walk;
    FS_InitFile(&walk);
    walk.arc = file->arc;
    const FSDirState& dir = FSi_GetDir(&walk);

    u32 dirID = NO_ID;
    u32 fileID = NO_ID;
    if (file->stat & FS_FILE_STAT_IS_DIR) {
        dirID = FSi_GetDir(file).pos.own_id;
    } else {
        fileID = file->own_id;
        if (args.length != 0) {
            dirID = args.dirID;
        } else {
            u32 count = 0;
            u32 id = 0;
            do {
                FSi_SeekDirDirect(&walk, id);
                if (id == 0)
                    count = dir.parent;
                setReadDirArgs(&walk, &entry, true);
                if (findFile(&walk, &entry, fileID))
                    dirID = dir.pos.own_id;
            } while (dirID == NO_ID && ++id < count);
        }
    }
    if (dirID == NO_ID) {
        args.length = 0;
        return FS_RESULT_FAILURE;
    }

    if (args.length == 0) {
        u32 length = getArchiveNameLength(archive) + 2;
        if (fileID != NO_ID)
            length += entry.nameLength;
        u32 id = dirID;
        if (id != 0) {
            FSi_SeekDirDirect(&walk, id);
            do {
                FSi_SeekDirDirect(&walk, dir.parent);
                setReadDirArgs(&walk, &entry, true);
                if (findDirectory(&walk, &entry, id))
                    length += entry.nameLength + 1;
                id = dir.pos.own_id;
            } while (id != 0);
        }
        args.length = length + 1;
        args.dirID = dirID;
    }

    char* buffer = args.buffer;
    if (buffer == NULL)
        return FS_RESULT_SUCCESS;
    u32 rest = args.length;
    if (args.size < rest)
        return FS_RESULT_FAILURE;
    u32 nameLength = getArchiveNameLength(archive);
    MI_CpuCopy8(&archive->name, buffer, nameLength);
    MI_CpuCopy8(":/", buffer + nameLength, 2);

    FSi_SeekDirDirect(&walk, dirID);
    if (fileID != NO_ID) {
        setReadDirArgs(&walk, &entry, false);
        findFile(&walk, &entry, fileID);
        u32 length = entry.nameLength + 1;
        MI_CpuCopy8(entry.name, buffer + rest - length, length);
        rest -= length;
    } else {
        buffer[--rest] = '\0';
    }
    while (dirID != 0) {
        FSi_SeekDirDirect(&walk, dir.parent);
        setReadDirArgs(&walk, &entry, false);
        buffer[--rest] = '/';
        if (findDirectory(&walk, &entry, dirID)) {
            rest -= entry.nameLength;
            MI_CpuCopy8(entry.name, buffer + rest, entry.nameLength);
        }
        dirID = dir.pos.own_id;
    }
    return FS_RESULT_SUCCESS;
}

static inline bool isSeparator(char c)
{
    return c == '/' || c == '\\';
}

s32 FSi_FindPathCommand(FSFile* file)
{
    FSFindPathArgs& args = FSi_GetArgs<FSFindPathArgs>(file);
    const char* path = args.path;
    BOOL isDir = args.isDir;
    FSDirState& dir = FSi_GetDir(file);
    FSDirEntry entry;
    FSi_TranslateCommand(file, FS_COMMAND_SEEKDIR);

    while (*path != '\0') {
        u32 length = 0;
        while (path[length] != '\0' && !isSeparator(path[length]))
            length++;
        BOOL wantsDirectory = path[length] != '\0' || isDir;
        if (length == 0)
            return FS_RESULT_FAILURE;

        if (path[0] == '.' && length == 1) {
            path += 1;
        } else if (path[0] == '.' && length == 2 && path[1] == '.') {
            if (dir.pos.own_id != 0)
                FSi_SeekDirDirect(file, dir.parent);
            path += 2;
        } else {
            if (length > FS_NAME_MAX)
                return FS_RESULT_FAILURE;
            setReadDirArgs(file, &entry, false);
            do {
                if (FSi_TranslateCommand(file, FS_COMMAND_READDIR) != FS_RESULT_SUCCESS)
                    return FS_RESULT_FAILURE;
            } while (wantsDirectory != entry.isDirectory || length != entry.nameLength
                     || FSi_StrNICmp(path, entry.name, length) != 0);
            if (!wantsDirectory) {
                if (isDir)
                    return FS_RESULT_FAILURE;
                *(FSFileID*)args.result = entry.id.file;
                return FS_RESULT_SUCCESS;
            }
            FSi_GetArgs<FSDirPos>(file) = entry.id.dir;
            path += length;
            FSi_TranslateCommand(file, FS_COMMAND_SEEKDIR);
        }
        if (*path != '\0')
            path++;
    }
    if (!isDir)
        return FS_RESULT_FAILURE;
    *(FSDirPos*)args.result = dir.pos;
    return FS_RESULT_SUCCESS;
}

// ---------------------------------------------------------------- the table of names

#define ENTRY_IS_DIRECTORY 0x80             // the rest of the byte is the length of the name
#define DIR_ID_MASK 0xFFF

s32 FSi_ReadDirCommand(FSFile* file)
{
    const FSReadDirArgs& args = FSi_GetArgs<FSReadDirArgs>(file);
    FSDirEntry* entry = args.entry;
    FSDirState& dir = FSi_GetDir(file);
    FSTableReader reader;
    reader.arc = file->arc;
    reader.pos = dir.pos.pos;
    u8 head;
    FSi_ReadTable(&reader, &head, sizeof(head));
    entry->nameLength = head & ~ENTRY_IS_DIRECTORY;
    entry->isDirectory = (head & ENTRY_IS_DIRECTORY) != 0;
    if (entry->nameLength == 0)
        return FS_RESULT_FAILURE;
    if (args.skipName) {
        reader.pos += entry->nameLength;
    } else {
        FSi_ReadTable(&reader, entry->name, entry->nameLength);
        entry->name[entry->nameLength] = '\0';
    }
    if (entry->isDirectory) {
        u16 id;
        FSi_ReadTable(&reader, &id, sizeof(id));
        entry->id.dir.arc = file->arc;
        entry->id.dir.own_id = id & DIR_ID_MASK;
        entry->id.dir.index = 0;
        entry->id.dir.pos = 0;
    } else {
        entry->id.file.arc = file->arc;
        entry->id.file.file_id = dir.pos.index;
        dir.pos.index++;
    }
    dir.pos.pos = reader.pos;
    return FS_RESULT_SUCCESS;
}

s32 FSi_SeekDirCommand(FSFile* file)
{
    struct Directory {
        u32 start;
        u16 firstFile;
        u16 parent;
    } directory;
    FSArchive* archive = file->arc;
    const FSDirPos& to = FSi_GetArgs<FSDirPos>(file);
    FSDirState& dir = FSi_GetDir(file);
    FSTableReader reader;
    reader.arc = archive;
    reader.pos = archive->fnt + to.own_id * sizeof(Directory);
    FSi_ReadTable(&reader, &directory, sizeof(directory));
    dir.pos = to;
    if (to.index == 0 && to.pos == 0) {
        dir.pos.index = directory.firstFile;
        dir.pos.pos = archive->fnt + directory.start;
    }
    dir.parent = directory.parent & DIR_ID_MASK;
    return FS_RESULT_SUCCESS;
}

// ---------------------------------------------------------------- contents

s32 FSi_WriteFileCommand(FSFile* file)
{
    u32 pos = file->pos;
    file->pos += file->readSize;
    return file->arc->writeFunc(file->arc, file->readTo, pos, file->readSize);
}

s32 FSi_ReadFileCommand(FSFile* file)
{
    u32 pos = file->pos;
    file->pos += file->readSize;
    return file->arc->readFunc(file->arc, file->readTo, pos, file->readSize);
}

// ---------------------------------------------------------------- helpers

s32 FSi_SeekDirDirect(FSFile* file, u32 id)
{
    FSDirPos& to = FSi_GetArgs<FSDirPos>(file);
    file->stat |= FS_FILE_STAT_SYNC;
    to.arc = file->arc;
    to.pos = 0;
    to.index = 0;
    to.own_id = id;
    return FSi_TranslateCommand(file, FS_COMMAND_SEEKDIR);
}

void FSi_ReadTable(FSTableReader* reader, void* to, u32 size)
{
    FSArchive* archive = reader->arc;
    archive->flags |= FS_ARCHIVE_IS_SYNC;
    switch (archive->tableFunc(archive, to, reader->pos, size)) {
    case FS_RESULT_SUCCESS:
    case FS_RESULT_FAILURE:
        archive->flags &= ~FS_ARCHIVE_IS_SYNC;
        break;
    case FS_RESULT_PROC_ASYNC: {
        u32 state = OS_DisableInterrupts();
        waitUntilSyncIsOver(archive);
        OS_RestoreInterrupts(state);
        break;
    }
    }
    reader->pos += size;
}

static inline s32 toLower(u8 c)
{
    return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

// 0: the same, but for big and small letters.
s32 FSi_StrNICmp(const char* a, const char* b, u32 length)
{
    for (u32 i = 0; i < length; i++) {
        s32 difference = toLower(a[i]) - toLower(b[i]);
        if (difference != 0)
            return difference;
    }
    return 0;
}
