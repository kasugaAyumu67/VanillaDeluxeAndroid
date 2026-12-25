#include "Nitro/FsInternal.hpp"

// All but reading and writing: their threads wait for them.
#define SYNC_COMMANDS (FS_COMMAND_BIT(FS_COMMAND_SEEKDIR) | FS_COMMAND_BIT(FS_COMMAND_READDIR) \
                       | FS_COMMAND_BIT(FS_COMMAND_FINDPATH) | FS_COMMAND_BIT(FS_COMMAND_GETPATH) \
                       | FS_COMMAND_BIT(FS_COMMAND_OPENFILEFAST) | FS_COMMAND_BIT(FS_COMMAND_OPENFILEDIRECT) \
                       | FS_COMMAND_BIT(FS_COMMAND_CLOSEFILE))

extern "C" {
s32 FSi_WriteMemCallback(FSArchive* archive, const void* from, u32 to, u32 size);
s32 FSi_ReadMemCallback(FSArchive* archive, void* to, u32 from, u32 size);

FSArchive* FSi_ArchiveList;
FSDirPos FSi_CurrentDir;
}

// For archives whose functions gave FS_RESULT_PROC_ASYNC.
void FS_NotifyArchiveAsyncEnd(FSArchive* archive, s32 result)
{
    FSFile* file = archive->list.next;
    if (archive->flags & FS_ARCHIVE_IS_ASYNC) {
        archive->flags &= ~FS_ARCHIVE_IS_ASYNC;
        FSi_ReleaseCommand(file, result);
        FSFile* next = FSi_NextCommand(archive);
        if (next != NULL)
            FSi_ExecuteAsyncCommand(next);
    } else {
        u32 state = OS_DisableInterrupts();
        file->error = result;
        archive->flags &= ~FS_ARCHIVE_IS_SYNC;
        OS_WakeupThread(&archive->syncQueue);
        OS_RestoreInterrupts(state);
    }
}

void FS_SetArchiveProc(FSArchive* archive, FSArchiveProc proc, u32 flags)
{
    if (flags == 0)
        proc = NULL;
    else if (proc == NULL)
        flags = 0;
    archive->proc = proc;
    archive->procFlags = flags;
}

BOOL FS_ResumeArchive(FSArchive* archive)
{
    FSFile* next = NULL;
    u32 state = OS_DisableInterrupts();
    BOOL wasRunning = !(archive->flags & FS_ARCHIVE_SUSPEND);
    if (!wasRunning) {
        archive->flags &= ~FS_ARCHIVE_SUSPEND;
        next = FSi_NextCommand(archive);
    }
    OS_RestoreInterrupts(state);
    if (next != NULL)
        FSi_ExecuteAsyncCommand(next);
    return wasRunning;
}

BOOL FS_SuspendArchive(FSArchive* archive)
{
    u32 state = OS_DisableInterrupts();
    BOOL wasRunning = !(archive->flags & FS_ARCHIVE_SUSPEND);
    if (wasRunning) {
        if (archive->flags & FS_ARCHIVE_RUNNING) {
            archive->flags |= FS_ARCHIVE_SUSPENDING;
            do
                OS_SleepThread(&archive->suspendQueue);
            while (archive->flags & FS_ARCHIVE_SUSPENDING);
        } else {
            archive->flags |= FS_ARCHIVE_SUSPEND;
        }
    }
    OS_RestoreInterrupts(state);
    return wasRunning;
}

// All commands that wait are canceled.
BOOL FS_UnloadArchive(FSArchive* archive)
{
    u32 state = OS_DisableInterrupts();
    if (archive->flags & FS_ARCHIVE_LOADED) {
        BOOL wasRunning = FS_SuspendArchive(archive);
        archive->flags |= FS_ARCHIVE_UNLOADING;
        FSFile* file = archive->list.next;
        while (file != NULL) {
            FSFile* next = file->next;
            FSi_ReleaseCommand(file, FS_RESULT_CANCELED);
            file = next;
        }
        archive->list.next = NULL;
        if (wasRunning)
            FS_ResumeArchive(archive);
        archive->base = 0;
        archive->fat = 0;
        archive->fatSize = 0;
        archive->fnt = 0;
        archive->fntSize = 0;
        archive->fntOriginal = 0;
        archive->fatOriginal = 0;
        archive->flags &= ~(FS_ARCHIVE_LOADED | FS_ARCHIVE_CANCELING | FS_ARCHIVE_UNLOADING);
    }
    OS_RestoreInterrupts(state);
    return true;
}

