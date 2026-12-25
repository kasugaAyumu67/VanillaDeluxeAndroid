#include "Nitro/CardInternal.hpp"
#include "Nitro/Mi.hpp"

// Stands in the program to say which libraries are in it.
extern "C" {
extern const char CARDi_BackupVersion[] = "[SDK+NINTENDO:BACKUP]";
}

static inline BOOL fillSpec(CARDCommand* command, CARDBackupType type)
{
    CARDBackupSpec* spec = &command->spec;
    u32 size = CARD_BACKUP_SIZE(type);
    spec->totalSize = size;
    spec->initialStatus = CARD_STATUS_NONE;
    switch (CARD_BACKUP_DEVICE(type)) {
    case CARD_DEVICE_EEPROM:
        switch (size) {
        case 0x200:
            spec->pageSize = 0x10;
            spec->addressBytes = 1;
            spec->programPageTime = 5;
            spec->initialStatus = 0xF0;
            break;
        case 0x2000:
            spec->pageSize = 0x20;
            spec->addressBytes = 2;
            spec->programPageTime = 5;
            spec->initialStatus = 0;
            break;
        case 0x10000:
            spec->pageSize = 0x80;
            spec->addressBytes = 2;
            spec->programPageTime = 10;
            spec->initialStatus = 0;
            break;
        default:
            return false;
        }
        spec->sectorSize = spec->pageSize;
        return true;
    case CARD_DEVICE_FLASH:
        switch (size) {
        case 0x40000:
            spec->writePageTime = 25;
            spec->writePageMaxTime = 300;
            spec->erasePageTime = 300;
            spec->unk20 = 5000;
            spec->unk1C = 5000;
            break;
        case 0x80000:
        case 0x100000:
            spec->writePageTime = 25;
            spec->writePageMaxTime = 300;
            spec->erasePageTime = 300;
            spec->unk20 = 5000;
            break;
        default:
            return false;
        }
        spec->sectorSize = 0x10000;
        spec->pageSize = 0x100;
        spec->addressBytes = 3;
        spec->programPageTime = 5;
        return true;
    case CARD_DEVICE_FRAM:
        switch (size) {
        case 0x2000:
        case 0x8000:
            break;
        default:
            return false;
        }
        spec->pageSize = size;
        spec->sectorSize = size;
        spec->addressBytes = 2;
        spec->initialStatus = 0;
        return true;
    }
    return false;
}

void CARDi_IdentifyBackupCore(CARDBackupType type)
{
    CARDCommand* command = CARDi_Work.command;
    MI_CpuFill8(&command->spec, 0, sizeof(command->spec));
    command->type = type;
    if (type == CARD_BACKUP_TYPE_NONE)
        return;
    if (!fillSpec(command, type)) {
        command->type = CARD_BACKUP_TYPE_NONE;
        command->spec.totalSize = 0;
        CARDi_Work.command->result = CARD_RESULT_UNSUPPORTED;
    }
}

// Tells the other processor the type, and tries to read a byte.
BOOL CARD_IdentifyBackup(CARDBackupType type)
{
    CARDWork* work = &CARDi_Work;
    OSi_KeepSymbol(CARDi_BackupVersion);
    if (type == CARD_BACKUP_TYPE_NONE)
        OS_Terminate();
    CARD_CheckEnabled();
    CARDi_BeginTask(work, NULL, NULL);
    CARDi_IdentifyBackupCore(type);
    work->waitingThread = OS_GetCurrentThread();
    CARDi_Request(work, CARD_REQ_IDENTIFY, 1);
    work->command->from = 0;
    work->command->to = (u32)work->page;
    work->command->size = 1;
    CARDi_Request(work, CARD_REQ_READ_BACKUP, 1);
    CARDi_EndTask(work);
    return work->command->result == CARD_RESULT_SUCCESS;
}

u32 CARD_GetBackupTotalSize()
{
    return CARDi_Work.command->spec.totalSize;
}

BOOL CARDi_RequestStreamCommand(u32 from, u32 to, u32 size, MIDmaCallback callback, void* arg, BOOL async, CARDRequest request,
                                s32 retries, CARDRequestMode mode)
{
    CARDWork* work = &CARDi_Work;
    OSi_KeepSymbol(CARDi_BackupVersion);
    CARDi_BeginTask(work, callback, arg);
    work->from = from;
    work->to = to;
    work->size = size;
    work->requestType = request;
    work->retries = retries;
    work->mode = mode;
    if (async) {
        CARDi_SetTask(CARDi_RequestStreamCommandCore);
        return true;
    }
    work->waitingThread = OS_GetCurrentThread();
    CARDi_RequestStreamCommandCore(work);
    return work->command->result == CARD_RESULT_SUCCESS;
}

// Page by page.
void CARDi_RequestStreamCommandCore(CARDWork* work)
{
    s32 request = work->requestType;
    s32 mode = work->mode;
    s32 retries = work->retries;
    OSi_KeepSymbol(CARDi_BackupVersion);
    do {
        u32 size = work->size;
        if (size > CARD_BACKUP_PAGE_SIZE)
            size = CARD_BACKUP_PAGE_SIZE;
        work->command->size = size;
        if (work->flags & CARD_FLAG_CANCEL) {
            work->flags &= ~CARD_FLAG_CANCEL;
            work->command->result = CARD_RESULT_CANCELED;
            break;
        }

        if (mode == CARD_REQUEST_MODE_RECV) {
            DC_InvalidateRange(work->page, size);
            work->command->from = work->from;
            work->command->to = (u32)work->page;
        } else {
            MI_CpuCopy8((const void*)work->from, work->page, size);
            DC_FlushRange(work->page, size);
            DC_WaitWriteBufferEmpty();
            work->command->from = (u32)work->page;
            work->command->to = work->to;
        }
        if (!CARDi_Request(work, request, retries))
            break;
        if (mode == CARD_REQUEST_MODE_SEND_VERIFY) {
            if (!CARDi_Request(work, CARD_REQ_VERIFY_BACKUP, 1))
                break;
        } else if (mode == CARD_REQUEST_MODE_RECV) {
            MI_CpuCopy8(work->page, (void*)work->to, size);
        }
        work->from += size;
        work->to += size;
        work->size -= size;
    } while (work->size != 0);
    CARDi_EndTask(work);
}
