#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/App.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"
#ifdef NSMB_PC
extern "C" void PC_watchFrame();        // at the end of every frame: achievements
void PC_writeName(MBUserInfo* user, u32 aid);
#endif

u8 Net::currentLanguage;
bool Net::taskManagerActive;
u8 Net::localAid;
bool Net::packetOrderStability;
u8 Net::packetTransType;
u8 Net::connectionState;
u8 Net::packetTransIntegrity;
u8 Net::connectedConsoleCount;
bool Net::taskManagerBusy;
u8 Net::expectedConsoleCount;
bool Net::multiBootSession;
u8 Net::sessionState;
u8 Net::moduleState;
u8 Net::maxSessionChildren;
u8 Net::unused820;
u8 Net::unused824;
u8 Net::unused828;
u8 Net::maxConsoleCount;
u8 Net::packetFastTrans;
u8 Net::unused834;
u8 Net::unused838;
u16 Net::errorState;
u16 Net::packetTick;
u16 Net::timeoutTimer;
u16 Net::unused848;
Net::MultiBootUserParam Net::multiBootDownloadParam;
Net::ConsoleInfo* Net::consoleGameInfos;
u8* Net::consoleStates;
u32 Net::ggid;
u32 Net::randomBranchAddress;
Net::OnPacketPolling Net::onPacketPolling;
Net::OnConnectionError Net::onConnectionError;
Net::OnRenderSignalStrength Net::onRenderSignalStrength;
Heap* Net::taskManagerHeap;
u8* Net::taskManagerStack;
s32 Net::syncCount;
OSMessage Net::taskManagerMsgPool[5];
OSMutex Net::taskManagerMutex;
OSMessageQueue Net::taskManagerMsgQueue;
Net::Packet Net::sendPacket;
Net::TaskManager Net::taskManager;
OSThread Net::taskManagerThread;
u8 Net::randomCallCount;
u8 Net::marker;
u8 Net::randomShareStep;
u8 Net::packetSequencerSteps[4];
u8 Net::packetSequencerIDs[4];
u8 Net::packetSequencerBufCursors[4];
u32 Net::packetFreeBytesSendBitmap;
u8 Net::packetSequencerBufLengths[4];
Random Net::random(1);
u32 Net::packetFreeBytesRecvBitmap[4];
u8 Net::packetFreeBytes[32];
Net::PacketSequenceBuilder Net::packetSequenceBuilder;
Net::PacketSequencer Net::packetSequencers[4];

#define WIFI_TIMEOUT OS_SecondsToTicks(4)
#define CONNECT_TIMEOUT 420             // frames
#define FIND_PARENT_TIMEOUT 180
#define STOP_TIMEOUT 300
#define STABLE_FRAMES 3                 // all packets have to be from the same frame for so long

#define TASK_STACK_SIZE 0x1000
#define TASK_STACK_WARNING 0x400
#define TASK_PRIORITY 15

#define SIGNAL_ICON_ROW_SIZE 64         // bytes of the icon's upper and lower half
#define SIGNAL_ICON_COLOR 9             // the first color that is its own
#define SIGNAL_ICON_COLOR_COUNT 7

