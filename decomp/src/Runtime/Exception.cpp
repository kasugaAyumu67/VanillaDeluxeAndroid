#include "Runtime/Exception.hpp"

TerminateHandler thandler = dthandler;
DestructorChain* __global_destructor_chain;

// What happens when an exception is thrown. Every function that has to do something then, or that others are called from, has a
// record: how its stack frame looks, and for ranges of its code the list of actions that destroy what is there, up to the catch
// blocks. The handler walks the frames up twice: first only to find the block that catches the exception, then with the actions.
//
// Two functions in between are not here, since they save and load all registers: __throw makes a ThrowContext of the place it was
// called from and goes on in __ThrowHandler, and __TransferControl puts the registers back and jumps to the catch block.

const s32 ARM_REGISTER_COUNT = 16;

enum { REGISTER_THUMB_FRAME = 7, REGISTER_FRAME = 11, REGISTER_LR = 14 };

struct ThrowContext {
    const char* type;           // of what was thrown, or NULL to throw the one that is being caught again
    u8* thrown;
    DestructorFunc destructor;
    CatchInfo* caught;          // of the exception that is thrown again
    const u8* returnAddress;    // in the function that throws
    u8* sp;                     // of the function that is looked at
    u8* frame;                  // what its variables are counted from
    u32 registers[ARM_REGISTER_COUNT];      // its own, as they were when it called
    u8* throwSp;
    u32 frameSize;
    u32 dynamicSize;            // with a frame register: how far its stack goes down below that
    u16 savedRegisters;         // a bit for each
    bool hasSavedArguments;     // r0-r3 are on the stack above the other registers
    bool hasFrameRegister;
    bool isThumb;
};
CHECK_SIZEOF(ThrowContext, 0x70);

struct ExceptionTableEntry {
    const u8* function;
    u32 size;                   // bit 0: the record is so short that it is here instead of its address
    const u8* record;
};
CHECK_SIZEOF(ExceptionTableEntry, 0xC);

const s32 EXCEPTION_TABLE_LENGTH = 24;

struct ExceptionInfo {          // of a function
    const u8* function;
    const u8* record;
    const u8* action;           // the next one
    const ExceptionTableEntry* tableStart;
    const ExceptionTableEntry* tableEnd;
    u32 unk14;
};
CHECK_SIZEOF(ExceptionInfo, 0x18);

struct ActionIterator {
    ExceptionInfo info;
    ThrowContext context;
};

// The first byte of a record; the second has the saved registers r4-r11.
enum RecordFlag {
    RECORD_HAS_SAVED_ARGUMENTS = 0x20,
    RECORD_HAS_FRAME_REGISTER = 0x40,
    RECORD_IS_THUMB = 0x80
};

// The first byte of an action. What follows are numbers of one to four bytes, and addresses that aren't aligned.
enum Action {
    ACTION_NONE,
    ACTION_BRANCH,                      // go on elsewhere
    ACTION_DESTROY_LOCAL,
    ACTION_DESTROY_LOCAL_IF,            // if a flag among the variables is set
    ACTION_DESTROY_LOCAL_POINTER,       // what a variable points to
    ACTION_DESTROY_LOCAL_ARRAY,
    ACTION_DESTROY_BASE,                // of an object whose address is in a variable
    ACTION_DESTROY_MEMBER,
    ACTION_DESTROY_MEMBER_IF,
    ACTION_DESTROY_MEMBER_ARRAY,
    ACTION_DELETE_POINTER,
    ACTION_DELETE_POINTER_IF,
    ACTION_CATCH,
    ACTION_ACTIVE_CATCH,                // inside of a catch block
    ACTION_TERMINATE,
    ACTION_SPECIFICATION,               // the types that a function may throw
    ACTION_CALL_WITH_CONSTANT,          // an address in a variable plus an offset, and a constant
    ACTION_CALL_WITH_ADDRESS,           // two addresses like the first of these
    ACTION_DESTROY_ARRAY_PART,
    ACTION_SKIP,

