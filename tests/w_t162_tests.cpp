// t162: art-free tests of SetTLBHandler (C06043), the stream state routines (C04425, C04455), the texture manager (C04678,
// C04680) and the packet sizes (C04931, C04951). Expected values are worked out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t85.h"
#include "w_t162_support.h"

#include <cstdio>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t162test;

    int runW162Tlb()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        const uint32_t stub = 0x27b6c0u;
#elif GA2_DISC_IS(MUGEN_1)
        const uint32_t stub = 0x2972c0u;
#elif GA2_DISC_IS(MUGEN_2)
        const uint32_t stub = 0x27d180u;
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t stub = 0x2a4040u;
#else
        const uint32_t stub = 0x298340u;
#endif
        const uint64_t handler = 0x1234567889abcde0ull;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            // A kernel call override naming no function answers -1 and leaves the registers, so the last call stays visible.
            auto &scheduler = env.scope.runtime.eeScheduler();
            scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
            env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, 0x0du, 0x00180000u);
            env.prepare();
            const uint64_t got = invoke<&SetTLBHandler>(env, guest, kAddr_SetTLBHandler, handler);
            GA2T_CHECK(got == handler);
            GA2T_CHECK(get32(kData_TlbHandlerArg_t162) == 0x89abcde0u);
            GA2T_CHECK(get(env.ctx, 3u) == 0x0du && get(env.ctx, 4u) == 3u && get(env.ctx, 5u) == stub);
            GA2T_CHECK(get(env.ctx, 29u) == kStack);
            GA2T_CHECK(!guest || env.preserved());
            env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, 0x0du, 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162Tlb);

    namespace
    {
        constexpr uint32_t kEntries = 0x00a00000u;

        // Entry 2 of the stream array, handle word +0x84.
        constexpr uint32_t kEntry2 = kEntries + 2u * 0xb8u;

        void seedStreams(uint32_t handleWord, int32_t mode, uint8_t flag, uint32_t start, uint32_t now)
        {
            const uint32_t state = kData_MsState_t162;
            put32(state + 0x1acu, 3u);
            put32(state + 0x1a8u, kEntries);
            put32(state + 0x1b4u, 0u);
            put32(kEntry2 + 0x84u, handleWord);
            put32(kEntry2 + 0x80u, static_cast<uint32_t>(mode));
            *mem(kEntry2 + 0xa9u) = flag;
            put32(kEntry2 + 0xa0u, start);
            put32(kData_Word_2cdc60, now);
            put32(kData_Word_2ce0ec_t85, 0xfeed0001u);
            put32(kData_Word_2ce0f4_t85, 100u);
            text(kData_Str_ErrFmtMs_t162, "E[%x]");
            text(kData_Str_NoHandle_t162, "H[%x]");
        }
    }

    int runW162Stream()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t handle;
            uint32_t word;
            int32_t mode;
            uint8_t flag;
            uint32_t start, now;
            int32_t result;
            bool found;
            bool info; // the stream information is read
        };
        const Case cases[] = {
            {0x00050002u, 0x00050002u, 4, 0, 0, 0, 1, true, false},
            {0x00050002u, 0x00050002u, 2, 1, 0, 9, 0, true, false},
            {0x00050002u, 0x00050002u, 3, 0, 10, 100, 0, true, true},
            {0x00050002u, 0x00050002u, 3, 2, 10, 100, 0, true, true}, // bit 0 only
            {0x00050002u, 0x00050002u, 3, 1, 10, 11, 0, true, true},
            {0x00050002u, 0x00050002u, 3, 1, 10, 12, 1, true, true},
            {0x00050002u, 0x00050002u, 3, 1, 10, 0xffffffffu, 1, true, true}, // unsigned
            {0x00050002u, 0x00050002u, 3, 3, 0xffffffffu, 0, 0, true, true},  // start + 2 wraps to 1
            {0x00050002u, 0x00050002u, 3, 3, 0xffffffffu, 1, 1, true, true},
            {0xffffffff80000002ull, 0x80000002u, 4, 0, 0, 0, 1, true, false},
            {0x0000000080000002ull, 0x80000002u, 4, 0, 0, 0, 0, false, false}, // the word is sign extended
            {0x0000000100050002ull, 0x00050002u, 4, 0, 0, 0, 0, false, false}, // the whole register is compared
            {0x00060002u, 0x00050002u, 4, 0, 0, 0, 0, false, false},
            {0x00050003u, 0x00050003u, 4, 0, 0, 0, 0, false, false}, // index 3 of 3
        };
        for (const Case &c : cases)
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                seedStreams(c.word, c.mode, c.flag, c.start, c.now);
                const uint64_t got = invoke<&Game_SoundIsFileReading_C04425>(w.env, guest, kAddr_Game_SoundIsFileReading_C04425,
                                                                             c.handle);
                GA2T_CHECK(static_cast<int32_t>(got) == c.result);
                GA2T_CHECK(get32(kStack - 0x70u) == (c.info ? 0xfeed0001u : 0u));
                const std::string expected =
                    c.found ? std::string()
                            : format("E[%x]", kData_Str_MsIsReading_t162) + format("H[%x]", static_cast<uint32_t>(c.handle));
                GA2T_CHECK(w.out() == expected);
                if (!c.found)
                    GA2T_CHECK(lastArgument(0x70u, 1u) == c.handle);
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162Stream);

    int runW162Spu()
    {
        const int before = counters().failures;
        constexpr uint32_t kChannel = 0x00a01000u, kAddress = 0x00a01004u;
        struct Case
        {
            int32_t count;
            uint64_t mask;
            uint32_t base, length, used, size;
            int32_t channel; // -1: no channel, -2: no buffer
        };
        const Case cases[] = {
            {4, 0x3u, 0x1000u, 0x200u, 0x1100u, 0xc0u, 2},       // ends exactly at the limit
            {4, 0x3u, 0x1000u, 0x200u, 0x1100u, 0xc1u, -2},      // one byte over
            {4, 0x0u, 0x80000000u, 0u, 0x100u, 0x40u, 0},        // unsigned limit
            {4, 0x0u, 0x100u, 0u, 0x80000000u, 0x40u, -2},       // unsigned need
            {4, 0xfu, 0x1000u, 0x200u, 0x1000u, 0x40u, -1},      // all taken
            {0, 0x0u, 0x1000u, 0x200u, 0x1000u, 0x40u, -1},      // no channels
            {-1, 0x0u, 0x1000u, 0x200u, 0x1000u, 0x40u, -1},     // signed count
            {48, 0x000000ffffffffffull, 0x1000u, 0x200u, 0x1000u, 0x40u, 40},
            {70, ~uint64_t{0}, 0x1000u, 0x200u, 0x1000u, 0x40u, -1}, // shifts wrap at 64
        };
        for (const Case &c : cases)
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                const uint32_t state = kData_MsState_t162;
                put64(state + 8u, c.mask);
                put32(state + 0x14u, static_cast<uint32_t>(c.count));
                put32(state + 0x18u, c.base);
                put32(state + 0x1cu, c.length);
                put32(state + 0x20u, c.used);
                text(kData_Str_Error_t162, "E;");
                text(kData_Str_NoSpuBuffer_t162, "B;");
                text(kData_Str_NoSpuChannel_t162, "C;");
                const uint64_t got = invoke<&Common_AllocSpuChannel_C04455>(
                    w.env, guest, kAddr_Common_AllocSpuChannel_C04455, static_cast<int32_t>(c.size), gptr<int32_t>(kChannel),
                    gptr<uint32_t>(kAddress));
                const bool ok = c.channel >= 0;
                GA2T_CHECK(static_cast<int32_t>(got) == (ok ? 1 : 0));
                GA2T_CHECK(w.out() == (ok ? "" : c.channel == -1 ? "E;C;" : "E;B;"));
                if (ok)
                {
                    const uint32_t i = static_cast<uint32_t>(c.channel);
                    GA2T_CHECK(get32(state + 0x24u + 4u * i) == c.used && get32(state + 0xe4u + 4u * i) == c.size);
                    GA2T_CHECK(get64(state + 8u) == (c.mask | (uint64_t{1} << i)));
                    GA2T_CHECK(get32(kAddress) == c.used && get32(kChannel) == i);
                    GA2T_CHECK(get32(state + 0x20u) == c.used + c.size + 0x40u);
                }
                else
                {
                    GA2T_CHECK(get64(state + 8u) == c.mask && get32(state + 0x20u) == c.used);
                    GA2T_CHECK(get32(kAddress) == 0u && get32(kChannel) == 0u);
                }
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162Spu);

    int runW162TexReset()
    {
        const int before = counters().failures;
        constexpr uint32_t kNodeA = 0x00a02000u, kNodeB = 0x00a02100u, kWordA = 0x00a02200u;
        const uint32_t table = kData_BlockTable_t162;
        const uint32_t head = table + 0x2030u;
        for (const bool guest : {true, false})
            for (const bool ready : {false, true})
                for (const uint32_t top : {0x130u, 0x131u})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        break;
                    text(kData_Str_ErrFmtTex_t162, "E[%x]");
                    text(kData_Str_WorkVram_t162, "V;");
                    put16(table + 0x2008u, ready ? 2u : 3u);
                    put16(table + 0x2004u, 2u);
                    put16(table + 0x200au, 5u);
                    put16(table + 0x2010u, 0x30u);
                    put32(head + 0xcu, 0x100u);
                    put32(head + 0x10u, top);
                    // block 3 of the table is in use (flag 1): C04686 with a negative count frees it
                    const uint32_t block = table + 4u + 3u * 0x10u;
                    put32(block, 1u);
                    put16(block + 0xau, 1u);
                    put16(block + 8u, 3u);
                    put32(head, kNodeA);
                    put32(kNodeA, kNodeB);
                    put32(kNodeB, head);
                    put32(kNodeA + 8u, 7u);
                    put32(kNodeA + 0xcu, kWordA);
                    put32(kWordA, 0xffffffffu);
                    put32(kNodeB + 8u, 9u);
                    const uint64_t got = invoke<&Axl_TexMgrReset_C04678>(w.env, guest, kAddr_Axl_TexMgrReset_C04678,
                                                                          static_cast<int32_t>(0x12340020),
                                                                          static_cast<int32_t>(0x56780210));
                    GA2T_CHECK(static_cast<int32_t>(got) == (ready ? 1 : 0));
                    GA2T_CHECK(!guest || w.env.preserved());
                    if (!ready)
                    {
                        GA2T_CHECK(w.out() == format("E[%x]", kData_Str_TexReset_t162) + "V;");
                        GA2T_CHECK(get32(block) == 1u && get32(kWordA) == 0xffffffffu && get32(kNodeA + 8u) == 7u);
                        GA2T_CHECK(get16(table + 0x2004u) == 2u && get16(table + 0x2008u) == 3u);
                        continue;
                    }
                    GA2T_CHECK(w.out().empty());
                    GA2T_CHECK(get32(block) == 0u);
                    GA2T_CHECK(get32(kWordA) == 0xffffffefu);
                    GA2T_CHECK(get32(kNodeA + 8u) == 0u && get32(kNodeA + 0xcu) == 0u && get32(kNodeB + 8u) == 0u);
                    GA2T_CHECK(get16(table + 0x200cu) == 0x20u && get16(table + 0x2004u) == 0x20u);
                    GA2T_CHECK(get16(table + 0x2006u) == 0x210u && get16(table + 0x2008u) == 0x20u);
                    GA2T_CHECK(get16(table + 0x200au) == 0x1e0u && get16(table + 0x200eu) == 0x1e0u);
                    // the range is restarted only when it spanned exactly the base short (0x30)
                    GA2T_CHECK(get32(head + 0xcu) == (top == 0x130u ? 0x1e0u : 0x100u));
                    GA2T_CHECK(get32(head + 0x10u) == (top == 0x130u ? 0x210u : 0x131u));
                }
        // the base short is signed in the sum and the comparison, unsigned (lhu) in the subtraction
        World w;
        put16(table + 0x2010u, 0xfff0u);
        put32(head, head);
        put32(head + 0xcu, 0x100u);
        put32(head + 0x10u, 0xf0u); // span -16
        GA2T_CHECK(Axl_TexMgrReset_C04678(0, 0x40) == 1);
        GA2T_CHECK(get16(table + 0x200au) == 0x50u); // 0x40 - 0xfff0
        GA2T_CHECK(get32(head + 0xcu) == 0x50u && get32(head + 0x10u) == 0x40u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162TexReset);

    int runW162TexDump()
    {
        const int before = counters().failures;
        constexpr uint32_t kNodeA = 0x00a03000u, kNodeB = 0x00a03200u, kImage = 0x00a03400u, kClut = 0x00a03500u;
        for (const bool guest : {true, false})
            for (const bool empty : {false, true})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                const uint32_t head = kData_TexList_t162;
                put32(head, empty ? head : kNodeA);
                put32(kNodeA, kNodeB);
                put32(kNodeB, head);
                const uint32_t a = kNodeA - 0x1cu, b = kNodeB - 0x1cu;
                put16(a + 0x54u, 0xfffeu);
                put16(a + 0x56u, 64u);
                *mem(a + 0x58u) = 0x13u;
                put32(a + 0x18u, 0xffffffffu);
                put32(a + 0x24u, kImage);
                put32(a + 0x28u, kClut);
                put32(kImage + 0x18u, 0xabc00u);
                put32(kClut + 0x18u, 0x80000001u);
                put16(b + 0x54u, 8u);
                put16(b + 0x56u, 4u);
                *mem(b + 0x58u) = 0u;
                put32(b + 0x18u, 2u);
                put32(kData_TexPool_t162 + 0xcu, 5u);
                put32(kData_TexPool_t162 + 8u, 64u);
                put32(kData_RasterPool_t162 + 0xcu, 7u);
                put32(kData_RasterPool_t162 + 8u, 128u);
                text(kData_Str_TexLine_t162, "L %x %u %u %u %d %x %x;");
                text(kData_Str_TexPool_t162, "T %d/%d;");
                text(kData_Str_RasterPool_t162, "R %d/%d;");
                invoke<&Axl_TexMgrDump_C04680>(w.env, guest, kAddr_Axl_TexMgrDump_C04680);
                // the name is the address of the member at +0x34
                std::string expected;
                if (!empty)
                {
                    char line[128];
                    std::snprintf(line, sizeof line, "L %x 65534 64 19 -1 abc00 80000001;", a + 0x34u);
                    expected += line;
                    std::snprintf(line, sizeof line, "L %x 8 4 0 2 0 0;", b + 0x34u);
                    expected += line;
                }
                expected += "T 5/64;R 7/128;";
                GA2T_CHECK(w.out() == expected);
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162TexDump);

    int runW162PlgDefSize()
    {
        const int before = counters().failures;
        struct Case
        {
            int32_t mode;
            uint64_t count;
            uint32_t bytes; // 0: the assertion
        };
        const Case cases[] = {
            {1, 0, 16},    {1, 1, 96},     {2, 63, 2336}, {3, 64, 2416}, {6, 64, 2416},  {11, 1, 96},
            {1, 0x100000040ull, 2416},                                                  // the count is a whole register
            {4, 0, 16},    {4, 1, 16},     {4, 2, 80},    {4, 3, 80},    {4, 0x4c, 1888}, {4, 0x100000002ull, 80},
            {5, 0, 16},    {5, 1, 96},     {5, 63, 2080}, {5, 64, 2192}, {5, 0x100000040ull, 2192},
            {12, 2, 16},   {12, 3, 176},   {13, 65, 2528}, {13, 0x100000003ull, 176},
            {0, 5, 0},     {14, 5, 0},     {-1, 5, 0},    {static_cast<int32_t>(0x80000000u), 5, 0},
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t line = 0x60cu;
#else
        const uint32_t line = 0x623u;
#endif
        for (const Case &c : cases)
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                put32(kData_Word_PlgDefMode_t162, static_cast<uint32_t>(c.mode));
                text(kData_Str_PlgDefFmt_t162, "A %x %x %x %x;");
                const uint64_t got = invoke<&_PlgDefGetPacketSize>(w.env, guest, kAddr__PlgDefGetPacketSize, c.count);
                GA2T_CHECK(static_cast<uint32_t>(got) == c.bytes);
                const bool asserted = c.bytes == 0u;
                GA2T_CHECK(w.out() == (asserted ? format("A %x %x %x %x;", kData_Str_PlgDefFile_t162, line,
                                                          kData_Str_PlgDefFunc_t162, kData_Str_False_t162)
                                                : std::string()));
                GA2T_CHECK(w.lastBreak() == (asserted ? kAddr__PlgDefGetPacketSize + 0x1d8u : 0u));
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162PlgDefSize);

    int runW162MultiTexSize()
    {
        const int before = counters().failures;
        struct Case
        {
            int32_t mode;
            uint64_t count;
            uint32_t bytes;
        };
        const Case cases[] = {
            {1, 0, 16},  {1, 1, 112}, {2, 43, 1744}, {1, 43, 2096}, {2, 0x10000002bull, 1744},
            {3, 1, 112}, {0, 0, 16},  {-1, 43, 2096}, // the assertion, then the code goes on with the large vertex
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t line = 0x359u;
#else
        const uint32_t line = 0x370u;
#endif
        for (const Case &c : cases)
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                put32(kData_Word_MultiTexMode_t162, static_cast<uint32_t>(c.mode));
                text(kData_Str_MtFmt_t162, "A %x %x %x %x;");
                const uint64_t got = invoke<&_PlgMultiTexGetPacketSize>(w.env, guest, kAddr__PlgMultiTexGetPacketSize, c.count);
                GA2T_CHECK(static_cast<uint32_t>(got) == c.bytes);
                const bool asserted = c.mode != 1 && c.mode != 2;
                GA2T_CHECK(w.out() == (asserted ? format("A %x %x %x %x;", kData_Str_MtFile_t162, line, kData_Str_MtFunc_t162,
                                                          kData_Str_MtExpr_t162)
                                                : std::string()));
                GA2T_CHECK(w.lastBreak() == (asserted ? kAddr__PlgMultiTexGetPacketSize + 0x80u : 0u));
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162MultiTexSize);
}
GA2_END_DISC_NS
