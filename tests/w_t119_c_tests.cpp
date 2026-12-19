// t119: art-free test of C00852 (Common_UpdateKeyedSlotObjects_C00852, src/common/w_t119_keyed.cpp): the per-frame pass over the
// keyed slot table. The table, its list, the objects and their vtables are built in synthetic guest memory; the indirect calls go
// to stubs (tests/w_t115_support.h). Expected memory comes from the listing (key words, free stack, links); the effect of the
// native Common_UpdateMatrixSource is taken from running it on a copy of the owner object.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    inline void note119(const char *name, int checks0)
    {
        std::fprintf(stderr, "[t119] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checks0);
    }

    using ::ga2::gptr;
    using namespace ::t115test;

    int runW119KeyedUpdate()
    {
        const int checks0 = ::ga2test::counters().checks;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00900000u, kOwner = 0x00905000u, kMatrix = 0x00906000u, kModel = 0x00907000u,
                           kObjects = 0x00910000u, kVtables = 0x00920000u;
        const float kDt = 0.25f;
        const uint32_t kFreeHead = 0xfeed0001u;
        // scenario 0: runs; 1: the owner word is 0; 2: the busy word +8 is not 0; 3: runs with an empty list
        for (const bool guest : {true, false})
            for (unsigned scenario = 0; scenario < 4u; ++scenario)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Ptr_2badf0_t119, kTable);
                put32(kTable + 4u, scenario == 1u ? 0u : kOwner);
                put32(kTable + 8u, scenario == 2u ? 7u : 0u);
                put32(kTable + 0x28u, kFreeHead);
                put32(kTable + 0x182cu, 3u);
                // owner objects: the real one and its model copy (position +0, velocity +0x10, matrix pointer +0x20, mode +0x24)
                const float matrix[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1.5f, -2.0f, 4.0f, 1};
                for (unsigned i = 0; i < 16u; ++i)
                    put32(kMatrix + 4u * i, floatBitsOf(matrix[i]));
                for (const uint32_t o : {kOwner, kModel})
                {
                    const float position[4] = {3.0f, 4.0f, 5.0f, 1.0f};
                    for (unsigned i = 0; i < 4u; ++i)
                    {
                        put32(o + 4u * i, floatBitsOf(position[i]));
                        put32(o + 0x10u + 4u * i, floatBitsOf(0.5f * static_cast<float>(i)));
                    }
                    put32(o + 0x20u, kMatrix);
                    put32(o + 0x24u, 0u);
                }
                const uint32_t sentinel = kTable + 0x20u;
                const unsigned count = scenario == 3u ? 0u : 4u;
                const uint32_t indexOf[4] = {0x7u, 0x105u, 0x1ffu, 0x20u};
                const uint32_t keyOf[4] = {(2u << 9) | 0x7u, (5u << 9) | 0x105u, (3u << 9) | 0x1ffu, (0x7fffffu << 9) | 0x20u};
                const uint32_t tableKeyOf[4] = {keyOf[0], keyOf[1], (4u << 9) | 0x1ffu, keyOf[3]}; // object 2 does not match
                const int16_t askAdjust[4] = {0x20, -8, 0, 0x40}, updateAdjust[4] = {0x10, 0, 0, 0}, releaseAdjust[4] = {0, -0x18, 0x30, 8};
                put32(sentinel, count == 0u ? sentinel : kObjects + 4u);
                put32(sentinel + 4u, count == 0u ? sentinel : kObjects + 0x100u * (count - 1u) + 4u);
                for (unsigned k = 0; k < count; ++k)
                {
                    const uint32_t object = kObjects + 0x100u * k, vtable = kVtables + 0x100u * k;
                    put32(object, vtable);
                    put32(object + 4u, k + 1u < count ? kObjects + 0x100u * (k + 1u) + 4u : sentinel);          // next
                    put32(object + 8u, k == 0u ? sentinel : kObjects + 0x100u * (k - 1u) + 4u);                 // previous
                    put32(object + 0xcu, keyOf[k]);
                    put32(kTable + 0x82cu + 4u * indexOf[k], tableKeyOf[k]);
                    put32(kTable + 0x2cu + 4u * indexOf[k], 0x1000u + k); // the slot's object pointer: replaced by the free head when released
                    put16(vtable + 0x28u, static_cast<uint16_t>(askAdjust[k]));
                    put32(vtable + 0x2cu, stubAddress(0));
                    put16(vtable + 0x20u, static_cast<uint16_t>(updateAdjust[k]));
                    put32(vtable + 0x24u, stubAddress(1));
                    put16(vtable + 0x18u, static_cast<uint16_t>(releaseAdjust[k]));
                    put32(vtable + 0x1cu, stubAddress(2));
                }
                stubs().results[0] = {0u, 0x100000000ull, 1u, 0x8000000000000000ull};
                // the model of the owner update
                Common_UpdateMatrixSource(gptr<void>(kModel), kDt);
                (void)invoke<&Common_UpdateKeyedSlotObjects_C00852>(env, guest, kAddr_Common_UpdateKeyedSlotObjects_C00852, kDt);
                const auto &seen = stubs().seen;
                const bool runs = scenario == 0u || scenario == 3u;
                // the owner: updated only when the pass runs
                if (runs)
                    for (unsigned i = 0; i < 0x28u; i += 4u)
                        GA2T_CHECK(get32(kOwner + i) == get32(kModel + i));
                else
                    GA2T_CHECK(get32(kOwner) == floatBitsOf(3.0f) && get32(kOwner + 0x10u) == floatBitsOf(0.0f));
                if (scenario != 0u)
                {
                    GA2T_CHECK(seen.empty());
                }
                else
                {
                    // order: ask 0, update 0, ask 1, release 1, ask 2, release 2, ask 3, release 3
                    const unsigned order[8] = {0, 1, 0, 2, 0, 2, 0, 2};
                    const unsigned who[8] = {0, 0, 1, 1, 2, 2, 3, 3};
                    GA2T_CHECK(seen.size() == 8u);
                    for (size_t n = 0; n < seen.size() && n < 8u; ++n)
                    {
                        const unsigned k = who[n];
                        const int16_t adjust = order[n] == 0u ? askAdjust[k] : order[n] == 1u ? updateAdjust[k] : releaseAdjust[k];
                        GA2T_CHECK(seen[n].stub == order[n]);
                        GA2T_CHECK(seen[n].a0 == sx(kObjects + 0x100u * k + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                        GA2T_CHECK(seen[n].sp == kStack - 0x50u - kCalloutGap);
                        if (order[n] == 1u)
                            GA2T_CHECK(seen[n].f12 == floatBitsOf(kDt));
                        if (order[n] == 2u)
                            GA2T_CHECK(seen[n].a1 == 3u);
                        for (unsigned i = 0; i < 8u; ++i)
                            GA2T_CHECK(seen[n].frame[i] == pattern(16u + i));
                        GA2T_CHECK(seen[n].frame[8] == kReturn);
                        GA2T_CHECK(static_cast<uint32_t>(seen[n].frame[9]) == floatBitsOf(floatOf(0x3f000000u + 20u)));
                    }
                    // the table: object 1 and 3 give their keys back, object 2 does not match; the free stack and the count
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
                GA2T_CHECK(env.preserved());
                // the frame: s0 .. s7 at 0 .. 0x38, ra at 0x40, f20 at 0x48 of 0x50 bytes
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get64(kStack - 0x50u + 8u * i) == pattern(16u + i));
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
                GA2T_CHECK(get32(kStack - 8u) == floatBitsOf(floatOf(0x3f000000u + 20u)));
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        note119("runW119KeyedUpdate", checks0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW119KeyedUpdate);
}
GA2_END_DISC_NS