    ACTION_TYPE_MASK = 0x1F,
    ACTION_POINTER_IN_REGISTER = 0x20,  // the variable is a register and not on the stack
    ACTION_FLAG_IN_REGISTER = 0x40,
    ACTION_IS_LAST = 0x80               // go on in the function that called this one
};

struct CatchBlock {
    const char* type;           // NULL for all
    u32 codeOffset;             // from the function's start
    s32 infoOffset;             // of its CatchInfo, from the frame
};

struct ExceptionSpecification {
    u32 count;
    u32 codeOffset;
    s32 infoOffset;
    const u8* types;
};

typedef void (*DeleteFunc)(void* object);
typedef void (*TwoArgumentFunc)(u8* first, u32 second);

extern "C" {
extern const ExceptionTableEntry __exception_table_start__[EXCEPTION_TABLE_LENGTH];

void __TransferControl(ThrowContext* context, ExceptionInfo* info, const u8* code);

const u8* __SkipUnwindInfo(const u8* record);
BOOL __FindExceptionTable(ExceptionInfo* info);
void __SetupFrameInfo(ThrowContext* context, ExceptionInfo* info);
const u8* __PopStackFrame(ThrowContext* context, ExceptionInfo* info);
const u8* __DecodeUnsignedNumber(const u8* data, u32* value);
const u8* __DecodeSignedNumber(const u8* data, s32* value);
void __ThrowHandler(ThrowContext* context);
void SetupCatchInfo(ThrowContext* context, s32 infoOffset, s32 baseOffset);
const u8* FindExceptionHandler(ThrowContext* context, ExceptionInfo* info, s32* baseOffset);
void HandleUnexpected(ThrowContext* context, ExceptionInfo* info, ExceptionSpecification* specification, const u8* action);
BOOL IsInSpecification(const char* type, ExceptionSpecification* specification);
CatchInfo* FindMostRecentException(ThrowContext* context, ExceptionInfo* info);
void UnwindStack(ThrowContext* context, ExceptionInfo* info, const u8* lastAction);
u8 NextAction(ActionIterator* iterator);
u8 CurrentAction(const ActionIterator* iterator);
void FindExceptionRecord(const u8* returnAddress, ExceptionInfo* info);
const ExceptionTableEntry* BinarySearch(const ExceptionTableEntry* table, s32 length, const u8* address);
}

static inline u32 readWord(const u8* data)
{
    return data[0] | data[1] << 8 | data[2] << 16 | (u32)data[3] << 24;
}

// The start of a record, that is about the stack frame.
const u8* __SkipUnwindInfo(const u8* record)
{
    u32 size;
    u8 flags = record[0];
    record = __DecodeUnsignedNumber(record + 2, &size);
    if (flags & RECORD_HAS_FRAME_REGISTER)
        record = __DecodeUnsignedNumber(record, &size);
    return record;
}

BOOL __FindExceptionTable(ExceptionInfo* info)
{
    info->tableStart = __exception_table_start__;
    info->tableEnd = __exception_table_start__ + EXCEPTION_TABLE_LENGTH;
    return true;
}

void __SetupFrameInfo(ThrowContext* context, ExceptionInfo* info)
{
    const u8* record = info->record;
    u8 flags = record[0];
    context->hasFrameRegister = (flags & RECORD_HAS_FRAME_REGISTER) != 0;
    context->hasSavedArguments = (flags & RECORD_HAS_SAVED_ARGUMENTS) != 0;
    context->isThumb = (flags & RECORD_IS_THUMB) != 0;
    context->savedRegisters = record[1] << 4;
    context->savedRegisters |= 1 << REGISTER_LR;
    record = __DecodeUnsignedNumber(record + 2, &context->frameSize);

    if (flags & RECORD_HAS_FRAME_REGISTER) {
        __DecodeUnsignedNumber(record, &context->dynamicSize);
        context->frame = (u8*)context->registers[flags & RECORD_IS_THUMB ? REGISTER_THUMB_FRAME : REGISTER_FRAME];
    } else {
        context->frame = context->sp;
    }
}

