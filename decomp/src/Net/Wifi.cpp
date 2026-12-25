#include "Net/Wifi.hpp"
#include "Nitro/Mi.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "Net/Net.hpp"
#include "PC/Achievements.hpp"
#include "PC/Link.hpp"
extern "C" u32 PCH_event(u32 what, u32 a, u32 b, u32 c);
#endif

u16 Wifi::sessionTgid;
u16 Wifi::parentsBssDescCount;
u16 Wifi::disconnectReason;
BOOL Wifi::pictoChatParentFlag;
BOOL Wifi::MB::fakeChildFlag;
volatile BOOL Wifi::wmEnabled;
BOOL Wifi::parentFlag;
u32 Wifi::sessionGgid;
BOOL Wifi::sessionReady;
u32 Wifi::unused7E4;
u32 Wifi::beaconCount;
volatile BOOL Wifi::fastTransfer;
Heap* Wifi::heap;
BOOL Wifi::multiBooting;
MBGameRegistry* Wifi::MB::gameInfo;
BOOL Wifi::communicating;
OSTick Wifi::connectionTimeout;
BOOL Wifi::communicatingConsoles[4];
Wifi::SharedData Wifi::sendData;
Wifi::SharedData Wifi::recvData[4];
WMBssDesc Wifi::parentsBssDesc[4];
MBGameInfo Wifi::MB::fakeChildParentGameInfo[4];

#define WM_DMA_CHANNEL 1
#define WM_SYSTEM_BUF_SIZE 0xF00
#define WFS_PORT 1
#define WFS_PACKET_SIZE 252
#define FAKE_CHILD_PLAYER_NO 7
#define MEASURE_TIMEOUT OS_SecondsToTicks(10)

