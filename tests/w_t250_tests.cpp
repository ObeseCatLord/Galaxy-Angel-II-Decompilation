// Synthetic cases for the t250 translations.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t171.h"

GA2_BEGIN_DISC_NS
namespace tests {
using namespace ::t115test;
using ::ga2::gptr;
namespace {
constexpr uint32_t obj250 = 0x00950000u, owner250 = 0x00951000u, list250 = 0x00952000u,
                   object250 = 0x00953000u, table250 = 0x00954000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
template <auto Fn> void releaseCases250(uint32_t entry) {
    for (bool guest : {false, true}) for (bool present : {false, true}) {
        Env e;
        GA2T_CHECK(e.ok);
        if (!e.ok) continue;
        e.prepare();
        put32(kData_Ptr_2b6640_t106, owner250);
        put32(owner250 + 4u, list250);
        const uint32_t sentinel = list250 + 0x2cu;
        put32(sentinel, sentinel);
        put32(sentinel + 4u, sentinel);
        put32(obj250 + 0x60u, present ? object250 : 0u);
        put32(object250 + 0x1cu, table250);
        put16(table250 + 8u, static_cast<uint16_t>(-12));
        put32(table250 + 0xcu, stubAddress(0));
        invoke<Fn>(e, guest, entry, gptr<void>(obj250));
        GA2T_CHECK(stubs().seen.size() == (present ? 1u : 0u));
        if (present && !stubs().seen.empty()) {
            GA2T_CHECK(stubs().seen[0].a0 == sx(object250 - 12u));
            GA2T_CHECK(stubs().seen[0].a1 == 3u);
        }
        GA2T_CHECK(get32(obj250 + 0x60u) == (present ? object250 : 0u));
    }
}
#endif
void nodes250() {
    using namespace t181test;
    for (bool guest : {false, true}) {
        {
            Fixture f;
            GA2T_CHECK(f.env.ok);
            if (!f.env.ok) continue;
            put32(obj250 + 0x48u, owner250);
            put32(obj250 + 0x4cu, cgNode(0u));
            put32(obj250 + 0x50u, cgNode(1u));
            invoke<&Game_ReleaseCgPair_C03330>(f.env, guest, kAddr_Game_ReleaseCgPair_C03330, gptr<void>(obj250));
            GA2T_CHECK(get32(obj250 + 0x4cu) == 0u && get32(obj250 + 0x50u) == 0u);
            GA2T_CHECK(freedCg() == std::vector<uint32_t>({kCgNodes, kCgNodes + 0x40u}));
        }
        for (bool present : {false, true}) {
            Fixture f;
            put32(obj250, owner250);
            put32(owner250 + 0x48u, owner250);
            put32(obj250 + 0x24u, present ? cgNode(0u) : 0u);
            put32(obj250 + 4u, 1u); put32(obj250 + 0x1cu, 2u); put32(obj250 + 0x20u, 3u);
            uint64_t r = invoke<&AdvMode_CMatEffect_vfn_3>(f.env, guest, kAddr_AdvMode_CMatEffect_vfn_3, gptr<void>(obj250));
            GA2T_CHECK(static_cast<uint32_t>(r) == 0u);
            GA2T_CHECK(get32(obj250 + 0x24u) == 0u && get32(obj250 + 4u) == 0u);
            GA2T_CHECK(get32(obj250 + 0x1cu) == 0u && get32(obj250 + 0x20u) == 0xffffffffu);
            GA2T_CHECK(freedCg().size() == (present ? 1u : 0u));
        }
    }
}
}
int runW250() {
    const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    releaseCases250<&Game_ReleaseListed_C06932>(kAddr_Game_ReleaseListed_C06932);
    releaseCases250<&Game_ReleaseListed_C06952>(kAddr_Game_ReleaseListed_C06952);
    releaseCases250<&Game_ReleaseListed_C06959>(kAddr_Game_ReleaseListed_C06959);
    releaseCases250<&Game_ReleaseListed_C06966>(kAddr_Game_ReleaseListed_C06966);
    releaseCases250<&Game_ReleaseListed_C06985>(kAddr_Game_ReleaseListed_C06985);
    releaseCases250<&Game_ReleaseListed_C07181>(kAddr_Game_ReleaseListed_C07181);
#endif
    nodes250();
    for (bool guest : {false, true}) {
        for (uint64_t flag : {0ull, 1ull}) {
            t181test::Fixture f;
            if (!f.env.ok) continue;
            const uint32_t block = t181test::heapTake(0x80u);
            GA2T_CHECK(block != 0u);
            if (!block) continue;
            const uint32_t used = t181test::heapUsed();
            put32(block, 0u); put32(block + 4u, 0u); put32(block + 8u, 0u);
            f.env.prepare();
            invoke<&Game_DeleteNodePair_C01291>(f.env, guest, kAddr_Game_DeleteNodePair_C01291, gptr<void>(block), flag);
            GA2T_CHECK(get32(block + 4u) == 0u && get32(block + 8u) == 0u);
            GA2T_CHECK(flag ? t181test::heapUsed() < used : t181test::heapUsed() == used);
        }
        Env e; e.prepare();
        const uint32_t pool = kData_Pool_SlotPanel_t196;
        put32(pool + 0xcu, 1u); put32(pool + 0x10u, object250); put32(object250, 0u);
        const uint64_t r = invoke<&Game_AllocPanel_C03431>(e, guest, kAddr_Game_AllocPanel_C03431);
        GA2T_CHECK(static_cast<uint32_t>(r) == object250);
        GA2T_CHECK(get32(pool + 0xcu) == 0u && get32(pool + 0x10u) == 0u);
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    for (bool guest : {false, true}) for (uint32_t flag : {0u, 1u}) {
        Env e; e.prepare(); put32(obj250 + 0x1698u, flag);
        invoke<&Game_SetModelScissor_C03199>(e, guest, kAddr_Game_SetModelScissor_C03199, gptr<void>(obj250));
        GA2T_CHECK(get64(kData_RegShadow_t171) == (uint64_t(flag ? 0x1cu : 0xcu) | (0x7eull << 16) | (0x44ull << 32) | (0x176ull << 48)));
    }
#endif
#if GA2_DISC_IS(EIGOU_1)
    for (bool guest : {false, true}) for (uint64_t mode : {4ull, 5ull}) for (uint64_t value : {0ull, 0x100000000ull}) {
        Env e; e.prepare();
        put32(obj250 + 0xcu, 0u); put32(obj250 + 0x10u, table250);
        put16(table250 + 0x38u, static_cast<uint16_t>(-8)); put32(table250 + 0x3cu, stubAddress(0));
        invoke<&COmakeSoundTest_vfn_4>(e, guest, kAddr_COmakeSoundTest_vfn_4, gptr<void>(obj250), mode, value);
        const bool changed = mode == 5u && value != 0u;
        GA2T_CHECK(get32(obj250 + 0xcu) == (changed ? 1u : 0u));
        GA2T_CHECK(stubs().seen.size() == (changed ? 1u : 0u));
        if (changed && !stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0 == sx(obj250 - 8u));
    }
#endif
    return counters().failures - before;
}
GA2T_REGISTER(runW250);
}
GA2_END_DISC_NS
