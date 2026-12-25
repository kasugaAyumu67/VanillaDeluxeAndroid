#pragma once

#include "Graphics/FontBase.hpp"
#include "Nitro/Mi.hpp"

// Room for a string of its own.
class FontCache : public FontBase {
public:
    u32 copy;                       // 1: put the string there at its end
    u16* srcPtr;
    bool success;                   // it fit
    u8 pad[3];                      // the classes made from it don't start in here

    FontCache();
    virtual ~FontCache();
    virtual void onStringDispatched();
    virtual u32 getCacheSize() = 0;                             // bytes
    virtual u16* getCachePtr() = 0;

    bool processString(u16* string);                            // copies it; false when it was cut
    bool processString(FontCache* from);
    void processString(u32 copy, u16* string);

    void clear()
    {
        u32 size = getCacheSize();
        MI_CpuClear8(getCachePtr(), size);
    }
};
CHECK_SIZEOF(FontCache, 0x24);

// A whole message.
class StringCache : public FontCache {
public:
    u16 stringCache[128];

    StringCache();
    virtual ~StringCache();
    virtual u32 getCacheSize();
    virtual u16* getCachePtr();
};
CHECK_SIZEOF(StringCache, 0x124);

class NicknameCache : public FontCache {
public:
    u16 nicknameCache[11];

    NicknameCache();
    virtual ~NicknameCache();
    virtual u32 getCacheSize();
    virtual u16* getCachePtr();

    void stringifyNickname();                                   // the console owner's
    void stringifyOtherName(u16* name, u32 length);
};
CHECK_SIZEOF(NicknameCache, 0x3C);

class NumberCache : public FontCache {
public:
    u16 numberCache[11];

    NumberCache();
    virtual ~NumberCache();
    virtual u32 getCacheSize();
    virtual u16* getCachePtr();

    void stringifyNumber(u32 number);

    static const u16 numberTable[10];                           // the digits
};
CHECK_SIZEOF(NumberCache, 0x3C);

// For a piece of text that messages can contain.
class GenericCache : public FontCache {
public:
    u16 genericCache[32];

    GenericCache();
    virtual ~GenericCache();
    virtual u32 getCacheSize();
    virtual u16* getCachePtr();
};
CHECK_SIZEOF(GenericCache, 0x64);