// Goes to the function that called this one, and returns the address there.
const u8* __PopStackFrame(ThrowContext* context, ExceptionInfo* info)
{
    const u32* saved = (const u32*)(context->frame + context->frameSize - (context->hasSavedArguments ? 16 : 0));
    for (s32 i = ARM_REGISTER_COUNT - 1; i >= 0; i--) {
        if (context->savedRegisters & 1 << i)
            context->registers[i] = *--saved;
    }
    context->sp = context->frame + context->frameSize;
    return (const u8*)context->registers[REGISTER_LR];
}

// The lowest bits of the first byte that are set are the number of bytes that follow, 3 at most. Its other bits are the number's
// highest. Returns what is behind it.
const u8* __DecodeUnsignedNumber(const u8* data, u32* value)
{
    u32 first = data[0];
    if ((first & 1) == 0) {
        *value = first >> 1;
        return data + 1;
    }
    if ((first & 2) == 0) {
        *value = first >> 2 << 8 | data[1];
        return data + 2;
    }
    if ((first & 4) == 0) {
        *value = first >> 3 << 16 | data[1] << 8 | data[2];
        return data + 3;
    }
    *value = first >> 3 << 24 | data[1] << 16 | data[2] << 8 | data[3];
    return data + 4;
}

const u8* __DecodeSignedNumber(const u8* data, s32* value)
{
    s32 first = (s8)data[0];
    if ((first & 1) == 0) {
        *value = first >> 1;
        return data + 1;
    }
    if ((first & 2) == 0) {
        *value = first >> 2 << 8 | data[1];
        return data + 2;
    }
    if ((first & 4) == 0) {
        *value = first >> 3 << 16 | data[1] << 8 | data[2];
        return data + 3;
    }
    *value = first >> 3 << 24 | data[1] << 16 | data[2] << 8 | data[3];
    return data + 4;
}

// A catch block is over: the exception goes.
void __end__catch(CatchInfo* info)
{
    if (info->thrown != NULL && info->destructor != NULL)
        info->destructor(info->thrown, -1);
}

static inline const u8* decodeCatchBlock(const u8* action, CatchBlock* block)
{
    block->type = (const char*)readWord(action + 1);
    return __DecodeSignedNumber(__DecodeUnsignedNumber(action + 5, &block->codeOffset), &block->infoOffset);
}

static inline const u8* decodeSpecification(const u8* action, ExceptionSpecification* specification)
{
    action = __DecodeUnsignedNumber(action + 1, &specification->count);
    action = __DecodeUnsignedNumber(action, &specification->codeOffset);
    specification->types = __DecodeSignedNumber(action, &specification->infoOffset);
    return specification->types;
}

void __ThrowHandler(ThrowContext* context)
{
    ExceptionInfo info;
    FindExceptionRecord(context->returnAddress, &info);
    if (info.record == NULL)
        std::terminate();
    __SetupFrameInfo(context, &info);
    if (context->type != NULL)
        context->caught = NULL;
    else
        context->caught = FindMostRecentException(context, &info);

    s32 baseOffset;
    const u8* action = FindExceptionHandler(context, &info, &baseOffset);
    CatchBlock block;
    decodeCatchBlock(action, &block);
    UnwindStack(context, &info, action);
    SetupCatchInfo(context, block.infoOffset, baseOffset);
    __TransferControl(context, &info, info.function + block.codeOffset);
}

void SetupCatchInfo(ThrowContext* context, s32 infoOffset, s32 baseOffset)
{
    CatchInfo* info = (CatchInfo*)(context->frame + infoOffset);
    info->thrown = context->thrown;
    info->type = context->type;
    info->destructor = context->destructor;
    if (context->type[0] == '*') {
        info->object = &info->pointer;
        info->pointer = *(u8**)context->thrown + baseOffset;
    } else {
        info->object = context->thrown + baseOffset;
    }
}

