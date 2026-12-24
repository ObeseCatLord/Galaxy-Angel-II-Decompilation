// t248: w_t248_eh.cpp
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x2605f0, mugen-1 0x27c158, mugen-2 0x2620a0, eigou-1 0x288ed8, eigou-2 0x27d1c8; cluster C05530
// Calls the runtime match callback from the exception information.
int32_t Libc_EhRuntimeMatch_C05530(uint64_t value)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t info = Libc_GetEhInfo_C05520();
    const uint32_t fn = load<uint32_t>(load<uint32_t>(info));
    if (fn == 0u) return 0;
    return ::ga2::call<uint64_t(uint32_t, uint64_t, uint32_t)>(fn, load<uint32_t>(info), value, 0u) != 0u ? 1 : 0;
}

// orig zettai 0x263130, mugen-1 0x27ed38, mugen-2 0x264be0, eigou-1 0x28bab8, eigou-2 0x27fda8; cluster C05577
// RTTI match fills the result record when the type slots compare equal.
uint32_t UserTypeInfo_vfn_2_C05577(uint64_t self, uint64_t flags, uint64_t type, uint64_t value, gptr<uint32_t> out)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    if (Common_StringSlotsEqual_C05571(self, type) == 0u) return 0u;
    store<uint32_t>(out.addr, static_cast<uint32_t>(value));
    store<uint32_t>(out.addr + 8u, 8u);
    store<uint32_t>(out.addr + 4u, static_cast<uint32_t>(flags));
    return (flags & 6u) == 4u ? 1u : 0u;
}

// orig zettai 0x263d80, mugen-1 0x27f988, mugen-2 0x265830, eigou-1 0x28c708, eigou-2 0x2809f8; cluster C05592
// Checks the type tag and resolves the exception object for type matching.
uint32_t Libc_MatchException_C05592(gptr<void> self, uint64_t callback, gptr<void> type)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if (type.addr != 0u && load<int16_t>(type.addr + 4u) != 4) return 0u;
    if (callback == UINT64_MAX) return 1u;
    const uint64_t object = ::ga2::call<uint64_t(int32_t)>(static_cast<uint32_t>(callback),
        type.addr != 0u ? 4 : static_cast<int32_t>(self.addr));
    return Common_TypeMatch_C05608(object, load<uint32_t>(self.addr + 0xcu),
        load<uint32_t>(self.addr + 0x28u), gptr<void>(self.addr + 8u)) != 0 ? 1u : 0u;
}

// orig zettai 0x2675e8, mugen-1 0x2831f0, mugen-2 0x269098, eigou-1 0x28ff70, eigou-2 0x284260; cluster C05647
// Newlib reentrant printf wrapper; saves integer and floating argument registers.
int32_t Libc_printf_r_C05647(gptr<void> reent, gptr<const char> format, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1, uint64_t t2, uint64_t t3, float f12, float f13, float f14, float f15, float f16, float f17, float f18, float f19)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0u, w114::kRa);
    const uint64_t words[]{a2, a3, t0, t1, t2, t3};
    for (uint32_t i = 0; i < 6u; ++i) store<uint64_t>(sp + 0x30u + i * 8u, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i) store<float>(sp + 0x10u + i * 4u, floats[i]);
    return Libc__vfprintf_r(reent, gptr<void>(load<uint32_t>(reent.addr + 8u)), format, gptr<void>(sp + 0x30u));
}

// orig zettai 0x260950, mugen-1 0x27c4b8, mugen-2 0x262400, eigou-1 0x289238, eigou-2 0x27d528; cluster C05536
// SDK symbol next_stack_level: obtains the frame rules for pc and advances the previous frame's
// base using the saved register, optional indirection and the new CFA offset.
gptr<void> next_stack_level(uint64_t pc, gptr<void> previous, gptr<void> out)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const gptr<void> state = __frame_state_for(pc, out);
    if (state.addr == 0u)
        return state;
    const uint32_t reg = load<uint16_t>(state.addr + 0x3f8u);
    if (load<int8_t>(previous.addr + reg + 0x3fcu) != 0)
    {
        const uint32_t address = get_reg_addr(static_cast<int32_t>(reg), previous);
        store<uint32_t>(state.addr, static_cast<uint32_t>(load<uint64_t>(address)));
    }
    else
        store<uint32_t>(state.addr, load<uint32_t>(previous.addr));
    if (load<int8_t>(state.addr + 0x477u) != 0)
    {
        const uint32_t address = load<uint32_t>(state.addr) + load<uint32_t>(state.addr + 0x10u);
        store<uint32_t>(state.addr, load<uint32_t>(address));
    }
    const uint32_t base = load<uint32_t>(state.addr);
    store<uint32_t>(state.addr, base + load<uint32_t>(state.addr + 8u));
    return state;
}
GA2_END_DISC_NS
