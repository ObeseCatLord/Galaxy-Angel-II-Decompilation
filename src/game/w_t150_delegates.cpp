// Wave t150, game: static member-function delegate thunks C06575, C06577, C06622, C06639 (object in t0), C06615 (object in a0) and
// C06638 (object in a1). Same shape as src/game/w_t130_delegates.cpp: a record holds the halfword `this` adjustment (+0), the halfword
// slot index (+2) and the halfword vtable offset (+4); index >= 0 takes the 8 byte vtable entry (index - 1) of the object, whose upper
// word is the function and whose low halfword is a further adjustment; index < 0 calls the fixed function `fallback` (the cluster
// named in each comment). The adjusted object goes to a0 of a jalr (ga2::call). The original keeps ra at +0 of a 0x10 byte frame.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t150.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t callRecordDelegate(uint32_t record, uint32_t fallback, uint32_t object)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const int32_t index = at<int16_t>(record + 2u);
        const int32_t adjust = at<int16_t>(record + 0u);
        uint32_t target;
        int32_t offset = adjust;
        if (index < 0)
        {
            target = fallback;
        }
        else
        {
            const uint32_t vtable = at<uint32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record + 4u))));
            const uint64_t entry = at<uint64_t>(vtable + (static_cast<uint32_t>(index) << 3) - 8u);
            target = static_cast<uint32_t>(entry >> 32);
            offset = static_cast<int32_t>(static_cast<int16_t>(entry & 0xffffu)) + adjust;
        }
        return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(object + static_cast<uint32_t>(offset)));
    }
}

// orig zettai 0x00294278, mugen-1 0x002b0728, mugen-2 0x00295d88, eigou-1 0x002be770, eigou-2 0x002b17a8; cluster C06575
// descriptive name: the delegate record kData_Rec_C06575_t150 applied to the object in t0 (the fifth integer argument; a0-a3 are overwritten); index < 0 calls the function of cluster C03515 (zettai
// 0x1da748, mugen-1 0x1f2de8, mugen-2 0x1dc1f0, eigou-1 0x1fd120, eigou-2 0x1f39c8). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06575(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001da748u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x001f2de8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x001dc1f0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x001fd120u;
#else
    constexpr uint32_t kFallback = 0x001f39c8u;
#endif
    return callRecordDelegate(kData_Rec_C06575_t150, kFallback, t0.addr);
}

// orig zettai 0x00294340, mugen-1 0x002b07f0, mugen-2 0x00295e50, eigou-1 0x002be838, eigou-2 0x002b1870; cluster C06577
// descriptive name: the delegate record kData_Rec_C06577_t150 applied to the object in t0 (the fifth integer argument; a0-a3 are overwritten); index < 0 calls the function of cluster C03531 (zettai
// 0x1dbde0, mugen-1 0x1f4480, mugen-2 0x1dd888, eigou-1 0x1fe7b8, eigou-2 0x1f5060). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06577(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001dbde0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x001f4480u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x001dd888u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x001fe7b8u;
#else
    constexpr uint32_t kFallback = 0x001f5060u;
#endif
    return callRecordDelegate(kData_Rec_C06577_t150, kFallback, t0.addr);
}

// orig zettai 0x00295a10, mugen-1 0x002b1ec8, mugen-2 0x00297520, eigou-1 0x002bff10, eigou-2 0x002b2f48; cluster C06615
// descriptive name: the delegate record kData_Rec_C06615_t150 applied to the object in a0 (the other argument registers are overwritten); index < 0 calls the function of cluster C04052 (zettai
// 0x1fe658, mugen-1 0x217ca0, mugen-2 0x200100, eigou-1 0x224850, eigou-2 0x218c78). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06615(gptr<void> a0)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001fe658u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x00217ca0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00200100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x00224850u;
#else
    constexpr uint32_t kFallback = 0x00218c78u;
#endif
    return callRecordDelegate(kData_Rec_C06615_t150, kFallback, a0.addr);
}

// orig zettai 0x00296230, mugen-1 0x002b26e8, mugen-2 0x00297d40, eigou-1 0x002c0730, eigou-2 0x002b3768; cluster C06622
// descriptive name: the delegate record kData_Rec_C06622_t150 applied to the object in t0 (the fifth integer argument; a0-a3 are overwritten); index < 0 calls the function of cluster C04093 (zettai
// 0x200198, mugen-1 0x219838, mugen-2 0x201c40, eigou-1 0x226438, eigou-2 0x21a8a8). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06622(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x00200198u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x00219838u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00201c40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x00226438u;
#else
    constexpr uint32_t kFallback = 0x0021a8a8u;
#endif
    return callRecordDelegate(kData_Rec_C06622_t150, kFallback, t0.addr);
}

// orig zettai 0x00297078, mugen-1 0x002b3530, mugen-2 0x00298b88, eigou-1 0x002c15a0, eigou-2 0x002b45b0; cluster C06638
// descriptive name: the delegate record kData_Rec_C06638_t150 applied to the object in a1 (the second argument; a0 is ignored); index < 0 calls the function of cluster C04173 (zettai
// 0x204258, mugen-1 0x21d988, mugen-2 0x205d00, eigou-1 0x22a640, eigou-2 0x21e9f8). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06638(uint64_t a0, gptr<void> a1)
{
    (void)a0;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x00204258u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x0021d988u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00205d00u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x0022a640u;
#else
    constexpr uint32_t kFallback = 0x0021e9f8u;
#endif
    return callRecordDelegate(kData_Rec_C06638_t150, kFallback, a1.addr);
}

// orig zettai 0x002970f0, mugen-1 0x002b35a8, mugen-2 0x00298c00, eigou-1 0x002c1618, eigou-2 0x002b4628; cluster C06639
// descriptive name: the delegate record kData_Rec_C06639_t150 applied to the object in t0 (the fifth integer argument; a0-a3 are overwritten); index < 0 calls the function of cluster C04166 (zettai
// 0x203d80, mugen-1 0x21d4b0, mugen-2 0x205828, eigou-1 0x22a168, eigou-2 0x21e520). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06639(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x00203d80u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x0021d4b0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00205828u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x0022a168u;
#else
    constexpr uint32_t kFallback = 0x0021e520u;
#endif
    return callRecordDelegate(kData_Rec_C06639_t150, kFallback, t0.addr);
}

GA2_END_DISC_NS