// Without functions it is in memory from base on.
BOOL FS_LoadArchive(FSArchive* archive, u32 base, u32 fat, u32 fatSize, u32 fnt, u32 fntSize, void* readFunc, void* writeFunc)
{
    archive->base = base;
    archive->fatSize = fatSize;
    archive->fatOriginal = fat;
    archive->fat = fat;
    archive->fntSize = fntSize;
    archive->fntOriginal = fnt;
    archive->fnt = fnt;
    archive->readFunc = readFunc != NULL ? (FSReadFunction)readFunc : FSi_ReadMemCallback;
    archive->writeFunc = writeFunc != NULL ? (FSWriteFunction)writeFunc : FSi_WriteMemCallback;
    archive->tableFunc = archive->readFunc;
    archive->tableMemory = NULL;
    archive->flags |= FS_ARCHIVE_LOADED;
    return true;
}

void FS_ReleaseArchiveName(FSArchive* archive)
{
    if (archive->name == 0)
        return;
    u32 state = OS_DisableInterrupts();
    if (archive->next != NULL)
        archive->next->prev = archive->prev;
    if (archive->prev != NULL)
        archive->prev->next = archive->next;
    archive->name = 0;
    archive->prev = NULL;
    archive->next = NULL;
    archive->flags &= ~FS_ARCHIVE_REGISTERED;
    if (FSi_CurrentDir.arc == archive) {
        FSi_CurrentDir.arc = FSi_ArchiveList;
        FSi_CurrentDir.pos = 0;
        FSi_CurrentDir.index = 0;
        FSi_CurrentDir.own_id = 0;
    }
    OS_RestoreInterrupts(state);
}

// False: there is already one with that name.
BOOL FS_RegisterArchiveName(FSArchive* archive, const char* name, u32 length)
{
    BOOL isNew = false;
    u32 state = OS_DisableInterrupts();
    if (FS_FindArchive(name, length) == NULL) {
        FSArchive* last = FSi_ArchiveList;
        if (last == NULL) {
            FSi_ArchiveList = archive;
            FSi_CurrentDir.arc = archive;
            FSi_CurrentDir.pos = 0;
            FSi_CurrentDir.index = 0;
            FSi_CurrentDir.own_id = 0;
        } else {
            while (last->next != NULL)
                last = last->next;
            last->next = archive;
            archive->prev = last;
        }
        archive->name = FSi_GetPackedName(name, length);
        archive->flags |= FS_ARCHIVE_REGISTERED;
        isNew = true;
    }
    OS_RestoreInterrupts(state);
    return isNew;
}

FSArchive* FS_FindArchive(const char* name, s32 length)
{
    u32 packed = FSi_GetPackedName(name, length);
    u32 state = OS_DisableInterrupts();
    FSArchive* archive = FSi_ArchiveList;
    while (archive != NULL && archive->name != packed)
        archive = archive->next;
    OS_RestoreInterrupts(state);
    return archive;
}

void FS_InitArchive(FSArchive* archive)
{
    MI_CpuClear8(archive, sizeof(*archive));
    OS_InitThreadQueue(&archive->syncQueue);
    OS_InitThreadQueue(&archive->suspendQueue);
}

// ---------------------------------------------------------------- the queue of commands

BOOL FSi_SendCommand(FSFile* file, s32 command)
{
    FSArchive* archive = file->arc;
    file->error = FS_RESULT_BUSY;
    file->command = command;
    file->stat |= FS_FILE_STAT_BUSY;
    u32 state = OS_DisableInterrupts();
    if (archive->flags & FS_ARCHIVE_UNLOADING) {
        FSi_ReleaseCommand(file, FS_RESULT_CANCELED);
        OS_RestoreInterrupts(state);
        return false;
    }
    if (FS_COMMAND_BIT(command) & SYNC_COMMANDS)
        file->stat |= FS_FILE_STAT_SYNC;

    if (file->prev != NULL)
        file->prev->next = file->next;
    if (file->next != NULL)
        file->next->prev = file->prev;
    FSFile* last = (FSFile*)&archive->list;
    while (last->next != NULL)
        last = last->next;
    last->next = file;
    file->prev = last;
    file->next = NULL;

    if (!(archive->flags & (FS_ARCHIVE_SUSPEND | FS_ARCHIVE_RUNNING))) {
        archive->flags |= FS_ARCHIVE_RUNNING;
        OS_RestoreInterrupts(state);
        if (archive->procFlags & FS_COMMAND_BIT(FS_COMMAND_ACTIVATE))
            archive->proc(file, FS_COMMAND_ACTIVATE);
        state = OS_DisableInterrupts();
        file->stat |= FS_FILE_STAT_OPERATING;
        if (!(file->stat & FS_FILE_STAT_SYNC)) {
            OS_RestoreInterrupts(state);
            FSi_ExecuteAsyncCommand(file);
            return true;
        }
    } else {
        if (!(file->stat & FS_FILE_STAT_SYNC)) {
            OS_RestoreInterrupts(state);
            return true;
        }
        do
            OS_SleepThread(&file->queue);
        while (!(file->stat & FS_FILE_STAT_OPERATING));
    }
    OS_RestoreInterrupts(state);
    return FSi_ExecuteSyncCommand(file);
}

