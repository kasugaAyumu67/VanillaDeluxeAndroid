#include "Graphics/FontBase.hpp"

u16 EscapeSequence::getParameter()
{
    u16 parameter;
    readParameter(&parameter);
    return parameter;
}

void EscapeSequence::readParameter(u16* parameter)
{
    *parameter = buildU16(params, 0);
}

void EscapeSequence::parse(u8* sequence)
{
    Util::dereference(sequence, 0);
    u8 size = Util::dereference(sequence, 2);
    u8 group = Util::dereference(sequence, 3);
    u16 tag = buildU16(sequence, 4);
    this->group = group;
    this->tag = tag;
    paramBytes = size - FONT_ESCAPE_HEADER_SIZE;
    params = sequence + FONT_ESCAPE_HEADER_SIZE;
    this->sequence = sequence;
}

EscapeSequence::EscapeSequence(u8* sequence)
    : group(-1), tag(-1), paramBytes(0), params(NULL), sequence(NULL)
{
    if (sequence)
        parse(sequence);
}

u16 EscapeSequence::buildU16(u8* sequence, u32 offset)
{
    u16 value = sequence[offset] | sequence[offset + 1] << 8;
    return Util::dereference(&value);
}