namespace Net {

enum TaskManagerMessage {
    TASK_RUN = 1,
    TASK_QUIT
};

extern const u16 signalStrengthPalette[16];
extern const u8 signalStrength0Top[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength0Bottom[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength1Top[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength1Bottom[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength2Top[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength2Bottom[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength3Top[SIGNAL_ICON_ROW_SIZE];
extern const u8 signalStrength3Bottom[SIGNAL_ICON_ROW_SIZE];

u8 multiBootParentBssid[WM_SIZE_BSSID] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
const void* const signalStrengthGraphics[4][2] = {
    { signalStrength0Top, signalStrength0Bottom },
    { signalStrength1Top, signalStrength1Bottom },
    { signalStrength2Top, signalStrength2Bottom },
    { signalStrength3Top, signalStrength3Bottom }
};

static inline void readInput()
{
    sendPacket.keys = Input::readKeys();
    TPData point;
    Input::readTouchPad(&point);
    sendPacket.padTouch = point.touch;
    sendPacket.padX = point.x;
    sendPacket.padY = point.y;
}

bool assert(int condition)
{
    if (condition)
        return true;
    errorState |= ERROR_WIRELESS;
    return Wifi::isMultiBootChild();
}

u32 getRandom12()
{
    randomBranchAddress = (u32)__builtin_return_address(0);
    randomCallCount++;
    return (random.update() & 0x7FFFFFFF) >> 19;
}

u32 getRandom()
{
    randomBranchAddress = (u32)__builtin_return_address(0);
    randomCallCount++;
    return random.update();
}

bool syncRandomFull()
{
    return Core::shareRandomSeed();
}

void syncRandomFast()
{
    new (&random) Random(packetTick);
    randomCallCount++;
    random.update();
    randomCallCount = 0;
}

void clearUnused2A()
{
    setPacketByte(PACKET_UNUSED_2A, 0);
}

bool checkMarker(u32 index)
{
    return Core::checkMarker(index);
}

void clearMarker(u32 index)
{
    Core::clearMarker(index);
}

void setMarker(u32 index)
{
    Core::setMarker(index);
}

TPData getConsoleTouchPad(s32 aid)
{
    TPData point;
    const Packet* packet = getPacket(aid);
    if (packet != NULL) {
        point.touch = packet->padTouch;
        point.x = packet->padX;
        point.y = packet->padY;
        point.validity = TP_VALIDITY_VALID;
    } else {
        point.touch = false;
        point.x = 0xFF;
        point.y = 0xFF;
        point.validity = TP_VALIDITY_INVALID_XY;
    }
    return point;
}

u16 getConsoleKeys(s32 aid)
{
    const Packet* packet = getPacket(aid);
    return packet != NULL ? packet->keys : 0;
}

void renderSignalStrengthIcon(u32 charName, u32 paletteSlot, u8 subScreen)
{
    if (!(moduleState & MODULE_INITIALIZED))
        return;
    if (!isConnected() && !Wifi::isWMInitialized())
        return;
    const void* const* icon = signalStrengthGraphics[Wifi::getLinkLevel()];
    uploadSignalStrengthIcon((void*)(subScreen ? GXS_VRAM_OBJ : GX_VRAM_OBJ), icon[0], icon[1], charName, subScreen);
    onRenderSignalStrength(charName, paletteSlot);
}

void uploadSignalStrengthPalette(u32 charName, u32 paletteSlot, u8 subScreen)
{
    if (!isConnected() && !Wifi::isWMInitialized())
        return;
    const u16* colors = &signalStrengthPalette[SIGNAL_ICON_COLOR];
    u32 offset = paletteSlot * sizeof(signalStrengthPalette) + SIGNAL_ICON_COLOR * sizeof(u16);
    if (subScreen)
        GXS_LoadOBJPltt(colors, offset, SIGNAL_ICON_COLOR_COUNT * sizeof(u16));
    else
        GX_LoadOBJPltt(colors, offset, SIGNAL_ICON_COLOR_COUNT * sizeof(u16));
}

void uploadSignalStrengthIcon(void* charPtr, const void* iconTop, const void* iconBottom, u32 charName, u8 subScreen)
{
    s32 mode = subScreen ? GXS_GetOBJVRamModeChar() : GX_GetOBJVRamModeChar();
    if (mode == GX_OBJVRAMMODE_CHAR_2D) {
        u8* to = (u8*)charPtr + charName * 32;
        MIi_CpuCopyFast(iconTop, to, SIGNAL_ICON_ROW_SIZE);
        MIi_CpuCopyFast(iconBottom, to + 32 * 32, SIGNAL_ICON_ROW_SIZE);
        return;
    }

    u32 charNameSize;
    switch (mode) {
    case GX_OBJVRAMMODE_CHAR_1D_64K:
        charNameSize = 64;
        break;
    case GX_OBJVRAMMODE_CHAR_1D_128K:
        charNameSize = 128;
        break;
    case GX_OBJVRAMMODE_CHAR_1D_256K:
        charNameSize = 256;
        break;
    default:
        charNameSize = 32;
        break;
    }
    u8* to = (u8*)charPtr + charName * charNameSize;
    MIi_CpuCopyFast(iconTop, to, SIGNAL_ICON_ROW_SIZE);
    MIi_CpuCopyFast(iconBottom, to + SIGNAL_ICON_ROW_SIZE, SIGNAL_ICON_ROW_SIZE);
}

u8 getPacketByte(s32 aid, u32 offset)
{
    const Packet* packet = getPacket(aid);
    if (packet == NULL || (packet->action & ACTION_TYPE_MASK) != ACTION_TRANSFER)
        return 0;
    return packet->data[offset];
}

void setPacketByte(u32 offset, u8 data)
{
    sendPacket.data[offset] = data;
}

u16 getPacketTick(s32 aid)
{
    const Packet* packet = getPacket(aid);
    return packet != NULL ? packet->tick : 0;
}

PacketAction getPacketAction(s32 aid)
{
    const Packet* packet = getPacket(aid);
    return packet != NULL ? (PacketAction)packet->action : ACTION_NONE;
}

Packet* getPacket(s32 aid)
{
    if (isConnected()) {
        Packet* packet = (Packet*)Wifi::getSharedData(aid);
        if (packet != NULL)
            return packet;
    }
    return aid == localAid ? &sendPacket : NULL;
}

u32 getMultiBootGgid()
{
    const u8* ssid = MB_GetMultiBootParentBssDesc()->ssid;
    return ssid[0] | ssid[1] << 8 | ssid[2] << 16 | ssid[3] << 24;
}

bool hasMultiBootChildren()
{
    for (s32 aid = 0; aid < maxConsoleCount; aid++) {
        if (consoleGameInfos[aid].multiBootChild)
            return true;
    }
    return false;
}

void Core::selectSyncTransfer()
{
    if (Wifi::isParent())
        Wifi::enableSyncTransfer();
    packetTransType = TRANSFER_TYPE_SYNC;
    packetFastTrans = FAST_TRANSFER_DONE;
}

void Core::selectFastTransfer(PacketTransferType type)
{
    if (type == packetTransType)
        return;
    if (Wifi::isParent())
        Wifi::enableFastTransfer();
    packetTransType = type;
    if (type == TRANSFER_TYPE_FAST_UNORDERED) {
        packetOrderStability = false;
        packetTransIntegrity = INTEGRITY_STREAM;
    }
    setConnectionState(NET_FAST_TRANSFER);
}

void Core::setFastTransfer(PacketFastTransfer type)
{
    if (!Wifi::isMultiBootChild())
        return;
    if (connectionState == NET_SYNC_TRANSFER || connectionState == NET_FAST_TRANSFER)
        packetFastTrans = type;
}

void setTaskFastTransfer()
{
    OS_LockMutex(&taskManagerMutex);
    if (packetTransType == TRANSFER_TYPE_FAST_ORDERED)
        Core::setFastTransfer(FAST_TRANSFER_UNORDERED);
    OS_UnlockMutex(&taskManagerMutex);
}

void Core::revertTaskFastTransfer()
{
    if (!taskManagerBusy && Wifi::isMultiBootChild())
        selectSyncTransfer();
}

void revertFastTransfer(PacketFastTransfer type)
{
    if (isConnected() && packetTransType != TRANSFER_TYPE_FAST_UNORDERED)
        Core::setFastTransfer(type);
}

BOOL isTaskDone(s32 taskID)
{
    if (taskID >= 0)
        return taskManager.validateTask(taskID);
    return taskManager.validateAllTasks() && !taskManagerBusy;
}

s32 scheduleTask(TaskFunction function, void* arg, u32 timeout, PacketFastTransfer fastTransfer)
{
    if (!isConnected()) {
        function(arg);
        return 1;
    }
    s32 taskID = taskManager.scheduleTask(function, arg, timeout);
    if (taskID >= 0) {
        Core::setFastTransfer(fastTransfer);
        OS_SendMessage(&taskManagerMsgQueue, (OSMessage)TASK_RUN, OS_MESSAGE_NOBLOCK);
    }
    return taskID;
}

void Core::stopTaskManager()
{
    if (!taskManagerActive)
        return;
    OS_JamMessage(&taskManagerMsgQueue, (OSMessage)TASK_QUIT, OS_MESSAGE_BLOCK);
    while (!OS_IsThreadTerminated(&taskManagerThread)) {
    }
    if (taskManagerStack != NULL) {
        Memory::deallocate(taskManagerHeap, taskManagerStack);
        taskManagerStack = NULL;
    }
    taskManagerBusy = false;
    taskManagerActive = false;
}

void Core::startTaskManager()
{
    OS_InitMessageQueue(&taskManagerMsgQueue, taskManagerMsgPool, 5);
    taskManagerHeap = Memory::currentHeapPtr;
    taskManagerStack = (u8*)Memory::allocate(taskManagerHeap, TASK_STACK_SIZE, -4);
    OS_CreateThread(&taskManagerThread, taskManagerProc, NULL, taskManagerStack + TASK_STACK_SIZE, TASK_STACK_SIZE,
                    TASK_PRIORITY);
    OS_SetThreadStackWarningOffset(&taskManagerThread, TASK_STACK_WARNING);
    Memory::setThreadHeap(&taskManagerThread, Memory::currentHeapPtr);
    OS_WakeupThreadDirect(&taskManagerThread);
    taskManagerActive = true;
}

void Core::taskManagerProc(void*)
{
    while (true) {
        OSMessage message;
        if (!OS_ReceiveMessage(&taskManagerMsgQueue, &message, OS_MESSAGE_NOBLOCK)) {
            if (taskManagerBusy) {
                OS_LockMutex(&taskManagerMutex);
                taskManagerBusy = false;
                revertTaskFastTransfer();
                OS_UnlockMutex(&taskManagerMutex);
            }
            OS_ReceiveMessage(&taskManagerMsgQueue, &message, OS_MESSAGE_BLOCK);
        }
        taskManagerBusy = true;
        if (message == (OSMessage)TASK_RUN)
            taskManager.execute();
        else if (message == (OSMessage)TASK_QUIT)
            return;
    }
}

void Core::beginSyncTransfer()
{
    MI_CpuClear8(sendPacket.data, sizeof(sendPacket.data));
    setConnectionState(NET_SYNC_TRANSFER);
}

void Core::beginSynchronization()
{
    localAid = Wifi::getCurrentAid();
    packetTransIntegrity = INTEGRITY_STREAM;
    packetOrderStability = true;
    setConnectionState(NET_SYNCHRONIZING);
}

BOOL connectToParent(u32 parentIndex)
{
    const WMBssDesc* parents = Wifi::MB::isFakeChild() ? Wifi::MB::getFakeChildParentsBssDesc() : Wifi::getParentsBssDesc();
    if (parentIndex >= NET_NO_PARENT) {
        for (u8 i = 0; i < WIFI_CONSOLE_COUNT; i++) {
            if (parents[i].length != 0) {
                parentIndex = i;
                break;
            }
        }
        if (parentIndex >= NET_NO_PARENT)
            return false;
    }

    if (Wifi::MB::isFakeChild()) {
        if (!Wifi::MB::connectFakeChild(parentIndex))
            return false;
        MI_CpuCopy8(parents[parentIndex].bssid, multiBootParentBssid, WM_SIZE_BSSID);
        sessionState = SESSION_SYNCHRONIZE;
        return true;
    }
    if (!Wifi::connectToParent(parentIndex)) {
        errorState = ERROR_NO_PARENT;
        return false;
    }
    sessionState = SESSION_SYNCHRONIZE;
    timeoutTimer = CONNECT_TIMEOUT;
    return true;
}

WMBssDesc* Core::getParentBssDesc(u32 parentIndex)
{
    if (parentIndex >= WIFI_CONSOLE_COUNT)
        return NULL;
    WMBssDesc* parents = Wifi::MB::isFakeChild() ? Wifi::MB::getFakeChildParentsBssDesc() : Wifi::getParentsBssDesc();
    return parents[parentIndex].length != 0 ? &parents[parentIndex] : NULL;
}

void Core::resetConnection()
{
    connectionState = NET_STOPPED;
    sessionState = SESSION_WAITING;
    packetTransIntegrity = INTEGRITY_NONE;
    multiBootSession = false;
    connectedConsoleCount = 1;
    expectedConsoleCount = 0;
    localAid = 0;
    MI_CpuFill8(multiBootParentBssid, 0xFF, WM_SIZE_BSSID);
    MI_CpuClear8(consoleStates, maxConsoleCount);
    unused834 = 0;
    OSOwnerInfo owner;
    OS_GetOwnerInfo(&owner);
    currentLanguage = owner.language;
}

void stopConnection()
{
    switch (connectionState) {
    case NET_STOPPED:
        return;
    case NET_PARENT_MULTIBOOT:
        sessionState = SESSION_COMPLETE;
        timeoutTimer = STOP_TIMEOUT;
        return;
    case NET_UNUSED:
        sessionState = SESSION_INVALID;
        timeoutTimer = STOP_TIMEOUT;
        return;
    case NET_FAKE_CHILD_SCAN:
        Wifi::MB::terminateFakeChild();
        break;
    default:
        Wifi::terminateSession();
        break;
    }
    Core::stopTaskManager();
    Core::resetConnection();
}

void Core::readUserInfo(MBUserInfo* info)
{
    OSOwnerInfo owner;
    OS_GetOwnerInfo(&owner);
    info->favoriteColor = owner.favoriteColor;
    info->playerNo = localAid;
    info->nameLength = owner.nickNameLength;
    MI_CpuCopy8(owner.nickName, info->name, sizeof(info->name));
#ifdef NSMB_PC
    PC_writeName(info, localAid);
#endif
}

void Core::resetSessionInfo(BOOL populateParentInfo)
{
    errorState = 0;
    packetTick = 0;
    connectedConsoleCount = 1;
    localAid = 0;
    packetOrderStability = false;
    packetTransType = TRANSFER_TYPE_SYNC;
    packetFastTrans = FAST_TRANSFER_DONE;
    if (populateParentInfo) {
        readUserInfo(&consoleGameInfos->user);
        OS_GetMacAddress(consoleGameInfos->macAddress);
        consoleGameInfos->multiBootChild = false;
        consoleGameInfos->valid = true;
        MI_CpuClear8(&consoleGameInfos[1], (maxConsoleCount - 1) * sizeof(ConsoleInfo));
    } else {
        MI_CpuClear8(consoleGameInfos, maxConsoleCount * sizeof(ConsoleInfo));
    }
    MI_CpuClear8(consoleStates, maxConsoleCount);
    MI_CpuClear8(&sendPacket, sizeof(sendPacket));
    clearPacket();
}

BOOL shutdownWireless()
{
    if (!isActive() && Wifi::isWMInitialized())
        return Wifi::shutdownWM();
    return true;
}

BOOL initializeWireless()
{
    if (!isActive() && !Wifi::isWMInitialized())
        return Wifi::initializeWM();
    return true;
}

BOOL Core::startChildScan()
{
    if (!isReady() || (isActive() && connectionState != NET_FAKE_CHILD_SCAN))
        return false;
    shutdownWireless();
    if (Wifi::isMultiBootChild())
        MI_CpuCopy8(MB_GetMultiBootParentBssDesc()->bssid, multiBootParentBssid, WM_SIZE_BSSID);
    if (!Wifi::startChildScan(ggid, multiBootParentBssid))
        return false;
    resetSessionInfo(false);
    setConnectionState(NET_CHILD_SCAN);
    if (multiBootSession)
        packetTransType = TRANSFER_TYPE_FAST_UNORDERED;
    startTaskManager();
    return true;
}

void Core::setConnectionState(ConnectionState state)
{
    connectionState = state;
    sessionState = SESSION_WAITING;
    timeoutTimer = 0;
}

// Sees to it that the packets of all consoles come and are from the same frame. For a start, all send ACTION_SYNCHRONIZE
// and take over the parent's frame number.
void Core::stabilizeTransfer()
{
    for (u8 aid = 0; aid < maxConsoleCount; aid++) {
        if ((consoleStates[aid] & CONSOLE_PAIRED) && !(consoleStates[aid] & CONSOLE_RECEIVED)) {
            errorState |= ERROR_CONSOLE_0_LOST << aid;
            return;
        }
    }

    if (isTransferStable()) {
        if (!packetOrderStability) {
            packetTransIntegrity = INTEGRITY_STREAM;
            return;
        }
        u16 tick = getPacketTick(0);
        for (u8 aid = 1; aid < maxConsoleCount; aid++) {
            if ((consoleStates[aid] & CONSOLE_PAIRED) && getPacketTick(aid) != tick)
                errorState |= ERROR_OUT_OF_SYNC;
        }
        return;
    }

    if (!packetOrderStability || getPacketAction(0) != ACTION_SYNCHRONIZE)
        return;
    u16 tick = getPacketTick(0);
    bool inOrder = true;
    for (u8 aid = 1; aid < maxConsoleCount; aid++) {
        if ((consoleStates[aid] & CONSOLE_PAIRED) &&
            (getPacketTick(aid) != tick || getPacketAction(aid) != ACTION_SYNCHRONIZE)) {
            inOrder = false;
            break;
        }
    }
    if (!inOrder) {
        syncCount = 0;
        packetTick = tick;
        return;
    }
    syncCount++;
    if (syncCount >= STABLE_FRAMES) {
        packetTransIntegrity = INTEGRITY_ORDER;
        syncCount = 0;
    }
}

void Core::pairConsoles()
{
    u8 count = 0;
    for (u8 aid = 0; aid < maxConsoleCount; aid++) {
        if (Wifi::isConsoleCommunicating(aid) && consoleGameInfos[aid].valid) {
            consoleStates[aid] |= CONSOLE_PAIRED;
            count++;
        } else {
            consoleStates[aid] &= ~CONSOLE_PAIRED;
        }
    }
    if (count >= 1) {
        connectedConsoleCount = count;
    } else {
        connectedConsoleCount = 1;
        consoleStates[localAid] |= CONSOLE_PAIRED;
    }
}

// Sends this frame's packet and waits for the others'.
u32 Core::transferPacket(PacketAction action)
{
    u32 flags = 0;
    sendPacket.action = action;
    if (packetTransType == TRANSFER_TYPE_FAST_UNORDERED && Wifi::isMultiBootChild())
        return flags;
    while (!Wifi::updateSharedData(&sendPacket)) {
        if (Wifi::hasErrorOccurred()) {
            for (u8 aid = 0; aid < maxConsoleCount; aid++)
                consoleStates[aid] &= ~CONSOLE_RECEIVED;
            if (!multiBootSession && packetTransIntegrity < INTEGRITY_STREAM)
                errorState = ERROR_CONNECTION_FAILED;
            else
                errorState = ERROR_CONNECTION_LOST;
            return 0;
        }
        if (packetTransType == TRANSFER_TYPE_FAST_UNORDERED)
            return 0;
        if (multiBootSession && packetTransIntegrity < INTEGRITY_STREAM)
            return TRANSFER_MULTIBOOT_STARVING;
        onPacketPolling();
        App::updateSleep();
    }

    u8 doneCount = 0;
    for (u8 aid = 0; aid < maxConsoleCount; aid++) {
        const Packet* packet = (Packet*)Wifi::getSharedData(aid);
        if (packet == NULL) {
            consoleStates[aid] &= ~CONSOLE_RECEIVED;
            continue;
        }
        switch (packet->action) {
        case ACTION_PAIR: {
            const ConsoleInfo* info = (const ConsoleInfo*)packet->data;
            consoleGameInfos[aid].user = info->user;
#ifdef NSMB_PC
            if (info->user.nameLength > MB_USER_NAME_LENGTH)
                consoleGameInfos[aid].user.nameLength = MB_USER_NAME_LENGTH;
#endif
            MI_CpuCopy8(info->macAddress, consoleGameInfos[aid].macAddress, WM_SIZE_BSSID);
            consoleGameInfos[aid].multiBootChild = info->multiBootChild;
            consoleGameInfos[aid].valid = true;
            break;
        }
        case ACTION_SYNCHRONIZE:
            if (aid == 0 && connectionState == NET_CHILD_SCAN && sessionState == SESSION_COMPLETE)
                flags |= TRANSFER_PARENT_SYNCHRONIZING;
            break;
        case ACTION_FAST_ORDERED:
            flags |= TRANSFER_FAST_ORDERED;
            break;
        case ACTION_FAST_UNORDERED:
            flags |= TRANSFER_FAST_UNORDERED;
            break;
        case ACTION_TRANSFER_DONE:
            doneCount++;
            break;
        }
        consoleStates[aid] |= CONSOLE_RECEIVED;
    }
    if (doneCount == connectedConsoleCount)
        flags |= TRANSFER_ALL_DONE;
    return flags;
}

void Core::fastTransferState()
{
    u32 flags = 0;
    switch (sessionState) {
    case SESSION_WAITING:
        if (packetFastTrans != FAST_TRANSFER_DONE) {
            flags = transferPacket(getFastTransferAction(ACTION_TRANSFER_DONE));
            stabilizeTransfer();
            break;
        }
        sessionState = SESSION_SYNCHRONIZE;
        // fallthrough
    case SESSION_SYNCHRONIZE:
        flags = transferPacket(ACTION_TRANSFER_DONE);
        stabilizeTransfer();
        break;
    }

    if (flags & TRANSFER_ALL_DONE) {
        if (!Wifi::isMultiBootChild())
            selectSyncTransfer();
        beginSynchronization();
        return;
    }
    if (!(flags & TRANSFER_FAST_UNORDERED))
        return;
    OS_LockMutex(&taskManagerMutex);
    if (packetTransType == TRANSFER_TYPE_FAST_ORDERED) {
        packetTransType = TRANSFER_TYPE_FAST_UNORDERED;
        packetOrderStability = false;
        packetTransIntegrity = INTEGRITY_STREAM;
    }
    OS_UnlockMutex(&taskManagerMutex);
}

void Core::childScanState()
{
    switch (sessionState) {
    case SESSION_WAITING:
        if (multiBootSession && !connectToParent(NET_NO_PARENT)) {
            timeoutTimer++;
            if (timeoutTimer > FIND_PARENT_TIMEOUT)
                errorState = ERROR_NO_PARENT;
        }
        break;
    case SESSION_SYNCHRONIZE:
        if (Wifi::isWFSReady()) {
            sessionState = SESSION_COMPLETE;
            localAid = Wifi::getCurrentAid();
            selectSyncTransfer();
        } else {
            timeoutTimer--;
            if (timeoutTimer == 0)
                errorState = ERROR_WIRELESS;
        }
        break;
    case SESSION_COMPLETE: {
        u32 flags = transferPacket(ACTION_PAIR);
        if (flags & TRANSFER_MULTIBOOT_STARVING)
            break;
        pairConsoles();
        if (flags & TRANSFER_PARENT_SYNCHRONIZING)
            beginSynchronization();
        else if (!(consoleStates[0] & CONSOLE_RECEIVED) && multiBootSession)
            errorState |= ERROR_PARENT_SILENT;
        break;
    }
    }
    if (multiBootSession)
        updateConnectedConsoles();
}

void update()
{
    readInput();
    switch (connectionState) {
    case NET_PARENT_MULTIBOOT:
        Core::parentMultiBootState();
        break;
    case NET_FAKE_CHILD_SCAN:
        Core::fakeChildState();
        break;
    case NET_PARENT_BROADCAST:
        Core::parentBroadcastState();
        break;
    case NET_CHILD_SCAN:
        Core::childScanState();
        break;
    case NET_SYNCHRONIZING:
        Core::transferPacket(ACTION_SYNCHRONIZE);
        Core::stabilizeTransfer();
        if (isTransferStable())
            Core::beginSyncTransfer();
        break;
    case NET_SYNC_TRANSFER: {
        u32 flags = Core::transferPacket(Core::getFastTransferAction(ACTION_TRANSFER));
        Core::stabilizeTransfer();
        if (flags & TRANSFER_FAST_ORDERED)
            Core::selectFastTransfer(TRANSFER_TYPE_FAST_ORDERED);
        else if (flags & TRANSFER_FAST_UNORDERED)
            Core::selectFastTransfer(TRANSFER_TYPE_FAST_UNORDERED);
        break;
    }
    case NET_FAST_TRANSFER:
        Core::fastTransferState();
        break;
    case NET_UNUSED:
        Core::unusedState();
        break;
    }
    Core::processRecvPacket();
    if (!isConnected())
        return;

    if (packetTransIntegrity >= INTEGRITY_STREAM) {
        if (!(consoleStates[0] & CONSOLE_RECEIVED))
            errorState |= ERROR_PARENT_LOST;
        else if (!(consoleStates[localAid] & CONSOLE_RECEIVED))
            errorState |= ERROR_CHILD_LOST;
        if (Wifi::hasErrorOccurred() && packetTransType != TRANSFER_TYPE_SYNC)
            errorState |= ERROR_WIRELESS;
    }
    if ((errorState & ~ERROR_CONNECTION_FAILED) == 0)
        return;
    if (connectionState == NET_PARENT_MULTIBOOT)
        Wifi::MB::update(MBP_STATE_CANCEL);
    else if (Wifi::MB::isFakeChild())
        Wifi::MB::terminateFakeChild();
    else
        Wifi::terminateSession();
    Core::stopTaskManager();
    connectionState = NET_ERROR;
    if (onConnectionError != NULL)
        onConnectionError();
}

void updatePacket()
{
#ifdef NSMB_PC
    PC_watchFrame();
#endif
    if (!(moduleState & MODULE_INITIALIZED))
        return;
    packetTick++;
    Core::processSendPacket();
    sendPacket.tick = packetTick;
    if (connectionState == NET_PARENT_BROADCAST || connectionState == NET_CHILD_SCAN) {
        ConsoleInfo* info = (ConsoleInfo*)sendPacket.data;
        Core::readUserInfo(&info->user);
        OS_GetMacAddress(info->macAddress);
        info->multiBootChild = Wifi::isMultiBootChild();
    }
    sendPacket.action = ACTION_NONE;
}

void setHandlers(OnPacketPolling packetPolling, OnConnectionError connectionError,
                 OnRenderSignalStrength renderSignalStrength)
{
    if (isConnected())
        return;
    onPacketPolling = packetPolling;
    onConnectionError = connectionError;
    onRenderSignalStrength = renderSignalStrength;
    moduleState |= MODULE_HANDLERS_SET;
}

void initialize(s8 maxConsoles)
{
    Wifi::initialize(WIFI_TIMEOUT);
    Core::initPacket();
    errorState = 0;
    packetTick = 0;
    maxConsoleCount = NET_CONSOLE_COUNT;
    maxSessionChildren = maxConsoles - 1;
    timeoutTimer = 0;
    unused848 = 0;
    connectionState = NET_STOPPED;
    sessionState = SESSION_WAITING;
    packetTransIntegrity = INTEGRITY_NONE;
    connectedConsoleCount = 1;
    expectedConsoleCount = 0;
    localAid = 0;
    if (Wifi::isMultiBootChild()) {
        multiBootSession = true;
        MI_CpuCopy8(Wifi::MB::getDownloadParameter(), &multiBootDownloadParam, sizeof(multiBootDownloadParam));
        currentLanguage = multiBootDownloadParam.language;
    } else {
        multiBootSession = false;
        MI_CpuClear8(&multiBootDownloadParam, sizeof(multiBootDownloadParam));
        OSOwnerInfo owner;
        OS_GetOwnerInfo(&owner);
        currentLanguage = owner.language;
    }
    packetOrderStability = false;
    packetTransType = TRANSFER_TYPE_SYNC;
    packetFastTrans = FAST_TRANSFER_DONE;
    unused838 = 0;
    unused828 = 0;
    unused820 = 1;
    unused834 = 0;
    unused824 = 0;
    consoleGameInfos = (ConsoleInfo*)Memory::allocate(maxConsoleCount * sizeof(ConsoleInfo), 32);
    MI_CpuClear8(consoleGameInfos, maxConsoleCount * sizeof(ConsoleInfo));
    consoleStates = (u8*)Memory::allocate(maxConsoleCount, 4);
    MI_CpuClear8(consoleStates, maxConsoleCount);
    MI_CpuClear8(&sendPacket, sizeof(sendPacket));
    sendPacket.action = ACTION_NONE;
    readInput();
    moduleState |= MODULE_INITIALIZED;
}

}