namespace Wifi {

u8 wmWork[WM_SYSTEM_BUF_SIZE];
BOOL multiBootEnded;

u8 maxChildren = 3;
u16 optimalChannel = WIFI_NO_CHANNEL;
u16 communicatingConsoleCount = 1;

namespace MB {
void* fakeWork;
extern void* parentWork;            // the parent's library's memory, and what it sends
extern void* parentSegment;

volatile u16 fakeScanState = MB_FAKESCAN_STARTED;
volatile u32 childState = MB_COMM_CSTATE_FAKE_END;
}

static inline BOOL isTimeOver(OSTick start)
{
    return OS_GetTick() - start > connectionTimeout;
}

static inline BOOL abortSession()
{
    terminateSession();
    return false;
}

#ifdef NSMB_PC
static inline u32 linkCall(PCLinkCall call, u32 a = 0, u32 b = 0)
{
    return PCH_event(PC_EVENT_LINK, call, a, b);
}

static inline void setupLink()
{
    sessionReady = true;
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    MI_CpuClear8(parentsBssDesc, sizeof(WMBssDesc) * WIFI_CONSOLE_COUNT);
    communicatingConsoleCount = 1;
    pictoChatParentFlag = false;
    parentsBssDescCount = 0;
}
#endif

static inline BOOL isSameConsole(const WMBssDesc& a, const WMBssDesc& b)
{
    return a.bssid[0] == b.bssid[0] && a.bssid[1] == b.bssid[1] && a.bssid[2] == b.bssid[2] &&
           a.bssid[3] == b.bssid[3] && a.bssid[4] == b.bssid[4] && a.bssid[5] == b.bssid[5];
}

BOOL isWMInitialized()
{
    return wmEnabled;
}

#ifdef NSMB_PC
BOOL shutdownWM()
{
    wmEnabled = false;
    return true;
}
#else
BOOL shutdownWM()
{
    if (wmEnabled) {
        if (WM_Disable(onShutdownWM) != WM_ERRCODE_OPERATING)
            return false;
        OSTick start = OS_GetTick();
        while (wmEnabled) {
            if (isTimeOver(start))
                return false;
        }
    }
    return WM_Finish() == WM_ERRCODE_SUCCESS;
}
#endif

void onShutdownWM(void*)
{
    wmEnabled = false;
}

#ifdef NSMB_PC
BOOL initializeWM()
{
    wmEnabled = true;
    return true;
}
#else
BOOL initializeWM()
{
    if (WM_Init(wmWork, WM_DMA_CHANNEL) != WM_ERRCODE_SUCCESS)
        return false;
    if (WM_Enable(onInitializeWM) == WM_ERRCODE_OPERATING)
        return true;
    shutdownWM();
    return false;
}
#endif

void onInitializeWM(void*)
{
    wmEnabled = true;
}

bool MB::isChildDownloadFailed()
{
    return getChildDownloadState() == MB_COMM_CSTATE_DISCONNECTED_BY_PARENT ||
           getChildDownloadState() == MB_COMM_CSTATE_CONNECT_FAILED ||
           getChildDownloadState() == MB_COMM_CSTATE_REQ_REFUSED || getChildDownloadState() == MB_COMM_CSTATE_ERROR;
}

BOOL MB::isFakeChild()
{
    return fakeChildFlag;
}

bool MB::isChildReadyForBoot()
{
    return getChildDownloadState() == MB_COMM_CSTATE_BOOT_READY;
}

bool MB::connectFakeChild(u32 parentIndex)
{
    MB_FakeEndScan();
    OSTick start = OS_GetTick();
    while (getFakeScanState() != MB_FAKESCAN_ENDED) {
        if (isTimeOver(start)) {
            terminateFakeChild();
            return false;
        }
    }
    if (MB_FakeEntryToParent(parentIndex))
        return true;
    terminateFakeChild();
    return false;
}

void MB::terminateFakeChild()
{
    MB_FakeEndScan();
    OSTick start = OS_GetTick();
    while (getFakeScanState() != MB_FAKESCAN_ENDED) {
        if (isTimeOver(start))
            return;
    }
    MB_FakeEnd();
    start = OS_GetTick();
    while (getChildDownloadState() != MB_COMM_CSTATE_FAKE_END) {
        if (isTimeOver(start))
            return;
    }
    if (!terminateSession())
        return;
    Memory::deallocate(fakeWork);
    fakeWork = NULL;
}

MBGameInfo* MB::getFakeChildParentGameInfo()
{
    return fakeChildParentGameInfo;
}

// Also brings what the parents offer up to date.
WMBssDesc* MB::getFakeChildParentsBssDesc()
{
    if (fakeScanState != MB_FAKESCAN_ENDED) {
        for (u16 i = 0; i < WIFI_CONSOLE_COUNT; i++) {
            WMBssDesc desc;
            if (MB_FakeGetParentBssDesc(i, &desc))
                parentsBssDesc[i] = desc;
            else
                MI_CpuClear8(&parentsBssDesc[i], sizeof(WMBssDesc));
            MBGameInfo info;
            if (MB_FakeGetParentGameInfo(i, &info))
                fakeChildParentGameInfo[i] = info;
            else
                MI_CpuClear8(&fakeChildParentGameInfo[i], sizeof(MBGameInfo));
        }
    }
    return parentsBssDesc;
}

BOOL MB::startFakeChild(u32 ggid)
{
    if (sessionReady)
        return false;
    parentFlag = false;
    fakeChildFlag = true;
    fakeScanState = MB_FAKESCAN_STARTED;
    childState = MB_COMM_CSTATE_FAKE_END;
    MI_CpuClear8(fakeChildParentGameInfo, sizeof(MBGameInfo) * WIFI_CONSOLE_COUNT);
    sessionGgid = ggid;
    WH_SetGgid(ggid);
    if (!setupSession(false))
        return false;

    OSOwnerInfo owner;
    MBUserInfo user;
    OS_GetOwnerInfo(&owner);
    user.nameLength = owner.nickNameLength;
    user.favoriteColor = owner.favoriteColor;
    MI_CpuCopy8(owner.nickName, user.name, user.nameLength * 2);
    user.playerNo = FAKE_CHILD_PLAYER_NO;
    fakeWork = Memory::allocate(MB_FakeGetWorkSize(), 32);
    MB_FakeInit(fakeWork, &user);
    MB_FakeSetCStateCallback(onFakeSetCState);
    MB_FakeStartScanParent(onFakeStartScan, sessionGgid);
    OSTick start = OS_GetTick();
    while (getFakeScanState() != MB_FAKESCAN_STARTED) {
        if (isTimeOver(start))
            return false;
    }
    return true;
}

u32 MB::getChildDownloadState()
{
    return childState;
}

void MB::onFakeSetCState(u32 status, void*)
{
    childState = status;
}

u16 MB::getFakeScanState()
{
    return fakeScanState;
}

void MB::onFakeStartScan(u16 type, void*)
{
    fakeScanState = type;
}

const u8* MB::getChildMacAddress(u16 aid)
{
    s32 state = MBP_GetChildState(aid);
    if (state == MBP_CHILDSTATE_NONE || state == MBP_CHILDSTATE_CONNECTING)
        return NULL;
    return MBP_GetChildMacAddress(aid);
}

u8* MB::getDownloadParameter()
{
    return OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT ? MB_DOWNLOAD_PARAMETER : NULL;
}

const MBPChildInfo* MB::getChildInfo(u16 aid)
{
    s32 state = MBP_GetChildState(aid);
    if (state == MBP_CHILDSTATE_NONE || state == MBP_CHILDSTATE_CONNECTING)
        return NULL;
    return MBP_GetChildInfo(aid);
}

static inline void cancelMultiBoot()
{
    MBP_Cancel();
    multiBooting = false;
}

u16 MB::update(u16 targetState)
{
    communicating = false;
    switch (MBP_GetState()) {
    case MBP_STATE_IDLE:
        MBP_Start(gameInfo, optimalChannel);
        break;
    case MBP_STATE_ENTRY:
        communicating = true;
        if (targetState == MBP_STATE_CANCEL)
            cancelMultiBoot();
        if (MBP_GetChildBmp(MBP_BMPTYPE_ENTRY) || MBP_GetChildBmp(MBP_BMPTYPE_DOWNLOADING) ||
            MBP_GetChildBmp(MBP_BMPTYPE_BOOTABLE)) {
            if (targetState == MBP_STATE_DATASENDING)
                MBP_StartDownloadAll();
        }
        break;
    case MBP_STATE_DATASENDING:
        communicating = true;
        if (MBP_IsBootableAll())
            MBP_StartRebootAll();
        else if (!MBP_GetChildBmp(MBP_BMPTYPE_ENTRY) && !MBP_GetChildBmp(MBP_BMPTYPE_DOWNLOADING) &&
                 !MBP_GetChildBmp(MBP_BMPTYPE_BOOTABLE))
            cancelMultiBoot();
        break;
    case MBP_STATE_REBOOTING:
        communicating = true;
        if (!MBP_GetChildBmp(MBP_BMPTYPE_REBOOT) && !MBP_GetChildBmp(MBP_BMPTYPE_BOOTABLE))
            cancelMultiBoot();
        break;
    case MBP_STATE_COMPLETE:
        communicating = true;
        break;
    case MBP_STATE_ERROR:
        cancelMultiBoot();
        break;
    }

    if (multiBootEnded) {
        if (parentSegment != NULL) {
            heap->deallocate(parentSegment);
            parentSegment = NULL;
        }
        if (parentWork != NULL) {
            heap->deallocate(parentWork);
            parentWork = NULL;
        }
        multiBootEnded = false;
    }
    return MBP_GetState();
}

BOOL MB::startParent(u32 ggid, MBGameRegistry* gameInfo)
{
    sessionGgid = ggid;
    parentFlag = true;
    fakeChildFlag = false;
    multiBootEnded = false;
    WH_SetGgid(ggid);
    if (!measureOptimalChannel())
        return false;
    multiBooting = true;
    MB::gameInfo = gameInfo;
    sessionTgid = OS_GetTickLo();
    sessionTgid++;
    MBP_Init(sessionGgid, sessionTgid);
    return true;
}

#ifdef NSMB_PC
void disableChildEntry()
{
    linkCall(PC_LINK_CLOSE_ENTRY);
}
#else
void disableChildEntry()
{
    WM_SetEntry(NULL, false);
}
#endif

u16 getConnectedBitmap()
{
    return WH_GetBitmap();
}

#ifdef NSMB_PC
bool hasErrorOccurred()
{
    return linkCall(PC_LINK_FAILED);
}
#else
bool hasErrorOccurred()
{
    return WH_GetSystemState() == WH_SYSSTATE_CONNECT_FAIL || WH_GetSystemState() == WH_SYSSTATE_ERROR ||
           WH_GetSystemState() == WH_SYSSTATE_FATAL;
}
#endif

#ifdef NSMB_PC
u32 getLinkLevel()
{
    return communicating ? linkCall(PC_LINK_QUALITY) : 0;
}
#else
u32 getLinkLevel()
{
    return communicating ? WM_GetLinkLevel() : 0;
}
#endif

#ifdef NSMB_PC
u16 getCurrentAid()
{
    return linkCall(PC_LINK_NUMBER);
}
#else
u16 getCurrentAid()
{
    return WH_GetCurrentAid();
}
#endif

u16 getCommunicatingConsoleCount()
{
    return communicatingConsoleCount;
}

BOOL isConsoleCommunicating(u16 aid)
{
    return aid < WIFI_CONSOLE_COUNT ? communicatingConsoles[aid] : false;
}

BOOL isChild()
{
    return !parentFlag;
}

BOOL isParent()
{
    return parentFlag;
}

bool isMultiBootChild()
{
    return OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT;
}

// WH_Finalize() can hang once: a reset gets it going again.
static inline BOOL finalizeWH()
{
    WH_Finalize();
    s32 resets = 1;
    OSTick start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_IDLE) {
        if (!isTimeOver(start))
            continue;
        if (resets == 0)
            return false;
        WH_Reset();
        resets--;
        start = OS_GetTick();
    }
    return true;
}