// The action of the catch block for the exception. Works on copies: nothing is destroyed until it is found.
const u8* FindExceptionHandler(ThrowContext* context, ExceptionInfo* info, s32* baseOffset)
{
    ActionIterator iterator;
    iterator.info = *info;
    iterator.context = *context;

    for (u8 action = CurrentAction(&iterator);; action = NextAction(&iterator)) {
        switch (action) {
        case ACTION_CATCH: {
            CatchBlock block;
            decodeCatchBlock(iterator.info.action, &block);
            if (__throw_catch_compare(context->type, block.type, baseOffset))
                return iterator.info.action;
            break;
        }

        case ACTION_SPECIFICATION: {
            ExceptionSpecification specification;
            decodeSpecification(iterator.info.action, &specification);
            if (!IsInSpecification(context->type, &specification))
                HandleUnexpected(context, info, &specification, iterator.info.action);
            break;
        }

        case ACTION_BRANCH:             // NextAction doesn't stop at these
        case ACTION_TERMINATE:
        default:
            std::terminate();
            return iterator.info.action;

        case ACTION_NONE:
        case ACTION_DESTROY_LOCAL:
        case ACTION_DESTROY_LOCAL_IF:
        case ACTION_DESTROY_LOCAL_POINTER:
        case ACTION_DESTROY_LOCAL_ARRAY:
        case ACTION_DESTROY_BASE:
        case ACTION_DESTROY_MEMBER:
        case ACTION_DESTROY_MEMBER_IF:
        case ACTION_DESTROY_MEMBER_ARRAY:
        case ACTION_DELETE_POINTER:
        case ACTION_DELETE_POINTER_IF:
        case ACTION_ACTIVE_CATCH:
        case ACTION_CALL_WITH_CONSTANT:
        case ACTION_CALL_WITH_ADDRESS:
        case ACTION_DESTROY_ARRAY_PART:
        case ACTION_SKIP:
            break;
        }
    }
}

// An exception that the function's specification doesn't have: goes on in the code for that, at the end of the function.
void HandleUnexpected(ThrowContext* context, ExceptionInfo* info, ExceptionSpecification* specification, const u8* action)
{
    UnwindStack(context, info, action);
    CatchInfo* caught = (CatchInfo*)(context->frame + specification->infoOffset);
    caught->thrown = context->thrown;
    caught->type = context->type;
    caught->destructor = context->destructor;
    caught->specification = action;
    __TransferControl(context, info, info->function + specification->codeOffset);
}

BOOL IsInSpecification(const char* type, ExceptionSpecification* specification)
{
    const u8* types = specification->types;
    for (u32 i = 0; i < specification->count; i++) {
        s32 baseOffset;
        if (__throw_catch_compare(type, (const char*)readWord(types), &baseOffset))
            return true;
        types += 4;
    }
    return false;
}

// For a throw without anything to throw: takes what the innermost catch block around it has caught.
CatchInfo* FindMostRecentException(ThrowContext* context, ExceptionInfo* info)
{
    ActionIterator iterator;
    iterator.info = *info;
    iterator.context = *context;

    for (u8 action = CurrentAction(&iterator); action != ACTION_ACTIVE_CATCH; action = NextAction(&iterator)) {
        // Not ACTION_SKIP, which FindExceptionHandler does let pass.
        if (action == ACTION_BRANCH || action == ACTION_TERMINATE || action > ACTION_DESTROY_ARRAY_PART) {
            std::terminate();
            break;
        }
    }

    s32 infoOffset;
    __DecodeSignedNumber(iterator.info.action + 1, &infoOffset);
    CatchInfo* caught = (CatchInfo*)(iterator.context.frame + infoOffset);
    context->type = caught->type;
    context->thrown = (u8*)caught->thrown;
    context->destructor = NULL;         // the outer catch block still has it
    context->caught = caught;
    return caught;
}

// A variable of the function: one of its registers, or on its stack.
static inline u32 getVariable(const ThrowContext* context, s32 where, bool isRegister)
{
    return isRegister ? context->registers[where] : *(const u32*)(context->frame + where);
}

static inline void destroyArray(u8* end, u32 count, u32 elementSize, DestructorFunc destructor)
{
    for (; count != 0; count--) {
        end -= elementSize;
        destructor(end, -1);
    }
}

