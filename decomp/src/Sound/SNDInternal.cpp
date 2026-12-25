#include "Sound/SNDInternal.hpp"
#include "Nitro/Mi.hpp"

s32 SND::Internal::musicOverride;
s32 SND::Internal::currentSfxGroupID;
BOOL SND::Internal::ignoreSeq;
BOOL SND::Internal::heapCreated;
BOOL SND::Internal::initializedMB;
s32 SND::Internal::lastContinuousPan;
NNSSndArc* SND::Internal::lastSoundArchive;
s32 SND::Internal::unused0;
NNSSndHeapHandle SND::Internal::soundHeap;
BOOL SND::Internal::initialized;
BOOL SND::Internal::world8AllTracks;
BOOL SND::Internal::useLuigiSounds;
NNSSndCaptureOutputEffectType SND::Internal::outputEffect;
s32 SND::Internal::scheduledSeqTimer;
s32 SND::Internal::currentHeapState;
s32 SND::Internal::initialHeapState;
s32 SND::Internal::currentSeqID;
s32 SND::Internal::sfxVolume;
BOOL SND::Internal::sleepEnded;
BOOL SND::Internal::sleepStarted;
BOOL SND::Internal::sleepFade;
BOOL SND::Internal::hurryUpFade;
BOOL SND::Internal::hurryUpTempo;
s32 SND::Internal::seqVolume;
s32 SND::Internal::currentSeqPlayerID;
s32 SND::Internal::currentSfxEmitterID;
s16 SND::Internal::seqPlayerVariables[4];
SND::Internal::SeqPlayer SND::Internal::seqPlayerPool[2];
NNSSndArc SND::Internal::soundArchive;
NNSSndArc SND::Internal::mbSoundArchive;
SND::Internal::SFXEmitter SND::Internal::sfxEmitterPool[16];

