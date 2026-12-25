// The program's own code and data in memory of its own, for an AppImage (Linux).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once

// Before any other thread starts. An AppImage's files come from a process beside the program, which Steam ends together with it:
// what the program hadn't read by then (the code that closes the game, often) can't be read any more, and it crashes on its way
// out. Returns the kB that were copied; 0: not an AppImage, or it didn't work.
long KeepInMemory();
