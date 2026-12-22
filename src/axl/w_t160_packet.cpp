// Wave t160, axl: AxlPktSetCurrentPointer (C04602, axl_pkt.c). Name: the assertion's function string.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t160_assert.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00224cb8, mugen-1 0x0023e710, mugen-2 0x00226768, eigou-1 0x0024b410, eigou-2 0x0023f780; cluster C04602
// Unless bit 0 of the state word is set: keeps the old words +0x60..+0x6f at +0x70, makes pointer the packet start and
// current word, initialises the record at pointer and makes what follows it current. Returns 1 (0 when the bit is set).
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t AxlPktSetCurrentPointer(::ga2::gptr<void> pointer)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (Axl_TestStateBit0() != 0u)
        return 0;
    const uint32_t state = kData_AxlState_t160;
    const uint32_t flags = ::ga2::load<uint32_t>(state);
    const uint64_t low = ::ga2::load<uint64_t>(state + 0x60u);
    const uint64_t high = ::ga2::load<uint64_t>(state + 0x68u);
    ::ga2::store<uint64_t>(state + 0x70u, low);
    ::ga2::store<uint64_t>(state + 0x78u, high);
    ::ga2::store<uint32_t>(state + 0x60u, pointer.addr);
    ::ga2::store<uint32_t>(state, flags | 1u);
    ::ga2::store<uint32_t>(state + 0x64u, pointer.addr);
    ::ga2::store<uint32_t>(state + 0x68u, 0u);
    ::ga2::store<uint32_t>(state + 0x6Cu, 0u);
    const uint32_t next = Axl_InitRecord_2cf780(pointer).addr;
    if (::ga2::load<uint32_t>(state + 0x64u) == 0u)
        w160::assertFailed(kData_Str_AssertFormat_C04602_t160, kData_Str_AssertFile_C04602_t160, 0x470u,
                           kData_Str_AssertFunction_C04602_t160, kData_Str_AssertExpression_C04602_t160,
                           kAddr_AxlPktSetCurrentPointer + 0xA4u);
    ::ga2::store<uint32_t>(state + 0x64u, next);
    return 1;
}

GA2_END_DISC_NS
