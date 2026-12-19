// t123: art-free test of C00856 (Common_ReleaseKeyedSlotObjectsAnsweringZero_C00856, src/common/w_t123_keyed.cpp): the pass over the
// keyed slot table that releases the objects whose vtable slot +0x30 answers 0. The table, its list, the objects and their vtables
// are built in synthetic guest memory; the indirect calls go to stubs (tests/w_t115_support.h). Expected memory comes from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    int runW123KeyedRelease()
    {
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00900000u, kObjects = 0x00910000u, kVtables = 0x00920000u;
        const uint32_t kFreeHead = 0xfeed0001u;
        // scenario 0: four objects; 1: an empty list
        for (const bool guest : {true, false})
            for (unsigned scenario = 0; scenario < 2u; ++scenario)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_2badf0_t119, kTable);
                put32(kTable + 0x28u, kFreeHead);
                put32(kTable + 0x182cu, 3u);
                const uint32_t sentinel = kTable + 0x20u;
                const unsigned count = scenario == 1u ? 0u : 4u;
                const uint32_t indexOf[4] = {0x7u, 0x105u, 0x1ffu, 0x20u};
                const uint32_t keyOf[4] = {(2u << 9) | 0x7u, (5u << 9) | 0x105u, (3u << 9) | 0x1ffu, (0x7fffffu << 9) | 0x20u};
                const uint32_t tableKeyOf[4] = {keyOf[0], keyOf[1], (4u << 9) | 0x1ffu, keyOf[3]}; // object 2 does not match
                const int16_t askAdjust[4] = {0x20, -8, 0, 0x40}, releaseAdjust[4] = {0, -0x18, 0x30, 8};
                put32(sentinel, count == 0u ? sentinel : kObjects + 4u);
                put32(sentinel + 4u, count == 0u ? sentinel : kObjects + 0x100u * (count - 1u) + 4u);
                for (unsigned k = 0; k < count; ++k)
                {
                    const uint32_t object = kObjects + 0x100u * k, vtable = kVtables + 0x100u * k;
                    put32(object, vtable);
                    put32(object + 4u, k + 1u < count ? kObjects + 0x100u * (k + 1u) + 4u : sentinel);
                    put32(object + 8u, k == 0u ? sentinel : kObjects + 0x100u * (k - 1u) + 4u);
                    put32(object + 0xcu, keyOf[k]);
                    put32(kTable + 0x82cu + 4u * indexOf[k], tableKeyOf[k]);
                    put32(kTable + 0x2cu + 4u * indexOf[k], 0x1000u + k);
                    put16(vtable + 0x30u, static_cast<uint16_t>(askAdjust[k]));
                    put32(vtable + 0x34u, stubAddress(0));
                    put16(vtable + 0x18u, static_cast<uint16_t>(releaseAdjust[k]));
                    put32(vtable + 0x1cu, stubAddress(1));
                }
                // answers: object 0 non-zero (only the low word is zero in the second: the whole register counts), 1 zero, 2 zero, 3 zero
                stubs().results[0] = {1u, 0u, 0u, 0u};
                if (scenario == 0u)
                    stubs().results[0][0] = 0x100000000ull;
                (void)invoke<&Common_ReleaseKeyedSlotObjectsAnsweringZero_C00856>(env, guest,
                                                                                   kAddr_Common_ReleaseKeyedSlotObjectsAnsweringZero_C00856);
                const auto &seen = stubs().seen;
                GA2T_CHECK(env.preserved());
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get64(kStack - 0x50u + 8u * i) == pattern(16u + i));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
                if (scenario == 1u)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(sentinel) == sentinel && get32(kTable + 0x182cu) == 3u);
                    continue;
                }
                // order: ask 0 (answers non-zero: nothing), ask 1, release 1, ask 2, release 2, ask 3, release 3
                const unsigned order[7] = {0, 0, 1, 0, 1, 0, 1};
                const unsigned who[7] = {0, 1, 1, 2, 2, 3, 3};
                GA2T_CHECK(seen.size() == 7u);
                for (size_t n = 0; n < seen.size() && n < 7u; ++n)
                {
                    const unsigned k = who[n];
                    const int16_t adjust = order[n] == 0u ? askAdjust[k] : releaseAdjust[k];
                    GA2T_CHECK(seen[n].stub == order[n]);
                    GA2T_CHECK(seen[n].a0 == sx(kObjects + 0x100u * k + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                    GA2T_CHECK(seen[n].sp == kStack - 0x50u - kCalloutGap);
                    if (order[n] == 1u)
                        GA2T_CHECK(seen[n].a1 == 3u);
                    for (unsigned i = 0; i < 8u; ++i)
                        GA2T_CHECK(seen[n].frame[i] == pattern(16u + i));
                    GA2T_CHECK(seen[n].frame[8] == kReturn);
                }
                // the table: objects 1 and 3 give their keys back, object 2 does not match, object 0 is left alone
                GA2T_CHECK(get32(kTable + 0x82cu + 4u * 0x105u) == ((6u << 9) | 0x105u));
                GA2T_CHECK(get32(kTable + 0x82cu + 4u * 0x20u) == ((1u << 9) | 0x20u));
                GA2T_CHECK(get32(kTable + 0x82cu + 4u * 0x1ffu) == tableKeyOf[2]);
                GA2T_CHECK(get32(kTable + 0x82cu + 4u * 0x7u) == tableKeyOf[0]);
                GA2T_CHECK(get32(kTable + 0x2cu + 4u * 0x105u) == kFreeHead && get32(kTable + 0x2cu + 4u * 0x20u) == kFreeHead);
                GA2T_CHECK(get32(kTable + 0x2cu + 4u * 0x1ffu) == 0x1002u && get32(kTable + 0x2cu + 4u * 0x7u) == 0x1000u);
                GA2T_CHECK(get32(kTable + 0x102cu + 4u * 3u) == 0x105u && get32(kTable + 0x102cu + 4u * 4u) == 0x20u);
                GA2T_CHECK(get32(kTable + 0x182cu) == 5u && get32(kTable + 0x28u) == kFreeHead);
                // the list: only object 0 is left
                const uint32_t link0 = kObjects + 4u;
                GA2T_CHECK(get32(sentinel) == link0 && get32(sentinel + 4u) == link0);
                GA2T_CHECK(get32(link0) == sentinel && get32(link0 + 4u) == sentinel);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123KeyedRelease);
}
GA2_END_DISC_NS