// Does the actions of all functions up to lastAction, which is a catch block or a specification.
void UnwindStack(ThrowContext* context, ExceptionInfo* info, const u8* lastAction)
{
    while (true) {
        while (info->action == NULL) {
            FindExceptionRecord(__PopStackFrame(context, info), info);
            if (info->record == NULL)
                std::terminate();
            __SetupFrameInfo(context, info);
        }

        const u8* action = info->action;
        const u8* data = action + 1;
        u8 flags = action[0];
        bool isPointerInRegister = (flags & ACTION_POINTER_IN_REGISTER) != 0;
        bool isFlagInRegister = (flags & ACTION_FLAG_IN_REGISTER) != 0;
        s32 variable;
        s32 offset;
        u32 count;
        u32 elementSize;

        switch (flags & ACTION_TYPE_MASK) {
        case ACTION_BRANCH:
            __DecodeSignedNumber(data, &offset);
            info->action += offset;
            break;

        case ACTION_DESTROY_LOCAL:
            data = __DecodeSignedNumber(data, &offset);
            ((DestructorFunc)readWord(data))(context->frame + offset, -1);
            info->action = data + 4;
            break;

        case ACTION_DESTROY_LOCAL_IF: {
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &offset);
            DestructorFunc destructor = (DestructorFunc)readWord(data);
            u8 condition = isFlagInRegister ? context->registers[variable] : context->frame[variable];
            if (condition != 0)
                destructor(context->frame + offset, -1);
            info->action = data + 4;
            break;
        }

        case ACTION_DESTROY_LOCAL_POINTER:
            data = __DecodeSignedNumber(data, &variable);
            ((DestructorFunc)readWord(data))((void*)getVariable(context, variable, isPointerInRegister), -1);
            info->action = data + 4;
            break;

        case ACTION_DESTROY_LOCAL_ARRAY:
            data = __DecodeSignedNumber(data, &offset);
            data = __DecodeUnsignedNumber(data, &count);
            data = __DecodeUnsignedNumber(data, &elementSize);
            destroyArray(context->frame + offset + count * elementSize, count, elementSize, (DestructorFunc)readWord(data));
            info->action = data + 4;
            break;

        case ACTION_DESTROY_BASE:
        case ACTION_DESTROY_MEMBER:
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &offset);
            ((DestructorFunc)readWord(data))((u8*)getVariable(context, variable, isPointerInRegister) + offset,
                                            (flags & ACTION_TYPE_MASK) == ACTION_DESTROY_BASE ? 0 : -1);
            info->action = data + 4;
            break;

        case ACTION_DESTROY_MEMBER_IF: {
            s32 object;
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &object);
            data = __DecodeSignedNumber(data, &offset);
            DestructorFunc destructor = (DestructorFunc)readWord(data);
            s16 condition = isFlagInRegister ? context->registers[variable] : *(s16*)(context->frame + variable);
            if (condition != 0)
                destructor((u8*)getVariable(context, object, isPointerInRegister) + offset, -1);
            info->action = data + 4;
            break;
        }

        case ACTION_DESTROY_MEMBER_ARRAY: {
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &offset);
            data = __DecodeUnsignedNumber(data, &count);
            data = __DecodeUnsignedNumber(data, &elementSize);
            u8* array = (u8*)getVariable(context, variable, isPointerInRegister) + offset;
            destroyArray(array + count * elementSize, count, elementSize, (DestructorFunc)readWord(data));
            info->action = data + 4;
            break;
        }

        case ACTION_DELETE_POINTER:
            data = __DecodeSignedNumber(data, &variable);
            ((DeleteFunc)readWord(data))((void*)getVariable(context, variable, isPointerInRegister));
            info->action = data + 4;
            break;

        case ACTION_DELETE_POINTER_IF: {
            s32 object;
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &object);
            DeleteFunc func = (DeleteFunc)readWord(data);
            u8 condition = isFlagInRegister ? context->registers[variable] : context->frame[variable];
            if (condition != 0)
                func((void*)getVariable(context, object, isPointerInRegister));
            info->action = data + 4;
            break;
        }

        case ACTION_CATCH: {
            if (action == lastAction)
                return;
            CatchBlock block;
            info->action = decodeCatchBlock(action, &block);
            break;
        }

        case ACTION_ACTIVE_CATCH: {
            data = __DecodeSignedNumber(data, &offset);
            CatchInfo* caught = (CatchInfo*)(context->frame + offset);
            if (caught->destructor != NULL) {
                if (context->thrown == caught->thrown)
                    context->destructor = caught->destructor;       // thrown again: not yet
                else
                    caught->destructor(caught->thrown, -1);
            }
            info->action = data;
            break;
        }

        case ACTION_SPECIFICATION: {
            if (action == lastAction)
                return;
            ExceptionSpecification specification;
            data = decodeSpecification(action, &specification);
            info->action = data + specification.count * 4;
            break;
        }

        case ACTION_CALL_WITH_CONSTANT: {
            s32 constantOffset;
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &offset);
            u32 constant = readWord(data);
            data = __DecodeSignedNumber(data + 4, &constantOffset);
            ((TwoArgumentFunc)readWord(data))((u8*)getVariable(context, variable, isPointerInRegister) + offset,
                                              constant + constantOffset);
            info->action = data + 4;
            break;
        }

        case ACTION_CALL_WITH_ADDRESS: {
            s32 secondVariable;
            s32 secondOffset;
            data = __DecodeSignedNumber(data, &variable);
            data = __DecodeSignedNumber(data, &offset);
            bool isSecondInRegister = (*data & ACTION_POINTER_IN_REGISTER) != 0;
            data = __DecodeSignedNumber(data + 1, &secondVariable);
            data = __DecodeSignedNumber(data, &secondOffset);
            ((TwoArgumentFunc)readWord(data))((u8*)getVariable(context, variable, isPointerInRegister) + offset,
                                              getVariable(context, secondVariable, isSecondInRegister) + secondOffset);
            info->action = data + 4;
            break;
        }

        case ACTION_DESTROY_ARRAY_PART: {
            // The array's address is in one variable, the size of what is there already in another.
            s32 sizeVariable;
            data = __DecodeSignedNumber(data, &variable);
            bool isSizeInRegister = (*data & ACTION_POINTER_IN_REGISTER) != 0;
            data = __DecodeSignedNumber(data + 1, &sizeVariable);
            data = __DecodeUnsignedNumber(data, &elementSize);
            u8* array = (u8*)getVariable(context, variable, isPointerInRegister);
            u32 size = getVariable(context, sizeVariable, isSizeInRegister);
            destroyArray(array + size, size / elementSize, elementSize, (DestructorFunc)readWord(data));
            info->action = data + 4;
            break;
        }

        case ACTION_SKIP:
            info->action = __DecodeSignedNumber(data, &offset);
            break;

        case ACTION_NONE:
        case ACTION_TERMINATE:
        default:
            std::terminate();
            break;
        }

        if (flags & ACTION_IS_LAST)
            info->action = NULL;
    }
}

