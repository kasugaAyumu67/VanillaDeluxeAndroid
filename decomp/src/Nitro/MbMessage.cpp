// Download play: the messages between the parent and a child. In a packet they stand byte by byte, without gaps.
#include "Nitro/MbInternal.hpp"

struct MBiPieces {                          // how a request is cut up
    s32 size;
    s32 count;
    s32 requestSize;
};

extern "C" {
u8 MBi_LastSentPiece;
MBiPieceBuffer* MBi_ParentPieces;
MBiPieces MBi_RequestPieces;
}

static inline u16 readU16(const u8* from)
{
    return from[0] | from[1] << 8;
}

static inline void writeU16(u8* to, u16 value)
{
    to[0] = value;
    to[1] = value >> 8;
}

extern "C" {

const u8* MBi_SetRecvBufferFromParent(MBiParentMessage* message, const u8* from)
{
    message->type = *from++;
    switch (message->type) {
    case MB_MESSAGE_WAIT_REQUEST:
    case MB_MESSAGE_REFUSED:
    case MB_MESSAGE_FILE_INFO:
    case MB_MESSAGE_BOOT:
    case MB_MESSAGE_MEMBER_FULL:
        return from;
    case MB_MESSAGE_BLOCK:
        message->fileNo = *from++;
        message->fileNo |= *from++ << 8;
        message->block = *from++;
        message->block |= *from++ << 8;
        return from;
    case MB_MESSAGE_NONE:
    default:
        return NULL;
    }
}

// One piece after the other, again and again: gives the number of this one.
u8 MBi_SendRequestDataPiece(u8* to, const MBiRequest* request)
{
    MBi_LastSentPiece = (MBi_LastSentPiece + 1) % MBi_RequestPieces.count;
    MI_CpuCopy8((const u8*)request + MBi_LastSentPiece * MBi_RequestPieces.size, to, MBi_RequestPieces.size);
    return MBi_LastSentPiece;
}

u8* MBi_MakeChildSendBuffer(const MBiChildMessage* message, u8* to)
{
    *to++ = message->type;
    switch (message->type) {
    case MB_MESSAGE_REQUEST:
        *to++ = message->u.piece.index;
        if (message->u.piece.index > MBi_RequestPieces.count)
            return NULL;
        MI_CpuCopy8(message->u.piece.data, to, MBi_RequestPieces.size);
        return to + MBi_RequestPieces.size;
    case MB_MESSAGE_GOT_FILE_INFO:
    case MB_MESSAGE_GOT_ALL:
    case MB_MESSAGE_BOOTING:
        return to;
    case MB_MESSAGE_NEXT_BLOCK:
        writeU16(to, message->u.next.block);
        MI_CpuCopy8(message->u.next.data, to + 2, MBi_RequestPieces.size);
        return to + 2 + MBi_RequestPieces.size;
    default:
        return NULL;
    }
}

BOOL MBi_IsRequestComplete(u16 child)
{
    for (u16 i = 0; i < MBi_RequestPieces.count; i++) {
        if (!(MBi_ParentPieces->received[child - 1] & 1 << i))
            return false;
    }
    return true;
}

const MBiRequest* MBi_ReceiveRequestDataPiece(const MBiChildMessage* message, u16 child)
{
    if (MBi_ParentPieces == NULL)
        return NULL;
    u8 index = message->u.piece.index;
    if (index > MBi_RequestPieces.count)
        return NULL;
    u8* request = MBi_ParentPieces->data[child - 1];
    MI_CpuCopy8(message->u.piece.data, request + index * MBi_RequestPieces.size, MBi_RequestPieces.size);
    MBi_ParentPieces->received[child - 1] |= 1 << index;
    return MBi_IsRequestComplete(child) ? (const MBiRequest*)request : NULL;
}

// Gives the request when the message is one and all of it is there, for the others what follows the message.
const void* MBi_SetRecvBufferFromChild(const u8* from, MBiChildMessage* message, u16 child)
{
    message->type = *from++;
    switch (message->type) {
    case MB_MESSAGE_REQUEST:
        if (MBi_IsRequestComplete(child))
            return MBi_ParentPieces->data[child - 1];
        message->u.piece.index = *from++;
        if (message->u.piece.index > MBi_RequestPieces.count)
            return NULL;
        MI_CpuCopy8(from, message->u.piece.data, MBi_RequestPieces.size);
        return MBi_ReceiveRequestDataPiece(message, child);
    case MB_MESSAGE_GOT_FILE_INFO:
        message->u.next.block = readU16(from);
        return from + 2;
    case MB_MESSAGE_NEXT_BLOCK:
        message->u.next.block = readU16(from);
        MI_CpuCopy8(from + 2, message->u.next.data, MBi_RequestPieces.size);
        return from + 2 + MBi_RequestPieces.size;
    default:
        return NULL;
    }
}

void* MBi_MakeParentSendBuffer(const MBiParentMessage* message, u8* to)
{
    *to++ = message->type;
    switch (message->type) {
    case MB_MESSAGE_WAIT_REQUEST:
    case MB_MESSAGE_REFUSED:
    case MB_MESSAGE_FILE_INFO:
    case MB_MESSAGE_BOOT:
    case MB_MESSAGE_MEMBER_FULL:
        return to;
    case MB_MESSAGE_BLOCK:
        writeU16(to, message->fileNo);
        writeU16(to + 2, message->block);
        return to + 4;
    case MB_MESSAGE_NONE:
    default:
        return NULL;
    }
}

void MBi_ClearParentPieceBuffer(u16 child)
{
    if (MBi_ParentPieces == NULL)
        return;
    MI_CpuClear8(MBi_ParentPieces->data[child - 1], MB_REQUEST_SIZE);
    MBi_ParentPieces->received[child - 1] = 0;
}

void MBi_SetParentPieceBuffer(MBiPieceBuffer* buffer)
{
    MBi_ParentPieces = buffer;
    MI_CpuClear8(buffer, sizeof(MBiPieceBuffer));
}

void MBi_SetChildMPMaxSize(u16 size)
{
    MBi_RequestPieces.size = size - 2;      // the type and the number go in front
    MBi_RequestPieces.count = MB_REQUEST_SIZE / MBi_RequestPieces.size;
    MBi_RequestPieces.requestSize = MB_REQUEST_SIZE;
}

}