namespace SND {
namespace Internal {

// Some sound effects are treated specially: their numbers in the archive, with its names.
#define SOUND(seqArcNo, index) ((seqArcNo) << 8 | (index))

enum Sound {
    SE_PLY_TARZAN_ROPE = SOUND(0x00, 0x03),
    SE_AMB_EARTHQUAKE = SOUND(0x01, 0x16),
    SE_SYS_COURSE_IN = SOUND(0x01, 0x1A),
    SE_EMY_PIPO_BOUND = SOUND(0x06, 0x02),
    SE_AMB_TORNADO = SOUND(0x08, 0x01),
    SE_PLY_BURN_DOWN = SOUND(0x0E, 0x00),
    SE_OBJ_BURNER_LEVEL = SOUND(0x0E, 0x07),
    SE_VOC_BIRI = SOUND(0x0E, 0x0F),
    SE_VOC_BAKU_EATEN = SOUND(0x0F, 0x08),
    SE_AMB_DOKAN_AWA = SOUND(0x0F, 0x0A),
    SE_AMB_WATER_TORNADO = SOUND(0x0F, 0x0B),
    SE_VOC_MA_BURIED_IN_SNOW = SOUND(0x13, 0x05),
    SE_EMY_OLKP_FIRE = SOUND(0x17, 0x0F),
    SE_SYS_SLEEP_IN = SOUND(0x19, 0x0A),
    SE_SYS_SLEEP_OUT = SOUND(0x19, 0x0B),
    SE_VOC_OPDM_UN_01 = SOUND(0x1C, 0x01),
    SE_VOC_OPDM_UN_02 = SOUND(0x1C, 0x03),
    SE_VOC_OPDM_AWAWA_01 = SOUND(0x1C, 0x05),
    SE_VOC_OPDM_AWAWA_02 = SOUND(0x1C, 0x07),
    SE_PLY_GLIDING = SOUND(0x1D, 0x06),
    SE_OBJ_GET_RED_COIN = SOUND(0x1D, 0x13),
    SE_OBJ_BLOCK_EXTEND = SOUND(0x1D, 0x1C),
    SE_SYS_HURRY_UP = SOUND(0x1D, 0x28),
    SE_PLY_FOOTNOTE_F = SOUND(0x1F, 0x0E),
    SE_PLY_FOOTNOTE_SD = SOUND(0x1F, 0x0F),
    SE_PLY_FOOTNOTE_SN = SOUND(0x1F, 0x10),
    SE_PLY_KOURA_SLIDE = SOUND(0x1F, 0x1B),
    SE_VOC_JRDM_UN_02 = SOUND(0x22, 0x07),
    SE_VOC_M_HOEE = SOUND(0x25, 0x06),
    SE_EMY_ELCJ_DOWN_2 = SOUND(0x26, 0x02)
};

enum { SAR_MENU = 0x01, SE_AMB_SEA_WAVE = 0x17, SE_AMB_SABAKU_WIND = 0x18, SE_AMB_YOUGAN = 0x19 };

enum Player {                       // of the archive
    PLAYER_OF_BGM = 0,
    PLAYER_PLAYER = 6,
    PLAYER_PLAYER_2 = 7,
    PLAYER_PLAYER_3 = 24
};

#define VOLUME_MAX 127
#define ALL_TRACKS 0xFFFF
#define WORLD8_LAVA_TRACKS 0x102
#define NO_PAN -0x100
#define BOSS_HEAP_SIZE 0x1D8A8
#define CAPTURE_THREAD_PRIORITY 3
#define CHANGE_FRAMES 30            // music fades out before the next one starts

const char soundArchivePath[] = "/sound_data.sdat";
const char* soundArchivePaths[1] = { soundArchivePath };
s32 subTempoRatio = TEMPO_NORMAL;
s32 mainTempoRatio = TEMPO_NORMAL;

static inline bool isSound(s32 seqArcNo, s32 index, Sound sound)
{
    return seqArcNo == sound >> 8 && index == (sound & 0xFF);
}

static inline NNSSndHandle* currentSeqHandle()
{
    return &seqPlayerPool[currentSeqPlayerID].handle;
}

static inline void setWorld8Tracks(NNSSndHandle* handle, bool all)
{
    if (all)
        NNS_SndPlayerSetTrackMute(handle, ALL_TRACKS, false);
    else
        NNS_SndPlayerSetTrackMute(handle, WORLD8_LAVA_TRACKS, true);
}

void setWorld8AllTracks(bool all)
{
    world8AllTracks = all;
    if (currentSeqID == BGM_WORLD8)
        setWorld8Tracks(currentSeqHandle(), all);
}

BOOL createBossHeap()
{
    if (soundHeap == NULL)
        return false;
    BOOL done = NNS_SndPlayerCreateHeap(PLAYER_OF_BGM, soundHeap, BOSS_HEAP_SIZE);
    if (done)
        currentHeapState = NNS_SndHeapSaveState(soundHeap);
    return done;
}

void switchArchive(u32 id)
{
    switch (id) {
    case 0:
        lastSoundArchive = NNS_SndArcSetCurrent(&soundArchive);
        initializedMB = true;
        break;
    case 1:
        lastSoundArchive = NNS_SndArcSetCurrent(&mbSoundArchive);
        break;
    }
}

void setLuigiSounds(BOOL enabled)
{
    useLuigiSounds = enabled;
}

void setPlayerVoiceCount(u32 playerCount)
{
    if (playerCount == 2) {
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER, 2);
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER_2, 2);
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER_3, 2);
    } else {
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER, 1);
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER_2, 1);
        NNS_SndPlayerSetPlayableSeqCount(PLAYER_PLAYER_3, 1);
    }
}

void updateMusicEvents(s32 events[4])
{
    if (!isSeqPlaying())
        return;
    if (currentSeqID == BGM_SAMPLE || currentSeqID == BGM_WORLD1 || currentSeqID == BGM_WORLD2
        || currentSeqID == BGM_WORLD3 || currentSeqID == BGM_WORLD4 || currentSeqID == BGM_WORLD5
        || currentSeqID == BGM_WORLD7 || currentSeqID == BGM_WORLD8 || currentSeqID == BGM_SABAKU
        || currentSeqID == BGM_WATER3 || currentSeqID == BGM_CHIKA || currentSeqID == BGM_KAZAN_SOTO
        || currentSeqID == BGM_SANBASHI || currentSeqID == BGM_ATHLETIC || currentSeqID == BGM_CHIJOU_CONT) {
        for (s32 i = 0; i < 4; i++)
            events[i] = seqPlayerVariables[i];
    } else {
        for (s32 i = 0; i < 4; i++)         // the same
            events[i] = seqPlayerVariables[i];
    }
}

bool inRange(s32 value, s32 min, s32 max)
{
    return value >= min && value < max;
}

s32 abs(s32 value)
{
    return value < 0 ? -value : value;
}

