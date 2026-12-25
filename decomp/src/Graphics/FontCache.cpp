#include "Graphics/FontCache.hpp"
#include "Nitro/Os.hpp"
#ifdef NSMB_PC
#include "Net/Net.hpp"
#include "PC/Link.hpp"
#endif

#define NICKNAME_LENGTH 10

const u16 NumberCache::numberTable[10] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9' };

u16* NumberCache::getCachePtr()
{
    return numberCache;
}

u32 NumberCache::getCacheSize()
{
    return sizeof(numberCache);
}

void NumberCache::stringifyNumber(u32 number)
{
    clear();
    if (number == 0) {
        numberCache[0] = numberTable[0];
        return;
    }

    u16 digits[10];                 // the last one first
    s32 last = 0;
    for (; last < 10; last++) {
        digits[last] = numberTable[number % 10];
        number /= 10;
        if (number == 0)
            break;
    }
    for (u16* to = numberCache; to < &numberCache[10] && last >= 0; to++, last--)
        *to = digits[last];
}

NumberCache::~NumberCache()
{
}

NumberCache::NumberCache()
{
}

u16* GenericCache::getCachePtr()
{
    return genericCache;
}

u32 GenericCache::getCacheSize()
{
    return sizeof(genericCache);
}

GenericCache::~GenericCache()
{
}

GenericCache::GenericCache()
{
}

u16* NicknameCache::getCachePtr()
{
    return nicknameCache;
}

u32 NicknameCache::getCacheSize()
{
    return sizeof(nicknameCache);
}

void NicknameCache::stringifyOtherName(u16* name, u32 length)
{
    clear();
    if (length > NICKNAME_LENGTH)
        length = NICKNAME_LENGTH;
    for (u32 i = 0; i < length; i++)
        nicknameCache[i] = name[i];
}

void NicknameCache::stringifyNickname()
{
#ifdef NSMB_PC
    MBUserInfo user;
    PC_writeName(&user, Net::localAid);
    stringifyOtherName(user.name, user.nameLength);
#else
    OSOwnerInfo info;
    OS_GetOwnerInfo(&info);
    u32 length = info.nickNameLength;
    clear();
    for (u32 i = 0; i < length; i++)
        nicknameCache[i] = info.nickName[i];
#endif
}

NicknameCache::~NicknameCache()
{
}

NicknameCache::NicknameCache()
{
}

u16* StringCache::getCachePtr()
{
    return stringCache;
}

u32 StringCache::getCacheSize()
{
    return sizeof(stringCache);
}

StringCache::~StringCache()
{
}

StringCache::StringCache()
{
}

void FontCache::onStringDispatched()
{
    if (copy != 1)
        return;
    u16* cache = getCachePtr();
    u32 cacheSize = getCacheSize();
    u32 size = (u8*)charPtr - (u8*)srcPtr;
    bool fits = size + sizeof(u16) <= cacheSize;
    if (!fits)
        size = cacheSize - 1;
    clear();
    MI_CpuCopy8(srcPtr, cache, size);
    if (!fits)
        success = false;
}

void FontCache::processString(u32 copy, u16* string)
{
    reset();
    setCharPtr(string);
    success = true;
    srcPtr = string;
    this->copy = copy;
    while (processNextChar(false))
        ;
    this->copy = 0;
    srcPtr = NULL;
}

bool FontCache::processString(FontCache* from)
{
    processString(1, from->getCachePtr());
    return success;
}

bool FontCache::processString(u16* string)
{
    processString(1, string);
    return success;
}

FontCache::~FontCache()
{
}

FontCache::FontCache()
    : copy(0), success(false)
{
}
