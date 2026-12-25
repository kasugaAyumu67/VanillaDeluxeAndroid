#pragma once

#include "Types.hpp"

// Messages that take over both screens.
namespace Minigame {

#define MESSAGE_CONNECTION_ERROR_MULTIBOOT 0xA5     // turn the console off
#define MESSAGE_CONNECTION_ERROR 0xA6               // press A

void stopWithMessage(s16 messageID, s32 y, bool setupScreens);     // the last thing the program does
void onConnectionError();                   // for Net: never returns
s32 updateConnectionError();                // App::updateTask from then on
void showMessage(s16 messageID, s32 y);
void loadMessageBackground();

// The wireless connection as the minigames use it.
void onPacketPolling();
void onRenderSignalStrength(u32 charName, u32 paletteSlot);
void setNetHandlers();
BOOL startFakeChild();
BOOL startMultiBootParent();
BOOL startChildScan();

}