s32 clamp(s32 value, s32 min, s32 max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

s32 wrap(s32 value, s32 min, s32 max)
{
    s32 range = max - min;
    if (range < 0) {
        s32 low = max;
        max = min;
        min = low;
        range = max - min;
    }
    if (value < min)
        return value + range;
    if (value >= max)
        return value - range;
    return value;
}

void setOutputEffect(NNSSndCaptureOutputEffectType effect)
{
    NNS_SndCaptureChangeOutputEffect(effect);
    outputEffect = effect;
}

void fadeSeqVolume(s32 targetVolume, s32 frames)
{
    seqVolume = targetVolume;
    if (isSeqPlaying())
        NNS_SndPlayerMoveVolume(currentSeqHandle(), seqVolume, frames);
}

void stopAllSFXEmitters(s32 frames)
{
    if (!initialized && !initializedMB)
        return;
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        SFXEmitter& emitter = sfxEmitterPool[i];
        NNS_SndPlayerStopSeq(&emitter.handle, frames);
        emitter.seqArcIndex = -1;
        emitter.seqArcNo = -1;
    }
}

void stopSFXEmitter(s32 seqArcIndex, s32 seqArcNo)
{
    if (!initialized && !initializedMB)
        return;
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        SFXEmitter& emitter = sfxEmitterPool[i];
        if (seqArcIndex == emitter.seqArcIndex && seqArcNo == emitter.seqArcNo && emitter.handle.player != NULL) {
            NNS_SndPlayerStopSeqBySeqArcIdx(emitter.seqArcNo, emitter.seqArcIndex, 0);
            emitter.seqArcIndex = -1;
            emitter.seqArcNo = -1;
        }
    }
}

// Mario's sounds with one for Luigi right after them.
static inline bool hasLuigiSound(s32 seqArcNo, s32 index)
{
    return isSound(seqArcNo, index, SE_SYS_COURSE_IN) || isSound(seqArcNo, index, SE_VOC_OPDM_UN_01)
        || isSound(seqArcNo, index, SE_VOC_OPDM_UN_02) || isSound(seqArcNo, index, SE_VOC_OPDM_AWAWA_01)
        || isSound(seqArcNo, index, SE_VOC_OPDM_AWAWA_02) || isSound(seqArcNo, index, SE_PLY_BURN_DOWN)
        || isSound(seqArcNo, index, SE_VOC_BIRI) || isSound(seqArcNo, index, SE_VOC_MA_BURIED_IN_SNOW)
        || isSound(seqArcNo, index, SE_VOC_JRDM_UN_02) || isSound(seqArcNo, index, SE_VOC_M_HOEE)
        || isSound(seqArcNo, index, SE_VOC_BAKU_EATEN);
}

// Sounds that several objects make at the same time, one emitter for those close together.
static inline bool playsInSeveralPlaces(s32 seqArcNo, s32 index)
{
    return isSound(seqArcNo, index, SE_AMB_TORNADO) || isSound(seqArcNo, index, SE_OBJ_BURNER_LEVEL)
        || isSound(seqArcNo, index, SE_AMB_DOKAN_AWA) || isSound(seqArcNo, index, SE_AMB_WATER_TORNADO)
        || isSound(seqArcNo, index, SE_EMY_OLKP_FIRE);
}

static inline bool takesVolume(s32 seqArcNo, s32 index)
{
    return isSound(seqArcNo, index, SE_PLY_TARZAN_ROPE) || isSound(seqArcNo, index, SE_AMB_EARTHQUAKE)
        || isSound(seqArcNo, index, SE_EMY_PIPO_BOUND) || isSound(seqArcNo, index, SE_EMY_ELCJ_DOWN_2)
        || isSound(seqArcNo, index, SE_PLY_FOOTNOTE_F) || isSound(seqArcNo, index, SE_PLY_FOOTNOTE_SD)
        || isSound(seqArcNo, index, SE_PLY_FOOTNOTE_SN) || isSound(seqArcNo, index, SE_PLY_KOURA_SLIDE)
        || isSound(seqArcNo, index, SE_PLY_GLIDING);
}

