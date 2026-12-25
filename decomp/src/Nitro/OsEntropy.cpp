#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Pad.hpp"

// What the other processor writes for this one.
#define SHARED_U16(address) (*(volatile u16*)(address))
#define SHARED_U32(address) (*(volatile u32*)(address))
#define V_BLANK_COUNT SHARED_U32(0x027FFC3C)
#define MAC_ADDRESS_WORD SHARED_U32(0x027FFCF4)
#define MAC_ADDRESS_END SHARED_U16(0x027FFCF8)
#define CLOCK_DATE SHARED_U32(0x027FFDE8)
#define CLOCK_TIME SHARED_U32(0x027FFDEC)
#define MIC_LAST_ADDRESS SHARED_U32(0x027FFF90)
#define MIC_LAST_SAMPLE SHARED_U16(0x027FFF94)
#define WIRELESS_NOISE SHARED_U16(0x027FFF98)
#define TOUCH_LOW SHARED_U16(0x027FFFAA)
#define TOUCH_HIGH SHARED_U16(0x027FFFAC)

extern "C" void OS_GetLowEntropyData(u32* data);

// Eight words that differ a little each time, to make a random number of.
void OS_GetLowEntropyData(u32* data)
{
    u16 line = REG_VCOUNT;
    data[0] = line << 16 | OS_GetTickLo();
    data[1] = MAC_ADDRESS_END << 16 ^ (u32)OSi_TickCounter;
    data[2] = V_BLANK_COUNT ^ (u32)(OSi_TickCounter >> 32) ^ MAC_ADDRESS_WORD;
    data[2] ^= REG_GXSTAT;
    data[3] = CLOCK_DATE;
    data[4] = CLOCK_TIME;
    data[5] = MIC_LAST_SAMPLE << 16 ^ MIC_LAST_ADDRESS;
    data[6] = TOUCH_LOW << 16 | TOUCH_HIGH;
    data[7] = WIRELESS_NOISE << 16 | reg_PAD_KEYINPUT | HW_BUTTON_XY_BUF;
}