BOOL FSi_ExecuteSyncCommand(FSFile* file)
{
    FSi_ReleaseCommand(file, FSi_TranslateCommand(file, file->command));
    FSFile* next = FSi_NextCommand(file->arc);
    if (next != NULL)
        FSi_ExecuteAsyncCommand(next);
    return file->error == FS_RESULT_SUCCESS;
}

// This one and those after it, until one takes time or a thread waits for its turn.
void FSi_ExecuteAsyncCommand(FSFile* file)
{
    FSArchive* archive = file->arc;
    while (file != NULL) {
        u32 state = OS_DisableInterrupts();
        file->stat |= FS_FILE_STAT_OPERATING;
        if (file->stat & FS_FILE_STAT_SYNC) {
            OS_WakeupThread(&file->queue);
            OS_RestoreInterrupts(state);
            return;
        }
        file->stat |= FS_FILE_STAT_ASYNC;
        OS_RestoreInterrupts(state);
        if (FSi_TranslateCommand(file, file->command) == FS_RESULT_PROC_ASYNC)
            return;
        file = FSi_NextCommand(archive);
    }
}

static inline void cancelCommands(FSArchive* archive)
{
    archive->flags &= ~FS_ARCHIVE_CANCELING;
    FSFile* file = archive->list.next;
    while (file != NULL) {
        FSFile* next = file->next;
        if (file->stat & FS_FILE_STAT_CANCEL) {
            if (archive->list.next == file)
                archive->list.next = next;
            FSi_ReleaseCommand(file, FS_RESULT_CANCELED);
            if (next == NULL)
                next = archive->list.next;
        }
        file = next;
    }
}

FSFile* FSi_NextCommand(FSArchive* archive)
{
    u32 state = OS_DisableInterrupts();
    if (archive->flags & FS_ARCHIVE_CANCELING)
        cancelCommands(archive);

    if (!(archive->flags & (FS_ARCHIVE_SUSPENDING | FS_ARCHIVE_SUSPEND)) && archive->list.next != NULL) {
        FSFile* file = archive->list.next;
        bool isStart = !(archive->flags & FS_ARCHIVE_RUNNING);
        if (isStart)
            archive->flags |= FS_ARCHIVE_RUNNING;
        OS_RestoreInterrupts(state);
        if (isStart && (archive->procFlags & FS_COMMAND_BIT(FS_COMMAND_ACTIVATE)))
            archive->proc(file, FS_COMMAND_ACTIVATE);
        state = OS_DisableInterrupts();
        file->stat |= FS_FILE_STAT_OPERATING;
        if (file->stat & FS_FILE_STAT_SYNC) {
            OS_WakeupThread(&file->queue);
            OS_RestoreInterrupts(state);
            return NULL;
        }
        OS_RestoreInterrupts(state);
        return file;
    }

    if (archive->flags & FS_ARCHIVE_RUNNING) {
        archive->flags &= ~FS_ARCHIVE_RUNNING;
        if (archive->procFlags & FS_COMMAND_BIT(FS_COMMAND_IDLE)) {
            FSFile file;
            FS_InitFile(&file);
            file.arc = archive;
            archive->proc(&file, FS_COMMAND_IDLE);
        }
    }
    if (archive->flags & FS_ARCHIVE_SUSPENDING) {
        archive->flags &= ~FS_ARCHIVE_SUSPENDING;
        archive->flags |= FS_ARCHIVE_SUSPEND;
        OS_WakeupThread(&archive->suspendQueue);
    }
    OS_RestoreInterrupts(state);
    return NULL;
}

s32 FSi_WriteMemCallback(FSArchive* archive, const void* from, u32 to, u32 size)
{
    MI_CpuCopy8(from, (void*)(archive->base + to), size);
    return FS_RESULT_SUCCESS;
}

s32 FSi_ReadMemCallback(FSArchive* archive, void* to, u32 from, u32 size)
{
    MI_CpuCopy8((const void*)(archive->base + from), to, size);
    return FS_RESULT_SUCCESS;
}

// Big letters are the same as small ones. A longer name gives 0, as an empty one.
u32 FSi_GetPackedName(const char* name, s32 length)
{
    u32 packed = 0;
    if (length <= 3) {
        for (s32 i = 0; i < length; i++) {
            u32 c = (u8)name[i];
            if (c == 0)
                break;
            if (c >= 'A' && c <= 'Z')
                c += 'a' - 'A';
            packed |= c << i * 8;
        }
    }
    return packed;
}