bool startSFXEmitter(s32 seqArcIndex, s32 seqArcNo, SFXParams* params, SFXMode mode)
{
    if (!initialized && !initializedMB)
        return false;
    if (useLuigiSounds && hasLuigiSound(seqArcNo, seqArcIndex))
        seqArcIndex++;
    SFXEmitter* emitter = findActiveSFXEmitter(seqArcNo, seqArcIndex);
    bool playsOn = false;
    if (mode == Unique) {
        emitter = findFreeSFXEmitter(emitter == NULL);
    } else if (mode == Retrigger) {
        if (emitter == NULL)
            emitter = findFreeSFXEmitter(true);
    } else if (emitter == NULL) {
        emitter = findFreeSFXEmitter(true);
    } else if (playsInSeveralPlaces(seqArcNo, seqArcIndex)) {
        s32 pan = abs(params->x - 128);
        if (abs(pan - abs(lastContinuousPan)) <= 256)
            playsOn = true;
        else
            emitter = findFreeSFXEmitter(true);
        lastContinuousPan = params->x - 128;
    } else {
        playsOn = true;
    }
    if (emitter == NULL)
        return false;

    if (!playsOn) {
        NNS_SndPlayerStopSeq(&emitter->handle, 0);
        if (isSound(seqArcNo, seqArcIndex, SE_OBJ_BLOCK_EXTEND)) {
            if (params->parameter < 0)
                params->parameter = 0;
            if (params->parameter > 2)
                params->parameter = 0;
            NNS_SndPlayerWriteGlobalVariable(0, params->parameter);
        }
        if (isSound(seqArcNo, seqArcIndex, SE_OBJ_GET_RED_COIN)) {      // the first to the eighth one
            if (params->parameter - 1 < 0)
                params->parameter = 0;
            if (params->parameter - 1 > 8)
                params->parameter = 7;
            NNS_SndPlayerWriteGlobalVariable(1, params->parameter - 1);
        }
        NNS_SndArcPlayerStartSeqArc(&emitter->handle, seqArcNo, seqArcIndex);
        if (isSound(seqArcNo, seqArcIndex, SE_SYS_HURRY_UP)) {
            fadeSeqVolume(0, 1);
            hurryUpFade = true;
        }
        if (isSound(seqArcNo, seqArcIndex, SE_SYS_SLEEP_IN)) {
            fadeSeqVolume(0, 1);
            sleepFade = true;
            sleepStarted = true;
            sleepEnded = false;
        }
        if (isSound(seqArcNo, seqArcIndex, SE_SYS_SLEEP_OUT)) {
            fadeSeqVolume(0, 0);
            sleepEnded = true;
        }
        emitter->seqArcIndex = seqArcIndex;
        emitter->seqArcNo = seqArcNo;
        emitter->continuous = mode == Continuous;
    }
    emitter->requested = true;

    s32 volume = sfxVolume;
    s32 range = 64;
    if (params != NULL) {
        if (inRange(params->x, 0, 256))
            range /= 2;
        s32 offset = params->x - 128;
        NNS_SndPlayerSetTrackPan(&emitter->handle, ALL_TRACKS, clamp(offset * range / 128, -range, range));
        volume = clamp(volume * 2 - abs(offset), 0, VOLUME_MAX);
        if (takesVolume(seqArcNo, seqArcIndex))
            volume = volume * params->parameter / VOLUME_MAX;
        NNS_SndPlayerSetVolume(&emitter->handle, volume);
    }
    return true;
}

bool playSFX(s32 seqArcIndex, s32 seqArcNo, SFXParams* params, SFXMode mode)
{
    return startSFXEmitter(seqArcIndex, seqArcNo, params, mode);
}

SFXEmitter* findActiveSFXEmitter(s32 seqArcNo, s32 seqArcIndex)
{
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        SFXEmitter& emitter = sfxEmitterPool[i];
        if (seqArcNo == emitter.seqArcNo && seqArcIndex == emitter.seqArcIndex && emitter.handle.player != NULL)
            return &sfxEmitterPool[i];
    }
    return NULL;
}

SFXEmitter* findFreeSFXEmitter(bool recycleLast)
{
    currentSfxEmitterID = wrap(currentSfxEmitterID + 1, 0, EMITTER_COUNT);
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        s32 id = wrap(currentSfxEmitterID + i, 0, EMITTER_COUNT);
        if (sfxEmitterPool[id].handle.player == NULL) {
            currentSfxEmitterID = id;
            return &sfxEmitterPool[id];
        }
    }
    return recycleLast ? &sfxEmitterPool[currentSfxEmitterID] : NULL;
}

bool isSeqPlaying()
{
    return seqPlayerPool[currentSeqPlayerID].handle.player != NULL;
}

