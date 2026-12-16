// Art-free synthetic tests for wave t40: list walks, table resets, ARZ streams and the CIdxRead helpers.
#include "w_t40_env.h"
#include "w_strtod_env.h"

#include "ga2/data_addr.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        uint32_t defaultHeap() { return perDisc(0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u); }
        uint32_t subHeapSlot() { return perDisc(0x2b6380u, 0x2d2880u, 0x2b7e80u, 0x2e0900u, 0x2d3900u); }
    }

    int runWT40HeapTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        const uint32_t heap = defaultHeap(), slot = subHeapSlot();

        // C00016: only the default heap allocates; a zero size makes no allocation and restores the flag word
        f.enter(kAddr_Common_AllocDefaultHeap_C00016);
        GA2T_CHECK(Common_AllocDefaultHeap_C00016(heap + 0x40u, 0x40u, 0x10u, gptr<const char>(0u)).addr == 0u);
        GA2T_CHECK(f.returned(kAddr_Common_AllocDefaultHeap_C00016 + 0x130u) && f.reg(2u) == 0u);
        GA2T_CHECK(Common_AllocDefaultHeap_C00016(0x100000000ull + heap, 0x40u, 0x10u, gptr<const char>(0u)).addr == 0u); // whole register
        wr(heap + 0x2c, 0x1234u);
        wr(slot, 0u);
        f.enter(kAddr_Common_AllocDefaultHeap_C00016);
        GA2T_CHECK(Common_AllocDefaultHeap_C00016(heap, 0u, 0x10u, gptr<const char>(0u)).addr == 0u);
        GA2T_CHECK(f.returned(kAddr_Common_AllocDefaultHeap_C00016 + 0x130u) && f.reg(5u) == 0u && f.reg(2u) == 0u);
        GA2T_CHECK(rd(heap + 0x2c) == 0x1234u);

        // C00018: the pool page at +4 is unlinked from the +8 list and released
        {
            const uint32_t self = 0xc40000u, page = 0xc41000u, f1 = 0xc42000u, f2 = 0xc42100u, f3 = 0xc42200u;
            const uint32_t rec = page + 4u;
            const auto build = [&] {
                wr(self, heap);
                wr(self + 4, page);
                wr(self + 0x18, 5u);
                wr(page, 0xc43000u); // the page's own next link
                wr(slot, 0u);
                // list: f1, r0..r50, f2, r51..r102, f3
                uint32_t prev = 0;
                const auto link = [&](uint32_t node) {
                    if (prev == 0u)
                        wr(self + 8, node);
                    else
                        wr(prev + 0x10, node);
                    prev = node;
                    wr(node + 0x10, 0u);
                };
                link(f1);
                for (uint32_t i = 0; i != 0x67u; ++i)
                {
                    link(rec + 0x14u * i);
                    if (i == 50u)
                        link(f2);
                }
                link(f3);
            };
            build();
            f.enter(kAddr_Common_FreePoolPage_C00018);
            Common_FreePoolPage_C00018(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_FreePoolPage_C00018 + 0x100u));
            GA2T_CHECK(rd(self + 8) == f1 && rd(f1 + 0x10) == f2 && rd(f2 + 0x10) == f3 && rd(f3 + 0x10) == 0u);
            GA2T_CHECK(rd(self + 4) == 0xc43000u && rd(self + 0x18) == 4u);
            build();
            wr(slot, 0xc44000u); // a sub-heap exists but the page header lacks bit 25: the default path
            wr(page - 8u, 0u);
            f.enter(kAddr_Common_FreePoolPage_C00018);
            Common_FreePoolPage_C00018(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_FreePoolPage_C00018 + 0x100u) && rd(self + 4) == 0xc43000u && rd(self + 0x18) == 4u);
            build();
            wr(slot, 0xc44000u);
            wr(page - 8u, 0x2000000u); // sub-heap and marked page
            f.enter(kAddr_Common_FreePoolPage_C00018);
            Common_FreePoolPage_C00018(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_FreePoolPage_C00018 + 0x100u) && rd(self + 4) == 0xc43000u && rd(self + 0x18) == 4u);
            GA2T_CHECK(rd(self + 8) == f1 && rd(f2 + 0x10) == f3);
            build();
            wr(slot, 0u);
            wr(self + 4, 0u); // no page: nothing happens
            f.enter(kAddr_Common_FreePoolPage_C00018);
            Common_FreePoolPage_C00018(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_FreePoolPage_C00018 + 0x100u) && rd(self + 0x18) == 5u && rd(self + 8) == f1);
            GA2T_CHECK(rd(f1 + 0x10) == rec); // the list is unchanged
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40HeapTests);

    int runWT40ListTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C00046: tree walk (no memory effect; the frame comes back clean with the delay loops spun)
        {
            const uint32_t a = 0xc50000u, b = 0xc50100u, c = 0xc50200u, d = 0xc50300u;
            wr(a + 4, b);
            wr(b + 8, c);
            wr(b + 4, d);
            wr(a + 8, 0u);
            wr(c + 4, 0u);
            wr(d + 4, 0u);
            for (int64_t depth : {1ll, 2ll, 3ll, 0ll, -4ll, 0x100000001ll})
            {
                f.enter(kAddr_Common_VisitTree_C00046);
                Common_VisitTree_C00046(gptr<void>(a), depth);
                GA2T_CHECK(f.returned(kAddr_Common_VisitTree_C00046 + 0x70u));
                GA2T_CHECK(rd(a + 4) == b && rd(b + 8) == c && rd(b + 4) == d);
            }
            f.enter(0u);
            Common_VisitTree_C00046(gptr<void>(a), 2);
            f.enter(kAddr_Common_VisitTree_C00046);
            Common_VisitTree_C00046(gptr<void>(0xc50400u), 1); // a leaf
            GA2T_CHECK(f.returned(kAddr_Common_VisitTree_C00046 + 0x70u));
        }

        // C00388: cursor clamp and widest name
        {
            const uint32_t self = 0xc51000u, vec = 0xc51100u, e0 = 0xc51200u, e1 = 0xc51210u, e2 = 0xc51220u;
            put(0xc51300u, "abc");
            put(0xc51310u, "twelve chars");
            put(0xc51320u, "abcde");
            wr(e0 + 4, 0xc51300u);
            wr(e1 + 4, 0xc51310u);
            wr(e2 + 4, 0xc51320u);
            wr(vec, e0);
            wr(vec + 4, e1);
            wr(vec + 8, e2);
            wr(self + 4, vec);
            wr(self + 8, vec + 12u);
            wr(self + 0x10, 0xffffffffu);
            f.enter(kAddr_Common_UpdateNameWidth_C00388);
            Common_UpdateNameWidth_C00388(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_UpdateNameWidth_C00388 + 0x8cu));
            GA2T_CHECK(rd(self + 0x20) == 12u && rd(self + 0x10) == 0u);
            wr(self + 0x10, 2u); // a nonnegative cursor stays
            wr(self + 8, vec + 4u); // only "abc": the width stays at the minimum 8
            f.enter(kAddr_Common_UpdateNameWidth_C00388);
            Common_UpdateNameWidth_C00388(gptr<void>(self));
            GA2T_CHECK(rd(self + 0x20) == 8u && rd(self + 0x10) == 2u);
            wr(self + 8, vec); // empty
            wr(self + 0x10, 7u);
            f.enter(kAddr_Common_UpdateNameWidth_C00388);
            Common_UpdateNameWidth_C00388(gptr<void>(self));
            GA2T_CHECK(rd(self + 0x10) == 0xffffffffu && rd(self + 0x20) == 8u);
        }

        // C00629 (mugen-1, eigou-1, eigou-2 only)
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        {
            const uint32_t block = perDisc(0u, 0x506e10u, 0u, 0x515690u, 0x508290u);
            const uint32_t a0 = perDisc(0u, 0x2d2d48u, 0u, 0x2e0dc8u, 0x2d3dc8u);
            const uint32_t b0 = perDisc(0u, 0x506e90u, 0u, 0x515710u, 0x508310u);
            for (uint32_t i = 0; i != 0x40u; ++i)
                wb(block + i, 0x11u);
            const uint32_t tables[]{a0, a0 + 8u, b0, b0 + 0x10u, b0 + 0x20u, b0 + 0x30u};
            for (uint32_t t : tables)
            {
                wr(t, 0u);
                wr(t + 4, 0u);
                wr(t + 8, 0x77u);
            }
            f.enter(kAddr_Common_ResetControllerSlots_C00629);
            Common_ResetControllerSlots_C00629();
            GA2T_CHECK(f.returned(kAddr_Common_ResetControllerSlots_C00629 + 0x128u));
            for (uint32_t t : tables)
                GA2T_CHECK(rd(t) == 0xffffffffu && rd(t + 4) == 0xffffffffu);
            GA2T_CHECK(rd(a0 + 8) == 0xffffffffu); // A1 of slot 0 follows A0 of slot 1
            for (uint32_t slot = 0; slot != 2u; ++slot)
            {
                const uint32_t at = block + 0x20u * slot;
                for (uint32_t i = 0; i != 4u; ++i)
                    GA2T_CHECK(rb(at + i) == 0xffu && rb(at + 4 + i) == 0x80u);
                for (uint32_t i = 8; i != 0x20u; ++i)
                    GA2T_CHECK(rb(at + i) == 0u);
            }
        }
