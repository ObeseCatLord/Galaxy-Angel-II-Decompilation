// t155: art-free tests of C05626 (Libc_fopen_C05626) and C06867 (Game_ResetSlotCgLists_C06867). Each case runs as a guest entry
// (call-in thunk) and as a C++ call; the callees run for real. g_env is restored on every path (EnvGuard).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t146.h"
#include "ga2/data_addr_wave_t155.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        constexpr uint32_t kReent = 0x00d00000u, kRecs = 0x00d02000u, kPath = 0x00d04000u, kMode = 0x00d04100u;
        constexpr uint32_t kRecSize = 0x58u;

        void putText(uint32_t at, const char *s)
        {
            uint32_t i = 0;
            for (; s[i]; ++i)
                *mem(at + i) = static_cast<uint8_t>(s[i]);
            *mem(at + i) = 0;
        }

        // ---- C05626: the result and the memory equal those of C05625 called with the reentrant word of _impure_ptr
        void fopenCase(const char *mode, uint32_t freeAt, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            for (uint32_t o = 0; o < 0x400u; o += 4u)
                put32(kReent + o, 0x77000000u + o);
            put32(kReent + 0x38u, 1u);
            put32(kReent + 0x1D8u, 0u);
            put32(kReent + 0x1D8u + 4u, 3u);
            put32(kReent + 0x1D8u + 8u, kRecs);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                for (uint32_t o = 0; o < kRecSize; o += 4u)
                    put32(kRecs + i * kRecSize + o, 0x55000000u + o + i);
                put16(kRecs + i * kRecSize + 0xCu, i == freeAt ? 0u : 1u);
            }
            putText(kPath, "cdrom0:\\A.BIN");
            putText(kMode, mode);
            put32(kData_Ptr_C05626_Impure_t155, kReent);
            const std::vector<Range> rs = {{kReent, 0x400u}, {kRecs, 3u * kRecSize}};
            const std::vector<uint8_t> start = grab(rs);
            env.prepare();
            const uint64_t want = invoke<&Libc_fopen_r_C05625>(env, false, 0u, gptr<void>(kReent), gptr<const char>(kPath),
                                                               gptr<const char>(kMode));
            const std::vector<uint8_t> expected = grab(rs);
            GA2T_CHECK(expected != start || mode[0] == 'x');
            restore(rs, start);
            env.prepare();
            const uint64_t got = invoke<&Libc_fopen_C05626>(env, guest, kAddr_Libc_fopen_C05626, gptr<const char>(kPath), gptr<const char>(kMode));
            GA2T_CHECK(grab(rs) == expected);
            GA2T_CHECK((got & 0xffffffffu) == (want & 0xffffffffu));
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        // ---- C06867
        constexpr uint32_t kSelf = 0x00b00000u, kGame = 0x00b40000u, kItem = 0x00c00000u;

        void slotCase(uint32_t state, bool guest)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            for (uint32_t o = 0; o < 0xC00u; o += 4u)
                put32(kSelf + o, 0xa5a5a5a5u);
            put32(kSelf + 0x16Cu, state);
            for (uint32_t list : {0xAF0u, 0xB14u})
            {
                put32(kSelf + list + 4u, 0x00b80000u); // empty list: begin == end
                put32(kSelf + list + 8u, 0x00b80000u);
                put32(kSelf + list + 0x1Cu, 0x80000007u);
            }
            put32(kData_Ptr_C01669_Game_t146, kGame);
            for (uint32_t k = 0; k < 80u; ++k)
                put32(kGame + 0x174u + 4u * k, 0u);
            for (uint32_t o = 0; o < 0x800u; o += 4u)
                put32(kItem + o, 0x5a5a0000u + o);
            put32(kItem + 0x364u, 0x11u);
            put32(kItem + 0x168u, 0xAu);
            put32(kGame + 0x174u + 4u * 79u, kItem);
            const std::vector<Range> rs = {{kItem, 0x800u}};
            const std::vector<uint8_t> start = grab(rs);
            GA2T_CHECK(Game_RangeBaseOfWord168(gptr<void>(kItem)) == 10);
            // the reference for the callee's writes: the call the listing makes
            env.prepare();
            Game_UpdateSlotObjectsAndQueueTrees_C01669(kGame, 1u);
            const std::vector<uint8_t> updated = grab(rs);
            GA2T_CHECK(updated != start);
            restore(rs, start);
            env.prepare();
            (void)invoke<&Game_ResetSlotCgLists_C06867>(env, guest, kAddr_Game_ResetSlotCgLists_C06867, gptr<void>(kSelf));
            GA2T_CHECK(grab(rs) == (state == 4u ? updated : start));
            GA2T_CHECK(get32(kSelf + 0xAF0u + 0x1Cu) == 0x80000006u);
            GA2T_CHECK(get32(kSelf + 0xB14u + 0x1Cu) == 0x80000006u);
            GA2T_CHECK(get32(kSelf + 0xAECu) == 1u && get32(kSelf + 0xB38u) == 0u && get32(kSelf + 0xAE8u) == 0u);
            GA2T_CHECK(get32(kSelf + 0xAF0u) == 0xa5a5a5a5u && get32(kSelf + 0xB3Cu) == 0xa5a5a5a5u);
            GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
#else
            (void)state;
            (void)guest;
#endif
        }
    }

    int runW155Fopen()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            fopenCase("r", 0u, guest);
            fopenCase("w", 1u, guest);
            fopenCase("x", 0u, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155Fopen);

    int runW155SlotCg()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            slotCase(4u, guest);
            slotCase(3u, guest);
            slotCase(0x104u, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155SlotCg);
}
GA2_END_DISC_NS
