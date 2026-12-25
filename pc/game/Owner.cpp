#include "Nitro/G3dInternal.hpp"
#include "PC/View.hpp"

// Tells the program who draws (PCOwnerKind). For polygons it goes to the geometry engine between them, as a command that the
// DS does not have.

enum { G3OP_TAG = 0x0F };

u32 PC_owner;
u32 PC_picture;
bool PC_tagHeld;
u32 PC_hudDrawn;
static u32 sentOwner;
static u32 sentPart;

void PC_setOwner(u32 owner)
{
    PC_owner = owner;
    PC_picture = 0;
}

void PC_tag3D(u32 owner, u32 part)
{
    u32 parameters[2] = { owner, part };
    sentOwner = owner;
    sentPart = part;
    bool held = PC_tagHeld;
    PC_tagHeld = true;              // the buffer may have to be sent first
    NNS_G3dGeBufferOP_N(G3OP_TAG, parameters, 2);
    PC_tagHeld = held;
}

void PC_tagDirect3D()
{
    if (!PC_tagHeld && (sentOwner != PC_owner || sentPart != 0))
        PC_tag3D(PC_owner, 0);
}
