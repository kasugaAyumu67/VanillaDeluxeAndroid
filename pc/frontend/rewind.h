// Rewinding: the last minutes of the game, to go back through while a button is held.
//
// Every few frames the console is kept as it is (what a save state has, less the picture), and of every frame what the player
// held. Going back means putting back the state kept before a moment and playing the frames from there again, up to it: each of
// their pictures is shown, the last one first. The newest state is whole; of each older one only what differs from the one after
// it, compressed by a thread of its own. The oldest go when all of it takes more than its share of memory.
//
// All of this is for the game's thread, between two frames. It is not in a file, and neither is the player's save changed.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace melonDS { class NDS; }

namespace past
{
constexpr int kEvery = 6;               // frames between two states

struct Input { uint32_t keys, touch; };

// The most memory for it, in bytes.
void SetBudget(size_t bytes);
// Nothing to go back to.
void Clear();
// A frame was played with this input: its number (1, 2, ... since Clear).
long Played(Input in);
// Whether the console is to be kept after this frame, and keeping it with the modules' records (screen/extra.h).
bool Due(long frame);
void Keep(melonDS::NDS& nds, long frame, const std::vector<uint8_t>& modules);

long Newest();                          // the last frame played
// Puts back the last state kept after frame `at` or before it, and forgets the ones after that: the frame it was kept after, or
// -1 when there is none that old (nothing changes then). The player's save stays as it is.
long GoBack(melonDS::NDS& nds, long at, std::vector<uint8_t>& modules);
// How far back it goes: the first frame that GoBack takes, -1: none.
long Oldest();
Input InputOf(long frame);
// The game goes on after this frame: the ones after it never were.
void Forget(long after);

struct Numbers { size_t bytes; int states; double keep, pack, back; };      // (ms: the mean of the last ones)
Numbers Report();
void Stop();                            // before the program ends
}
