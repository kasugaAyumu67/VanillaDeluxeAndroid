// The achievements (decomp/include/PC/Achievements.hpp): the game sees when one is earned (pc/game/Watch.cpp); here they are kept, in
// user/achievements.txt, for the menu's page, the pop-ups and RetroAchievements (retro.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace achievements
{
struct Info
{
    const char* key;            // its name in achievements.txt
    uint32_t number;            // in RetroAchievements' set
    int points;
    const char* title;
    const char* text;
};
int Count();
const Info& Get(int i);

void Setup(const std::string& userDir);
// PC_EVENT_ACHIEVEMENT: which one. (On the game's thread.)
void FromGame(uint32_t achievement);
// Off: nothing is earned, nor sent.
void SetOn(bool on);
bool On();
// The game's variables are another moment's (a save state): what holds there counts too.
void StateLoaded();
// The next pop-up's sound, from the game.
void Chime();

// Any thread's.
int64_t When(int i);            // it was earned here (time_t), or 0
bool Has(int i);                // here, or on the RetroAchievements account
struct Sum { int earned, count, points, allPoints; };
Sum Total();
// Earned since the last call.
std::vector<int> TakeNew();
// As RetroAchievements has them while logged in, else ours.
std::string Title(int i);
std::string Text(int i);
}
