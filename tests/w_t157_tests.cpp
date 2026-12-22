// t157: art-free tests of the acosf wrapper, sprintf, vsnprintf and the four asserting axl routines. Expected values are
// written out from the listings; assertion arguments are read back from what the real printf prints.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t115.h"
#include "w_t157_support.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t157test;

    namespace
    {
        constexpr uint32_t kFmt = 0x00902000u, kStr = 0x00903000u, kList = 0x00904000u, kBuf = 0x00906000u;
        constexpr uint32_t kObj = 0x00920000u, kRec = 0x00921000u, kObj2 = 0x00930000u;

        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        std::string text(uint32_t at) { return std::string(reinterpret_cast<const char *>(mem(at))); }
        bool broke(Env &env, uint32_t at)
        {
            return ((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u && env.ctx.cop0_epc == at;
        }
        struct Fresh
        {
            Env env;
            bool ok;
            Fresh() : ok(env.ok)
            {
                if (!ok)
                    return;
                seedStdio();
                env.prepare();
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
            }
        };
    }

    // The data addresses against the lui / addiu pairs of every disc's listing.
    int runW157Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        constexpr uint32_t heap[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t asnFile[]{0x2f0000u - 0x6cc8u, 0x300000u + 0x6ad8u, 0x2f0000u - 0x5028u, 0x310000u + 0x5348u, 0x300000u + 0x7f68u};
        constexpr uint32_t asnCount[]{0x2d0000u - 0x124cu, 0x2f0000u - 0x4c4cu, 0x2d0000u + 0x8b4u, 0x300000u - 0x6b4cu, 0x2f0000u - 0x3b8cu};
        constexpr uint32_t animFmt[]{0x2f0000u - 0x3fc0u, 0x310000u - 0x6820u, 0x2f0000u - 0x2320u, 0x320000u - 0x7fb0u, 0x310000u - 0x5390u};
        constexpr uint32_t clumpFmt[]{0x2f0000u - 0x4590u, 0x310000u - 0x6df0u, 0x2f0000u - 0x28f0u, 0x310000u + 0x7a80u, 0x310000u - 0x5960u};
        constexpr uint32_t plugFunc[]{0x2f0000u - 0x40c8u, 0x310000u - 0x6928u, 0x2f0000u - 0x2428u, 0x310000u + 0x7f48u, 0x310000u - 0x5498u};
        constexpr uint32_t optionA[]{0x2d0000u - 0x85cu, 0x2f0000u - 0x425cu, 0x2d0000u + 0x12a4u, 0x300000u - 0x615cu, 0x2f0000u - 0x319cu};
        constexpr uint32_t atomicFunc[]{0x2f0000u - 0x4140u, 0x310000u - 0x69a0u, 0x2f0000u - 0x24a0u, 0x310000u + 0x7ed0u, 0x310000u - 0x5510u};
        constexpr uint32_t sifData[]{0x830000u + 0x9e0u, 0x550000u - 0x1ae0u, 0x830000u + 0x2660u, 0x560000u - 0x3260u, 0x550000u - 0x660u};
        GA2T_CHECK(kData_Heap_Default_t157 == heap[d] && kData_Str_AsnMemFile_t157 == asnFile[d]);
        GA2T_CHECK(kData_Word_AsnFreeCount_t157 == asnCount[d]);
        GA2T_CHECK(kData_Str_AnimDestroyFmt_t157 == animFmt[d] && kData_Str_ClumpFmt_t157 == clumpFmt[d]);
        GA2T_CHECK(kData_Str_PlugInFunc_t157 == plugFunc[d] && kData_Ptr_ClumpOptionA_t157 == optionA[d]);
        GA2T_CHECK(kData_Str_AtomicFunc_t157 == atomicFunc[d] && kData_Word_SifCmdData_t157 == sifData[d]);
        GA2T_CHECK(kData_AxlBss - 0x370u == kData_Obj_C04725);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157Addresses);

    int runW157Acosf()
    {
        const int before = counters().failures;
        // the listing is a tail jump: the result is that of the callee (checked in its own suite), here called directly; the
        // exact end points acos(1) = 0 and acos(-1) = pi (0x40490fda, pi_hi + 2 * pio2_lo) are spelled out
        const uint32_t in[]{0x3f800000u, 0xbf800000u, 0x00000000u, 0x3f000000u};
        uint32_t out[4];
        for (int i = 0; i < 4; ++i)
            out[i] = floatBitsOf(Libc_ieee754_acosf_C05488(floatOf(in[i])));
        GA2T_CHECK(out[0] == 0u && (out[1] >> 4) == 0x040490fdu && out[2] != out[3]);
        for (const bool guest : {false, true})
            for (int i = 0; i < 4; ++i)
            {
                Fresh f;
                GA2T_CHECK(f.ok);
                if (!f.ok)
                    break;
                if (guest)
                {
                    f.env.ctx.f[12] = floatOf(in[i]);
                    f.env.ctx.pc = kAddr_Libc_acosf_C05483;
                    ::ga2::abi::callin<&Libc_acosf_C05483, 0u>(::ga2::g_arena, &f.env.ctx, &f.env.scope.runtime);
                    GA2T_CHECK(floatBitsOf(f.env.ctx.f[0]) == out[i]);
                    GA2T_CHECK(f.env.preserved());
                }
                else
                    GA2T_CHECK(floatBitsOf(Libc_acosf_C05483(floatOf(in[i]))) == out[i]);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157Acosf);

    int runW157Sprintf()
    {
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            Fresh f;
            GA2T_CHECK(f.ok);
            if (!f.ok)
                break;
            putText(kFmt, "%s=%x %x %x %x %x");
            putText(kStr, "v");
            std::memset(mem(kBuf), 0xaa, 0x40u);
            const uint64_t got = invoke<&Libc_sprintf_C05663>(
                f.env, guest, kAddr_Libc_sprintf_C05663, gptr<char>(kBuf), gptr<const char>(kFmt), uint64_t(kStr), uint64_t(0x12),
                uint64_t(0x34), uint64_t(0x56), uint64_t(0x78), uint64_t(0x9a), 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f);
            const std::string expected = "v=12 34 56 78 9a";
            GA2T_CHECK(static_cast<int32_t>(got) == static_cast<int32_t>(expected.size()));
            GA2T_CHECK(text(kBuf) == expected);
            GA2T_CHECK(*mem(kBuf + static_cast<uint32_t>(expected.size())) == 0u);
            GA2T_CHECK(*mem(kBuf + static_cast<uint32_t>(expected.size()) + 1u) == 0xaau);
            // the frame left below the entry sp: stream, spilled floats and va_list
            const uint32_t sp = kStack - 0xc0u;
            GA2T_CHECK(get32(sp) == kBuf + expected.size());
            GA2T_CHECK(get32(sp + 8u) == 0x7fffffffu - expected.size());
            GA2T_CHECK(get16(sp + 0xcu) == 0x208u);
            GA2T_CHECK(get32(sp + 0x10u) == kBuf && get32(sp + 0x14u) == 0x7fffffffu);
            GA2T_CHECK(get32(sp + 0x54u) == kReent);
            for (uint32_t i = 0; i < 8u; ++i)
                GA2T_CHECK(get32(sp + 0x70u + 4u * i) == floatBitsOf(1.5f + static_cast<float>(i)));
            GA2T_CHECK(get64(sp + 0x90u) == kStr && get64(sp + 0xb8u) == 0x9aull);
            GA2T_CHECK(get(f.env.ctx, 29u) == kStack);
            GA2T_CHECK(!guest || f.env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157Sprintf);

    int runW157Vsnprintf()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t size;
            const char *format;
            const char *written; // null: the buffer is untouched
            int32_t result;
        };
        const Case cases[]{{0u, "abc%x", nullptr, 4},          {1u, "abc%x", "", 4},
                           {4u, "abc%x", "abc", 4},            {64u, "abc%x", "abc7", 4},
                           {0x100000000ull, "", "", 0},        {0x100000004ull, "abc%x", "abc", 4}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Fresh f;
                GA2T_CHECK(f.ok);
                if (!f.ok)
                    break;
                putText(kFmt, c.format);
                put64(kList, 7u);
                std::memset(mem(kBuf), 0xaa, 0x40u);
                const uint64_t got = invoke<&Libc_vsnprintf>(f.env, guest, kAddr_Libc_vsnprintf, gptr<char>(kBuf), c.size,
                                                             gptr<const char>(kFmt), gptr<void>(kList));
                GA2T_CHECK(static_cast<int32_t>(got) == c.result);
                if (c.written)
                {
                    const size_t n = std::strlen(c.written);
                    GA2T_CHECK(text(kBuf) == c.written);
                    GA2T_CHECK(*mem(kBuf + static_cast<uint32_t>(n) + 1u) == 0xaau);
                }
                else
                    GA2T_CHECK(*mem(kBuf) == 0xaau && *mem(kBuf + 3u) == 0xaau);
                const uint32_t sp = kStack - 0x70u;
                const uint32_t room = c.size == 0u ? 0u : static_cast<uint32_t>(c.size) - 1u;
                GA2T_CHECK(get32(sp + 0x14u) == room && get32(sp + 0x10u) == kBuf && get32(sp + 0x54u) == kReent);
                GA2T_CHECK(!guest || f.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157Vsnprintf);

    int runW157AnimDestroy()
    {
        const int before = counters().failures;
        constexpr uint64_t kResult = 0x1122334455667788ull;
        for (const bool guest : {false, true})
            for (const uint64_t anim : {0x0000000000920000ull, 0x7000000000920000ull, 0x0000000100000000ull, 0ull})
            {
                Fresh f;
                GA2T_CHECK(f.ok);
                if (!f.ok)
                    break;
                const uint32_t self = static_cast<uint32_t>(anim);
                putText(kData_Str_AnimDestroyFmt_t157, "%x,%x,%x,%x|");
                put32(self + 0x10u, kRec);
                put32(kRec, 0x80001234u);
                put32(kRec + 8u, stubAddress(0));
                stubs().results[0] = {kResult};
                const uint64_t got = invoke<&AxlAnimDestroy>(f.env, guest, kAddr_AxlAnimDestroy, anim);
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (!stubs().seen.empty())
                {
                    const Seen &s = stubs().seen[0];
                    GA2T_CHECK(s.a0 == sext(0x80001234u) && s.a1 == anim);
                    GA2T_CHECK(s.a2 == kData_Str_AnimFile_t157 && s.a3 == 0x204u);
                    GA2T_CHECK(static_cast<uint32_t>(s.sp) == kStack - 0x20u - kCalloutGap);
                }
                if (anim == 0u)
                {
                    GA2T_CHECK(printed() == assertText(kData_Str_AnimFile_t157, 0x202u, kData_Str_AnimDestroyFunc_t157,
                                                       kData_Str_AnimDestroyExpr_t157));
                    GA2T_CHECK(broke(f.env, kAddr_AxlAnimDestroy + 0x40u));
                }
                else
                    GA2T_CHECK(printed().empty() && f.env.ctx.cop0_cause == 0u);
                GA2T_CHECK(get(f.env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || f.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157AnimDestroy);

    int runW157GetFrameByUserId()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t line = 0x4d4u;
#else
        constexpr uint32_t line = 0x4d7u;
#endif
        struct Case
        {
            uint32_t count;
            uint64_t id;
            int found; // index, -1 for null
        };
        const Case cases[]{{3u, 5u, 0},
                           {3u, 0xffffffffffffffffull, 1},
                           {3u, 0x00000000ffffffffull, -1},
                           {3u, 0x100000005ull, -1},
                           {4u, 9u, 2},
                           {4u, 5u, 0},
                           {2u, 9u, -1},
                           {0u, 5u, -1}};
        const uint32_t ids[]{5u, 0xffffffffu, 9u, 5u};
        for (const bool guest : {false, true})
            for (const bool null : {false, true})
                for (const Case &c : cases)
                {
                    Fresh f;
                    GA2T_CHECK(f.ok);
                    if (!f.ok)
                        break;
                    const uint32_t self = null ? 0u : kObj;
                    putText(kData_Str_ClumpFmt_t157, "%x,%x,%x,%x|");
                    put32(self + 4u, kRec);
                    put32(self + 8u, c.count);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kRec + 0xc0u * i + 4u, ids[i]);
                    const uint64_t got = invoke<&AxlClumpGetFrameByUserId>(f.env, guest, kAddr_AxlClumpGetFrameByUserId,
                                                                           uint64_t(self), c.id);
                    const uint32_t expected = c.found < 0 ? 0u : kRec + 0xc0u * static_cast<uint32_t>(c.found);
                    GA2T_CHECK(static_cast<uint32_t>(got) == expected);
                    if (null)
                    {
                        GA2T_CHECK(printed() == assertText(kData_Str_ClumpFile_t157, line, kData_Str_GetFrameFunc_t157,
                                                           kData_Str_GetFrameExpr_t157));
                        GA2T_CHECK(broke(f.env, kAddr_AxlClumpGetFrameByUserId + 0x44u));
                    }
                    else
                        GA2T_CHECK(printed().empty() && f.env.ctx.cop0_cause == 0u);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157GetFrameByUserId);

    int runW157SetPlugInOption()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t line = 0x610u;
#else
        constexpr uint32_t line = 0x613u;
#endif
        for (const bool guest : {false, true})
            for (const bool null : {false, true})
                for (const uint32_t flag : {0u, 1u, 0x80000000u})
                {
                    Fresh f;
                    GA2T_CHECK(f.ok);
                    if (!f.ok)
                        break;
                    const uint32_t self = null ? 0u : kObj;
                    putText(kData_Str_ClumpFmt_t157, "%x,%x,%x,%x|");
                    put32(self + 0x48u, flag);
                    put32(self + 0x4cu, 0x11111111u);
                    put32(self + 0x50u, 0x22222222u);
                    put32(kData_Ptr_ClumpOptionA_t157, 0x00a00000u);
                    put32(kData_Ptr_ClumpOptionB_t157, 0x00b00000u);
                    invoke<&AxlClumpSetPlugInOption>(f.env, guest, kAddr_AxlClumpSetPlugInOption, uint64_t(self));
                    const bool set_ = flag != 0u;
                    GA2T_CHECK(get32(self + 0x4cu) == (set_ ? 0x00a00000u : 0x11111111u));
                    GA2T_CHECK(get32(self + 0x50u) == (set_ ? 0x00b00000u : 0x22222222u));
                    GA2T_CHECK(get32(kData_Ptr_ClumpOptionA_t157) == (set_ ? 0x00a00008u : 0x00a00000u));
                    GA2T_CHECK(get32(kData_Ptr_ClumpOptionB_t157) == (set_ ? 0x00b00004u : 0x00b00000u));
                    if (null)
                    {
                        GA2T_CHECK(printed() == assertText(kData_Str_ClumpFile_t157, line, kData_Str_PlugInFunc_t157,
                                                           kData_Str_PlugInExpr_t157));
                        GA2T_CHECK(broke(f.env, kAddr_AxlClumpSetPlugInOption + 0x3cu));
                    }
                    else
                        GA2T_CHECK(printed().empty() && f.env.ctx.cop0_cause == 0u);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157SetPlugInOption);

    int runW157AtomicRender()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t line = 0x509u;
#else
        constexpr uint32_t line = 0x50cu;
#endif
        struct Case
        {
            uint32_t flags;
            bool object, callback;
            uint64_t answer;
            bool kept; // returns the atomic
        };
        const Case cases[]{{0u, true, true, 0u, true},         {0xfffffffeu, true, true, 0u, true},
                           {1u, false, true, 1u, false},       {1u, true, false, 1u, false},
                           {1u, true, true, 0u, false},        {1u, true, true, 1u, true},
                           {3u, true, true, 0x100000000ull, true}};
        for (const bool guest : {false, true})
            for (const bool null : {false, true})
                for (const Case &c : cases)
                {
                    Fresh f;
                    GA2T_CHECK(f.ok);
                    if (!f.ok)
                        break;
                    const uint64_t atomic = null ? 0ull : 0x7000000000920000ull;
                    const uint32_t self = static_cast<uint32_t>(atomic);
                    putText(kData_Str_ClumpFmt_t157, "%x,%x,%x,%x|");
                    put32(self, c.flags);
                    put32(self + 0xcu, c.object ? kObj2 : 0u);
                    put32(kData_Obj_C04725 + 0x4cu, 1u); // force: the object's +0x18 callback runs
                    put32(kObj2 + 0x18u, stubAddress(1));
                    put32(kObj2 + 0x70u, c.callback ? stubAddress(2) : 0u);
                    stubs().results[2] = {c.answer};
                    const uint64_t got = invoke<&AxlAtomicRender>(f.env, guest, kAddr_AxlAtomicRender, atomic);
                    GA2T_CHECK(got == (c.kept ? atomic : 0ull));
                    const bool current = (c.flags & 1u) != 0u && c.object;
                    GA2T_CHECK(stubs().seen.size() == (current ? (c.callback ? 2u : 1u) : 0u));
                    if (current && stubs().seen.size() >= 1u)
                    {
                        GA2T_CHECK(stubs().seen[0].stub == 1u && stubs().seen[0].a0 == kObj2);
                        GA2T_CHECK(get32(kData_Obj_C04725) == kObj2);
                    }
                    if (current && c.callback && stubs().seen.size() == 2u)
                    {
                        GA2T_CHECK(stubs().seen[1].stub == 2u && stubs().seen[1].a0 == atomic);
                        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[1].sp) == kStack - 0x20u - kCalloutGap);
                    }
                    if (null)
                    {
                        const std::string first = assertText(kData_Str_ClumpFile_t157, line, kData_Str_AtomicFunc_t157,
                                                             kData_Str_AtomicExpr_t157);
                        const std::string second = assertText(kData_Str_AtomicHeaderFile_t157, 0x200u,
                                                              kData_Str_AtomicHeaderFunc_t157, kData_Str_AtomicExpr_t157);
                        GA2T_CHECK(printed() == first + second);
                        GA2T_CHECK(broke(f.env, kAddr_AxlAtomicRender + 0x70u));
                    }
                    else
                        GA2T_CHECK(printed().empty() && f.env.ctx.cop0_cause == 0u);
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157AtomicRender);
}
GA2_END_DISC_NS