// Goes on to the next action, in the functions further up if there is no other here, and returns its type.
u8 NextAction(ActionIterator* iterator)
{
    ExceptionInfo* info = &iterator->info;
    const u8* action = info->action;
    if (action == NULL || (action[0] & ACTION_IS_LAST)) {
        do {
            FindExceptionRecord(__PopStackFrame(&iterator->context, info), info);
            if (info->record == NULL)
                std::terminate();
            __SetupFrameInfo(&iterator->context, info);
        } while (info->action == NULL);
    } else {
        const u8* data = action + 1;
        s32 number;
        u32 size;
        switch (action[0] & ACTION_TYPE_MASK) {
        case ACTION_DESTROY_LOCAL:
        case ACTION_DESTROY_LOCAL_POINTER:
        case ACTION_DELETE_POINTER:
            info->action = __DecodeSignedNumber(data, &number) + 4;
            break;

        case ACTION_DESTROY_LOCAL_IF:
        case ACTION_DESTROY_BASE:
        case ACTION_DESTROY_MEMBER:
        case ACTION_DELETE_POINTER_IF:
            data = __DecodeSignedNumber(data, &number);
            info->action = __DecodeSignedNumber(data, &number) + 4;
            break;

        case ACTION_DESTROY_LOCAL_ARRAY:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeUnsignedNumber(data, &size);
            info->action = __DecodeUnsignedNumber(data, &size) + 4;
            break;

        case ACTION_DESTROY_MEMBER_IF:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data, &number);
            info->action = __DecodeSignedNumber(data, &number) + 4;
            break;

        case ACTION_DESTROY_MEMBER_ARRAY:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeUnsignedNumber(data, &size);
            info->action = __DecodeUnsignedNumber(data, &size) + 4;
            break;

        case ACTION_CATCH: {
            CatchBlock block;
            info->action = decodeCatchBlock(action, &block);
            break;
        }

        case ACTION_ACTIVE_CATCH:
        case ACTION_SKIP:
            info->action = __DecodeSignedNumber(data, &number);
            break;

        case ACTION_SPECIFICATION: {
            ExceptionSpecification specification;
            data = decodeSpecification(action, &specification);
            info->action = data + specification.count * 4;
            break;
        }

        case ACTION_CALL_WITH_CONSTANT:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data, &number);
            info->action = __DecodeSignedNumber(data + 4, &number) + 4;
            break;

        case ACTION_CALL_WITH_ADDRESS:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data + 1, &number);
            info->action = __DecodeSignedNumber(data, &number) + 4;
            break;

        case ACTION_DESTROY_ARRAY_PART:
            data = __DecodeSignedNumber(data, &number);
            data = __DecodeSignedNumber(data + 1, &number);
            info->action = __DecodeUnsignedNumber(data, &size) + 4;
            break;

        case ACTION_NONE:
        case ACTION_BRANCH:
        case ACTION_TERMINATE:
        default:
            std::terminate();
            break;
        }
    }

    u8 type = info->action[0] & ACTION_TYPE_MASK;
    while (type == ACTION_BRANCH) {
        s32 offset;
        __DecodeSignedNumber(info->action + 1, &offset);
        info->action += offset;
        type = info->action[0] & ACTION_TYPE_MASK;
    }
    return type;
}

