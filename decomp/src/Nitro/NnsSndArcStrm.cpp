#include "Nitro/SndInternal.hpp"

// The sound archive's streams: files that play while they are read. The functions that start one aren't in the game, so
// not all is known about the structures.

#define STRM_PLAYER_COUNT 4

struct NNSiSndStrmPlayer;

struct NNSSndStrmHandle {
    NNSiSndStrmPlayer* player;
};

struct NNSiSndStrmPlayer {
    NNSSndStrm stream;
    u32 unk5C[35];
    NNSSndFader fader;
    u32 unkF8[6];
    s32 isActive : 1;
    s32 isStarted : 1;
    s32 isWaiting : 1;                  // starts when it is prepared
    s32 isStopping : 1;                 // when the fader is at its end
    s32 : 28;
    s32 unk114;                         // 0: it stops
    BOOL isPrepared;
    u32 unk11C;
    s32 channelUses;
    u32 unk124[10];
    NNSSndStrmHandle* handle;
    u32 unk150;
    s32 volume;
    s32 decibel;                        // that the stream has
    u32 unk15C[2];
    void (*onShutdown)(NNSiSndStrmPlayer* player);
    u32 unk168;
    void (*onStop)(NNSiSndStrmPlayer* player);
};
CHECK_SIZEOF(NNSiSndStrmPlayer, 0x170);

struct NNSiSndStrmThread {              // reads the files
    OSThread thread;
    u32 unkC0[258];
    OSMutex mutex;
    NNSFndList commands;
};
CHECK_SIZEOF(NNSiSndStrmThread, 0x4EC);

struct NNSiSndStrmCommand {
    NNSFndLink link;
    NNSiSndStrmPlayer* player;
};

extern "C" {
void FreeCommandBuffer(NNSiSndStrmCommand* command);
void RemoveCommandByPlayer(NNSFndList* commands, NNSiSndStrmPlayer* player);
void FreeChannel(NNSiSndStrmPlayer* player);
void ShutdownPlayer(NNSiSndStrmPlayer* player);
void ForceStopStrm(NNSiSndStrmPlayer* player);
void FreePlayer(NNSiSndStrmPlayer* player);

NNSiSndStrmThread* NNSi_SndPrepareThread;       // a second one that reads the starts; NULL: there is none
NNSFndList NNSi_SndFreeStrmCommands;
NNSiSndStrmThread NNSi_SndStrmThread;
NNSiSndStrmPlayer NNSi_SndStrmPlayers[STRM_PLAYER_COUNT];
}

void FreeCommandBuffer(NNSiSndStrmCommand* command)
{
    u32 state = OS_DisableInterrupts();
    NNS_FndAppendListObject(&NNSi_SndFreeStrmCommands, command);
    OS_RestoreInterrupts(state);
}

void RemoveCommandByPlayer(NNSFndList* commands, NNSiSndStrmPlayer* player)
{
    u32 state = OS_DisableInterrupts();
    NNSiSndStrmCommand* next;
    for (NNSiSndStrmCommand* command = (NNSiSndStrmCommand*)NNS_FndGetNextListObject(commands, NULL); command != NULL;
         command = next) {
        next = (NNSiSndStrmCommand*)NNS_FndGetNextListObject(commands, command);
        if (command->player == player) {
            NNS_FndRemoveListObject(commands, command);
            FreeCommandBuffer(command);
        }
    }
    OS_RestoreInterrupts(state);
}

void FreeChannel(NNSiSndStrmPlayer* player)
{
    if (player->channelUses != 0 && --player->channelUses == 0)
        NNS_SndStrmFreeChannel(&player->stream);
}

void ShutdownPlayer(NNSiSndStrmPlayer* player)
{
    if (!player->isActive)
        return;
    FreeChannel(player);
    player->onShutdown(player);
    RemoveCommandByPlayer(&NNSi_SndStrmThread.commands, player);
    if (NNSi_SndPrepareThread != NULL)
        RemoveCommandByPlayer(&NNSi_SndPrepareThread->commands, player);
    FreePlayer(player);
}

void ForceStopStrm(NNSiSndStrmPlayer* player)
{
    OS_LockMutex(&NNSi_SndStrmThread.mutex);
    if (NNSi_SndPrepareThread != NULL)
        OS_LockMutex(&NNSi_SndPrepareThread->mutex);
    if (player->isStarted)
        NNS_SndStrmStop(&player->stream);
    if (player->isActive)
        player->onStop(player);
    ShutdownPlayer(player);
    OS_UnlockMutex(&NNSi_SndStrmThread.mutex);
    if (NNSi_SndPrepareThread != NULL)
        OS_UnlockMutex(&NNSi_SndPrepareThread->mutex);
}

void FreePlayer(NNSiSndStrmPlayer* player)
{
    if (player->handle != NULL) {
        player->handle->player = NULL;
        player->handle = NULL;
    }
    player->isActive = false;
    player->isWaiting = false;
    player->isStarted = false;
}

void NNSi_SndArcStrmMain()
{
    for (s32 i = 0; i < STRM_PLAYER_COUNT; i++) {
        NNSiSndStrmPlayer* player = &NNSi_SndStrmPlayers[i];
        if (!player->isActive)
            continue;
        if (player->unk114 == 0) {
            ForceStopStrm(player);
            continue;
        }
        if (player->isWaiting && player->isPrepared) {
            NNS_SndStrmStart(&player->stream);
            player->isStarted = true;
            player->isWaiting = false;
        }
        if (!player->isStarted)
            continue;
        NNSi_SndFaderUpdate(&player->fader);
        s32 decibel = SND_ToDecibel(player->volume) + SND_ToDecibel(NNSi_SndFaderGet(&player->fader) >> NNSI_SND_FADER_SHIFT);
        if (decibel != player->decibel) {
            NNS_SndStrmSetVolume(&player->stream, decibel);
            player->decibel = decibel;
        }
        if (player->isStopping && NNSi_SndFaderIsFinished(&player->fader))
            ForceStopStrm(player);
    }
}
