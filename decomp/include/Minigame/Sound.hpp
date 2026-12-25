#pragma once

#include "Math/Math.hpp"
#include "Minigame/SoundIDs.hpp"
#include "Nitro/Snd.hpp"

// The minigames' music and sound effects (ov130), which don't go through SND.
namespace Minigame {
namespace Sound {

enum SeqArchive { VOICE_ARCHIVE, SFX_ARCHIVE };

enum Parameters {                       // which of the parameters count, bits
    SET_VOLUME = 1,                     // 0..127
    SET_PITCH = 2,                      // 64ths of a semitone
    SET_PAN = 4                         // 0 left, 64 middle, 127 right
};

#define FULL_VOLUME 127

extern u8 ready;                        // nothing plays before setup()
extern bool muted;                      // while the console's lid is closed
extern u32 outputEffect;                // NNSSndCaptureOutputEffectType

// ---------------------------------------------------------------- sound effects

void playSFX(u32 sfxID);                // the menus use this one,
void playGameSFX(u32 sfxID);            // the games mostly this one, which does the same
void playSFX(s32 sfxID, u32 parameters, s32 volume, s32 pitch, s32 pan);
void playSFXAt(s32 sfxID, fx32 x);      // from its place on the screen, 0 to 256
void playSFXAt(s32 sfxID, fx32 x, s32 volume);
s32 getPan(fx32 x);

void playSound(s32 archive, s32 index);
void playSound(s32 archive, s32 index, u32 parameters, s32 volume, s32 pitch, s32 pan);
void playSound(s32 archive, s32 index, u32 tracks, s32 pan);

// tracks and pan for the last one, from a place on the screen in pixels: up to 60 to a side.
#define ALL_TRACKS 0xFFFF
#define MAX_TRACK_PAN 60

inline s32 getTrackPan(s32 x)
{
    s32 pan = (x - 128) >> 1;
    if (pan >= MAX_TRACK_PAN)
        pan = MAX_TRACK_PAN;
    if (pan <= -MAX_TRACK_PAN)
        pan = -MAX_TRACK_PAN;
    return pan;
}

BOOL startSeqArc(NNSSndHandle* handle, s32 archive, s32 index);
void setParameters(NNSSndHandle* handle, u32 parameters, s32 volume, s32 pitch, s32 pan);

// Sounds that go on for as long as they are run every frame: soundID = runSFX(soundID, ...), at first with 0.
u32 runSFX(u32 soundID, s32 sfxID, s16 fadeFrames);
u32 runSound(u32 soundID, s32 archive, s32 index, s16 fadeFrames);
u32 runSound(u32 soundID, s32 archive, s32 index, u32 parameters, s32 volume, s32 pitch, s32 pan, s16 fadeFrames);

// ---------------------------------------------------------------- music

extern s32 currentMusic;                // MusicID; -1: none
void playMusic(s32 musicID);            // < 0: none
void stopMusic(s32 fadeFrames);
void resetMusic();                      // its volume, and stops the second music
bool fadeMusic(s32 volume, fx32 step);  // in every frame; true: it is there

// Two pieces of music at once, each with its volume. Called every frame until it returns true. Another second music only
// takes the place of the one there is with force.
bool mixMusic(s32 secondMusicID, s32 volume, s32 secondVolume, fx32 step, bool force);

void dimMusic();                        // while a game is paused
void undimMusic();
void lowerMusic();
void lowerMusicSlowly();
s32 countSecondMusic();                 // 0: it has come to its end
void updateMusicVolume();
BOOL startSequence(NNSSndHandle* handle, s32 musicID);
void setVolume(NNSSndHandle* handle, s32 volume, s32 frames);       // 0 while all is muted

// ---------------------------------------------------------------- everything

void setup(bool multiBoot);
void init();
void update();                          // every frame
void loadGroup(s32 group);              // Group. All that was loaded after GROUP_STATIC goes
void loadGroup(s32 group, bool unk);
void stopAll();                         // but the player for menus, for good
void stopGameSounds(s32 fadeFrames);    // and the music
void mute();
void unmute();
void restartOutputEffect();
BOOL loadGroupInto(s32 group, NNSSndHeapHandle heap);
void clearUnused();

// ---------------------------------------------------------------- what plays longer than a moment

class Effect {
public:
    u32 id;                             // 0: free
    s16 fadeFrames;                     // at the end
    u8 active;                          // true: run since the last frame
    NNSSndHandle handle;
    Effect* newer;
    Effect* older;

    Effect() { id = 0; }
    void start(u32 id, s32 archive, s32 index, s16 fadeFrames);
    void stop();
};
CHECK_SIZEOF(Effect, 0x14);

class EffectPlayer {                    // like Particle::EmitterSystem
public:
    u32 lastID;                         // counts up; the next effect gets the next number
    u8 current;                         // where to look for a free effect
    Effect effects[64];
    Effect* newestEffects[16];          // by the lower bits of the ID

    EffectPlayer();
    void init();
    void unregisterEffect(Effect* effect);      // and stops it
    void registerEffect(Effect* effect);
    u32 startEffect(s32 archive, s32 index, s16 fadeFrames);
    Effect* getEffect(u32 id);
    void stopAll();
    void stopUnused();                  // every frame: those that nobody runs anymore
};
CHECK_SIZEOF(EffectPlayer, 0x548);

extern EffectPlayer effectPlayer;

}
}