static inline BOOL endWH()
{
    OSTick start = OS_GetTick();
    while (!WH_End()) {
        if (isTimeOver(start))
            return false;
    }
    start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_STOP) {
        if (isTimeOver(start))
            return false;
    }
    return true;
}

#ifdef NSMB_PC
BOOL terminateSession()
{
    linkCall(PC_LINK_END);
    communicating = false;
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    multiBooting = false;
    MB::fakeChildFlag = false;
    fastTransfer = false;
    pictoChatParentFlag = false;
    sessionReady = false;
    return true;
}
#else
BOOL terminateSession()
{
    if (sessionReady) {
        if (!finalizeWH())
            return false;
        if (multiBooting)
            WFS_End();
        if (!endWH())
            return false;
    }
    communicating = false;
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    multiBooting = false;
    MB::fakeChildFlag = false;
    fastTransfer = false;
    pictoChatParentFlag = false;
    sessionReady = false;
    return true;
}
#endif

void* getSharedData(u16 aid)
{
    if (aid < WIFI_CONSOLE_COUNT && communicatingConsoles[aid] == true)
        return recvData[aid];
    return NULL;
}

#ifdef NSMB_PC
BOOL updateSharedData(const void* data)
{
    MI_CpuCopy8(data, sendData, WIFI_SHARED_DATA_SIZE);
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    PC_sumMatch();
    u32 came = linkCall(PC_LINK_STEP, (u32)sendData, (u32)recvData);
    if (came == 0) {
        communicatingConsoleCount = 1;
        return false;
    }
    communicatingConsoleCount = 0;
    for (u16 aid = 0; aid < WIFI_CONSOLE_COUNT; aid++) {
        if (!(came & 1 << aid))
            continue;
        communicatingConsoles[aid] = true;
        communicatingConsoleCount++;
    }
    return true;
}
#else
BOOL updateSharedData(const void* data)
{
    MI_CpuCopy8(data, sendData, WIFI_SHARED_DATA_SIZE);
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    if (WH_GetSystemState() == WH_SYSSTATE_DATASHARING && WH_StepDS(sendData)) {
        communicatingConsoleCount = 0;
        for (u16 aid = 0; aid < WIFI_CONSOLE_COUNT; aid++) {
            const void* received = WH_GetSharedDataAdr(aid);
            if (received == NULL)
                continue;
            MI_CpuCopy8(received, recvData[aid], WIFI_SHARED_DATA_SIZE);
            communicatingConsoles[aid] = true;
            communicatingConsoleCount++;
        }
        return true;
    }
    communicatingConsoleCount = 1;
    return false;
}
#endif

