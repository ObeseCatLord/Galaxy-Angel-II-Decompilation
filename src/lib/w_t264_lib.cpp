// Wave t264: entries and adapters.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x25fd20, mugen-1 0x27b888, mugen-2 0x2617d0, eigou-1 0x288608, eigou-2 0x27c8f8; cluster C05514
void Libc_AbortEntry_C05514()
{
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame, 0u, w114::kRa); }
    Libc_abort_C05615();
}

// orig zettai 0x263d28, mugen-1 0x27f930, mugen-2 0x2657d8, eigou-1 0x28c6b0, eigou-2 0x2809a0; cluster C05590
uint32_t Libc_EhInfoWord_C05590()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return load<uint32_t>(Libc_GetEhInfo_C05520());
}

// orig zettai 0x26c2c0, mugen-1 0x287ec8, mugen-2 0x26dd70, eigou-1 0x294c48, eigou-2 0x288f38; cluster C05690
int32_t Libc_vsnprintf_r_C05690(gptr<void> reent, gptr<char> out, uint64_t size,
                                  gptr<const char> format, gptr<void> args)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x60u, w114::kS0);
    store<uint32_t>(sp + 0x54u, reent.addr);
    w114::save(frame, 0x68u, w114::kRa);
    const uint32_t count = size != 0u ? static_cast<uint32_t>(size) - 1u : 0u;
    store<uint16_t>(sp + 0xcu, 0x208u);
    store<uint32_t>(sp + 0x10u, out.addr);
    store<uint32_t>(sp + 0x14u, count);
    store<uint32_t>(sp, out.addr);
    store<uint32_t>(sp + 8u, count);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, args);
    if (size != 0u)
        store<uint8_t>(load<uint32_t>(sp), 0u);
    return result;
}

// orig zettai 0x26c380, mugen-1 0x287f88, mugen-2 0x26de30, eigou-1 0x294d08, eigou-2 0x288ff8; cluster C05692
int32_t Libc_vsprintf_r_C05692(gptr<void> reent, gptr<char> out, gptr<const char> format, gptr<void> args)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp + 0x54u, reent.addr);
    w114::save(frame, 0x60u, w114::kRa);
    store<uint32_t>(sp + 0x14u, 0x7fffffffu);
    store<uint32_t>(sp + 8u, 0x7fffffffu);
    store<uint16_t>(sp + 0xcu, 0x208u);
    store<uint32_t>(sp + 0x10u, out.addr);
    store<uint32_t>(sp, out.addr);
    const int32_t result = Libc_vfprintf(gptr<void>(sp), format, args);
    store<uint8_t>(load<uint32_t>(sp), 0u);
    return result;
}

// orig zettai 0x26df70, mugen-1 0x289b78, mugen-2 0x26fa20, eigou-1 0x2968f8, eigou-2 0x28abe8; cluster C05702
gptr<const char> Libc_SetlocaleEntry_C05702(uint64_t category, uint64_t locale)
{
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame, 0u, w114::kRa); }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t slot = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t slot = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot = 0x002fc7a0u;
#else
    constexpr uint32_t slot = 0x002ef760u;
#endif
    return Libc_SetlocaleR_C05700(gptr<void>(load<uint32_t>(slot)), static_cast<uint32_t>(category), locale);
}

// orig zettai 0x298630, mugen-1 0x2b4ae8, mugen-2 0x29a140, eigou-1 0x2c2b58, eigou-2 0x2b5b68; cluster C06664
uint64_t Libc_CallAdjustedEntry_C06664(gptr<void> self, int64_t index, uint64_t unused, uint64_t a3, uint64_t t0)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const int32_t difference = static_cast<int32_t>(static_cast<uint32_t>(t0) - static_cast<uint32_t>(a3));
    if (index >= 0)
        return static_cast<int64_t>(difference) == index ? 6u : 1u;
    if (index == -2)
        return 1u;
    const uint32_t table = load<uint32_t>(self.addr + 4u);
    const int16_t adjustment = static_cast<int16_t>(load<uint16_t>(table + 0x20u));
    const uint32_t target = load<uint32_t>(table + 0x24u);
    const uint32_t arg = self.addr + static_cast<uint32_t>(adjustment);
    return ::ga2::call<uint64_t(int64_t)>(target, static_cast<int64_t>(static_cast<int32_t>(arg)));
}

GA2_END_DISC_NS
