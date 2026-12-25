#pragma once

#include "Math/Vec.hpp"
#include "Sound/SNDInternal.hpp"

// What the game calls for its music and sounds.
//
// Three kinds of music go through here: the stage's own (playStageBGM), one that takes its place for a while, such as the
// invincibility star's (requestSpecialBGM), and what scenes play themselves (playBGM).
namespace SND {

using Internal::SFXMode;

enum StopFlag {
    STOP_SOUND = 1,                 // loop() does nothing at all
    STOP_REQUESTS = 2               // requests wait
};

enum Request {                      // in requestedSeq, next to the numbers of music
    REQUEST_END = -1,               // the special music is over
    REQUEST_NONE = -2,
    REQUEST_RESUME = -3             // back to the stage's music
};

enum {
    STAGE_BGM = -1,                 // as currentSeqID: the stage's own music plays
    NO_BGM = 0x80,                  // in playStageBGM()'s number: only remember it
    NO_ARGUMENT = 0x7F,             // as the arg of a sound
    SFX_NONE = 0x29                 // as seqArcNo: one more than there are
};

struct SFXEntry {
    u32 seqArcNo;
    u32 seqArcIndex;
};

// A position that is one on the screen already, in pixels, has this as its z.
#define SFX_SCREEN_POSITION 0x76543210

extern const SFXEntry soundEffectTable[451];    // the sound effects' numbers in the archive, by sfxID

extern u16 currentTempoRatio;
extern u16 pendingSeqCount;         // how many switches run: the music goes on until all are over
extern u32 stopFlags;
extern u32 unused0;
extern BOOL useBossMusic;           // its large heap is there; the other music isn't loaded
extern s32 currentSfxGroupID;
extern s32 loadedSeqID;             // what playBGM() played last
extern s32 requestedSeq;
extern s32 seqHeapState;            // how many levels of the sound heap the stage's music takes
extern s32 bgmSeqID;                // the stage's music
extern BOOL bgmInactive;            // the stage's music has to be loaded
extern BOOL bgmResumeFlag;          // the stage's music may come back
extern s32 bgmResumeTimer;          // frames until it does
extern s32 currentSeqID;            // the special music, STAGE_BGM without any
extern u32 unused1;
extern s32 lastReqSeqID;            // the special music that ends
extern BOOL requestsPaused[2];      // by player
extern s32 bgmVariables[4];         // not 0 in the frame the music marks: [2] on the beat enemies dance to
extern s32 screenBoundsLeft;        // pixels: sounds outside of these aren't played
extern s32 screenBoundsRight;
extern s32 screenBoundsTop;
extern s32 screenBoundsBottom;

void initialize();
void initializeMB();                // in a downloaded game: a small archive in memory
void useDefaultArchive();
void loop();                        // every frame
void reset();
void resetState();
void resetUnused();

// These free what was loaded before. Lists of music end with BGM_COUNT, of groups with SOUND_GROUP_COUNT.
void loadCommonToadHouseMusic();
void loadCommonStageMusic();
void loadAllSoundEffects();
void loadMenuSoundList(s32* seqIDs);
void loadMenuSounds(s32 seqID);     // BGM_NONE for only the sounds
void loadSoundLists(s32* seqIDs, s32* groupIDs);
void loadSounds(s32 seqID, s32 groupID);
void loadSoundGroup(s32 groupID);
// These add to it.
void loadStageBGM();
void loadStageSounds();
void loadVSSoundEffects();

bool playBGM(s32 seqID, bool restart);          // true if it starts
void playStageBGM(s32 seqID);                   // not while special music plays
void requestSpecialBGM(s32 seqID);
void stopRequestedBGM(s32 seqID);               // the stage's music comes back
void stopBGM(s32 frames);                       // fading out
void stopStageBGM(s32 frames);                  // unless special music plays
void stopSounds();                              // music and effects
bool isBGMStopped();
void setTempoRatio(u16 ratio);                  // 0x100: as written

// Play a sound effect: always, only when its place is on the screen or near. arg is a volume or a number, for the few
// sounds that take one.
bool playSFX(s32 sfxID, const Vec3* pos = NULL);                    // from its start
bool playSFX(s32 sfxID, const Vec3* pos, s32 arg);
bool playSFXContinuous(s32 sfxID, const Vec3* pos = NULL);          // for as long as it is called every frame
bool playSFXContinuous(s32 sfxID, const Vec3* pos, s32 arg);
bool playSFXHold(s32 sfxID, const Vec3* pos = NULL);                // the same
bool playSFXUnique(s32 sfxID, const Vec3* pos = NULL);              // next to one that plays already
bool playSFXUnique(s32 sfxID, const Vec3* pos, s32 arg);
bool playSFX(s32 seqArcNo, s32 seqArcIndex, const Vec3* pos, s32 arg, SFXMode mode);
void stopSFX(s32 sfxID);

void updateScreenBoundaries();

}
