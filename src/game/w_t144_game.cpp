// t144, game: COmakeTopPage::vfn_7 (C01104) and the dispatcher C01155 (virtual calls through the objects a global names).
// Every number that differs between the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t144.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sext144(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x001467e0, mugen-1 0x00149598, mugen-2 0x00147028, eigou-1 0x00141da0, eigou-2 0x0014a0e0; cluster C01104
// COmakeTopPage::vfn_7 (name hint of the cluster: vtable slot 7). Cg_Start(0.0f, the manager at +4, the object at +0x14, mode) with mode 1
// when the word at +0xC is not zero, else 2 (the original also zeroes a3 / t0, which Cg_Start does not use); on eigou-1 a second
// Cg_Start follows with the object at +0x18, f12 is f20 (zeroed, the caller's f20 is saved at +0x10 of the 0x20 byte frame and put
// back). Then the refresh: C01113(self) on zettai and mugen-1, C01167(self) on the others. On zettai and mugen-1 the word +0xC is
// read again: zero is returned, otherwise C01225(*self, 6, 3, 1) and its whole v0; on the other discs the refresh's v0 is returned.
// Frame 0x10 (0x20 on eigou-1): s0 +0, ra +8.
uint64_t COmakeTopPage_vfn_7(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0x20u);
#else
    ::ga2::GuestFrame frame(0x10u);
#endif
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, std::bit_cast<uint32_t>(ctx->f[20]));
    const float savedF20 = ctx->f[20];
#endif
    const int32_t mode = field<uint32_t>(self, 0xCu) != 0u ? 1 : 2;
#if GA2_DISC_IS(EIGOU_1)
    ctx->f[20] = 0.0f; // mtc1 zero, f20
    (void)Cg_Start(ctx->f[20], gptr<void>(field<uint32_t>(self, 4u)), gptr<void>(field<uint32_t>(self, 0x14u)), mode);
    (void)Cg_Start(ctx->f[20], gptr<void>(field<uint32_t>(self, 4u)), gptr<void>(field<uint32_t>(self, 0x18u)), mode);
    const uint64_t result = sext144(Game_ReplaceReferencesBySelector_C01167(self));
    ctx->f[20] = savedF20;
    return result;
#else
    (void)Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 4u)), gptr<void>(field<uint32_t>(self, 0x14u)), mode);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    (void)Game_RefreshObjectReferences_C01113(self);
    if (field<uint32_t>(self, 0xCu) == 0u)
        return 0u;
    return Game_CallSlotObjectMethod_C01225(gptr<void>(field<uint32_t>(self, 0u)), 6u, 3u, 1u);
#else
    return sext144(Game_ReplaceReferencesBySelector_C01167(self));
#endif
#endif
}

#if !GA2_DISC_IS(EIGOU_2)
// orig zettai 0x00146370, mugen-1 0x001490e8, mugen-2 0x00146bd8, eigou-1 0x0014a180; cluster C01155 (not on eigou-2)
// Descriptive name. The word at +0x10 of `self` names a flag word: with its bit 0 clear the result is the constant the listing's lui
// leaves in v0 (0x2B0000 on zettai, 0x2D0000 mugen-1, 0x2C0000 mugen-2, 0x2E0000 eigou-1). Otherwise the not-sign-bit test of the
// object the global word kData_Ptr_2b68f0_t144 holds (Common_GetNotSignBit7840_C06707 on zettai, Common_WordTailNonNegative
// (C00703) on the other discs) decides: non-zero is returned as it is; zero goes on with the object chain: object = **kData_Ptr_2b6640_t144
// and its vtable word +0x34 (adjust halfword, function at +4) entry +0x40 is called with (adjusted object, 1, object). A result below
// zero (the whole register) then calls entry +0x10 of the object read again (adjusted, 1, 1, object), otherwise entry +0x28 (adjusted,
// 0, object); the called function's v0 is the result. Frame 0x10: s0 +0, ra +8.
uint64_t Game_DispatchByGlobalObject_C01155(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHigh = 0x2Bu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHigh = 0x2Du;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHigh = 0x2Cu;
#else
    constexpr uint32_t kHigh = 0x2Eu;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t flagWord = field<uint32_t>(self, 0x10u);
    if ((at<uint32_t>(flagWord) & 1u) == 0u)
        return sext144(kHigh << 16);
    const gptr<void> argument(at<uint32_t>(kData_Ptr_2b68f0_t144));
#if GA2_DISC_IS(ZETTAI)
    const uint32_t notSet = Common_GetNotSignBit7840_C06707(argument);
#else
    const uint32_t notSet = Common_WordTailNonNegative(argument);
#endif
    if (notSet != 0u)
        return sext144(notSet);
    const uint32_t holder = kData_Ptr_2b6640_t144; // s0
    {
        const uint32_t object = at<uint32_t>(at<uint32_t>(holder));
        const uint32_t entry = at<uint32_t>(object + 0x34u) + 0x40u;
        const int16_t adjust = at<int16_t>(entry);
        const uint32_t function = at<uint32_t>(entry + 4u);
        const int64_t first = static_cast<int64_t>(::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t)>(
            function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 1u, sext144(object)));
        if (first < 0)
        {
            const uint32_t again = at<uint32_t>(at<uint32_t>(holder));
            const uint32_t entry2 = at<uint32_t>(again + 0x34u) + 0x10u;
            const int16_t adjust2 = at<int16_t>(entry2);
            const uint32_t function2 = at<uint32_t>(entry2 + 4u);
            return ::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t, uint64_t)>(
                function2, gptr<void>(again + static_cast<uint32_t>(static_cast<int32_t>(adjust2))), 1u, 1u, sext144(again));
        }
    }
    const uint32_t object = at<uint32_t>(at<uint32_t>(holder));
    const uint32_t entry = at<uint32_t>(object + 0x34u) + 0x28u;
    const int16_t adjust = at<int16_t>(entry);
    const uint32_t function = at<uint32_t>(entry + 4u);
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t)>(
        function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 0u, sext144(object));
}
#endif
GA2_END_DISC_NS