u8 CurrentAction(const ActionIterator* iterator)
{
    const u8* action = iterator->info.action;
    return action != NULL ? action[0] & ACTION_TYPE_MASK : ACTION_NONE;
}

// The record and the actions for an address in a function. There is no record for functions of C, and no action where there is
// nothing to destroy.
void FindExceptionRecord(const u8* returnAddress, ExceptionInfo* info)
{
    info->record = NULL;
    info->action = NULL;
    if (!__FindExceptionTable(info))
        return;
    s32 tableSize = (const u8*)info->tableEnd - (const u8*)info->tableStart;
    const ExceptionTableEntry* entry =
        BinarySearch(info->tableStart, tableSize / (s32)sizeof(ExceptionTableEntry), returnAddress);
    if (entry == NULL)
        return;

    if (entry->size & 1)
        info->record = (const u8*)&entry->record;
    else
        info->record = entry->record;
    info->function = entry->function;

    // The ranges of code with actions: how far each is from the end of the one before, its size and where the actions are.
    u32 address = returnAddress - entry->function;
    const u8* data = __SkipUnwindInfo(info->record);
    u32 end = 0;
    u32 actionOffset;
    do {
        u32 distance;
        u32 size;
        data = __DecodeUnsignedNumber(data, &distance);
        if (distance == 0)
            return;
        data = __DecodeUnsignedNumber(data, &size);
        data = __DecodeUnsignedNumber(data, &actionOffset);
        u32 start = end + distance;
        if (address < start)
            return;
        end = start + size;
    } while (address > end);
    info->action = info->record + actionOffset;
}

const ExceptionTableEntry* BinarySearch(const ExceptionTableEntry* table, s32 length, const u8* address)
{
    s32 first = 0;
    s32 last = length - 1;
    while (first <= last) {
        s32 middle = (first + last) >> 1;
        const ExceptionTableEntry* entry = &table[middle];
        if (address < entry->function)
            last = middle - 1;
        else if (address > entry->function + (entry->size & ~1))
            first = middle + 1;
        else
            return entry;
    }
    return NULL;
}
