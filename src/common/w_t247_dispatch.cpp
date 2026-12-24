// t247: indirect dispatch and the shared voice manager pointer.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t signedWord247(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kManager247 = 0x2b6688u, kFlag247 = 0x2b6684u, kStop247 = 0x2b6680u, kVoice247 = 0x2b68e0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kManager247 = 0x2d2b88u, kFlag247 = 0x2d2b84u, kStop247 = 0x2d2b80u, kVoice247 = 0x2d2de0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kManager247 = 0x2b8188u, kFlag247 = 0x2b8184u, kStop247 = 0x2b8180u, kVoice247 = 0x2b83e0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager247 = 0x2e0c08u, kFlag247 = 0x2e0c04u, kStop247 = 0x2e0c00u, kVoice247 = 0x2e0e60u;
#else
    constexpr uint32_t kManager247 = 0x2d3c08u, kFlag247 = 0x2d3c04u, kStop247 = 0x2d3c00u, kVoice247 = 0x2d3e60u;
#endif
}

// orig zettai 0x103788, mugen-1 0x1037e8, mugen-2 0x103810, eigou-1 0x1037e8, eigou-2 0x1037e8; cluster C00053
// Dispatch through the table reached through the word at +0x34.
uint64_t Common_C00053(gptr<void> self, uint64_t a1, uint64_t unusedA2, uint64_t a3)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    (void)unusedA2;
    const uint32_t base = load<uint32_t>(self.addr);
    const uint32_t table = load<uint32_t>(base + 0x34u) + 0x28u;
    const int16_t offset = load<int16_t>(table);
    const uint32_t fn = load<uint32_t>(table + 4u);
    const uint64_t adjusted = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(base + static_cast<uint32_t>(offset))));
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(fn, adjusted, a1, base, a3);
}

// orig zettai 0x1207f0, mugen-1 0x120a08, mugen-2 0x120870, eigou-1 0x120a08, eigou-2 0x120a08; cluster C00561
// Forward the arguments through the manager's slot at +4.
uint64_t Common_C00561(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t mgr = load<uint32_t>(kManager247);
    const uint32_t fn = load<uint32_t>(mgr + 4u);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        fn, signedWord247(load<uint32_t>(mgr)), a0, a1, a2, a3, t0);
}

// orig zettai 0x120838, mugen-1 0x120a50, mugen-2 0x1208b8, eigou-1 0x120a50, eigou-2 0x120a50; cluster C00562
// Forward the arguments through the manager's slot at +8.
uint64_t Common_C00562(uint64_t a0, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t mgr = load<uint32_t>(kManager247);
    const uint32_t fn = load<uint32_t>(mgr + 8u);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(fn, signedWord247(load<uint32_t>(mgr)), a0, a1, a2);
}

// orig zettai 0x126b90, mugen-1 0x126d60, mugen-2 0x126c10, eigou-1 0x126ed0, eigou-2 0x126d60; cluster C00655
// Destroy the voice manager if present and clear its pointer.
void Common_C00655()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t mgr = load<uint32_t>(kVoice247);
    if (mgr != 0u)
    {
        (void)Game_DestroyVoiceManager_C00657(gptr<void>(mgr), 3u);
        store<uint32_t>(kVoice247, 0u);
    }
}

// orig zettai 0x220b70, mugen-1 0x23a598, mugen-2 0x222620, eigou-1 0x247298, eigou-2 0x23b608; cluster C04512
// Invoke the slot at +0x84 and return 3 when it returns zero.
int32_t Common_C04512(gptr<void> self, uint64_t a1, gptr<uint32_t> a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t arg = load<uint32_t>(a2.addr);
    const uint32_t a3 = load<uint32_t>(self.addr + 0x28u);
    const uint32_t fn = load<uint32_t>(self.addr + 0x84u);
    const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(fn, self.addr, a1, signedWord247(arg), signedWord247(a3));
    return result != 0u ? 0 : 3;
}

// orig zettai 0x220d00, mugen-1 0x23a728, mugen-2 0x2227b0, eigou-1 0x247428, eigou-2 0x23b798; cluster C04515
// Invoke the slot at +0x8c with the truth value of the word at a2.
int32_t Common_C04515(gptr<void> self, uint64_t a1, gptr<uint32_t> a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t arg = load<uint32_t>(a2.addr) != 0u ? 1u : 0u;
    const uint32_t a3 = load<uint32_t>(self.addr + 0x28u);
    const uint32_t fn = load<uint32_t>(self.addr + 0x8cu);
    const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(fn, self.addr, a1, signedWord247(arg), signedWord247(a3));
    return result != 0u ? 0 : 3;
}
GA2_END_DISC_NS
