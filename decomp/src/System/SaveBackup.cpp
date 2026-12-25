#include "Net/Wifi.hpp"
#include "Nitro/Mi.hpp"
#include "System/Save.hpp"

#define BACKUP_SLOT_SIZE 128
#define SIGNATURE_SIZE 8

namespace Save {

char backupSignature[SIGNATURE_SIZE];        // tells this game's saves from other data

struct BackupHeader {
    u8 checksum[2];
    char signature[SIGNATURE_SIZE];
};

static inline u16 getChecksum(const void* data, u32 size)
{
    u16 sum = 0;
    for (u32 i = 0; i < SIGNATURE_SIZE; i++)
        sum += (u8)backupSignature[i];
    for (u32 i = 0; i < size; i++)
        sum = (u16)(sum << 1 | sum >> 15) ^ ((const u8*)data)[i];
    return sum;
}

static inline u16 getChecksum(const BackupHeader& header)
{
    return header.checksum[0] | header.checksum[1] << 8;
}

static inline bool isSignatureRight(const BackupHeader& header)
{
    for (u32 i = 0; i < SIGNATURE_SIZE; i++) {
        if (backupSignature[i] != header.signature[i])
            return false;
    }
    return true;
}

static inline bool readCopy(u16 lockID, u32 offset, BackupHeader* header, void* data, u32 size)
{
    CARD_LockBackup(lockID);
    bool read = CARD_ReadEeprom(offset, header, sizeof(BackupHeader)) == true &&
                CARD_ReadEeprom(offset + sizeof(BackupHeader), data, size) == true;
    CARD_UnlockBackup(lockID);
    return read;
}

static inline bool writeCopy(u16 lockID, u32 offset, const BackupHeader* header, const void* data, u32 size)
{
    CARD_LockBackup(lockID);
    bool written = CARD_WriteAndVerifyEeprom(offset, header, sizeof(BackupHeader)) == true &&
                   CARD_WriteAndVerifyEeprom(offset + sizeof(BackupHeader), data, size) == true;
    CARD_UnlockBackup(lockID);
    return written;
}

// The first copy, or the second one, which then replaces the first.
ReturnCode readBackup(void* data, u32 size, u32 slot)
{
    if (Wifi::isMultiBootChild())
        return FAILURE;
    u32 copySize = CARD_GetBackupTotalSize() / 2;
    u32 offset = slot * BACKUP_SLOT_SIZE;
    if (copySize <= offset || size > copySize - offset - sizeof(BackupHeader))
        return FAILURE;
    s32 lockID = OS_GetLockID();
    if (lockID == OS_LOCK_ID_ERROR)
        return FAILURE;

    BackupHeader header;
    bool signatureRight = false;
    if (readCopy(lockID, offset, &header, data, size)) {
        signatureRight = isSignatureRight(header);
        if (signatureRight && getChecksum(data, size) == getChecksum(header)) {
            OS_ReleaseLockID(lockID);
            return SUCCESS;
        }
    }
    if (!readCopy(lockID, copySize + offset, &header, data, size)) {
        OS_ReleaseLockID(lockID);
        return FAILURE;
    }
    if (!isSignatureRight(header)) {
        OS_ReleaseLockID(lockID);
        return signatureRight ? BACKUP_BROKEN : BOTH_BROKEN;
    }
    if (getChecksum(data, size) == getChecksum(header)) {
        CARD_LockBackup(lockID);
        CARD_WriteAndVerifyEeprom(offset, &header, sizeof(header));
        CARD_WriteAndVerifyEeprom(offset + sizeof(header), data, size);
        CARD_UnlockBackup(lockID);
        OS_ReleaseLockID(lockID);
        return SUCCESS;
    }
    OS_ReleaseLockID(lockID);
    return BACKUP_BROKEN;
}

ReturnCode writeBackup(void* data, u32 size, u32 slot)
{
    if (Wifi::isMultiBootChild())
        return FAILURE;
    u32 copySize = CARD_GetBackupTotalSize() / 2;
    u32 offset = slot * BACKUP_SLOT_SIZE;
    if (copySize <= offset || size > copySize - offset - sizeof(BackupHeader))
        return FAILURE;

    BackupHeader header;
    u16 checksum = getChecksum(data, size);
    header.checksum[0] = checksum;
    header.checksum[1] = checksum >> 8;
    MI_CpuCopy8(backupSignature, header.signature, SIGNATURE_SIZE);

    s32 lockID = OS_GetLockID();
    if (lockID == OS_LOCK_ID_ERROR)
        return FAILURE;
    ReturnCode result = FAILURE;
    if (writeCopy(lockID, copySize + offset, &header, data, size) && writeCopy(lockID, offset, &header, data, size))
        result = SUCCESS;
    OS_ReleaseLockID(lockID);
    return result;
}

ReturnCode setupBackup(CARDBackupType type, const char* signature)
{
    if (Wifi::isMultiBootChild())
        return FAILURE;
    CARD_Init();
    s32 lockID = OS_GetLockID();
    if (lockID == OS_LOCK_ID_ERROR)
        return FAILURE;
    CARD_LockBackup(lockID);
    BOOL found = CARD_IdentifyBackup(type);
    CARD_UnlockBackup(lockID);
    OS_ReleaseLockID(lockID);
    if (!found)
        return FAILURE;
    MI_CpuClear8(backupSignature, SIGNATURE_SIZE);
    for (u32 i = 0; i < SIGNATURE_SIZE && signature[i] != '\0'; i++)
        backupSignature[i] = signature[i];
    return SUCCESS;
}

}
