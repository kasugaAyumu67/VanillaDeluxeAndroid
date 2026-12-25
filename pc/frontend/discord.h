// Discord status ("Rich Presence"): on the player's Discord profile, that they are playing, where ("World 1-1") and for how long.
//
// Only the Discord app on this computer is told, through its own local connection; nothing else is sent anywhere. Without the app it is
// looked for again every 20 seconds. Settings, Gameplay page: "Discord status" (settings.ini [discord] status).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <string>

namespace discord
{
extern const char* const kInvite;               // the server's

// A thread that keeps the status. In tests there is none, but with NSMB_DISCORD: "log" only says what would be shown, "on" shows it,
// anything else is the name of a stand-in's connection in place of the app's.
void Start(const std::string& version, bool test, bool on);
void SetOn(bool on);
void Show(const std::string& details, const std::string& state);        // any thread, as often as it likes
void Finish();                                  // takes the status away, before the program ends or starts again
}