void stopSeq(s32 frames)
{
    seqPlayerPool[currentSeqPlayerID].paused = false;
    seqPlayerPool[currentSeqPlayerID].started = false;
    if (isSeqPlaying())
        NNS_SndPlayerStopSeq(currentSeqHandle(), frames);
}

void pauseSeq(bool paused)
{
    if (!isSeqPlaying())
        return;
    NNS_SndPlayerPause(currentSeqHandle(), paused);
    seqPlayerPool[currentSeqPlayerID].paused = paused;
    NNS_SndPlayerPauseAll(paused);
}

bool setTempoRatio(NNSSndHandle* handle, s32 ratio)
{
    if (handle == NULL || handle->player == NULL)
        return false;
    NNS_SndPlayerSetTempoRatio(handle, ratio);
    if (ratio == TEMPO_NORMAL)
        hurryUpTempo = false;
    if (ratio == TEMPO_HURRY_UP)
        hurryUpTempo = true;
    return true;
}

bool setTempoRatio(s32 ratio)
{
    SeqPlayer* player = &seqPlayerPool[1];
    if (player->handle.player != NULL) {
        subTempoRatio = ratio;
    } else {
        if (!isSeqPlaying())
            return false;
        if (currentSeqID == BGM_KUPPACLEAR_DEMO)
            return false;
        mainTempoRatio = ratio;
        player = &seqPlayerPool[currentSeqPlayerID];
    }
    return setTempoRatio(&player->handle, ratio);
}

// The music before doesn't fade out for these.
static inline bool startsAtOnce(s32 id)
{
    return id == BGM_COURSE_CLEAR || id == BGM_GOAL_FANFARE2 || id == BGM_DOWN || id == BGM_GAMEOVER
        || id == BGM_BOSS_CLEAR || id == BGM_FINAL_CLEAR || id == BGM_KUPPACLEAR_DEMO || id == BGM_VS_WIN
        || id == BGM_VS_LOSE || id == BGM_ENDING || id == BGM_VS_LOSE_FANFARE;
}

// With one player to choose from, always the same.
static inline s32 nextSeqPlayer()
{
    return wrap(currentSeqPlayerID + 1, 0, 1);
}

bool startSeq(s32 id)
{
    if (!initialized)
        return false;
    if (ignoreSeq)
        return true;
    s32 playerID = currentSeqPlayerID;
    if (!(currentSeqID == id && isSeqPlaying()) && id != BGM_MUTEKI && id != BGM_SWITCH && id != BGM_HUGE) {
        playerID = nextSeqPlayer();
        NNS_SndPlayerStopSeq(&seqPlayerPool[playerID].handle, CHANGE_FRAMES);
        if (currentSeqID == BGM_NONE || startsAtOnce(id)) {
            NNS_SndArcPlayerStartSeq(&seqPlayerPool[playerID].handle, id);
            hurryUpTempo = false;
            scheduledSeqTimer = -1;
        } else {
            scheduledSeqTimer = CHANGE_FRAMES;
        }
        seqPlayerPool[playerID].started = true;
    } else if (id == BGM_MUTEKI || id == BGM_HUGE || id == BGM_SWITCH) {
        playerID = nextSeqPlayer();
        NNS_SndPlayerStopSeq(&seqPlayerPool[playerID].handle, 1);
        NNS_SndArcPlayerStartSeq(&seqPlayerPool[playerID].handle, id);
        hurryUpTempo = false;
        seqPlayerPool[playerID].started = true;
        scheduledSeqTimer = -1;
    } else if (isSeqPlaying() && seqPlayerPool[playerID].paused) {
        NNS_SndPlayerPause(&seqPlayerPool[playerID].handle, false);
    }
    seqPlayerPool[playerID].paused = false;
    if (sleepFade)
        fadeSeqVolume(0, 0);
    currentSeqPlayerID = playerID;
    currentSeqID = id;
    if (id == BGM_WORLD8)
        setWorld8Tracks(&seqPlayerPool[playerID].handle, world8AllTracks);
    for (s32 i = 0; i < 4; i++)
        seqPlayerVariables[i] = -1;
    return true;
}

bool resumeSeq(s32 framesMain, s32 framesSecondary)
{
    if (!initialized)
        return false;
    if (isSeqPlaying()) {
        NNS_SndPlayerPause(currentSeqHandle(), false);
        seqPlayerPool[currentSeqPlayerID].paused = false;
        NNS_SndPlayerMoveVolume(currentSeqHandle(), seqVolume, framesMain);
    }
    NNS_SndPlayerStopSeq(&seqPlayerPool[1].handle, framesSecondary);
    seqPlayerPool[1].started = false;
    return true;
}