BOOL isWFSReady()
{
    return !multiBooting || WFS_GetStatus() == WFS_STATE_READY;
}

#ifdef NSMB_PC
BOOL connectToParent(u32 parentIndex)
{
    u32 state;
    while ((state = linkCall(PC_LINK_CONNECT, parentIndex)) == 0)
        Net::onPacketPolling();
    if (state != 1)
        return abortSession();
    communicating = true;
    if (multiBooting) {
        WFS_InitChild(WFS_PORT, wfsCallback, wfsAllocator, NULL);
        WFS_Start();
    }
    return true;
}
#else
BOOL connectToParent(u32 parentIndex)
{
    OSTick start = OS_GetTick();
    while (!WH_EndScan()) {
        if (isTimeOver(start))
            return abortSession();
    }
    s32 state;
    do {
        state = WH_GetSystemState();
        if (state == WH_SYSSTATE_ERROR)
            return abortSession();
    } while (state != WH_SYSSTATE_IDLE);
    if (parentIndex >= parentsBssDescCount || !WH_ChildConnect(WH_CONNECTMODE_DS_CHILD, &parentsBssDesc[parentIndex]))
        return abortSession();
    start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_DATASHARING) {
        if (isTimeOver(start) || WH_GetSystemState() == WH_SYSSTATE_CONNECT_FAIL)
            return abortSession();
    }
    communicating = true;
    if (multiBooting) {
        WFS_InitChild(WFS_PORT, wfsCallback, wfsAllocator, NULL);
        WFS_Start();
    }
    return true;
}
#endif

