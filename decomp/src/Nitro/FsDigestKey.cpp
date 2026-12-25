#include "Types.hpp"

// What the overlays' digests are made with. The key itself stays in the ROM.
extern "C" {
extern const u8 FSi_DefaultDigestKey[64];
const u8* FSi_DigestKey = FSi_DefaultDigestKey;
}
