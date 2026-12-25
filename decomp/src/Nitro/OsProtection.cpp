#include "Nitro/Cp15.hpp"
#include "Nitro/OsInternal.hpp"

u32 OS_GetDTCMAddress()
{
    return CP15_GetDTCMRegion() & CP15_DTCM_ADDRESS_MASK;
}

void OS_EnableProtectionUnit()
{
    CP15_SetControl(CP15_GetControl() | CP15_CONTROL_PROTECTION);
}

void OS_DisableProtectionUnit()
{
    CP15_SetControl(CP15_GetControl() & ~CP15_CONTROL_PROTECTION);
}

void OS_SetProtectionRegion1(u32 region)
{
    CP15_SetProtectionRegion1(region);
}

void OS_SetProtectionRegion2(u32 region)
{
    CP15_SetProtectionRegion2(region);
}