#ifdef NSMB_PC
WMBssDesc* getParentsBssDesc()
{
    PCLinkHost hosts[PC_LINK_HOST_COUNT];
    linkCall(PC_LINK_HOSTS, (u32)hosts);
    parentsBssDescCount = 0;
    for (u32 i = 0; i < WIFI_CONSOLE_COUNT; i++) {
        WMBssDesc& desc = parentsBssDesc[i];
        MI_CpuClear8(&desc, sizeof(WMBssDesc));
        if (hosts[i].size == 0)
            continue;
        desc.length = sizeof(WMBssDesc) / sizeof(u16);
        MI_CpuCopy8(hosts[i].id, desc.bssid, WM_SIZE_BSSID);
        MI_CpuCopy8(hosts[i].info, desc.gameInfo.userGameInfo, sizeof(desc.gameInfo.userGameInfo));
        MBUserInfo* user = (MBUserInfo*)desc.gameInfo.userGameInfo;
        if (user->nameLength > MB_USER_NAME_LENGTH)
            user->nameLength = MB_USER_NAME_LENGTH;
        parentsBssDescCount++;
    }
    return parentsBssDesc;
}
#else
WMBssDesc* getParentsBssDesc()
{
    return parentsBssDesc;
}
#endif

#ifdef NSMB_PC
BOOL startChildScan(u32 ggid, u8*)
{
    if (sessionReady)
        return false;
    parentFlag = false;
    sessionGgid = ggid;
    setupLink();
    return linkCall(PC_LINK_LOOK, ggid) ? true : abortSession();
}
#else
BOOL startChildScan(u32 ggid, u8* parentMacAddress)
{
    if (sessionReady)
        return false;
    parentFlag = false;
    sessionGgid = ggid;
    WH_SetGgid(ggid);
    if (!setupSession(false))
        return false;
    WH_TurnOnPictoCatch();
    OSTick start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_IDLE) {
        if (isTimeOver(start))
            return abortSession();
    }
    if (!WH_StartScan(onParentFound, parentMacAddress, 0))
        return abortSession();
    return true;
}
#endif

