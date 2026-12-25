#include "Sound/SND.hpp"
#include "Entity/Scene.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Nitro/Gx.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

u16 SND::currentTempoRatio;
u16 SND::pendingSeqCount;
u32 SND::stopFlags;
u32 SND::unused0;
BOOL SND::useBossMusic;
s32 SND::currentSfxGroupID;
s32 SND::loadedSeqID;
s32 SND::requestedSeq;
s32 SND::seqHeapState;
s32 SND::bgmSeqID;
BOOL SND::bgmInactive;
BOOL SND::bgmResumeFlag;
s32 SND::bgmResumeTimer;
s32 SND::currentSeqID;
u32 SND::unused1;
s32 SND::lastReqSeqID;
BOOL SND::requestsPaused[2];
s32 SND::bgmVariables[4];
s32 SND::screenBoundsLeft;
s32 SND::screenBoundsRight;
s32 SND::screenBoundsTop;
s32 SND::screenBoundsBottom;

namespace SND {

#define SOUND_HEAP_SIZE 0xC0000
#define OUTPUT_EFFECT_BUFFER_SIZE 0x1000

#define STAGE_BGM_FADE_FRAMES 30            // when special music ends
#define STAGE_BGM_RESUME_FRAMES 60          // from there to the stage's music

extern u8 mbSoundArchiveFile[];             // a sound archive for downloaded games, inside the program

// All sequences of each of the archive's groups of sequences (SAR_), one after the other. sfxID at the first one.
#define SFX_1(seqArcNo, index) { seqArcNo, index },
#define SFX_2(seqArcNo, index) SFX_1(seqArcNo, index) SFX_1(seqArcNo, index + 1)
#define SFX_4(seqArcNo, index) SFX_2(seqArcNo, index) SFX_2(seqArcNo, index + 2)
#define SFX_8(seqArcNo, index) SFX_4(seqArcNo, index) SFX_4(seqArcNo, index + 4)
#define SFX_16(seqArcNo, index) SFX_8(seqArcNo, index) SFX_8(seqArcNo, index + 8)
#define SFX_32(seqArcNo, index) SFX_16(seqArcNo, index) SFX_16(seqArcNo, index + 16)

const SFXEntry soundEffectTable[451] = {
    SFX_16(0x00, 0) SFX_2(0x00, 16)                                 // 0x000: SAR_COURSE
    SFX_32(0x01, 0) SFX_2(0x01, 32)                                 // 0x012: SAR_MENU
    SFX_8(0x02, 0) SFX_2(0x02, 8)                                   // 0x034: SAR_KOOPAJR
    SFX_4(0x03, 0) SFX_2(0x03, 4)                                   // 0x03E: SAR_VOLCANO
    SFX_4(0x04, 0) SFX_2(0x04, 4) SFX_1(0x04, 6)                    // 0x044: SAR_MARIO_BASE
    SFX_8(0x05, 0) SFX_2(0x05, 8) SFX_1(0x05, 10)                   // 0x04B: SAR_VS
    SFX_8(0x06, 0)                                                  // 0x056: SAR_THUNDER
    SFX_8(0x07, 0)                                                  // 0x05E: SAR_HUGE_KURIBO
    SFX_2(0x08, 0)                                                  // 0x066: SAR_TORNADO
    SFX_2(0x09, 0)                                                  // 0x068: SAR_VS_COMMON_ENEMY_01
    SFX_4(0x0A, 0)                                                  // 0x06A: SAR_OBJ_TEKKYU
    SFX_8(0x0B, 0) SFX_4(0x0B, 8) SFX_2(0x0B, 12) SFX_1(0x0B, 14)   // 0x06E: SAR_ENEMY_BASE
    SFX_2(0x0C, 0)                                                  // 0x07D: SAR_ENEMY_01
    SFX_1(0x0D, 0)                                                  // 0x07F: SAR_ENEMY_02
    SFX_16(0x0E, 0) SFX_1(0x0E, 16)                                 // 0x080: SAR_ENEMY_03
    SFX_8(0x0F, 0) SFX_4(0x0F, 8)                                   // 0x091: SAR_ENEMY_04
    SFX_4(0x10, 0) SFX_1(0x10, 4)                                   // 0x09D: SAR_ENEMY_05
    SFX_8(0x11, 0) SFX_4(0x11, 8) SFX_1(0x11, 12)                   // 0x0A2: SAR_ENEMY_06
    SFX_4(0x12, 0)                                                  // 0x0AF: SAR_ENEMY_GOREM
    SFX_4(0x13, 0) SFX_2(0x13, 4) SFX_1(0x13, 6)                    // 0x0B3: SAR_ENEMY_GABON
    SFX_8(0x14, 0)                                                  // 0x0BA: SAR_BOSS_PAKKUN
    SFX_4(0x15, 0) SFX_1(0x15, 4)                                   // 0x0C2: SAR_SABAKU_BOSS
    SFX_8(0x16, 0) SFX_1(0x16, 8)                                   // 0x0C7: SAR_VS_COMMON_MARIO_BASE
    SFX_16(0x17, 0) SFX_4(0x17, 16)                                 // 0x0D0: SAR_OLD_KOOPA
    SFX_1(0x18, 0)                                                  // 0x0E4: SAR_VS_PREDOWNLOAD
    SFX_8(0x19, 0) SFX_4(0x19, 8)                                   // 0x0E5: SAR_VS_COMMON_MENU
    SFX_1(0x1A, 0)                                                  // 0x0F1: SAR_ENEMY_DOSSY
    SFX_2(0x1B, 0) SFX_1(0x1B, 2)                                   // 0x0F2: SAR_OBJ_FENCE
    SFX_32(0x1C, 0) SFX_1(0x1C, 32)                                 // 0x0F5: SAR_OPENING_DEMO
    SFX_32(0x1D, 0) SFX_8(0x1D, 32) SFX_2(0x1D, 40)                 // 0x116: SAR_PLAYER_BASE
    SFX_4(0x1E, 0) SFX_2(0x1E, 4) SFX_1(0x1E, 6)                    // 0x140: SAR_LUIGI_BASE
    SFX_32(0x1F, 0) SFX_16(0x1F, 32) SFX_8(0x1F, 48) SFX_1(0x1F, 56)// 0x147: SAR_VS_COMMON_PLAYER_BASE
    SFX_8(0x20, 0) SFX_1(0x20, 8)                                   // 0x180: SAR_VS_COMMON_LUIGI_BASE
    SFX_4(0x21, 0) SFX_2(0x21, 4) SFX_1(0x21, 6)                    // 0x189: SAR_ITEM_HOUSE
    SFX_8(0x22, 0) SFX_4(0x22, 8) SFX_1(0x22, 12)                   // 0x190: SAR_KOOPAJR_COMMON
    SFX_4(0x23, 0) SFX_1(0x23, 4)                                   // 0x19D: SAR_PIPE_CANNON
    SFX_2(0x24, 0) SFX_1(0x24, 2)                                   // 0x1A2: SAR_LAST_KOOPA_DOOR
    SFX_8(0x25, 0) SFX_1(0x25, 8)                                   // 0x1A5: SAR_LAST_KOOPA_DEMO
    SFX_8(0x26, 0) SFX_1(0x26, 8)                                   // 0x1AE: SAR_BOSS_COMMON
    SFX_8(0x27, 0)                                                  // 0x1B7: SAR_BOSS_CHOROPU
    SFX_2(0x28, 0) SFX_1(0x28, 2)                                   // 0x1BF: SAR_OBJ_CORK
    { 0, 0 }
};

// In silence no music is loaded.
static inline bool isMusicOff()
{
    return Internal::musicOverride == -2;
}

void loadCommonToadHouseMusic()
{
    Internal::resetHeap();
    useBossMusic = false;
    if (!isMusicOff()) {
        Internal::loadSeq(BGM_DOWN);
        Internal::loadSeq(BGM_MUTEKI);
        Internal::loadSeq(BGM_HUGE);
        Internal::loadSeq(BGM_FANFARE_KINO);
    }
    resetState();
}

void loadCommonStageMusic()
{
    Internal::resetHeap();
    useBossMusic = false;
    if (!isMusicOff()) {
        if (Stage::stageLayout->isBossBackground(Stage::stageBlocks.backgrounds->screenID) && Internal::createBossHeap())
            useBossMusic = true;
        if (!useBossMusic) {
            Internal::loadSeq(BGM_COURSE_CLEAR);
            Internal::loadSeq(BGM_GOAL_FANFARE2);
            Internal::loadSeq(BGM_DOWN);
            Internal::loadSeq(BGM_MUTEKI);
            Internal::loadSeq(BGM_HUGE);
            Internal::loadSeq(BGM_SWITCH);
            if (Game::vsMode)
                Internal::loadSeq(BGM_VS_LOSE_FANFARE);
        }
    }
    resetState();
}

void loadStageBGM()
{
    if (isMusicOff() || !bgmInactive)
        return;
    if (seqHeapState != 0)
        Internal::unload(seqHeapState);
    Internal::loadSeq(Entrance::getSpawnMusic(Game::localPlayerID));
    seqHeapState = 1;
    bgmInactive = false;
    currentSfxGroupID = SOUND_GROUP_COUNT;
}

void loadAllSoundEffects()
{
    Internal::resetHeap();
    Internal::loadSFXGroup(GROUP_ALL_SE);
    reset();
}

void loadStageSounds()
{
    if (!useBossMusic)
        loadStageBGM();
    s16 group = Stage::stageBlocks.header->soundGroup;
    if (group == 0)
        group = GROUP_M13;
    if (group >= SOUND_GROUP_COUNT)
        group = GROUP_MENU_SE;
    if (currentSfxGroupID != group) {
        Internal::unloadAll();
        Internal::loadSFXGroup(group);
        Internal::setPlayerVoiceCount(Game::getPlayerCount());
        currentSfxGroupID = group;
    }
    resetUnused();
}

void loadMenuSoundList(s32* seqIDs)
{
    Internal::resetHeap();
    if (seqIDs != NULL) {
        for (; *seqIDs != BGM_COUNT; seqIDs++)
            Internal::loadSeq(*seqIDs);
    }
    Internal::loadSFXGroup(GROUP_MENU_SE);
    reset();
}

void loadMenuSounds(s32 seqID)
{
    Internal::resetHeap();
    if (seqID != BGM_NONE)
        Internal::loadSeq(seqID);
    Internal::loadSFXGroup(GROUP_MENU_SE);
    reset();
}

void loadVSSoundEffects()
{
    Internal::loadSFXGroup(GROUP_VS_SE);
    Internal::setPlayerVoiceCount(2);
}

void loadSoundLists(s32* seqIDs, s32* groupIDs)
{
    Internal::resetHeap();
    if (seqIDs != NULL) {
        for (; *seqIDs != BGM_COUNT; seqIDs++)
            Internal::loadSeq(*seqIDs);
    }
    if (groupIDs != NULL) {
        for (; *groupIDs != SOUND_GROUP_COUNT; groupIDs++)
            Internal::loadSFXGroup(*groupIDs);
    }
    reset();
}

void loadSounds(s32 seqID, s32 groupID)
{
    Internal::resetHeap();
    if (seqID != BGM_COUNT)
        Internal::loadSeq(seqID);
    if (groupID != SOUND_GROUP_COUNT)
        Internal::loadSFXGroup(groupID);
    reset();
}

void loadSoundGroup(s32 groupID)
{
    Internal::resetHeap();
    Internal::loadSFXGroup(groupID);
    reset();
}

void stopSounds()
{
    stopBGM(0);
    Internal::stopAllSFXEmitters(0);
}

void setTempoRatio(u16 ratio)
{
    if (currentTempoRatio == ratio)
        return;
    currentTempoRatio = ratio;
    Internal::setTempoRatio(ratio);
}

void stopRequestedBGM(s32 seqID)
{
    if (currentSeqID == seqID) {
        requestedSeq = REQUEST_END;
        lastReqSeqID = seqID;
    }
}

void requestSpecialBGM(s32 seqID)
{
    requestedSeq = seqID;
}

bool isBGMStopped()
{
    return !Internal::isSeqPlaying();
}

void stopStageBGM(s32 frames)
{
    if (currentSeqID == STAGE_BGM)
        stopBGM(frames);
    bgmInactive = true;
}

void stopBGM(s32 frames)
{
    loadedSeqID = BGM_NONE;
    requestedSeq = REQUEST_NONE;
    currentSeqID = STAGE_BGM;
    Internal::stopSeq(frames);
}

bool playBGM(s32 seqID, bool restart)
{
    currentSeqID = STAGE_BGM;
    if (Scene::softResetting)
        return false;
    if (loadedSeqID == seqID && !restart)
        return false;
    bool started = false;
    if (seqID < BGM_COUNT) {
        loadedSeqID = seqID;
        started = Internal::startSeq(seqID);
        Internal::setTempoRatio(currentTempoRatio);
    } else {
        stopBGM(0);
    }
    return started;
}

void playStageBGM(s32 seqID)
{
    bgmSeqID = seqID & (NO_BGM - 1);
    if (seqID & NO_BGM)
        return;
    if (currentSeqID != STAGE_BGM)
        return;
    playBGM(seqID, false);
}

void updateScreenBoundaries()
{
    // Half a screen around the screen. The zoom is how much of the stage a pixel shows.
    fx32 zoom = Stage::cameraZoom[Game::localPlayerID];
    screenBoundsLeft = FX_Mul(zoom, -GX_LCD_WIDTH / 2);
    screenBoundsRight = FX_Mul(zoom, GX_LCD_WIDTH + GX_LCD_WIDTH / 2 - 1);
    screenBoundsTop = FX_Mul(zoom, -63);
    screenBoundsBottom = FX_Mul(zoom, GX_LCD_HEIGHT + 95);
}

#ifdef NSMB_PC
// How loud a sound is and which side it comes from goes by the DS's screen. Where x is on that, when the view is wider: what
// is in the view is on the screen, and what is beside the view is as far beside the screen.
static inline s32 PC_onScreen(s32 x)
{
    fx32 zoom = Stage::cameraZoom[Game::localPlayerID];
    s32 screen = FX_Mul(zoom, GX_LCD_WIDTH);
    s32 view = FX_Mul(zoom, PC_viewWidth()) >> 12;
    if (Scene::currentSceneID != SCENE_STAGE || x <= 0 || view <= screen)
        return x;
    return x < view ? x * screen / view : x - (view - screen);
}
#endif

bool playSFX(s32 seqArcNo, s32 seqArcIndex, const Vec3* pos, s32 arg, SFXMode mode)
{
    if (seqArcNo == SFX_NONE)
        return false;

    Internal::SFXParams params;
    if (pos != NULL) {
        if (pos->z == SFX_SCREEN_POSITION) {
            params.x = pos->x;
            params.y = pos->y;
        } else {
            fx32 cameraX = Stage::cameraX[Game::localPlayerID];
            if (Game::wrapX == -1) {
                params.x = (pos->x - cameraX) >> 12;
            } else {
                fx32 x = pos->x & Game::wrapX;
                if (cameraX > x)
                    x += Game::wrapX + 1;
                params.x = (x - cameraX) >> 12;
            }
            params.y = -(pos->y + Stage::cameraY[Game::localPlayerID]) >> 12;
#ifdef NSMB_PC
            params.x = PC_onScreen(params.x);
#endif
        }
        if (params.x < screenBoundsLeft || params.x > screenBoundsRight)
            return false;
        if (params.y < screenBoundsTop || params.y > screenBoundsBottom)
            return false;
        params.parameter = arg;
        Internal::playSFX(seqArcIndex, seqArcNo, &params, mode);
    } else if (arg != NO_ARGUMENT) {
        params.x = GX_LCD_WIDTH / 2;
        params.y = GX_LCD_HEIGHT / 2;
        params.parameter = arg;
        Internal::playSFX(seqArcIndex, seqArcNo, &params, mode);
    } else {
        Internal::playSFX(seqArcIndex, seqArcNo, NULL, mode);
    }
    return true;
}

void stopSFX(s32 sfxID)
{
    const SFXEntry& entry = soundEffectTable[sfxID];
    Internal::stopSFXEmitter(entry.seqArcIndex, entry.seqArcNo);
}

static inline bool playEntry(s32 sfxID, const Vec3* pos, s32 arg, SFXMode mode)
{
    const SFXEntry& entry = soundEffectTable[sfxID];
    return playSFX(entry.seqArcNo, entry.seqArcIndex, pos, arg, mode);
}

bool playSFXHold(s32 sfxID, const Vec3* pos)
{
    return playEntry(sfxID, pos, NO_ARGUMENT, Internal::Continuous);
}

bool playSFXUnique(s32 sfxID, const Vec3* pos, s32 arg)
{
    return playEntry(sfxID, pos, arg, Internal::Unique);
}

bool playSFXUnique(s32 sfxID, const Vec3* pos)
{
    return playEntry(sfxID, pos, NO_ARGUMENT, Internal::Unique);
}

bool playSFXContinuous(s32 sfxID, const Vec3* pos, s32 arg)
{
    return playEntry(sfxID, pos, arg, Internal::Continuous);
}

bool playSFXContinuous(s32 sfxID, const Vec3* pos)
{
    return playEntry(sfxID, pos, NO_ARGUMENT, Internal::Continuous);
}

bool playSFX(s32 sfxID, const Vec3* pos, s32 arg)
{
    return playEntry(sfxID, pos, arg, Internal::Retrigger);
}

bool playSFX(s32 sfxID, const Vec3* pos)
{
    return playEntry(sfxID, pos, NO_ARGUMENT, Internal::Retrigger);
}

// Special music is over: the stage's comes back a moment later, unless another switch still runs.
static inline void endSpecialBGM()
{
    if (currentSeqID != lastReqSeqID) {
        requestedSeq = currentSeqID;            // other special music plays by now, and goes on
        return;
    }
    if (lastReqSeqID == BGM_SWITCH) {
        if (pendingSeqCount != 0)
            pendingSeqCount--;
    } else {
        pendingSeqCount = 0;
    }
    if (pendingSeqCount != 0) {
        requestedSeq = lastReqSeqID;
    } else {
        stopBGM(STAGE_BGM_FADE_FRAMES);
        bgmResumeTimer = STAGE_BGM_RESUME_FRAMES;
    }
}

static inline void handleRequests()
{
    if (requestedSeq == REQUEST_NONE && bgmResumeTimer != 0 && bgmResumeFlag) {
        bgmResumeTimer--;
        if (bgmResumeTimer == 0)
            requestedSeq = REQUEST_RESUME;
    }
    if (requestedSeq == REQUEST_NONE)
        return;
    if (requestedSeq == currentSeqID && requestedSeq != BGM_SWITCH)
        return;

    bgmResumeTimer = 0;
    switch (requestedSeq) {
    case REQUEST_END:
        endSpecialBGM();
        break;
    case REQUEST_RESUME:
        playBGM(bgmSeqID, false);
        requestedSeq = STAGE_BGM;
        break;
    case BGM_SWITCH:
        pendingSeqCount++;
        playBGM(requestedSeq, true);
        break;
    default:
        pendingSeqCount = 0;
        playBGM(requestedSeq, false);
        break;
    }
    currentSeqID = requestedSeq;
    requestedSeq = REQUEST_NONE;
}

void loop()
{
    if (stopFlags & STOP_SOUND)
        return;
    if (!requestsPaused[Game::localPlayerID] && !(stopFlags & STOP_REQUESTS))
        handleRequests();
    Internal::updateSound();
    Internal::updateMusicEvents(bgmVariables);
    updateScreenBoundaries();
}

void useDefaultArchive()
{
    Internal::switchArchive(0);
}

void initializeMB()
{
    Internal::initializeMB(mbSoundArchiveFile);
}

void initialize()
{
    Internal::createHeap(Memory::allocate(SOUND_HEAP_SIZE), SOUND_HEAP_SIZE);
    Internal::startOutputEffect(Memory::allocate(OUTPUT_EFFECT_BUFFER_SIZE, 0x20), OUTPUT_EFFECT_BUFFER_SIZE);
    Internal::initialize();
    reset();
}

void resetUnused()
{
    unused0 = 0;
}

void resetState()
{
    unused1 = 0;
    bgmSeqID = BGM_NONE;
    currentTempoRatio = TEMPO_NORMAL;
    seqHeapState = 0;
    bgmInactive = true;
    loadedSeqID = BGM_NONE;
    for (s32 i = 0; i < 4; i++)
        bgmVariables[i] = 0;
    lastReqSeqID = REQUEST_NONE;
    requestedSeq = REQUEST_NONE;
    currentSeqID = STAGE_BGM;
    bgmResumeTimer = 0;
    for (s32 i = 0; i < 2; i++)
        requestsPaused[i] = false;
    pendingSeqCount = 0;
    bgmResumeFlag = true;
}

void reset()
{
    resetState();
    resetUnused();
    Internal::setPlayerVoiceCount(1);
    currentSfxGroupID = SOUND_GROUP_COUNT;
}

}
