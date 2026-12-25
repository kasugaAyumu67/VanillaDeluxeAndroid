// ov130
#include "Minigame/Sound.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Os.hpp"
#include "System/Heap.hpp"

namespace Minigame {
namespace Sound {

#define HEAP_SIZE 0x100000
#define CAPTURE_BUFFER_SIZE 0x1000
#define CAPTURE_THREAD_PRIORITY 2
#define ALL_TRACKS 0xFFFF
#define PAN_MIDDLE 64
#define PAN_LEFT 26                     // for the edges of the screen
#define PAN_RIGHT 102
#define LOWERED_VOLUME 30
#define DIMMED_VOLUME 64

s8 savedSecondVolume = -1;              // the music's targets while it is dimmed
s8 savedVolume = -1;                    // -1: it isn't
s8 loadGroupArgument = -1;              // nobody reads this one,
s8 targetVolume = FULL_VOLUME;
s32 unk021385A0 = -1;                   // nor this,
s32 secondMusic = -1;                   // -1: none
s32 lastMusic = -1;
s32 unk021385AC = -1;                   // nor this

struct PlayerCount {
    s32 player;
    s32 sequences;                      // how many can play at once
};

#define PLAYER_COUNT 22

const PlayerCount playerCounts[PLAYER_COUNT] = {
    { PLAYER_SE_VS_4_LV, 4 },
    { PLAYER_SE_VS_2_LV, 4 },
    { PLAYER_SE_VOICE_MARIO, 1 },
    { PLAYER_SE_VOICE_LUIGI, 1 },
    { PLAYER_SE_VOICE_WARIO, 1 },
    { PLAYER_SE_VOICE_YOSSY, 1 },
    { PLAYER_SE_VOICE_PEACH, 1 },
    { PLAYER_SE_SCENE_TRG, 6 },
    { PLAYER_SE_SCENE_LEV, 3 },
    { PLAYER_SE_VS_M2, 2 },
    { PLAYER_SE_VS_L2, 2 },
    { PLAYER_SE_SYSTEM, 3 },
    { PLAYER_SE_MINIGAME, 4 },
    { PLAYER_SE_MINIGAME_LV, 2 },
    { PLAYER_SE_SYSTEM_LV, 1 },
    { PLAYER_SE_BOMBSMOKE, 2 },
    { PLAYER_SE_BUZZER, 1 },
    { PLAYER_SE_MG_PRIORITY, 2 },
    { PLAYER_SE_OP_SOUNDMODE, 1 },
    { PLAYER_SE_AMIDA_MOVE, 2 },
    { PLAYER_SE_PAUSE, 1 },
    { PLAYER_SE_MG_COIN, 1 }
};

u8 unk02139630;                         // only ever cleared
s8 targetSecondVolume;
bool muted;
u8 ready;
u32 outputEffect;
u8 loadedGroup;
s32 currentMusic;                       // -1: none
s32 unk02139644;                        // only ever cleared
fx32 musicVolume;
fx32 volumeStep;                        // for each frame
NNSSndHeapHandle soundHeap;
fx32 secondVolume;
NNSSndHandle musicHandle;
NNSSndHandle sfxHandle;
s32 staticLevel;                        // of the heap, with GROUP_STATIC
s32 musicLowered;                       // nobody reads it
NNSSndHandle secondHandle;
s32 groupLevel;                         // with the group for a game; nobody reads it
NNSSndArc soundArc;
EffectPlayer effectPlayer;
u8 captureBuffer[CAPTURE_BUFFER_SIZE] __attribute__((aligned(32)));

void lowerMusicSlowly()
{
    musicLowered = false;
    fadeMusic(LOWERED_VOLUME, FX32(1.0 / 3));
}

void lowerMusic()
{
    musicLowered = true;
    fadeMusic(LOWERED_VOLUME, FX32(97.0 / 15));
}

s32 countSecondMusic()
{
    return NNS_SndPlayerCountPlayingSeqByPlayerNo(PLAYER_BGM_SUB);
}

void restartOutputEffect()
{
    NNS_SndCaptureStopOutputEffect();
    NNS_SndCaptureStartOutputEffect(captureBuffer, CAPTURE_BUFFER_SIZE, (NNSSndCaptureOutputEffectType)outputEffect);
}

void resetMusic()
{
    musicVolume = FX32(FULL_VOLUME);
    targetVolume = FULL_VOLUME;
    volumeStep = FX32(FULL_VOLUME);
    if (secondMusic >= 0) {
        secondMusic = -1;
        NNS_SndPlayerStopSeq(&secondHandle, 0);
    }
    unk021385AC = -1;
    unk021385A0 = -1;
    secondVolume = 0;
    targetSecondVolume = 0;
    savedVolume = -1;
}

void unmute()
{
    for (u32 i = 0; i < PLAYER_COUNT; i++)
        NNS_SndPlayerSetPlayableSeqCount(playerCounts[i].player, playerCounts[i].sequences);
}

void stopAll()
{
    for (u32 i = 0; i < PLAYER_COUNT; i++) {
        s32 player = playerCounts[i].player;
        if (player != PLAYER_SE_SYSTEM) {
            NNS_SndPlayerStopSeqByPlayerNo(player, 0);
            NNS_SndPlayerSetPlayableSeqCount(player, 0);
        }
        SND_FlushCommand(SND_COMMAND_BLOCK);
    }
}

void mute()
{
    for (u32 i = 0; i < PLAYER_COUNT; i++)
        NNS_SndPlayerSetPlayableSeqCount(playerCounts[i].player, 0);
}

BOOL startSequence(NNSSndHandle* handle, s32 musicID)
{
    return NNS_SndArcPlayerStartSeq(handle, musicID);
}

BOOL startSeqArc(NNSSndHandle* handle, s32 archive, s32 index)
{
    if (!ready)
        return true;
    return NNS_SndArcPlayerStartSeqArc(handle, archive, index);
}

void clearUnused()
{
    unk02139630 = 0;
}

void loadGroup(s32 group)
{
    loadGroup(group, true);
}

// A child without a game card only has the groups that came with the program.
void loadGroup(s32 group, bool unk)
{
    if (Wifi::isMultiBootChild()) {
        if (group < GROUP_MINIGAME_CHILD || group >= GROUP_CHILD_LAST)
            return;
        Net::assert(loadGroupInto(group, soundHeap));
        loadGroupArgument = unk;
        loadedGroup = group;
        return;
    }
    if (group == GROUP_STATIC) {
        loadGroupInto(group, soundHeap);
        staticLevel = NNS_SndHeapSaveState(soundHeap);
        loadGroupInto(GROUP_TITLE, soundHeap);
    } else if (group == GROUP_TITLE) {
        NNS_SndHeapLoadState(soundHeap, staticLevel);
        loadGroupInto(group, soundHeap);
    } else if (group == GROUP_MINIGAME) {
        NNS_SndHeapLoadState(soundHeap, staticLevel);
        loadGroupInto(group, soundHeap);
    } else if (loadedGroup != group) {
        NNS_SndHeapLoadState(soundHeap, staticLevel);
        loadGroupInto(group, soundHeap);
        groupLevel = NNS_SndHeapSaveState(soundHeap);
    }
    loadGroupArgument = unk;
    loadedGroup = group;
    unk02139630 = 0;
}

u32 runSFX(u32 soundID, s32 sfxID, s16 fadeFrames)
{
    return runSound(soundID, SFX_ARCHIVE, sfxID, fadeFrames);
}

u32 runSound(u32 soundID, s32 archive, s32 index, u32 parameters, s32 volume, s32 pitch, s32 pan, s16 fadeFrames)
{
    u32 id = runSound(soundID, archive, index, fadeFrames);
    Effect* effect = effectPlayer.getEffect(id);
    if (effect != NULL)
        setParameters(&effect->handle, parameters, volume, pitch, pan);
    return id;
}

u32 runSound(u32 soundID, s32 archive, s32 index, s16 fadeFrames)
{
    Effect* effect = effectPlayer.getEffect(soundID);
    if (effect != NULL) {
        effect->active = true;
        return effect->id;
    }
    return effectPlayer.startEffect(archive, index, fadeFrames);
}

void playSFX(s32 sfxID, u32 parameters, s32 volume, s32 pitch, s32 pan)
{
    playSound(SFX_ARCHIVE, sfxID, parameters, volume, pitch, pan);
}

s32 getPan(fx32 x)
{
    s32 pan = x * (PAN_RIGHT - PAN_LEFT) / FX32(256) + PAN_LEFT;
    if (pan < PAN_LEFT)
        return PAN_LEFT;
    if (pan > PAN_RIGHT)
        return PAN_RIGHT;
    return pan;
}

void playSFXAt(s32 sfxID, fx32 x, s32 volume)
{
    playSound(SFX_ARCHIVE, sfxID, SET_VOLUME | SET_PAN, volume, 0, getPan(x));
}

void playSFXAt(s32 sfxID, fx32 x)
{
    playSound(SFX_ARCHIVE, sfxID, SET_PAN, 0, 0, getPan(x));
}

void playGameSFX(u32 sfxID)
{
    playSound(SFX_ARCHIVE, sfxID);
}

void playSFX(u32 sfxID)
{
    playSound(SFX_ARCHIVE, sfxID);
}

void playSound(s32 archive, s32 index, u32 tracks, s32 pan)
{
    startSeqArc(&sfxHandle, archive, index);
    NNS_SndPlayerSetTrackPan(&sfxHandle, tracks, pan);
}

void playSound(s32 archive, s32 index, u32 parameters, s32 volume, s32 pitch, s32 pan)
{
    startSeqArc(&sfxHandle, archive, index);
    setParameters(&sfxHandle, parameters, volume, pitch, pan);
}

void playSound(s32 archive, s32 index)
{
    startSeqArc(&sfxHandle, archive, index);
}

void setParameters(NNSSndHandle* handle, u32 parameters, s32 volume, s32 pitch, s32 pan)
{
    if (parameters & SET_VOLUME)
        NNS_SndPlayerSetTrackVolume(handle, ALL_TRACKS, volume);
    if (parameters & SET_PITCH)
        NNS_SndPlayerSetTrackPitch(handle, ALL_TRACKS, pitch);
    if (parameters & SET_PAN)
        NNS_SndPlayerSetTrackPan(handle, ALL_TRACKS, pan - PAN_MIDDLE);
}

bool mixMusic(s32 secondMusicID, s32 volume, s32 secondMusicVolume, fx32 step, bool force)
{
    if (secondMusicVolume == 0) {
        if (!force) {
            if (secondMusic >= 0 && secondMusic != secondMusicID)
                return true;
            if (secondVolume == 0 && targetVolume == volume && musicVolume == volume << 12)
                return true;
        }
    } else if (secondMusic >= 0 && !force) {
        if (secondMusic != secondMusicID)
            return false;
    } else if (secondMusic != secondMusicID) {
        secondMusic = secondMusicID;
        startSequence(&secondHandle, secondMusicID);
    }
    targetVolume = volume;
    targetSecondVolume = secondMusicVolume;
    volumeStep = step;
    return musicVolume == volume << 12 && secondVolume == secondMusicVolume << 12;
}

bool fadeMusic(s32 volume, fx32 step)
{
    targetVolume = volume;
    volumeStep = step;
    return musicVolume == targetVolume << 12;
}

void updateMusicVolume()
{
    Math::stepFx<fx32>(musicVolume, targetVolume << 12, volumeStep);
    setVolume(&musicHandle, musicVolume >> 12, 0);
}

void stopGameSounds(s32 fadeFrames)
{
    NNS_SndPlayerStopSeqByPlayerNo(PLAYER_BGM_MAIN, fadeFrames);
    NNS_SndPlayerStopSeqByPlayerNo(PLAYER_BGM_SUB, fadeFrames);
    NNS_SndPlayerStopSeqByPlayerNo(PLAYER_SE_MINIGAME, fadeFrames);
    NNS_SndPlayerStopSeqByPlayerNo(PLAYER_SE_MG_PRIORITY, fadeFrames);
    NNS_SndPlayerStopSeqByPlayerNo(PLAYER_SE_MG_COIN, fadeFrames);
}

void undimMusic()
{
    if (savedVolume < 0)
        return;
    targetVolume = savedVolume;
    targetSecondVolume = savedSecondVolume;
    savedVolume = -1;
}

void dimMusic()
{
    if (savedVolume >= 0)
        return;
    savedVolume = targetVolume;
    savedSecondVolume = targetSecondVolume;
    targetVolume = DIMMED_VOLUME;
    targetSecondVolume = DIMMED_VOLUME;
    volumeStep = FX32(12.6);
}

void stopMusic(s32 fadeFrames)
{
    currentMusic = -1;
    NNS_SndPlayerStopSeq(&musicHandle, fadeFrames);
}

// The same music goes on if a second one was with it.
void playMusic(s32 musicID)
{
    musicLowered = false;
    unk02139644 = 0;
    if (musicID < 0) {
        NNS_SndPlayerStopSeq(&musicHandle, 0);
    } else {
        if (secondMusic < 0 || currentMusic < 0 || lastMusic != musicID)
            startSequence(&musicHandle, musicID);
        setVolume(&musicHandle, FULL_VOLUME, 0);
        NNS_SndPlayerStopSeq(&secondHandle, 0);
    }
    currentMusic = musicID;
    lastMusic = musicID;
    resetMusic();
}

void update()
{
    if (!ready)
        return;
    updateMusicVolume();
    if (secondMusic >= 0) {
        Math::stepFx<fx32>(secondVolume, targetSecondVolume << 12, volumeStep);
        setVolume(&secondHandle, secondVolume >> 12, 0);
        if (secondVolume == 0) {
            secondMusic = -1;
            NNS_SndPlayerStopSeq(&secondHandle, 0);
        }
    }
    effectPlayer.stopUnused();
    NNS_SndMain();
}

void init()
{
    NNS_SndInit();
    soundHeap = NNS_SndHeapCreate(Memory::allocate(HEAP_SIZE), HEAP_SIZE);
    if (!NNS_SndArcInitWithResult(&soundArc, "/mgvs_sound_data.sdat", soundHeap, false)) {
        if (Wifi::isMultiBootChild())
            OS_ExitThread();
    }
    NNS_SndArcPlayerSetup(soundHeap);
    Wifi::isMultiBootChild();
    NNS_SndHandleInit(&musicHandle);
    NNS_SndHandleInit(&secondHandle);
    NNS_SndHandleInit(&sfxHandle);
    effectPlayer.init();
    NNS_SndCaptureCreateThread(CAPTURE_THREAD_PRIORITY);
    NNS_SndCaptureStartOutputEffect(captureBuffer, CAPTURE_BUFFER_SIZE, NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL);
    outputEffect = NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL;
    ready = true;
}

void setup(bool multiBoot)
{
    init();
}

BOOL loadGroupInto(s32 group, NNSSndHeapHandle heap)
{
    return NNS_SndArcLoadGroup(group, heap);
}

void setVolume(NNSSndHandle* handle, s32 volume, s32 frames)
{
    if (muted) {
        volume = 0;
        frames = 0;
    }
    NNS_SndPlayerMoveVolume(handle, volume, frames);
}

}
}