void onParentFound(WMBssDesc* desc)
{
    if (CHT_IsPictochatParent(desc)) {
        pictoChatParentFlag = true;
        return;
    }
    u16 count = parentsBssDescCount;
    for (u32 i = 0; i < count; i++) {
        if (isSameConsole(parentsBssDesc[i], *desc)) {
            MI_CpuCopy8(desc, &parentsBssDesc[i], sizeof(WMBssDesc));
            return;
        }
    }
    if (count >= WIFI_CONSOLE_COUNT)
        return;
    MI_CpuCopy8(desc, &parentsBssDesc[count], sizeof(WMBssDesc));
    parentsBssDescCount++;
}

#ifdef NSMB_PC
BOOL startParent(u32 ggid, u8 maxEntries, void* gameInfo, u16 gameInfoSize)
{
    if (sessionReady)
        return false;
    parentFlag = true;
    MB::fakeChildFlag = false;
    sessionGgid = ggid;
    maxChildren = maxEntries;
    setupLink();
    PCLinkGame game;
    game.game = ggid;
    game.most = maxEntries;
    game.size = gameInfoSize < PC_LINK_INFO_SIZE ? gameInfoSize : PC_LINK_INFO_SIZE;
    MI_CpuCopy8(gameInfo, game.info, game.size);
    if (!linkCall(PC_LINK_HOST, (u32)&game))
        return abortSession();
    if (multiBooting)
        WM_SetMPFrequency(onEnableFastTransfer, 0);
    communicating = true;
    return true;
}
#else
BOOL startParent(u32 ggid, u8 maxEntries, void* gameInfo, u16 gameInfoSize)
{
    if (sessionReady)
        return false;
    parentFlag = true;
    MB::fakeChildFlag = false;
    sessionGgid = ggid;
    maxChildren = maxEntries;
    WH_SetGgid(ggid);
    if (!multiBooting && !measureOptimalChannel())
        return false;
    if (!setupSession(multiBooting))
        return false;
    if (!multiBooting)
        sessionTgid = OS_GetTickLo();
    WH_SetUserGameInfo(gameInfo, gameInfoSize);
    sessionTgid++;
    if (!WH_ParentConnect(WH_CONNECTMODE_DS_PARENT, sessionTgid, optimalChannel))
        return abortSession();
    if (multiBooting) {
        OSTick start = OS_GetTick();
        while (WM_SetMPFrequency(onEnableFastTransfer, 0) != WM_ERRCODE_OPERATING) {
            if (isTimeOver(start))
                return abortSession();
        }
        WFS_InitParent(WFS_PORT, wfsCallback, wfsAllocator, NULL, WFS_PACKET_SIZE, NULL, true);
        WFS_EnableSync(0);
        start = OS_GetTick();
        while (!isFastTransferEnabled()) {
            if (isTimeOver(start))
                return abortSession();
        }
        WFS_Start();
        start = OS_GetTick();
        while (WFS_GetStatus() != WFS_STATE_READY) {
            if (isTimeOver(start))
                return abortSession();
        }
    }
    communicating = true;
    return true;
}
#endif

BOOL isFastTransferEnabled()
{
    return fastTransfer;
}