static inline bool isSoundPlaying(Sound sound)
{
    return findActiveSFXEmitter(sound >> 8, sound & 0xFF) != NULL;
}

void updateSound()
{
    if (!heapCreated)
        return;
    if (scheduledSeqTimer > 0) {
        scheduledSeqTimer--;
    } else if (scheduledSeqTimer == 0) {
        NNS_SndArcPlayerStartSeq(currentSeqHandle(), currentSeqID);
        if (hurryUpTempo)
            setTempoRatio(TEMPO_HURRY_UP);
        scheduledSeqTimer = -1;
    }
    if (!isSeqPlaying()) {
        scheduledSeqTimer = -1;
        currentSeqID = BGM_NONE;
        hurryUpTempo = false;
        mainTempoRatio = TEMPO_NORMAL;
    } else if (hurryUpTempo && mainTempoRatio != TEMPO_HURRY_UP) {
        setTempoRatio(TEMPO_HURRY_UP);
    }

    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        SFXEmitter& emitter = sfxEmitterPool[i];
        if (emitter.handle.player == NULL)
            continue;
        if (emitter.requested) {
            emitter.requested = false;
        } else if (emitter.continuous) {
            NNS_SndPlayerStopSeq(&emitter.handle, 0);
            emitter.seqArcIndex = -1;
            emitter.seqArcNo = -1;
            lastContinuousPan = NO_PAN;
        }
    }

    if (hurryUpFade && !isSoundPlaying(SE_SYS_HURRY_UP)) {
        fadeSeqVolume(VOLUME_MAX, CHANGE_FRAMES);
        hurryUpFade = false;
    }
    if (sleepStarted) {
        if (!isSoundPlaying(SE_SYS_SLEEP_OUT))
            sleepStarted = false;
    } else if (sleepEnded && !isSoundPlaying(SE_SYS_SLEEP_OUT)) {
        fadeSeqVolume(VOLUME_MAX, CHANGE_FRAMES);
        sleepFade = false;
        sleepEnded = false;
    }

    // The sounds that belong to the music of three world maps: wind, waves and lava.
    if (isSeqPlaying() && currentSeqID == BGM_WORLD2 && !sleepFade)
        playSFX(SE_AMB_SABAKU_WIND, SAR_MENU, NULL, Continuous);
    if (isSeqPlaying() && currentSeqID == BGM_WORLD3 && !sleepFade)
        playSFX(SE_AMB_SEA_WAVE, SAR_MENU, NULL, Continuous);
    if (isSeqPlaying() && currentSeqID == BGM_WORLD8 && world8AllTracks && !sleepFade)
        playSFX(SE_AMB_YOUGAN, SAR_MENU, NULL, Continuous);

    // The music sets a variable where something is to happen; it is cleared again in the next frame.
    if (isSeqPlaying()) {
        for (s32 i = 0; i < 4; i++) {
            if (seqPlayerVariables[i] == -1 || seqPlayerVariables[i] == 0) {
                NNS_SndPlayerReadVariable(currentSeqHandle(), i, &seqPlayerVariables[i]);
            } else {
                seqPlayerVariables[i] = 0;
                NNS_SndPlayerWriteVariable(currentSeqHandle(), i, seqPlayerVariables[i]);
            }
        }
    }
    NNS_SndMain();
}

BOOL loadGroup(s32 id)
{
    if (id != GROUP_MENU_SE && id != GROUP_VS_SE && id != GROUP_VS_PREDOWNLOAD && id != GROUP_TITLE_SE
        && id != GROUP_ENDING && id != GROUP_MARIO_VOICE && id != GROUP_LUIGI_VOICE
        && id != GROUP_VS_COMMON_MARIO_VOICE && id != GROUP_VS_COMMON_LUIGI_VOICE) {
        if (useLuigiSounds) {
            NNS_SndArcLoadGroup(GROUP_VS_COMMON_LUIGI_VOICE, soundHeap);
            if (id != GROUP_N38_02 && id != GROUP_N38_03 && id != GROUP_Q22_01)
                NNS_SndArcLoadGroup(GROUP_LUIGI_VOICE, soundHeap);
        } else {
            NNS_SndArcLoadGroup(GROUP_VS_COMMON_MARIO_VOICE, soundHeap);
            if (id != GROUP_N38_02 && id != GROUP_N38_03 && id != GROUP_Q22_01)
                NNS_SndArcLoadGroup(GROUP_MARIO_VOICE, soundHeap);
        }
    }
    return NNS_SndArcLoadGroup(id, soundHeap);
}

