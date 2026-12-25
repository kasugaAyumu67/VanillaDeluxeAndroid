#include "Graphics/Font.hpp"
#include "Graphics/MenuText.hpp"
#include "System/FS.hpp"

void MenuText::unloadFile()
{
    FS::unloadFile(bmg);
    bmg = NULL;
}

void MenuText::loadFile(u32 scriptFile)
{
    bmg = FS::loadExtFile(Font::getScriptFileID(scriptFile));
    clear();
}

MenuText::~MenuText()
{
}

MenuText::MenuText() :
    bmg(NULL),
    drawFunction(NULL),
    x(0),
    y(0),
    x2(0),
    y2(0),
    loadingTimer(-1),
    loadingFrame(-1)
{
}

u16* CharacterCache::getCachePtr()
{
    return cache;
}

u32 CharacterCache::getCacheSize()
{
    return sizeof(cache);
}

void CharacterCache::setCharacter(u32 character)
{
    clear();
    cache[0] = character;
    cache[1] = 0;
}

CharacterCache::~CharacterCache()
{
}

CharacterCache::CharacterCache()
{
}
