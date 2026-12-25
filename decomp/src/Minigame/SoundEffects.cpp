// ov130
#include "Minigame/Sound.hpp"

namespace Minigame {
namespace Sound {

void EffectPlayer::unregisterEffect(Effect* effect)
{
    Effect* newer = effect->newer;
    Effect* older = effect->older;
    if (newer != NULL)
        newer->older = older;
    else
        newestEffects[effect->id & 0xF] = older;
    if (older != NULL)
        older->newer = newer;
    effect->stop();
}

void EffectPlayer::registerEffect(Effect* effect)
{
    Effect*& newest = newestEffects[effect->id & 0xF];
    if (newest != NULL) {
        newest->newer = effect;
        effect->older = newest;
    }
    newest = effect;
}

// 0 when all are in use.
u32 EffectPlayer::startEffect(s32 archive, s32 index, s16 fadeFrames)
{
    for (s32 i = 0; i < 64; i++) {
        if (effects[current].id == 0) {
            lastID++;
            if (lastID == 0)
                lastID++;
            effects[current].start(lastID, archive, index, fadeFrames);
            registerEffect(&effects[current]);
            return lastID;
        }
        current = (current + 1) % 64;
    }
    return 0;
}

Effect* EffectPlayer::getEffect(u32 id)
{
    if (id == 0)
        return NULL;
    for (Effect* effect = newestEffects[id & 0xF]; effect != NULL; effect = effect->older) {
        if (effect->id == id)
            return effect;
    }
    return NULL;
}

void EffectPlayer::stopAll()
{
    for (s32 i = 0; i < 64; i++) {
        if (effects[i].id == 0)
            continue;
        effects[i].active = false;
        unregisterEffect(&effects[i]);
        current = i;
    }
}

void EffectPlayer::stopUnused()
{
    for (s32 i = 0; i < 64; i++) {
        if (effects[i].id == 0)
            continue;
        if (effects[i].active == true) {
            effects[i].active = false;
        } else {
            unregisterEffect(&effects[i]);
            current = i;
        }
    }
}

void EffectPlayer::init()
{
    for (s32 i = 0; i < 64; i++)
        NNS_SndHandleInit(&effects[i].handle);
}

EffectPlayer::EffectPlayer()
{
    lastID = 0;
    current = 0;
    for (s32 i = 0; i < 16; i++)
        newestEffects[i] = NULL;
}

void Effect::stop()
{
    NNS_SndPlayerStopSeq(&handle, fadeFrames);
    id = 0;
}

void Effect::start(u32 id, s32 archive, s32 index, s16 fadeFrames)
{
    this->id = id;
    this->fadeFrames = fadeFrames;
    active = true;
    newer = NULL;
    older = NULL;
    startSeqArc(&handle, archive, index);
}

}
}