#endif

        // C00693: per-disc record count and second table offset
        {
            const uint32_t count = perDisc(0x60u, 0x89u, 0x69u, 0xadu, 0x89u);
            const uint32_t second = perDisc(0x3c0cu, 0x55acu, 0x41acu, 0x6c2cu, 0x55acu);
            const uint32_t self = 0xc60000u, buffer = 0xc70000u;
            for (uint32_t i = 0; i != count; ++i)
            {
                wr(self + 0xa0u * i + 0xcu + 0x9cu, 0x5a5au);
                wr(self + 0xa0u * i + second + 0x9cu, 0x6b6bu);
            }
            wr(self + 4, 0u);
            f.enter(kAddr_Common_TeardownBgmTable_C00693);
            Common_TeardownBgmTable_C00693(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_TeardownBgmTable_C00693 + 0x70u));
            for (uint32_t i = 0; i != count; ++i)
                GA2T_CHECK(rd(self + 0xa0u * i + 0xcu + 0x9cu) == 0u && rd(self + 0xa0u * i + second + 0x9cu) == 0u);
            wr(self + 4, buffer); // the buffer goes back to the default heap (the empty test heap refuses it) and the slot clears
            wr(subHeapSlot(), 0u);
            f.enter(kAddr_Common_TeardownBgmTable_C00693);
            Common_TeardownBgmTable_C00693(gptr<void>(self));
            GA2T_CHECK(f.returned(kAddr_Common_TeardownBgmTable_C00693 + 0x70u) && rd(self + 4) == 0u);
            wr(self + 4, buffer);
            f.enter(0u);
            Common_TeardownBgmTable_C00693(gptr<void>(self));
            GA2T_CHECK(rd(self + 4) == 0u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40ListTests);

    int runWT40ArzTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C00200: header check and window clear
        {
            const uint32_t state = 0xc80000u, src = 0xc82000u;
            const auto open = [&](const uint8_t *header, int64_t size) {
                for (uint32_t i = 0; i != 0x1100u; ++i)
                    wb(state + i, 0xaau);
                std::memcpy(::ga2test::mem(src), header, 8);
                f.enter(kAddr_Arz_OpenStream_C00200);
                const uint32_t r = Arz_OpenStream_C00200(gptr<void>(state), gptr<const uint8_t>(src), size);
                GA2T_CHECK(f.returned(kAddr_Arz_OpenStream_C00200 + 0x13cu) && r == 1u && f.reg(2u) == 1u);
                return rd(state + 0x28);
            };
            const uint8_t arz5[8]{'A', 'R', 'Z', '5', 0x78, 0x56, 0x34, 0x12};
            GA2T_CHECK(open(arz5, 8) == 0x12345678u);
            GA2T_CHECK(rd(state + 0x18) == 8u && rd(state + 0xc) == 0xffffffffu && rd(state + 0x10) == 0xfeeu);
            GA2T_CHECK(rd(state + 0x20) == src && rd(state + 0x24) == 8u && rd(state + 0x1c) == 0u && rd(state + 0x14) == 0u);
            GA2T_CHECK(rb(state + 4) == 0xaau && rb(state + 0x2c) == 0u && rb(state + 0x1019) == 0u && rb(state + 0x101a) == 0xaau);
            GA2T_CHECK(rb(state + 0x30) == 0u && rb(state + 0x800) == 0u);
            const uint8_t alt[8]{' ', '3', ';', 'a', 1, 2, 3, 0x80};
            GA2T_CHECK(open(alt, 0x100000008ll) == 0x80030201u && rd(state + 0x24) == 8u);
            const uint8_t hexF[8]{'A', 'R', 'Z', 'F', 1, 2, 3, 4};
            GA2T_CHECK(open(hexF, 8) == 0xffffffffu); // only lower case a-f
            const uint8_t hexColon[8]{'A', 'R', 'Z', ':', 1, 2, 3, 4};
            GA2T_CHECK(open(hexColon, 8) == 0xffffffffu);
            const uint8_t hexG[8]{' ', '3', ';', 'g', 1, 2, 3, 4};
            GA2T_CHECK(open(hexG, 8) == 0xffffffffu);
            const uint8_t badTag[8]{'A', 'R', 'X', '0', 1, 2, 3, 4};
            GA2T_CHECK(open(badTag, 8) == 0xffffffffu);
            const uint8_t mixed[8]{'A', '3', ';', '0', 1, 2, 3, 4}; // neither tag
            GA2T_CHECK(open(mixed, 8) == 0xffffffffu);
            const uint8_t zeroDigit[8]{'A', 'R', 'Z', '0', 9, 0, 0, 0};
            GA2T_CHECK(open(zeroDigit, 8) == 9u);
            GA2T_CHECK(open(arz5, 7) == 0xffffffffu && rd(state + 0x24) == 7u);
            GA2T_CHECK(open(arz5, -1) == 0xffffffffu && rd(state + 0x24) == 0xffffffffu);
            f.enter(0u);
            GA2T_CHECK(Arz_OpenStream_C00200(gptr<void>(state), gptr<const uint8_t>(src), 8) == 1u && rd(state + 0x28) == 0x12345678u);
        }

        // C00203: stored reads (xor 0x72, plain), skips and the C00201 hand-over
        {
            const uint32_t state = 0xc90000u, buf = 0xc91000u, dst = 0xc92000u;
            const auto setup = [&](int32_t mode, uint32_t pos, uint32_t end) {
                wr(state, static_cast<uint32_t>(mode));
                wr(state + 0x18, pos);
                wr(state + 0x20, buf);
                wr(state + 0x24, end);
                for (uint32_t i = 0; i != 16u; ++i)
                {
                    wb(buf + i, static_cast<uint8_t>(0x10u + i));
                    wb(dst + i, 0x99u);
                }
            };
            const auto read = [&](uint64_t d, int64_t count) {
                f.enter(kAddr_Arz_ReadStream_C00203);
                const int64_t r = Arz_ReadStream_C00203(gptr<void>(state), d, count);
                GA2T_CHECK(f.returned(kAddr_Arz_ReadStream_C00203 + 0x138u));
                GA2T_CHECK(f.reg(2u) == static_cast<uint64_t>(r));
                return r;
            };
            setup(0, 2, 10);
            GA2T_CHECK(read(dst, 4) == 4);
            GA2T_CHECK(rb(dst) == (0x12u ^ 0x72u) && rb(dst + 3) == (0x15u ^ 0x72u) && rb(dst + 4) == 0x99u && rd(state + 0x18) == 6u);
            setup(0x100, 2, 10);
            GA2T_CHECK(read(dst, 4) == 4 && rb(dst) == 0x12u && rb(dst + 3) == 0x15u && rd(state + 0x18) == 6u);
            setup(0x100, 8, 10); // stops at the end of the source
            GA2T_CHECK(read(dst, 5) == 2 && rb(dst + 1) == 0x19u && rb(dst + 2) == 0x99u && rd(state + 0x18) == 10u);
            setup(0, 10, 10); // nothing left
            GA2T_CHECK(read(dst, 5) == 0 && rd(state + 0x18) == 10u && rb(dst) == 0x99u);
            setup(0, 3, 10);
            GA2T_CHECK(read(dst, 0) == 0 && rd(state + 0x18) == 3u);
            GA2T_CHECK(read(dst, -3) == 0 && rd(state + 0x18) == 3u);
            setup(0, 3, 10); // a null destination only skips min(count, remaining)
            GA2T_CHECK(read(0u, 4) == 4 && rd(state + 0x18) == 7u && rb(dst) == 0x99u);
            GA2T_CHECK(read(0u, 100) == 3 && rd(state + 0x18) == 10u);
            setup(0x100, 3, 10);
            GA2T_CHECK(read(0x100000000ull + dst, 2) == 2 && rb(dst) == 0x13u); // dst low word used, register nonzero
            setup(0x100, 3, 10);
            GA2T_CHECK(read(0u, -2) == -2 && rd(state + 0x18) == 1u); // a negative count moves the position back
            setup(7, 3, 10); // other modes
            GA2T_CHECK(read(dst, 4) == 0 && rd(state + 0x18) == 3u && rb(dst) == 0x99u);
            setup(0x101, 3, 10);
            GA2T_CHECK(read(dst, 4) == 0);
            setup(1, 3, 10); // mode 1 hands over to C00201 (a zero count returns at once)
            f.enter(kAddr_Arz_ReadStream_C00203);
            GA2T_CHECK(Arz_ReadStream_C00203(gptr<void>(state), dst, 0) == 0);
            GA2T_CHECK(f.ctx->pc == GEnv::kReturn && f.reg(29u) == GEnv::kStack);
            f.enter(0u);
            setup(0, 0, 4);
            GA2T_CHECK(Arz_ReadStream_C00203(gptr<void>(state), dst, 2) == 2 && rb(dst) == (0x10u ^ 0x72u));
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40ArzTests);

    int runWT40IdxTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        wr(kData_ReentVar, 0x00900000u);

        // C00243: comma separated floats of the key with the given id. Only "0" texts are used: strtod on them needs none
        // of the program's number tables (as in the t37 tests); the stores are told from the 0xcccccccc fill.
        {
            const uint32_t self = 0xca0000u, data = 0xca0100u, secs = 0xca0200u, keys = 0xca0300u, out = 0xca0800u;
            const auto build = [&](const char *text0, const char *text1) {
                wr(kData_ReentVar, 0x00900000u);
                wr(self + 4, 2u);
                wr(self + 8, 0u);
                wr(self + 0xc, data);
                wr(data + 8, secs);
                wr(data + 0xc, keys);
                wr(data + 0x10, 2u);
                wr(data + 0x14, 4u);
                wr(secs + 0x08, 0u);  // section 0: keys 0..1
                wr(secs + 0x14, 2u);  // section 1: keys 2..3
                wr(secs + 0x20, 4u);
                const int ids[] = {7, 5, 9, 5};
                put(0xca0400u, text0);
                put(0xca0440u, text1);
                put(0xca0480u, "0");
                for (uint32_t i = 0; i != 4u; ++i)
                {
                    wr(keys + i * 0x14u + 4u, static_cast<uint32_t>(ids[i]));
                    wr(keys + i * 0x14u + 0xcu, i == 1u ? 0xca0400u : i == 3u ? 0xca0440u : 0xca0480u);
                }
                for (uint32_t i = 0; i != 8u; ++i)
                    wr(out + 4u * i, 0xcccccccc);
            };
            const auto stored = [&] {
                uint32_t n = 0;
                while (n != 8u && rd(out + 4u * n) != 0xccccccccu)
                    ++n;
                return n;
            };
            const auto read = [&](int64_t id, int64_t count) {
                f.enter(kAddr_CIdxRead_GetFloatsFromIdx_C00243);
                const int32_t r = CIdxRead_GetFloatsFromIdx_C00243(gptr<void>(self), id, gptr<float>(out), count);
                GA2T_CHECK(f.returned(kAddr_CIdxRead_GetFloatsFromIdx_C00243 + 0x150u));
                GA2T_CHECK(f.reg(2u) == static_cast<uint64_t>(static_cast<int64_t>(r)));
                return r;
            };
            build("0,0,0", "0,0");
            GA2T_CHECK(read(5, 5) == 3 && stored() == 3 && rd(out) == 0u);
            build("0,0,0", "0,0");
            GA2T_CHECK(read(5, 2) == 2 && stored() == 2);
            build("0,0,0", "0,0");
            GA2T_CHECK(read(5, 0x100000001ll) == 3 && stored() == 3); // a positive 64-bit count
            build("0,0,0", "0,0");
            GA2T_CHECK(read(5, 1) == 1 && stored() == 1);
            GA2T_CHECK(read(5, 0) == 0 && read(5, -1) == 0);
            build("0,", "0,0");
            GA2T_CHECK(read(5, 4) == 1 && stored() == 1); // the text ends after the comma
            build("0,x", "0,0");
            GA2T_CHECK(read(5, 4) == 1 && stored() == 1);
            build("x", "0,0");
            GA2T_CHECK(read(5, 4) == 0 && stored() == 0);
            build("0", "0,0"); // section 1: id 5 is its key 3 ("0,0"), id 9 its key 2 ("0")
            wr(self + 8, 1u);
            GA2T_CHECK(read(5, 4) == 2 && stored() == 2);
            GA2T_CHECK(read(9, 4) == 1);
            GA2T_CHECK(read(7, 4) == 0); // key 0 belongs to section 0
            wr(self + 8, 0u);
            GA2T_CHECK(read(7, 4) == 1);
            GA2T_CHECK(read(0x100000005ll, 4) == 0);    // the whole id register is compared
            GA2T_CHECK(read(-5, 4) == 0 && read(6, 4) == 0);
            wr(self + 4, 1u); // flag bit 1 clear: no keys
            GA2T_CHECK(read(5, 4) == 0);

            // Real numbers (the number tables and a Bigint free list in the reentrancy struct), entered as the guest
            // function and from plain C++ (pc at no entry); the stores are told from the 0xcccccccc fill.
            strtodenv::seedTables();
            strtodenv::seedFreeLists(0x00900000u, 0x00910000u);
            const auto readNative = [&](int64_t id, int64_t count) {
                f.enter(0u);
                const R5900Context before = *f.ctx;
                const int32_t r = CIdxRead_GetFloatsFromIdx_C00243(gptr<void>(self), id, gptr<float>(out), count);
                GA2T_CHECK(std::memcmp(before.r, f.ctx->r, sizeof before.r) == 0 && f.ctx->pc == before.pc &&
                           f.ctx->branch_pc == before.branch_pc);
                return r;
            };
            const auto outf = [&](unsigned i) { return rd(out + 4u * i); };
            for (int mode = 0; mode != 2; ++mode)
            {
                const auto run = [&](int64_t id, int64_t count) { return mode == 0 ? read(id, count) : readNative(id, count); };
                build("1.5,-2.25,3e1", "0,0");
                GA2T_CHECK(run(5, 8) == 3 && stored() == 3);
                GA2T_CHECK(outf(0) == fbits(1.5f) && outf(1) == fbits(-2.25f) && outf(2) == fbits(30.0f));
                build("1.5,-2.25,3e1", "0,0");
                GA2T_CHECK(run(5, 2) == 2 && stored() == 2 && outf(1) == fbits(-2.25f));
                build("1.5,", "0,0");
                GA2T_CHECK(run(5, 4) == 1 && stored() == 1 && outf(0) == fbits(1.5f));
                build("7,x", "0,0");
                GA2T_CHECK(run(5, 4) == 1 && stored() == 1 && outf(0) == fbits(7.0f));
                build("  42,0.1,1e999", "0,0");
                GA2T_CHECK(run(5, 4) == 3 && outf(0) == fbits(42.0f) && outf(1) == 0x3dcccccdu - 1u /* truncated, not rounded */ && outf(2) == 0x7f800000u);
                build("abc", "0,0");
                GA2T_CHECK(run(5, 4) == 0 && stored() == 0);
            }
        }

        // C00248: the two tables (zero sizes: the allocators answer 0 without touching the heap)
        {
            const uint32_t data = 0xcb0000u;
            for (uint64_t shared : {0ull, 1ull, 0x100000000ull})
            {
                for (uint32_t i = 0; i != 8u; ++i)
                    wr(data + 4u * i, 0xdddddddd);
                f.enter(kAddr_CIdxRead_AllocTables_C00248);
                CIdxRead_AllocTables_C00248(gptr<void>(data), 0u, 0u, shared, gptr<const char>(0u));
                GA2T_CHECK(f.returned(kAddr_CIdxRead_AllocTables_C00248 + 0x10cu));
                GA2T_CHECK(rd(data + 8) == 0u && rd(data + 0xc) == 0u && rd(data + 0x10) == 0u && rd(data + 0x14) == 0u);
                GA2T_CHECK(rd(data) == 0xddddddddu && rd(data + 0x18) == 0xddddddddu);
            }
            f.enter(0u);
            wr(data + 8, 0xddddddddu);
            CIdxRead_AllocTables_C00248(gptr<void>(data), 0u, 0u, 1u, gptr<const char>(0u));
            GA2T_CHECK(rd(data + 8) == 0u);
        }

        // C06141: __tf6CModel type_info initializer
        {
            const uint32_t object = perDisc(0x8379b0u, 0x5554f0u, 0x839630u, 0x563d70u, 0x556970u);
            const uint32_t parent = perDisc(0x4e64c8u, 0x504048u, 0x4e8148u, 0x5128c8u, 0x5054c8u);
            const uint32_t parentName = perDisc(0x2d9e70u, 0x2f6680u, 0x2db9f0u, 0x304900u, 0x2f7780u);
            const uint32_t name = parentName + 0x10u;
            const auto call = [&] {
                f.enter(kAddr___tf6CModel_C06141);
                const uint32_t r = __tf6CModel_C06141().addr;
                GA2T_CHECK(f.returned(kAddr___tf6CModel_C06141 + 0x6cu) && f.reg(2u) == object && r == object);
            };
            wr(object, 0u);
            wr(parent, 0u);
            call();
            GA2T_CHECK(rd(parent) == parentName && rd(object) == name && rd(object + 8) == parent);
            wr(object, 0u);
            wr(parent, 0x1234u); // the parent is already built
            wr(object + 8, 0u);
            call();
            GA2T_CHECK(rd(parent) == 0x1234u && rd(object) == name && rd(object + 8) == parent);
            wr(object, 0x4321u); // already built: nothing happens
            wr(parent, 0u);
            wr(object + 8, 0u);
            call();
            GA2T_CHECK(rd(object) == 0x4321u && rd(parent) == 0u && rd(object + 8) == 0u);
            f.enter(0u);
            wr(object, 0u);
            GA2T_CHECK(__tf6CModel_C06141().addr == object && rd(object) == name);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40IdxTests);
} // namespace tests
GA2_END_DISC_NS
