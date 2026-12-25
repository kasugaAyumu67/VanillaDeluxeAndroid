#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

struct OSiConsoleSettings {             // the start of the system copies them there
    u8 version[2];
    u8 favoriteColor : 4;
    u8 : 4;
    u8 birthMonth;
    u8 birthDay;
    u8 unk5;
    u16 nickName[10];
    u8 nickNameLength;
    u8 unk1B;
    u16 comment[26];
    u8 commentLength;
    u8 unk51[0x13];
    u8 language : 3;
    u8 : 5;
    u8 unk65[0xF];
    u8 macAddress[6];
};
#define OS_CONSOLE_SETTINGS ((OSiConsoleSettings*)0x027FFC80)

void OS_GetOwnerInfo(OSOwnerInfo* info)
{
    const OSiConsoleSettings* settings = OS_CONSOLE_SETTINGS;
    info->language = settings->language;
    info->favoriteColor = settings->favoriteColor;
    info->birthMonth = settings->birthMonth;
    info->birthDay = settings->birthDay;
    info->nickNameLength = settings->nickNameLength;
    info->commentLength = settings->commentLength;
    MIi_CpuCopy16(settings->nickName, info->nickName, sizeof(info->nickName));
    MIi_CpuCopy16(settings->comment, info->comment, sizeof(info->comment));
}

void OS_GetMacAddress(u8* address)
{
    MI_CpuCopy8(OS_CONSOLE_SETTINGS->macAddress, address, sizeof(OS_CONSOLE_SETTINGS->macAddress));
}
