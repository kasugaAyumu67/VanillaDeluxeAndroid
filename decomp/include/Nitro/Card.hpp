#pragma once

// The parts of the DS SDK's game card library the game's code uses: the backup memory with the saves.
#include "Nitro/Os.hpp"

enum CARDBackupType {                   // the device, and in the second byte the size: as a power of 2
    CARD_BACKUP_TYPE_NONE,
    CARD_BACKUP_TYPE_EEPROM_4KBITS = 0x901,
    CARD_BACKUP_TYPE_EEPROM_64KBITS = 0xD01,
    CARD_BACKUP_TYPE_EEPROM_512KBITS = 0x1001,
    CARD_BACKUP_TYPE_FLASH_2MBITS = 0x1202,
    CARD_BACKUP_TYPE_FLASH_4MBITS = 0x1302,
    CARD_BACKUP_TYPE_FLASH_8MBITS = 0x1402,
    CARD_BACKUP_TYPE_FRAM_64KBITS = 0xD03,
    CARD_BACKUP_TYPE_FRAM_256KBITS = 0xF03
};

enum CARDRequest {                      // to the other processor
    CARD_REQ_INIT,
    CARD_REQ_IDENTIFY = 2,
    CARD_REQ_READ_BACKUP = 6,
    CARD_REQ_PROGRAM_BACKUP = 8,
    CARD_REQ_VERIFY_BACKUP
};

enum CARDRequestMode {
    CARD_REQUEST_MODE_RECV,
    CARD_REQUEST_MODE_SEND,
    CARD_REQUEST_MODE_SEND_VERIFY
};

#define CARD_RETRY_COUNT_MAX 10

typedef void (*MIDmaCallback)(void* arg);
typedef BOOL (*CARDPulledOutCallback)();

extern "C" {
void CARD_Init();
void CARD_Enable(BOOL enabled);
BOOL CARD_IsEnabled();
void CARD_CheckEnabled();                               // ends the program when it isn't
void CARD_LockRom(u16 lockID);
void CARD_UnlockRom(u16 lockID);
void CARD_LockBackup(u16 lockID);
void CARD_UnlockBackup(u16 lockID);
BOOL CARD_IdentifyBackup(CARDBackupType type);
u32 CARD_GetBackupTotalSize();
void CARD_SetPulledOutCallback(CARDPulledOutCallback callback);
BOOL CARD_IsPulledOut();
void CARD_TerminateForPulledOut();
// From the game's program and files. dmaChannel: above 3, the CPU does it.
void CARDi_ReadRom(u32 dmaChannel, u32 from, void* to, u32 size, MIDmaCallback callback, void* arg, BOOL async);
BOOL CARD_WaitRomAsync();
BOOL CARDi_RequestStreamCommand(u32 from, u32 to, u32 size, MIDmaCallback callback, void* arg, BOOL async, CARDRequest request,
                                s32 retries, CARDRequestMode mode);
}

inline BOOL CARD_ReadEeprom(u32 from, void* to, u32 size)
{
    return CARDi_RequestStreamCommand(from, (u32)to, size, NULL, NULL, false, CARD_REQ_READ_BACKUP, 1, CARD_REQUEST_MODE_RECV);
}

inline BOOL CARD_WriteAndVerifyEeprom(u32 to, const void* from, u32 size)
{
    return CARDi_RequestStreamCommand((u32)from, to, size, NULL, NULL, false, CARD_REQ_PROGRAM_BACKUP, CARD_RETRY_COUNT_MAX,
                                      CARD_REQUEST_MODE_SEND_VERIFY);
}
