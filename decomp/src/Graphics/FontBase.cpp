#include "Graphics/FontBase.hpp"

void FontBase::restoreLink()
{
    charPtr = *linkStack.peek();
    linkStack.pop();
}

void FontBase::addLink(u16* string)
{
    if (string == NULL)
        return;
    linkStack.push(&charPtr);
    charPtr = string;
}

void FontBase::copy(FontBase* from)
{
    charPtr = from->charPtr;
    for (u32 i = 0; i < 3; i++)
        linkStack.fontLinks[i] = from->linkStack.fontLinks[i];
    linkStack.linkCount = from->linkStack.linkCount;
    prepare();
}

void FontBase::setCharPtr(u16* string)
{
    charPtr = string;
    prepare();
}

bool FontBase::processNextChar(bool stopAtNewline)
{
    UTF16Character c(charPtr);
    if (c.invalidChar)
        return true;                // for ever

    if (c.utf16Char == 0) {
        if (linkStack.empty()) {
            onStringDispatched();
            return false;
        }
        restoreLink();
    } else if (stopAtNewline && c.utf16Char == '\n') {
        linkStack.clear();
        onStringDispatched();
        return false;
    } else if (c.utf16Char == FONT_ESCAPE) {
        EscapeSequence sequence((u8*)charPtr);
        charPtr = (u16*)((u8*)charPtr + FONT_ESCAPE_HEADER_SIZE + sequence.paramBytes);
        parseEscapeSequence(&sequence);
    } else {
        charPtr = (u16*)((u8*)charPtr + c.size);
        processChar(&c);
    }
    return true;
}

void FontBase::parseEscapeSequence(EscapeSequence* sequence)
{
}

void FontBase::processChar(UTF16Character* c)
{
}

void FontBase::onStringDispatched()
{
}

void FontBase::prepare()
{
}

FontBase::~FontBase()
{
    reset();
}

FontBase::FontBase()
    : charPtr(NULL)
{
}

void FontBase::reset()
{
    charPtr = NULL;
    linkStack.clear();
}
