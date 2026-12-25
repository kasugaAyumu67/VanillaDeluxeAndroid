#pragma once

// When the game was built: the text of the file /BUILDTIME, for the error screen.
namespace BuildTime {

extern char text[32];

void load();
void onStartup();                   // empty

}
