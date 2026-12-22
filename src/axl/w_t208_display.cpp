// orig zettai 0x237310, mugen-1 0x250d70, mugen-2 0x238dc0, eigou-1 0x25da70, eigou-2 0x251de0; cluster C04830
// Starts the display system: prints the library version, starts the display, installs the vertical blank start handler
// once, initialises the buffers and state blocks, and sends a first list of register writes.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kHandlerC04830 = w208::pick(0x2377f8u, 0x251258u, 0x2392a8u, 0x25df58u, 0x2522c8u);
}

// The version word of C04838 is printed as three (or, with a fourth digit, four) hexadecimal digits. Returns 0 when the
// display does not start, else 1. Frame 0xe0: semaphore parameters +0, the register list +0x20, s0..s2 +0xc0, ra +0xd8.
int32_t Axl_InitDisplaySystem_C04830(gptr<const void> description, uint32_t buffer, uint32_t size)
{
    ::ga2::GuestFrame frame(0xe0u);
    w208::saveRegisters(frame, 3u, 0xd8u, 0xc0u);
    const uint32_t sp = frame.addr();
    const uint32_t version = static_cast<uint32_t>(Axl_Const_3030());
    const uint64_t major = (version >> 12u) & 0xfu;
    const uint64_t minor = (version >> 8u) & 0xfu;
    const uint64_t patch = (version >> 4u) & 0xfu;
    const uint64_t build = version & 0xfu;
    const uint32_t format = build != 0u ? kData_StrDisplayInterlace_t208 : kData_StrDisplay_t208;
    (void)Libc_printf(gptr<const char>(format), major, minor, patch, build, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                      0.0f, 0.0f, 0.0f);
    if (Axl_StartDisplay_C04648(description, 0u) == 0)
        return 0;
    if (static_cast<int32_t>(w208::lw(kData_DisplayFlag_t208)) < 0)
    {
        ::ga2::store<uint64_t>(kData_DisplayTimeA_t208, 0u);
        w208::sw(sp + 4u, 1u);
        ::ga2::store<uint64_t>(kData_DisplayTimeB_t208, 0u);
        w208::sw(kData_DisplayCount_t208, 0u);
        w208::sw(sp + 8u, 0u);
        w208::sw(sp + 0x14u, 0u);
        const int32_t sema = CreateSema(sp);
        w208::sw(kData_DisplaySema_t208, static_cast<uint32_t>(sema));
        const int32_t handler = AddIntcHandler(2u, kHandlerC04830, 0u);
        w208::sw(kData_DisplayFlag_t208, static_cast<uint32_t>(handler));
        (void)EnableIntc(2u);
    }
    Common_InitSplitBuffer_C04574(buffer, size);
    Axl_ResetEntryTable_C04722();
    Axl_InitBlock_2cef90();
    Axl_InitState();
    Axl_InitPacketRecords();
    const uint32_t state = Axl_GetStateMember().addr;
    const uint32_t height = w208::lw(state + 0xcu);
    Axl_SetScreenSizeWords_2cf360(w208::lw(state + 8u), height);
    (void)Axl_SetRenderParam7_C04746(w208::sx(w208::lw(kData_RenderParam_t208)));
    (void)Axl_SetDepthParams_C04745(0.0f, 255.0f, w208::floatOf(0x4b7ffffeu), w208::floatOf(0x4b7fffffu));
    for (uint32_t at = 0u; at < 0xa0u; at += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = ::ga2::load<uint64_t>(kData_DisplayRegisters_t208 + at + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            ::ga2::store<uint64_t>(sp + 0x20u + at + 8u * i, words[i]);
    }
    Gs_WriteRegisterList(w208::ptr(sp + 0x20u), 0xa);
    Axl_FinishPacketBuffer();
    (void)Gs_KickPendingList_C04576(0u);
    (void)Axl_WaitPacketSlot_C04591(0u);
    return 1;
}
GA2_END_DISC_NS
