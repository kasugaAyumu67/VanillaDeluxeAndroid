#include "Runtime/Exception.hpp"

// Types of exceptions are strings, made by the compiler:
//   !Name!0!Base!4!!     a class: itself and each of its bases, with the place of the base in the object
//   *Name!0!Base!4!!     a pointer to a class
//   P..., R...           other pointers and references, then K for const and V for volatile, then what they point to
//   others               the type's name

// const and volatile may be added by the catch block, but not taken away. NULL if they would be.
static inline const char* skipQualifier(const char* thrownType, const char** caughtType, char qualifier)
{
    if (**caughtType == qualifier) {
        ++*caughtType;
        if (*thrownType == qualifier)
            thrownType++;
    }
    return *thrownType == qualifier ? NULL : thrownType;
}

// Looks for the class that is caught among the one that is thrown and its bases.
static inline BOOL compareClasses(const char* thrownType, const char* caughtType, s32* baseOffset)
{
    const char* pattern = caughtType;
    if (*thrownType++ != *pattern++)
        return false;

    while (true) {
        char c = *thrownType;
        if (c == *pattern++) {
            thrownType++;
            if (c != '!')
                continue;
            s32 offset = 0;
            while (*thrownType != '!')
                offset = offset * 10 + (u8)*thrownType++ - '0';
            *baseOffset = offset;
            return true;
        }

        // Another name: go behind it and its number, and begin again with the one that is caught.
        while (*thrownType++ != '!') {
        }
        while (*thrownType++ != '!') {
        }
        if (*thrownType == '\0')
            return false;
        pattern = caughtType + 1;
    }
}

// Whether a catch block for one type gets what was thrown with the other. If so, *baseOffset is where in the object the part is
// that the block sees.
BOOL __throw_catch_compare(const char* thrownType, const char* caughtType, s32* baseOffset)
{
    *baseOffset = 0;
    if (caughtType == NULL)
        return true;        // catch (...)

    if (*caughtType == 'P') {
        // void* gets all pointers.
        const char* target = caughtType + 1;
        if (*target == 'V')
            target++;
        if (*target == 'K')
            target++;
        if (*target == 'v' && (*thrownType == 'P' || *thrownType == '*'))
            return true;
    }

    if (*thrownType == '!' || *thrownType == '*')
        return compareClasses(thrownType, caughtType, baseOffset);

    while ((*thrownType == 'P' || *thrownType == 'R') && *thrownType == *caughtType) {
        thrownType++;
        caughtType++;
        thrownType = skipQualifier(thrownType, &caughtType, 'K');
        if (thrownType == NULL)
            return false;
        thrownType = skipQualifier(thrownType, &caughtType, 'V');
        if (thrownType == NULL)
            return false;
    }
    while (*thrownType == *caughtType) {
        if (*thrownType == '\0')
            return true;
        thrownType++;
        caughtType++;
    }
    return false;
}
