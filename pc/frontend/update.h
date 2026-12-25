// New versions, from inside the program: it asks GitHub for the project's releases at the start, and when there is a newer one the
// start screen offers it. It is loaded, checked and put in the place of this one: on Windows the program's files are swapped (what is
// in user/ and everything else beside them stays), on Linux the AppImage is. Then the program starts again.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <string>
#include <vector>

namespace update
{
enum class State { None, Found, Loading, Installing, Installed, Failed };
struct View
{
    State state = State::None;
    std::string version;                // the newer one: "0.0.2"
    std::vector<std::string> news;      // what is new in it, from its notes
    float progress = 0.0f;              // Loading: 0 to 1
    std::string problem;                // Failed
};

// At the start: clears away what the last update left.
void Start(const std::string& programDir, const std::string& version);
void Check();                           // looks for a newer version (on a thread of its own)
View Now();
bool Busy();                            // Loading, Installing or Installed
void Install();                         // Found, Failed: begins it (a thread of its own)
void Stop();                            // Loading: the program stays as it is
void Finish();                          // before the program ends: stops loading, and waits while the files are replaced
}
