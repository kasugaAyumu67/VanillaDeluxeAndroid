#pragma once

#include "Nitro/Wm.hpp"

class Heap;

// Local wireless play, over the SDK's libraries. Functions that wait for the device give up after connectionTimeout.
// A console is known by its number, "aid": 0 is the parent, the one that others connect to.
namespace Wifi {

#define WIFI_CONSOLE_COUNT 4
#define WIFI_SHARED_DATA_SIZE 62        // what every console sends to all others each frame
#define WIFI_NO_CHANNEL 0xFFFF

typedef u8 SharedData[WIFI_SHARED_DATA_SIZE];

extern u8 maxChildren;
extern u16 optimalChannel;              // the one with the least noise
extern u16 communicatingConsoleCount;
extern u16 sessionTgid;
extern u16 parentsBssDescCount;
extern u16 disconnectReason;
extern BOOL pictoChatParentFlag;
extern volatile BOOL wmEnabled;           // volatile: set in the libraries' callbacks, during interrupts
extern BOOL parentFlag;
extern u32 sessionGgid;
extern BOOL sessionReady;
extern u32 unused7E4;
extern u32 beaconCount;
extern volatile BOOL fastTransfer;
extern Heap* heap;
extern BOOL multiBooting;               // download play, up to its end
extern BOOL communicating;
extern OSTick connectionTimeout;
extern BOOL communicatingConsoles[WIFI_CONSOLE_COUNT];
extern SharedData sendData;
extern SharedData recvData[WIFI_CONSOLE_COUNT];
extern WMBssDesc parentsBssDesc[WIFI_CONSOLE_COUNT];       // the parents that were found

void initialize(OSTick timeout);
BOOL initializeWM();
BOOL shutdownWM();
BOOL isWMInitialized();

BOOL startParent(u32 ggid, u8 maxEntries, void* gameInfo, u16 gameInfoSize);
BOOL startChildScan(u32 ggid, u8* parentMacAddress);
BOOL connectToParent(u32 parentIndex);
WMBssDesc* getParentsBssDesc();
void disableChildEntry();
BOOL setupSession(BOOL multiboot);
BOOL terminateSession();
BOOL measureOptimalChannel();

BOOL updateSharedData(const void* data);            // sends ours and receives the others': false when nothing came
void* getSharedData(u16 aid);                       // NULL: that console sent nothing
BOOL enableFastTransfer();                          // the file system goes on during the game's packets
BOOL enableSyncTransfer();
BOOL isFastTransferEnabled();
BOOL isWFSReady();

BOOL isParent();
BOOL isChild();
bool isMultiBootChild();                // sent over by another console: there is no game card
u16 getCurrentAid();
u16 getConnectedBitmap();
u16 getCommunicatingConsoleCount();
BOOL isConsoleCommunicating(u16 aid);
u32 getLinkLevel();                     // 0 to 3
bool hasErrorOccurred();

void onInitializeWM(void* arg);
void onShutdownWM(void* arg);
void onEnableFastTransfer(void* arg);
void onEnableSyncTransfer(void* arg);
void onParentFound(WMBssDesc* desc);
void indicateCallback(void* arg);
BOOL whJudgeAcceptor(WMStartParentCallback* arg);
void wfsCallback(void* arg);
void* wfsAllocator(void* arg, u32 size, void* block);

// Download play. A console with the game's card that is to join as well is a "fake child": it acts as if it downloaded.
namespace MB {

extern volatile u16 fakeScanState;
extern volatile u32 childState;         // MBCommCState
extern BOOL fakeChildFlag;
extern MBGameRegistry* gameInfo;
extern MBGameInfo fakeChildParentGameInfo[WIFI_CONSOLE_COUNT];

BOOL startParent(u32 ggid, MBGameRegistry* gameInfo);
u16 update(u16 targetState);            // brings the parent closer to a state (MBPState); returns the one it's in
const MBPChildInfo* getChildInfo(u16 aid);
const u8* getChildMacAddress(u16 aid);

BOOL startFakeChild(u32 ggid);
bool connectFakeChild(u32 parentIndex);
void terminateFakeChild();
BOOL isFakeChild();
WMBssDesc* getFakeChildParentsBssDesc();
MBGameInfo* getFakeChildParentGameInfo();
u16 getFakeScanState();
void onFakeStartScan(u16 type, void* arg);
void onFakeSetCState(u32 status, void* arg);

u32 getChildDownloadState();
bool isChildReadyForBoot();
bool isChildDownloadFailed();
u8* getDownloadParameter();             // from the parent, NULL: not a downloaded program

}
}
