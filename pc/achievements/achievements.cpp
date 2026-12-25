// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "achievements.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>

#include "PC/Achievements.hpp"
#include "PC/Values.hpp"
#include "game_host.h"
#include "retro.h"

namespace achievements
{
namespace
{
const Info kList[] = {
#define ENTRY(name, number, points, title, description) {#name, number, points, title, description},
    PC_ACHIEVEMENTS(ENTRY)
#undef ENTRY
};

std::mutex lock;
int64_t when[PC_ACHIEVEMENT_COUNT];
std::vector<int> fresh;
bool on = false;
uint32_t round = 0, chimes = 0;
std::filesystem::path path;

FILE* Open(const std::filesystem::path& p, const char* mode)
{
#ifdef _WIN32
    return _wfopen(p.c_str(), *mode == 'r' ? L"rb" : L"wb");
#else
    return fopen(p.c_str(), mode);
#endif
}

void Read()
{
    FILE* f = Open(path, "rb");
    if (!f) return;
    char line[256], key[64];
    long long at;
    int count = 0;
    while (fgets(line, sizeof line, f))
    {
        if (sscanf(line, "%63s %lld", key, &at) != 2 || at <= 0) continue;
        for (int i = 0; i < PC_ACHIEVEMENT_COUNT; i++)
            if (!strcmp(kList[i].key, key)) count += !when[i], when[i] = at;
    }
    fclose(f);
    fprintf(stderr, "achievements: %d of %d earned here\n", count, PC_ACHIEVEMENT_COUNT);
}

bool Write()
{
    std::filesystem::path next = path;
    next += ".new";
    FILE* f = Open(next, "wb");
    if (!f) return false;
    fprintf(f, "; The achievements earned, and when (seconds since 1970).\n");
    for (int i = 0; i < PC_ACHIEVEMENT_COUNT; i++)
        if (when[i]) fprintf(f, "%s %lld\n", kList[i].key, (long long)when[i]);
    const bool written = !ferror(f);
    if (fclose(f) != 0 || !written) return false;
    std::error_code e;
    std::filesystem::rename(next, path, e);
    return !e;
}

void NewRound()
{
    game::SetValue(PC_ACHIEVEMENT_ROUND, on ? ++round : 0);
}
}

void FromGame(uint32_t a)
{
    if (a >= PC_ACHIEVEMENT_COUNT) return;
    {
        std::lock_guard<std::mutex> l(lock);
        if (!on || when[a]) return;
        when[a] = time(nullptr);
        fresh.push_back((int)a);
        fprintf(stderr, "achievements: earned %s, \"%s\" (%d points)%s\n", kList[a].key, kList[a].title, kList[a].points,
                Write() ? "" : ", error: user/achievements.txt could not be written");
    }
    retro::Earned();
}

int Count() { return PC_ACHIEVEMENT_COUNT; }
const Info& Get(int i) { return kList[i]; }

void Setup(const std::string& userDir)
{
    std::lock_guard<std::mutex> l(lock);
    path = std::filesystem::u8path(userDir + "/achievements.txt");
    Read();
}

void SetOn(bool now)
{
    {
        std::lock_guard<std::mutex> l(lock);
        on = now;
        NewRound();
    }
    retro::SetOn(now);
}

bool On()
{
    std::lock_guard<std::mutex> l(lock);
    return on;
}

void StateLoaded()
{
    std::lock_guard<std::mutex> l(lock);
    NewRound();
}

void Chime() { game::SetValue(PC_ACHIEVEMENT_CHIMES, ++chimes); }

int64_t When(int i)
{
    std::lock_guard<std::mutex> l(lock);
    return when[i];
}

bool Has(int i) { return When(i) != 0 || retro::OnAccount(i); }

Sum Total()
{
    Sum s{};
    for (int i = 0; i < PC_ACHIEVEMENT_COUNT; i++)
    {
        const bool has = Has(i);
        s.count++, s.allPoints += kList[i].points;
        s.earned += has, s.points += has ? kList[i].points : 0;
    }
    return s;
}

std::vector<int> TakeNew()
{
    std::lock_guard<std::mutex> l(lock);
    std::vector<int> out;
    out.swap(fresh);
    return out;
}

std::string Title(int i)
{
    std::string title, text;
    return retro::Names(i, title, text) ? title : kList[i].title;
}

std::string Text(int i)
{
    std::string title, text;
    return retro::Names(i, title, text) ? text : kList[i].text;
}
}
