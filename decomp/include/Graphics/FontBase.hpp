#pragma once

#include "Types.hpp"

// Text is UTF-16. A 0x1A starts an escape sequence: its size in bytes (all of it), a group, a 16-bit tag, parameters.
#define FONT_ESCAPE 0x1A
#define FONT_ESCAPE_HEADER_SIZE 6   // bytes before the parameters

namespace Util {

u8 dereference(u8* p, u32 offset);
u8 dereference(u8* p);
u16 dereference(u16* p);
u32 dereference(u32* p);
u32 reverse(u32* value);            // the bytes the other way around

}

struct UTF16Character {
    u16* charPtr;
    u32 utf16Char;
    u32 size;                       // bytes: 2 or 4
    bool invalidChar;

    UTF16Character(u16* string);    // the first one of the string
    void decode();
};
CHECK_SIZEOF(UTF16Character, 0x10);

struct EscapeSequence {
    u32 group;
    u32 tag;
    u32 paramBytes;
    u8* params;
    u8* sequence;                   // from the 0x1A on

    EscapeSequence(u8* sequence);
    void parse(u8* sequence);
    void readParameter(u16* parameter);
    u16 getParameter();             // the first one

    static u16 buildU16(u8* sequence, u32 offset);
};
CHECK_SIZEOF(EscapeSequence, 0x14);

// Where to go on after a piece of text that is somewhere else: at most three deep.
struct FontLinkStack {
    u16* fontLinks[3];
    u32 linkCount;

    FontLinkStack();
    ~FontLinkStack();
    bool empty();
    void push(u16** link);
    u16** peek();
    void pop();
    void clear();
};
CHECK_SIZEOF(FontLinkStack, 0x10);

// Goes through a string; the classes made from it draw, measure or copy it.
class FontBase {
public:
    u16* charPtr;                   // the next character
    FontLinkStack linkStack;

    FontBase();
    virtual ~FontBase();
    virtual void prepare();                                     // the string is set
    virtual void onStringDispatched();                          // its end, or that of the line, is reached
    virtual void processChar(UTF16Character* c);
    virtual void parseEscapeSequence(EscapeSequence* sequence);

    void reset();
    void setCharPtr(u16* string);
    void copy(FontBase* from);                                  // go on where the other one is
    bool processNextChar(bool stopAtNewline);                   // false at the end
    void addLink(u16* string);                                  // read this one first, then go on
    void restoreLink();
};
CHECK_SIZEOF(FontBase, 0x18);