BOOL loadSFXGroup(s32 id)
{
    if (!initialized)
        return false;
    if (id == currentSfxGroupID)
        return true;
    BOOL done = true;
    if (soundHeap != NULL)
        done = loadGroup(id);
    if (done)
        currentSfxGroupID = id;
    return done;
}

static inline void loadCurrentHeapState()
{
    if (currentHeapState < 1) {
        NNS_SndHeapLoadState(soundHeap, initialHeapState);
        currentHeapState = initialHeapState;
    } else {
        NNS_SndHeapLoadState(soundHeap, currentHeapState);
    }
}

void unloadAll()
{
    if (soundHeap != NULL)
        loadCurrentHeapState();
    currentSfxGroupID = -1;
}

void unload(u32 count)
{
    if (soundHeap != NULL) {
        currentHeapState -= count;
        loadCurrentHeapState();
    }
    currentSfxGroupID = -1;
}

void resetHeap()
{
    if (soundHeap != NULL)
        NNS_SndHeapLoadState(soundHeap, initialHeapState);
    currentHeapState = initialHeapState;
    currentSfxGroupID = -1;
}

static inline void initHandle(SeqPlayer& player)
{
    MI_CpuClear32(&player, sizeof(player));
    NNS_SndHandleInit(&player.handle);
}

static inline void initHandles()
{
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        MI_CpuClear32(&sfxEmitterPool[i], sizeof(SFXEmitter));
        NNS_SndHandleInit(&sfxEmitterPool[i].handle);
    }
}

void initArchive()
{
    if (initialized)
        return;
    currentSfxGroupID = -1;
    currentSeqID = BGM_NONE;
    unused0 = -1;
    scheduledSeqTimer = -1;
    sfxVolume = VOLUME_MAX;
    seqVolume = VOLUME_MAX;
    hurryUpTempo = false;
    currentSfxEmitterID = 0;
    currentSeqPlayerID = 0;
    sleepStarted = false;
    lastContinuousPan = NO_PAN;
    mainTempoRatio = TEMPO_NORMAL;
    subTempoRatio = TEMPO_NORMAL;
    hurryUpFade = false;
    sleepFade = false;
    sleepEnded = false;
    useLuigiSounds = false;
    world8AllTracks = false;
    NNS_SndArcInit(&soundArchive, soundArchivePaths[0], soundHeap, true);
    NNS_SndArcPlayerSetup(soundHeap);
    if (initializedMB)
        lastSoundArchive = NNS_SndArcSetCurrent(&mbSoundArchive);
    if (soundHeap != NULL)
        NNS_SndArcLoadGroup(GROUP_REGI_SE, soundHeap);
    initialHeapState = NNS_SndHeapSaveState(soundHeap);
    initHandle(seqPlayerPool[0]);
    initHandle(seqPlayerPool[1]);
    if (!initializedMB)
        initHandles();
    initialized = true;
}

BOOL loadSeq(s32 seqID)
{
    if (soundHeap == NULL)
        return false;
    BOOL done = NNS_SndArcLoadSeq(seqID, soundHeap);
    if (done)
        currentHeapState = NNS_SndHeapSaveState(soundHeap);
    return done;
}

BOOL startOutputEffect(void* buffer, u32 size)
{
    NNS_SndCaptureCreateThread(CAPTURE_THREAD_PRIORITY);
    return NNS_SndCaptureStartOutputEffect(buffer, size, NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND);
}

void initializeMB(void* archive)
{
    if (initializedMB)
        return;
    currentSfxGroupID = -1;
    currentSfxEmitterID = 0;
    sfxVolume = VOLUME_MAX;
    NNS_SndInit();
    NNS_SndArcInitOnMemory(&mbSoundArchive, archive);
    NNS_SndArcPlayerSetup(NULL);
    initHandles();
    heapCreated = true;
    initializedMB = true;
}

void initialize()
{
    initArchive();
}

void createHeap(void* start, u32 size)
{
    NNS_SndInit();
    soundHeap = NNS_SndHeapCreate(start, size);
    heapCreated = true;
}

}
}