#ifdef NSMB_PC
BOOL enableFastTransfer()
{
    fastTransfer = true;
    return true;
}
#else
BOOL enableFastTransfer()
{
    if (multiBooting)
        WFS_EnableSync(WFS_GetCurrentBitmap());
    return WM_SetMPFrequency(onEnableFastTransfer, 0) == WM_ERRCODE_OPERATING;
}
#endif

void onEnableFastTransfer(void* arg)
{
    if (((WMCallback*)arg)->errcode == WM_ERRCODE_SUCCESS)
        fastTransfer = true;
}

#ifdef NSMB_PC
BOOL enableSyncTransfer()
{
    fastTransfer = false;
    return true;
}
#else
BOOL enableSyncTransfer()
{
    if (multiBooting)
        WFS_EnableSync(0);
    return WM_SetMPFrequency(onEnableSyncTransfer, 1) == WM_ERRCODE_OPERATING;
}
#endif

void onEnableSyncTransfer(void* arg)
{
    if (((WMCallback*)arg)->errcode == WM_ERRCODE_SUCCESS)
        fastTransfer = false;
}

void initialize(OSTick timeout)
{
    heap = Memory::currentHeapPtr;
    communicating = false;
    sessionTgid = 0;
    optimalChannel = WIFI_NO_CHANNEL;
    parentFlag = false;
    MB::fakeChildFlag = false;
    fastTransfer = false;
    MB::gameInfo = NULL;
    multiBooting = isMultiBootChild();
    connectionTimeout = timeout;
    maxChildren = 3;
    sessionReady = false;
    wmEnabled = false;
}

static inline BOOL measureChannel()
{
    OSTick start = OS_GetTick();
    while (!WH_StartMeasureChannel()) {
        if (isTimeOver(start))
            return false;
    }
    start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_MEASURECHANNEL) {
        if (OS_GetTick() - start > MEASURE_TIMEOUT)
            return false;
    }
    optimalChannel = WH_GetMeasureChannel();
    return true;
}

BOOL measureOptimalChannel()
{
    if (!WH_Initialize())
        return false;
    BOOL measured = measureChannel();
    if (!finalizeWH() || !endWH())
        return false;
    return measured;
}

BOOL setupSession(BOOL multiboot)
{
    sessionReady = true;
    MI_CpuClear8(communicatingConsoles, sizeof(BOOL) * WIFI_CONSOLE_COUNT);
    MI_CpuClear8(parentsBssDesc, sizeof(WMBssDesc) * WIFI_CONSOLE_COUNT);
    communicatingConsoleCount = 1;
    pictoChatParentFlag = false;
    parentsBssDescCount = 0;
    beaconCount = 0;
    unused7E4 = 0;
    disconnectReason = 0;
    if (!WH_Initialize())
        return false;
    if (multiboot)
        WH_SetJudgeAcceptFunc(whJudgeAcceptor);
    if (WM_SetIndCallback(indicateCallback) != WM_ERRCODE_SUCCESS)
        return abortSession();
    OSTick start = OS_GetTick();
    while (WH_GetSystemState() != WH_SYSSTATE_IDLE) {
        if (isTimeOver(start))
            return abortSession();
    }
    return true;
}

// Only consoles that got the program from here.
BOOL whJudgeAcceptor(WMStartParentCallback* arg)
{
    return MBP_GetPlayerNo(arg->macAddress) != 0;
}

void wfsCallback(void*)
{
    WFS_GetStatus();
}

void* wfsAllocator(void*, u32 size, void* block)
{
    u32 flags = heap->setFlags(Heap::KEEP_FLAGS);
    heap->setFlags(flags | Heap::ALLOW_IN_INTERRUPT);
    void* allocated = NULL;
    if (block == NULL)
        allocated = heap->allocate(size, 32);
    else
        heap->deallocate(block);
    heap->setFlags(flags);
    return allocated;
}

void indicateCallback(void* arg)
{
    if (((WMIndCallback*)arg)->state == WM_STATECODE_BEACON_RECV)
        beaconCount = 2;
}

}
