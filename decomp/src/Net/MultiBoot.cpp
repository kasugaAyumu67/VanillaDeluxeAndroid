#include "Net/Net.hpp"
#include "Nitro/Mi.hpp"

#define DOWNLOAD_TIMEOUT 3600           // frames
#define DOWNLOADED_START_TIMEOUT 600

namespace Net {

void acceptChildren()
{
    if (!Wifi::isParent())
        return;
    Wifi::disableChildEntry();
    Core::selectSyncTransfer();
    Core::beginSynchronization();
}

u8* getParentBssid(u32 parentIndex)
{
    WMBssDesc* desc = Core::getParentBssDesc((u8)parentIndex);
    return desc != NULL ? desc->bssid : NULL;
}

MBUserInfo* getParentGameInfo(u32 parentIndex)
{
    WMBssDesc* desc = Core::getParentBssDesc((u8)parentIndex);
    if (desc == NULL)
        return NULL;
    MBUserInfo* user = Wifi::MB::isFakeChild() ? &Wifi::MB::getFakeChildParentGameInfo()[parentIndex].fixed.parent
                                               : (MBUserInfo*)desc->gameInfo.userGameInfo;
    return user->nameLength != 0 ? user : NULL;
}

void startMultiBootTransfer()
{
    if (connectionState != NET_PARENT_MULTIBOOT || sessionState != SESSION_WAITING)
        return;
    sessionState = SESSION_SYNCHRONIZE;
    timeoutTimer = DOWNLOAD_TIMEOUT;
}

BOOL startFakeChild()
{
    if (!isReady() || isActive())
        return false;
    shutdownWireless();
    if (!Wifi::MB::startFakeChild(ggid))
        return false;
    Core::resetSessionInfo(false);
    multiBootSession = true;
    Core::setConnectionState(NET_FAKE_CHILD_SCAN);
    return true;
}

BOOL startMultiBootParent(MBGameRegistry* gameInfo)
{
    if (!isReady() || isActive())
        return false;
    shutdownWireless();
    ((MultiBootUserParam*)gameInfo->userParam)->language = currentLanguage;
    if (!Wifi::MB::startParent(ggid, gameInfo))
        return false;
    Core::resetSessionInfo(true);
    localAid = 0;
    multiBootSession = true;
    Core::setConnectionState(NET_PARENT_MULTIBOOT);
    consoleStates[0] |= CONSOLE_PAIRED;
    return true;
}

BOOL Core::startParentBroadcast()
{
    if (!isReady() || (isActive() && connectionState != NET_PARENT_MULTIBOOT))
        return false;
    shutdownWireless();
    readUserInfo(&consoleGameInfos->user);
    consoleGameInfos->valid = true;
    if (!Wifi::startParent(ggid, maxSessionChildren, getConsoleGameInfo(0), sizeof(ConsoleInfo))) {
        consoleGameInfos->valid = false;
        return false;
    }
    resetSessionInfo(true);
    consoleStates[0] |= CONSOLE_PAIRED;
    localAid = 0;
    setConnectionState(NET_PARENT_BROADCAST);
    if (multiBootSession) {
        packetTransType = TRANSFER_TYPE_FAST_UNORDERED;
        sessionState = SESSION_SYNCHRONIZE;
    }
    startTaskManager();
    return true;
}

void Core::multiBootPairChildren()
{
    u8 count = 1;
    for (u8 aid = 1; aid < maxConsoleCount; aid++) {
        const MBPChildInfo* child = Wifi::MB::getChildInfo(aid);
        if (child != NULL) {
            consoleStates[aid] |= CONSOLE_PAIRED;
            consoleGameInfos[aid].user = child->user;
            MI_CpuCopy8(Wifi::MB::getChildMacAddress(aid), consoleGameInfos[aid].macAddress, WM_SIZE_BSSID);
            consoleGameInfos[aid].valid = true;
            count++;
        } else {
            consoleStates[aid] &= ~CONSOLE_PAIRED;
            consoleGameInfos[aid].valid = false;
        }
    }
    connectedConsoleCount = count;
}

void Core::unusedState()
{
}

void Core::parentBroadcastState()
{
    if (!(transferPacket(ACTION_PAIR) & TRANSFER_MULTIBOOT_STARVING)) {
        pairConsoles();
        if (multiBootSession && connectedConsoleCount >= expectedConsoleCount)
            acceptChildren();
    }
    if (!multiBootSession)
        return;
    s32 count = updateConnectedConsoles();
    if (sessionState != SESSION_SYNCHRONIZE)
        return;
    if (count >= expectedConsoleCount) {
        sessionState = SESSION_WAITING;
        return;
    }
    timeoutTimer++;
    if (timeoutTimer > DOWNLOADED_START_TIMEOUT)
        errorState = ERROR_CONSOLE_LEFT;
}

void Core::fakeChildState()
{
    if (sessionState != SESSION_SYNCHRONIZE)
        return;
    if (Wifi::MB::isChildReadyForBoot()) {
        Wifi::MB::terminateFakeChild();
        startChildScan();
    } else if (Wifi::MB::isChildDownloadFailed()) {
        errorState = ERROR_CONNECTION_FAILED;
    }
}

void Core::parentMultiBootState()
{
    u16 state;
    switch (sessionState) {
    case SESSION_WAITING:
        state = Wifi::MB::update(MBP_STATE_ENTRY);
        multiBootPairChildren();
        if (state == MBP_STATE_STOP)
            errorState = ERROR_MULTIBOOT;
        break;
    case SESSION_SYNCHRONIZE:
        state = Wifi::MB::update(MBP_STATE_DATASENDING);
        multiBootPairChildren();
        if (state == MBP_STATE_COMPLETE) {
            expectedConsoleCount = connectedConsoleCount;
            startParentBroadcast();
        } else if (state == MBP_STATE_STOP) {
            errorState = ERROR_MULTIBOOT;
        }
        break;
    case SESSION_COMPLETE:
        if (Wifi::MB::update(MBP_STATE_CANCEL) == MBP_STATE_STOP)
            resetConnection();
        break;
    }

    if (connectionState != NET_PARENT_MULTIBOOT)
        return;
    if (sessionState == SESSION_SYNCHRONIZE || sessionState == SESSION_COMPLETE) {
        timeoutTimer--;
        if (timeoutTimer == 0)
            errorState = ERROR_MULTIBOOT;
    }
}

}
