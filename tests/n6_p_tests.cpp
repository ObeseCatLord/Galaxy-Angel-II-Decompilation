// Art-free tests of the N6 group P natives (compiled once per disc): the natives that write the Axl DMA packet (the flip,
// the GS register writers, the upload, texture state, copy and beam packets) against hand models of the packet state and of the
// GS register layouts, including what they do with a busy or missing buffer (w_fp_support.h). The packet state is a 0x70 byte
// block at kData_StateBlock_7f8d20 (see src/axl/n6p_packet.cpp). The real check against the original code is the lockstep
// harness (L1).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "test_support.h"
#include "w_fp_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
        constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kShadow = kData_SlotWords_7f8df0;
        constexpr uint32_t kBuf0 = 0x00c00000u; // the two buffers of the double buffer
        constexpr uint32_t kBuf1 = 0x00c20000u;
        constexpr uint32_t kObj = 0x00d00000u;
        constexpr uint32_t kStack = 0x01f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        void clear(uint32_t a, uint32_t n) { std::memset(mem(a), 0, n); }
        // a quadword (low doubleword, high doubleword) at a
        bool Qeq(uint32_t a, uint64_t lo, uint64_t hi) { return R64(a) == lo && R64(a + 8) == hi; }
        void WQ(uint32_t a, uint64_t lo, uint64_t hi) { W64(a, lo); W64(a + 8, hi); }

        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        // the regions a call that does nothing leaves alone: the packet state with the shadow block behind it, the data words the
        // beam and queue functions use, and the start of the two buffers
        struct World
        {
            std::vector<uint8_t> a, b, c, d, e, f, g, h, i;
            World()
                : a(snap(kBlk20, 0x300)), b(snap(kBuf0 - 0x10, 0x410)), c(snap(kBuf1, 0x400)), d(snap(kObj, 0x1100)),
                  e(snap(kData_AccumTable_2cf940, 0x20)), f(snap(kData_SubmitBlock_7f8c20, 0x80)),
                  g(snap(kData_BeamStart_2cedb8, 0x30)), h(snap(kData_QueueHeader_7fbac0, 0x20)), i(snap(kData_QueueFlag_7fb7c8, 4))
            {
            }
            bool operator==(const World &o) const { return a == o.a && b == o.b && c == o.c && d == o.d && e == o.e && f == o.f && g == o.g && h == o.h && i == o.i; }
        };

        void setup()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        // The packet state of a steady frame: double buffering off for the flip (word +0x30 not negative), the two rows with their
        // buffers, nothing open, the current buffer kBuf0. The accumulator slot 0.
        void initState()
        {
            clear(kBlk20, 0x70);
            W32(kBlk20 + 0x30, 0);
            W32(kBlk20 + 0xc + 4, kBuf0);
            W32(kBlk20 + 0x1c + 4, kBuf1);
            W32(kBlk20 + 0x44, 0x1234);
            W32(kBlk80 + 4, kBuf0);
            W32(kData_AccumCounter_2cf958, 0);
            clear(kData_AccumTable_2cf940, 24);
        }
        // a packet open on kBuf0: tag at the start, the cursor behind it
        void openPacket(uint32_t qwordsAfterTag = 0)
        {
            W32(kBlk80 + 8, kBuf0);
            W32(kBlk80 + 0xc, kBuf0 + 0x10 + 0x10 * qwordsAfterTag);
        }
        // the double buffer switches (word +0x30 negative) onto row 0, whose DMA is still busy: the flip would spin
        void busyState()
        {
            initState();
            W32(kBlk20 + 0x30, static_cast<uint32_t>(-1));
            W32(kBlk20 + 0x2c, 0);
            W32(kBlk20 + 0xc, 1);
        }

        // ---------------------------------------------------------------------------------------- the packet helpers

        // what the flip leaves at +0x4 and returns: the row's buffer when it switches rows, then the close moves it to the
        // cursor when the packet it closes is not empty
        uint32_t flipModel()
        {
            uint32_t result = R32(kBlk80 + 4);
            if ((R32(kBlk20) & 1u) == 0u && static_cast<int32_t>(R32(kBlk20 + 0x30)) < 0)
                result = R32(kBlk20 + 0xc + (R32(kBlk20 + 0x2c) << 4) + 4);
            const uint32_t cursor = R32(kBlk80 + 0xc);
            if (cursor != 0u && (static_cast<int32_t>(cursor - R32(kBlk80 + 8)) >> 4) - 1 != 0)
                result = cursor;
            return result;
        }

        // the flip against that model on random states (rows 0 and 1 when it switches)
        void testFlipResult()
        {
            Rng rng(0x6a09e667u);
            int accepted = 0;
            setup();
            fp::Machine machine;
            machine.releaseAt = 1;
            int waited = 0, asserted = 0;
            for (int i = 0; i < 4000; ++i)
            {
                initState();
                W32(kBlk20, rng.below(3));                          // bit 0 of the state word
                W32(kBlk20 + 0x30, rng.below(4) == 0 ? static_cast<uint32_t>(-1) : rng.below(2)); // -1: switching
                W32(kBlk20 + 0x2c, rng.below(5) == 0 ? 2 : rng.below(2));
                W32(kBlk20 + 0xc, rng.below(3) == 0 ? 1 : 0);        // busy words
                W32(kBlk20 + 0x1c, rng.below(3) == 0 ? 1 : 0);
                W32(kBlk20 + 0xc + 4, 0x00c00000u + 0x1000u * rng.below(16));
                W32(kBlk20 + 0x1c + 4, rng.below(6) == 0 ? 0 : 0x00c20000u + 0x1000u * rng.below(16));
                W32(kBlk80 + 4, rng.below(4) == 0 ? 0 : 0x00c40000u + 0x10u * rng.below(64));
                const uint32_t tag = 0x00c60000u + 0x10u * rng.below(64);
                if (rng.below(3) != 0)
                {
                    W32(kBlk80 + 8, tag);
                    W32(kBlk80 + 0xc, tag + 0x10u * (1 + rng.below(4)));
                }
                if ((R32(kBlk20) & 1u) == 0u && static_cast<int32_t>(R32(kBlk20 + 0x30)) < 0 && R32(kBlk20 + 0x2c) > 1u)
                    continue; // another row's words are the ones the flip writes: not modelled
                ++accepted;
                const bool switching = (R32(kBlk20) & 1u) == 0u && static_cast<int32_t>(R32(kBlk20 + 0x30)) < 0;
                const uint32_t row = R32(kBlk20 + 0x2c);
                const bool waits = switching && R32(kBlk20 + 0xc + (row << 4)) != 0u;
                // the close asserts when it stores a tag and there is no buffer
                const bool closes = R32(kBlk80 + 0xc) != 0u && ((R32(kBlk80 + 0xc) - R32(kBlk80 + 8)) >> 4) != 1u;
                const bool asserts = closes && R32(switching ? kBlk20 + 0xc + (row << 4) + 4 : kBlk80 + 4) == 0u;
                machine.clear();
                const uint32_t predicted = flipModel();
                GA2T_CHECK(predicted == Axl_FlipPacketBuffer().addr);
                machine.finish();
                GA2T_CHECK(machine.waits == (waits ? 1u : 0u));
                GA2T_CHECK(machine.out == (asserts ? fp::packetAssertText() : ""));
                GA2T_CHECK(machine.breaks == std::vector<uint32_t>(asserts ? 1u : 0u, kAddr_Axl_ClosePacket + 0x94u));
                waited += waits;
                asserted += asserts;
            }
            GA2T_CHECK(accepted > 500);
            GA2T_CHECK(waited > 20 && asserted > 20);
        }

        // the same bytes at two places
        bool sameAs(uint32_t a, uint32_t b, uint32_t n) { return std::memcmp(mem(a), mem(b), n) == 0; }

        // ---------------------------------------------------------------------------------------- GS register writers

        void testGsRegisters()
        {
            const uint32_t p = kBuf0 + 0x10;
            // an open packet: the allocation is the cursor
            setup();
            initState();
            openPacket();
            const gptr<void> r = Gs_WriteRegister(0x4c, 0x1122334455667788ull);
            GA2T_CHECK(r.addr == p);
            GA2T_CHECK(Qeq(p, 0x1000000000008001ull, 0xe));
            GA2T_CHECK(Qeq(p + 0x10, 0x1122334455667788ull, 0x4c));
            GA2T_CHECK(R32(kBlk80 + 0xc) == p + 0x20);
            // nothing open: the buffer is flipped (no switch: the current buffer), the packet opened behind a tag quadword
            initState();
            clear(kBuf0, 0x100);
            GA2T_CHECK(Gs_WriteRegister(0x3f, 0).addr == kBuf0 + 0x10);
            GA2T_CHECK(R32(kBlk80 + 8) == kBuf0 && R32(kBlk80 + 0xc) == kBuf0 + 0x10 + 0x20);
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 0, 0x3f));
            // the busy flip declines before any write
            busyState();
            fp::waitsForDma([] { Gs_WriteRegister(1, 2); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 2, 1) && R32(kBlk80 + 0xc) == kBuf0 + 0x30);

            // ALPHA presets
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
            {
                const uint64_t want[4] = {0x44, 0x48, 0x42, (0x80ull << 32) | 0xa8};
                for (uint32_t preset = 0; preset < 4; ++preset)
                {
                    initState();
                    openPacket();
                    GA2T_CHECK(Gs_SetAlphaPreset(ctx, preset) == 1);
                    GA2T_CHECK(Qeq(p, 0x1000000000008001ull, 0xe) && Qeq(p + 0x10, want[preset], 0x42 + ctx));
                    GA2T_CHECK(R32(kBlk80 + 0xc) == p + 0x20);
                }
            }
            initState();
            openPacket();
            GA2T_CHECK(Gs_SetAlphaPreset(2, 0) == 0 && Gs_SetAlphaPreset(0, 4) == 0 && Gs_SetAlphaPreset(5, 9) == 0);
            GA2T_CHECK(R32(kBlk80 + 0xc) == p); // nothing allocated
            busyState();
            GA2T_CHECK(Gs_SetAlphaPreset(2, 0) == 0); // the invalid arguments do not reach the allocation: no decline
            fp::waitsForDma([] { Gs_SetAlphaPreset(0, 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 0x48, 0x42) && R32(kBlk80 + 0xc) == kBuf0 + 0x30);

            // FRAME mask: the shadow's high word is replaced
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
            {
                initState();
                openPacket();
                clear(kShadow, 0x180);
                const uint32_t shadow = kShadow + 0x20 + ctx * 0x50;
                W64(shadow, 0xaaaaaaaa12345678ull);
                GA2T_CHECK(Gs_SetFrameMask(ctx, 0xdeadbeef) == 1);
                GA2T_CHECK(R64(shadow) == 0xdeadbeef12345678ull);
                GA2T_CHECK(Qeq(p + 0x10, 0xdeadbeef12345678ull, 0x4c + ctx));
            }
            initState();
            openPacket();
            GA2T_CHECK(Gs_SetFrameMask(2, 1) == 0 && R32(kBlk80 + 0xc) == p);
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { Gs_SetFrameMask(1, 7); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 7ull << 32, 0x4d) && R32(kBlk80 + 0xc) == kBuf0 + 0x30);

            // TEST: ATE, ATST, AREF, AFAIL
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
                for (uint32_t enable = 0; enable < 2; ++enable)
                {
                    const uint32_t method = 3 + ctx, ref = 0x1a5 + enable, fail = 2 + enable;
                    initState();
                    openPacket();
                    clear(kShadow, 0x180);
                    const uint32_t shadow = kShadow + 0x60 + ctx * 0x50;
                    W64(shadow, 0xffffffffffffffffull);
                    GA2T_CHECK(Gs_SetAlphaTest(ctx, enable, method, ref, fail) == 1);
                    const uint64_t want = 0xffffffffffffc000ull | enable | (method << 1) | ((ref & 0xffu) << 4) | (fail << 12);
                    GA2T_CHECK(R64(shadow) == want);
                    GA2T_CHECK(Qeq(p + 0x10, want, 0x47 + ctx));
                }
            initState();
            openPacket();
            GA2T_CHECK(Gs_SetAlphaTest(2, 0, 0, 0, 0) == 0 && Gs_SetAlphaTest(0, 0, 8, 0, 0) == 0 && Gs_SetAlphaTest(0, 0, 0, 0, 4) == 0);
            GA2T_CHECK(R32(kBlk80 + 0xc) == p);
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { Gs_SetAlphaTest(0, 1, 1, 1, 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 0x1013, 0x47) && R32(kBlk80 + 0xc) == kBuf0 + 0x30);

            // ALPHA from the operands
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
            {
                initState();
                openPacket();
                GA2T_CHECK(Gs_SetAlphaBlend(ctx, 1, 2, 0, 1, 0x180) == 1);
                GA2T_CHECK(Qeq(p + 0x10, 1ull | (2ull << 2) | (1ull << 6) | (0x80ull << 32), 0x42 + ctx));
                // the operands are not masked
                initState();
                openPacket();
                GA2T_CHECK(Gs_SetAlphaBlend(ctx, 0x5, 0x6, 0x30, 0x1, 0) == 1);
                GA2T_CHECK(Qeq(p + 0x10, 5ull | (6ull << 2) | (0x30ull << 4) | (1ull << 6), 0x42 + ctx));
            }
            initState();
            openPacket();
            GA2T_CHECK(Gs_SetAlphaBlend(2, 0, 0, 0, 0, 0) == 0 && R32(kBlk80 + 0xc) == p);
            busyState();
            fp::waitsForDma([] { Gs_SetAlphaBlend(0, 0, 0, 0, 0, 0); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 0, 0x42) && R32(kBlk80 + 0xc) == kBuf0 + 0x30);
        }

        // ---------------------------------------------------------------------------------------- register lists and Z state

        void testRegisterLists()
        {
            const uint32_t p = kBuf0 + 0x10;
            const uint32_t src = kObj + 0x100;
            setup();
            for (int32_t n : {0, 1, 3})
            {
                initState();
                openPacket();
                for (int i = 0; i < 4; ++i)
                    WQ(src + 0x10u * i, 0x1111111111111111ull * (i + 1), 0x100u + i);
                Gs_WriteRegisterList(gptr<void>(src), n);
                GA2T_CHECK(Qeq(p, (1ull << 60) | 0x8000u | static_cast<uint32_t>(n), 0xe));
                for (int i = 0; i < n; ++i)
                    GA2T_CHECK(Qeq(p + 0x10u * (i + 1), 0x1111111111111111ull * (i + 1), 0x100u + i));
                GA2T_CHECK(R32(kBlk80 + 0xc) == p + 0x10u * (n + 1));
            }
            // the source address is aligned down (lq)
            initState();
            openPacket();
            Gs_WriteRegisterList(gptr<void>(src + 8), 1);
            GA2T_CHECK(Qeq(p + 0x10, 0x1111111111111111ull, 0x100));
            // no room (more than 0xffff quadwords): the packet is closed, the buffer flipped and a new packet opened
            initState();
            openPacket();
            W32(kBlk80 + 0xc, kBuf0 + 0x10 + 0x10 * 0xfffe);
            Gs_WriteRegisterList(gptr<void>(src), 2);
            GA2T_CHECK(Qeq(kBuf0, 0xfffe | 0x10000000u, 0x50000000ull << 32 | 0x11000000u | (0xfffeull << 32)));
            GA2T_CHECK(R32(kBlk80 + 4) == kBuf0 + 0x10 + 0x10 * 0xfffe);
            busyState();
            fp::waitsForDma([&] { Gs_WriteRegisterList(gptr<void>(src), 2); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8002u, 0xe) && sameAs(kBuf0 + 0x20, src, 0x20) && R32(kBlk80 + 0xc) == kBuf0 + 0x40);

            // ---- Z state of context 0
            const uint32_t W = kShadow;
            for (int variant = 0; variant < 4; ++variant)
            {
                initState();
                openPacket();
                clear(kShadow, 0x180);
                W64(W + 0x60, 0xfedcba9876543210ull);
                W32(W + 8, 2);
                W32(W + 4, 1);
                const uint32_t old = 0x76543210u;
                uint32_t sel, val, wantMode;
                switch (variant)
                {
                case 0: sel = 0; val = 5; wantMode = 2; break;   // test enabled, mode word 2
                case 1: sel = 0; val = 0; wantMode = 1; break;   // test disabled: ZTST = 1
                case 2: sel = 2; val = 3; wantMode = 3; break;   // mode word 3
                default: sel = 2; val = 0; wantMode = 0; break;  // mode word 0 with the test enabled
                }
                GA2T_CHECK(Gs_SetZState(sel, val) == 1);
                const uint32_t want = (old & 0xfff9ffffu) | (wantMode << 17);
                GA2T_CHECK(R64(W + 0x60) == want);
                GA2T_CHECK(Qeq(p + 0x10, want, 0x47) && R32(kBlk80 + 0xc) == p + 0x20);
                if (sel == 0)
                    GA2T_CHECK(R32(W + 4) == (val != 0 ? 1u : 0u));
                else
                    GA2T_CHECK(R32(W + 8) == val);
            }
            // selector 1: the z write word and ZMSK of the ZBUF shadow
            for (uint32_t val : {0u, 7u})
            {
                initState();
                openPacket();
                clear(kShadow, 0x180);
                W64(W + 0x30, 0x0000000100000024ull);
                GA2T_CHECK(Gs_SetZState(1, val) == 1);
                const uint64_t want = val != 0 ? 0x24ull : 0x0000000100000024ull;
                GA2T_CHECK(R32(W) == (val != 0 ? 1u : 0u) && R64(W + 0x30) == want && Qeq(p + 0x10, want, 0x4e));
            }
            // selectors 3..14 store the value in a word and never allocate
            {
                const uint32_t offsets[12] = {0x110, 0x118, 0x114, 0x11c, 0x120, 0x124, 0x128, 0x12c, 0x130, 0x134, 0x138, 0x13c};
                busyState(); // no decline: no packet is touched
                clear(kShadow, 0x180);
                for (uint32_t sel = 3; sel < 15; ++sel)
                {
                    GA2T_CHECK(Gs_SetZState(sel, 0x1000 + sel) == 1);
                    GA2T_CHECK(R32(W + offsets[sel - 3]) == 0x1000 + sel);
                }
                for (uint32_t sel = 3; sel < 15; ++sel)
                    GA2T_CHECK(R32(W + offsets[sel - 3]) == 0x1000 + sel); // all twelve are distinct words
                GA2T_CHECK(Gs_SetZState(15, 1) == 0 && Gs_SetZState(0xffffffffu, 1) == 0);
            }
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { GA2T_CHECK(Gs_SetZState(0, 1) == 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8001u, 0xe) && Qeq(kBuf0 + 0x20, 0, 0x47));
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { GA2T_CHECK(Gs_SetZState(1, 1) == 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8001u, 0xe) && Qeq(kBuf0 + 0x20, 0, 0x4e));
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { GA2T_CHECK(Gs_SetZState(2, 1) == 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8001u, 0xe) && Qeq(kBuf0 + 0x20, 0x20000, 0x47));

            // ---- Z state of a context
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
                for (uint32_t enable = 0; enable < 2; ++enable)
                    for (uint32_t flag = 0; flag < 2; ++flag)
                    {
                        initState();
                        openPacket();
                        clear(kShadow, 0x180);
                        const uint32_t regs = kShadow + 0x20 + ctx * 0x50;
                        W64(regs + 0x40, 0xaaaabbbbccccddddull);
                        W64(regs + 0x10, flag ? 0x0000000100000099ull : 0x0000000000000099ull);
                        const uint32_t mode = 2 + ctx;
                        GA2T_CHECK(Gs_SetZStateContext(ctx, enable, mode, flag) == 1);
                        const uint32_t words = kShadow + ctx * 12;
                        GA2T_CHECK(R32(words + 4) == enable && R32(words) == flag && R32(words + 8) == mode);
                        const uint32_t wantMode = enable ? mode : 1;
                        const uint64_t test = (0xccccddddu & 0xfff9ffffu) | (wantMode << 17);
                        const uint64_t zbuf = flag ? 0x99ull : 0x0000000100000099ull;
                        GA2T_CHECK(R64(regs + 0x40) == test && R64(regs + 0x10) == zbuf);
                        GA2T_CHECK(Qeq(p + 0x10, test, 0x47 + ctx) && Qeq(p + 0x20, zbuf, 0x4e + ctx));
                        GA2T_CHECK(Qeq(p, (1ull << 60) | 0x8002u, 0xe) && R32(kBlk80 + 0xc) == p + 0x30);
                    }
            initState();
            openPacket();
            GA2T_CHECK(Gs_SetZStateContext(2, 1, 1, 1) == 0 && Gs_SetZStateContext(0, 1, 4, 1) == 0 && R32(kBlk80 + 0xc) == p);
            busyState();
            clear(kShadow, 0x180);
            fp::waitsForDma([] { Gs_SetZStateContext(0, 1, 1, 1); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8002u, 0xe) && Qeq(kBuf0 + 0x20, 0x20000, 0x47) && Qeq(kBuf0 + 0x30, 0, 0x4e));

            // ---- the whole register block
            {
                initState();
                openPacket();
                clear(kShadow, 0x180);
                Rng rng(77);
                for (uint32_t i = 0; i < 24; ++i)
                    W64(src + 8 * i, (static_cast<uint64_t>(rng.next()) << 32) | rng.next());
                // ctx 0: ZTST = 2, ZMSK clear; ctx 1: ZTST = 1, ZMSK set (the source dwords at +0x40/+0x90 are TEST_n, +0x10/+0x60 ZBUF_n)
                W64(src + 0x40, 0x40000ull);
                W64(src + 0x90, 0x20000ull);
                W64(src + 0x10, 0x0000000000000011ull);
                W64(src + 0x60, 0x0000000100000022ull);
                Gs_LoadRegisterBlock(gptr<void>(src));
                for (uint32_t i = 0; i < 24; ++i)
                {
                    uint64_t want = R64(src + 8 * i);
                    if (i == 8 || i == 18)
                        want |= 0x10000u; // TEST_1, TEST_2 shadows: ZTE
                    GA2T_CHECK(R64(kShadow + 0x20 + 8 * i) == want);
                    GA2T_CHECK(R64(p + 0x10 + 8 * i) == want);
                }
                GA2T_CHECK(R64(p) == ((1ull << 60) | 0x800c) && R64(p + 8) == 0xe && R32(kBlk80 + 0xc) == p + 0xd0);
                GA2T_CHECK(R32(kShadow + 4) == 1 && R32(kShadow + 8) == 2 && R32(kShadow + 0) == 1);   // ctx 0
                GA2T_CHECK(R32(kShadow + 0xc + 4) == 0 && R32(kShadow + 0xc + 8) == 1 && R32(kShadow + 0xc) == 0); // ctx 1
            }
            busyState();
            fp::waitsForDma([&] { Gs_LoadRegisterBlock(gptr<void>(src)); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x800cu, 0xe) && sameAs(kBuf0 + 0x20, kShadow + 0x20, 0xc0) && R32(kBlk80 + 0xc) == kBuf0 + 0xe0);
            GA2T_CHECK(R64(kBuf0 + 0x20 + 8 * 8) == (R64(src + 0x40) | 0x10000u) && R64(kBuf0 + 0x20 + 8) == R64(src + 8));
        }

        // ---------------------------------------------------------------------------------------- queued packets

        // a packet of `bytes` bytes of a pattern with the halfword count at +0
        void putPacket(uint32_t a, uint32_t halfword, uint32_t bytes)
        {
            for (uint32_t i = 0; i < bytes; ++i)
                W8(a + i, 0x40u + (i * 7u) % 0xb0u);
            W16(a, halfword);
        }
        bool sameBytes(uint32_t a, uint32_t b, uint32_t n) { return std::memcmp(mem(a), mem(b), n) == 0; }

        void testSubmit()
        {
            const uint32_t src = kObj + 0x200;
            // closed: the flip result is the current buffer
            setup();
            initState();
            putPacket(src, 3, 0x40);
            clear(kBuf0, 0x100);
            GA2T_CHECK(Axl_SubmitPacketCopy(gptr<void>(src)) == 4);
            GA2T_CHECK(sameBytes(kBuf0, src, 0x40) && R32(kBlk80 + 4) == kBuf0 + 0x40);
            // open with two quadwords after its tag: the flip closes it (tag store) and returns the cursor
            initState();
            openPacket(2);
            clear(kBuf0, 0x100);
            GA2T_CHECK(Axl_SubmitPacketCopy(gptr<void>(src)) == 4);
            GA2T_CHECK(Qeq(kBuf0, 0x10000002ull, (0x50000002ull << 32) | 0x11000000u));
            GA2T_CHECK(sameBytes(kBuf0 + 0x30, src, 0x40) && R32(kBlk80 + 4) == kBuf0 + 0x30 + 0x40);
            GA2T_CHECK(R32(kBlk80 + 8) == 0 && R32(kBlk80 + 0xc) == 0);
            // busy, no buffer (the base assert), the copy reaching the packet state
            busyState();
            fp::waitsForDma([&] { Axl_SubmitPacketCopy(gptr<void>(src)); });
            GA2T_CHECK(sameBytes(kBuf0, src, 0x40) && R32(kBlk80 + 4) == kBuf0 + 0x40);
            initState();
            W32(kBlk80 + 4, 0);
            {
                // the copy goes to address 0, then the base assert, and the base is stored
                fp::Machine m;
                GA2T_CHECK(Axl_SubmitPacketCopy(gptr<void>(src)) == 4);
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(sameBytes(0, src, 0x40) && R32(kBlk80 + 4) == 0x40);
            }
            initState();
            W32(kBlk80 + 4, kBlk20 - 0x30);
            GA2T_CHECK(Axl_SubmitPacketCopy(gptr<void>(src)) == 4);
            GA2T_CHECK(sameBytes(kBlk20 - 0x30, src, 0x40) && R32(kBlk80 + 4) == kBlk20 + 0x10);
            // a count read from a quadword the flip's tag store changes: the source is the open packet's tag
            initState();
            openPacket(2);
            // the count is read after the flip's tag store: 2, so three quadwords
            GA2T_CHECK(Axl_SubmitPacketCopy(gptr<void>(kBuf0)) == 3);
            GA2T_CHECK(sameBytes(kBuf0 + 0x30, kBuf0, 0x30) && R32(kBlk80 + 4) == kBuf0 + 0x60);

            // the block with 64 bytes copied in
            initState();
            clear(kBuf0, 0x100);
            const uint32_t block = kData_SubmitBlock_7f8c20;
            putPacket(kObj + 0x300, 0x55, 0x40);
            putPacket(block, 4, 0x10);
            GA2T_CHECK(Axl_SubmitBlockWith64Bytes(gptr<void>(kObj + 0x300)) == 5);
            GA2T_CHECK(sameBytes(block + 0x10, kObj + 0x300, 0x40) && sameBytes(kBuf0, block, 0x50) && R32(kBlk80 + 4) == kBuf0 + 0x50);
            busyState();
            putPacket(block, 4, 0x10);
            fp::waitsForDma([&] { Axl_SubmitBlockWith64Bytes(gptr<void>(kObj + 0x300)); });
            GA2T_CHECK(sameBytes(kBuf0, block, 0x50) && R32(kBlk80 + 4) == kBuf0 + 0x50);

            // the queue quadword
            initState();
            clear(kBuf0, 0x100);
            putPacket(kData_QueueHeader_7fbac0, 1, 0x10);
            putPacket(kObj + 0x400, 0x66, 0x10);
            W32(kData_QueueFlag_7fb7c8, 5);
            Axl_QueueQuadword(gptr<void>(kObj + 0x408)); // aligned down
            GA2T_CHECK(sameBytes(kData_QueueHeader_7fbac0 + 0x10, kObj + 0x400, 0x10) && sameBytes(kBuf0, kData_QueueHeader_7fbac0, 0x20));
            GA2T_CHECK(R32(kData_QueueFlag_7fb7c8) == 0 && R32(kBlk80 + 4) == kBuf0 + 0x20);
            busyState();
            W32(kData_QueueFlag_7fb7c8, 5);
            fp::waitsForDma([&] { Axl_QueueQuadword(gptr<void>(kObj + 0x400)); });
            GA2T_CHECK(sameBytes(kBuf0, kData_QueueHeader_7fbac0, 0x20) && R32(kBlk80 + 4) == kBuf0 + 0x20 && R32(kData_QueueFlag_7fb7c8) == 0);

            // the input pair table
            const uint32_t payload = kData_QueueHeader_7fbac0 + 0x10;
            const uint32_t row = kData_InputWord_2cf7c8, column = kData_InputWord_2cf7d0;
            const int32_t table[14][4] = {{0, 0, 0, 0},        {10, 250, 550, 550},  {10, 250, 550, 550},    {10, 250, 550, 550},  {10, 10, 300, 300},
                                          {10, 10, 300, 300},  {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000},
                                          {10, 250, 550, 550}, {10, 250, 550, 550}, {10, 250, 550, 550},   {10, 250, 550, 550}};
            for (uint32_t r = 1; r < 14; ++r)
                for (uint32_t c = 0; c < 4; ++c)
                {
                    initState();
                    clear(kBuf0, 0x100);
                    putPacket(kData_QueueHeader_7fbac0, 1, 0x10);
                    clear(payload, 0x10);
                    W32(row, r);
                    W32(column, c);
                    const uint32_t flags = ((c == 1 || c == 3) ? 0x21u : 1u) | ((c == 2 || c == 3) ? 4u : 0u);
                    GA2T_CHECK(Axl_QueueInputPair() == 1);
                    GA2T_CHECK(R32(payload) == static_cast<uint32_t>(table[r][c]) && R32(payload + 4) == flags && R64(payload + 8) == 0);
                    GA2T_CHECK(sameBytes(kBuf0, kData_QueueHeader_7fbac0, 0x20) && R32(kBlk80 + 4) == kBuf0 + 0x20);
                    // the pair already queued: no submit
                    initState();
                    clear(kBuf0, 0x100);
                    GA2T_CHECK(Axl_QueueInputPair() == 1 && R32(kBuf0) == 0 && R32(kBlk80 + 4) == kBuf0);
                }
            W32(row, 0);
            GA2T_CHECK(Axl_QueueInputPair() == static_cast<int32_t>(-1));
            W32(row, 3);
            W32(column, 4);
            GA2T_CHECK(Axl_QueueInputPair() == static_cast<int32_t>(-1));
            W32(column, 0);
            W32(row, 14);
            // row 14 reads the stale stack word at sp + 0xf0 of the frame below the caller
            initState();
            clear(kBuf0, 0x100);
            W32(kStack - 0x110 + 0xf0, 77);
            GA2T_CHECK(Axl_QueueInputPair() == 1);
            GA2T_CHECK(R32(payload) == 77 && R32(payload + 4) == 1 && R32(kBlk80 + 4) == kBuf0 + 0x20);
            W32(row, 2);
            busyState();
            W32(kData_QueueHeader_7fbac0 + 0x10, 0);
            fp::waitsForDma([] { Axl_QueueInputPair(); });
            GA2T_CHECK(R32(kBuf0 + 0x10) == 10 && R32(kBuf0 + 0x14) == 1 && R32(kBlk80 + 4) == kBuf0 + 0x20);

            // a call tag
            initState();
            clear(kBuf0, 0x100);
            Axl_AddCallTag(0x00123450u);
            GA2T_CHECK(Qeq(kBuf0, (0x00123450ull << 32) | 0x50000000u, 0) && R32(kBlk80 + 4) == kBuf0 + 0x10);
            busyState();
            fp::waitsForDma([] { Axl_AddCallTag(1); });
            GA2T_CHECK(Qeq(kBuf0, (1ull << 32) | 0x50000000u, 0) && R32(kBlk80 + 4) == kBuf0 + 0x10);
            initState();
            W32(kBlk80 + 4, 0);
            {
                fp::Machine m;
                Axl_AddCallTag(1);
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_AddCallTag + 0x74u}));
                GA2T_CHECK(Qeq(0, (1ull << 32) | 0x50000000u, 0) && R32(kBlk80 + 4) == 0x10);
            }
            initState();
            W32(kBlk80 + 4, kBlk20 + 0x40);
            Axl_AddCallTag(1);
            GA2T_CHECK(Qeq(kBlk20 + 0x40, (1ull << 32) | 0x50000000u, 0) && R32(kBlk80 + 4) == kBlk20 + 0x50);

            // a call packet with data
            for (int32_t n : {0, 3})
            {
                initState();
                clear(kBuf0, 0x200);
                putPacket(kObj + 0x500, 0x77, 0x40);
                GA2T_CHECK(Axl_SubmitCallPacket(gptr<void>(kObj + 0x500), n, 0x00200000u) == n + 1);
                GA2T_CHECK(Qeq(kBuf0, (0x00200000ull << 32) | (0x50000000u | static_cast<uint32_t>(n)), 0x1100000011000000ull));
                GA2T_CHECK(sameBytes(kBuf0 + 0x10, kObj + 0x500, 0x10 * n) && R32(kBlk80 + 4) == kBuf0 + 0x10 + 0x10 * n);
                if (n == 0)
                    GA2T_CHECK(R64(kBuf0 + 0x10) == 0);
            }
            busyState();
            fp::waitsForDma([&] { Axl_SubmitCallPacket(gptr<void>(kObj + 0x500), 2, 3); });
            GA2T_CHECK(Qeq(kBuf0, (3ull << 32) | 0x50000002u, 0x1100000011000000ull) && sameBytes(kBuf0 + 0x10, kObj + 0x500, 0x20));
            GA2T_CHECK(R32(kBlk80 + 4) == kBuf0 + 0x30);
            initState();
            W32(kBlk80 + 4, kBlk20 - 0x20);
            GA2T_CHECK(Axl_SubmitCallPacket(gptr<void>(kObj + 0x500), 4, 3) == 5);
            GA2T_CHECK(sameBytes(kBlk20 - 0x10, kObj + 0x500, 0x40) && R32(kBlk80 + 4) == kBlk20 + 0x30);

            // the end of the buffer
            initState();
            clear(kBuf0, 0x100);
            W32(kBlk20 + 0x30, 1); // row 1 was sent last: no switching
            W32(kBlk20 + 0x3c, 0);
            const uint32_t status = ::ga2::cop0::status();
            Axl_FinishPacketBuffer();
            GA2T_CHECK(Qeq(kBuf0, 0x70000002ull, 0x5000000211000000ull) && Qeq(kBuf0 + 0x10, 0x1000000000008001ull, 0xe) && Qeq(kBuf0 + 0x20, 0, 0x61));
            GA2T_CHECK(R32(kBlk80) == 0 && R32(kBlk80 + 4) == 0 && static_cast<int32_t>(R32(kBlk20 + 0x30)) == -1);
            GA2T_CHECK(R32(kBlk20 + 0xc + 0x10) == 2 && R32(kBlk20 + 0x38) == 1 && R32(kBlk20 + 0x3c) == 1);
            GA2T_CHECK(::ga2::cop0::status() == status);
            // counted again: the first row word stays
            W32(kBlk20 + 0x30, 0);
            W32(kBlk80 + 4, kBuf0 + 0x30);
            Axl_FinishPacketBuffer();
            GA2T_CHECK(R32(kBlk20 + 0x38) == 1 && R32(kBlk20 + 0x3c) == 2 && R32(kBlk20 + 0xc) == 2);
            // switching (+0x30 negative) or state bit 0 set: nothing
            initState();
            W32(kBlk20 + 0x30, static_cast<uint32_t>(-1));
            const World before;
            Axl_FinishPacketBuffer();
            GA2T_CHECK(before == World());
            initState();
            W32(kBlk20, 1);
            const World before2;
            Axl_FinishPacketBuffer();
            GA2T_CHECK(before2 == World());
            initState();
            W32(kBlk80 + 4, 0);
            {
                W32(kBlk20 + 0x3c, 0);
                fp::Machine m;
                Axl_FinishPacketBuffer();
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(Qeq(0, 0x70000002ull, 0x5000000211000000ull) && Qeq(0x10, 0x1000000000008001ull, 0xe) && Qeq(0x20, 0, 0x61));
                GA2T_CHECK(R32(kBlk80 + 4) == 0 && static_cast<int32_t>(R32(kBlk20 + 0x30)) == -1 && R32(kBlk20 + 0xc) == 2 && R32(kBlk20 + 0x3c) == 1);
            }
        }

        // ---------------------------------------------------------------------------------------- uploads, texture state, copies

        // the six quadwords of the upload header at a (cnt tag, GIF tag, BITBLTBUF, TRXPOS, TRXREG, TRXDIR)
        bool uploadHeader(uint32_t a, uint64_t bitbltbuf, uint64_t trxpos, uint64_t trxreg)
        {
            return Qeq(a, 0x10000005ull, 0x5000000511000000ull) && Qeq(a + 0x10, 0x1000000000000004ull, 0xe) && Qeq(a + 0x20, bitbltbuf, 0x50) &&
                   Qeq(a + 0x30, trxpos, 0x51) && Qeq(a + 0x40, trxreg, 0x52) && Qeq(a + 0x50, 0, 0x53);
        }
        // the three quadwords of one chunk of the image data
        bool uploadChunk(uint32_t a, uint32_t qwords, bool last, uint32_t data)
        {
            return Qeq(a, 0x10000001ull, 0x5000000100000000ull) && Qeq(a + 0x10, qwords | (last ? 0x8000u : 0u) | (1ull << 59), 0) &&
                   Qeq(a + 0x20, (static_cast<uint64_t>(data) << 32) | (qwords | 0x30000000u), static_cast<uint64_t>(qwords | 0x50000000u) << 32);
        }

        void testUploads()
        {
            setup();
            const uint32_t img = kObj + 0x600;
            const uint32_t accum = kData_AccumTable_2cf940;
            auto describe = [&](uint32_t size) {
                clear(img, 0x40);
                W32(img + 8, size);
                W16(img + 0xc, 16);
                W16(img + 0xe, 4);
                W16(img + 0x10, 0x1234);
                W8(img + 0x14, 0x13);
                W8(img + 0x15, 8);
                W32(img + 0x18, 0x00e00000u);
            };
            // 4 quadwords of data
            initState();
            clear(kBuf0, 0x400);
            describe(0x40);
            Axl_AddImageUploadPacket(gptr<void>(img));
            GA2T_CHECK(uploadHeader(kBuf0, (0x1234ull << 32) | (8ull << 48) | (0x13ull << 56), 0, 16ull | (4ull << 32)));
            GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 4, true, 0x00e00000u) && R32(kBlk80 + 4) == kBuf0 + 0x90);
            GA2T_CHECK(R32(accum + 4) == 1 && R32(accum + 8) == 0x40);
            // no data: the header only
            initState();
            clear(kBuf0, 0x400);
            describe(0);
            Axl_AddImageUploadPacket(gptr<void>(img));
            GA2T_CHECK(R32(kBlk80 + 4) == kBuf0 + 0x60 && R64(kBuf0 + 0x60) == 0);
            // more than 0x7fff quadwords: two chunks, the data address advances
            initState();
            clear(kBuf0, 0x400);
            describe(0x8001u * 16u);
            Axl_AddImageUploadPacket(gptr<void>(img));
            GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 0x7fff, false, 0x00e00000u) && uploadChunk(kBuf0 + 0x90, 2, true, 0x00e00000u + 0x7fffu * 16u));
            GA2T_CHECK(R32(kBlk80 + 4) == kBuf0 + 0xc0);
            // exactly 0x7fff quadwords: one chunk with EOP
            initState();
            clear(kBuf0, 0x400);
            describe(0x7fffu * 16u);
            Axl_AddImageUploadPacket(gptr<void>(img));
            GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 0x7fff, true, 0x00e00000u) && R32(kBlk80 + 4) == kBuf0 + 0x90);
            busyState();
            describe(0x40);
            fp::waitsForDma([&] { Axl_AddImageUploadPacket(gptr<void>(img)); });
            GA2T_CHECK(uploadHeader(kBuf0, (0x1234ull << 32) | (8ull << 48) | (0x13ull << 56), 0, 16ull | (4ull << 32)));
            GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 4, true, 0x00e00000u) && R32(kBlk80 + 4) == kBuf0 + 0x90);
            initState();
            W32(kBlk80 + 4, 0);
            {
                fp::Machine m;
                Axl_AddImageUploadPacket(gptr<void>(img));
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(uploadHeader(0, (0x1234ull << 32) | (8ull << 48) | (0x13ull << 56), 0, 16ull | (4ull << 32)));
                GA2T_CHECK(uploadChunk(0x60, 4, true, 0x00e00000u) && R32(kBlk80 + 4) == 0x90);
            }
            initState();
            W32(kBlk80 + 4, kBlk20 - 0x40);
            Axl_AddImageUploadPacket(gptr<void>(img));
            GA2T_CHECK(uploadHeader(kBlk20 - 0x40, (0x1234ull << 32) | (8ull << 48) | (0x13ull << 56), 0, 16ull | (4ull << 32)));
            GA2T_CHECK(uploadChunk(kBlk20 + 0x20, 4, true, 0x00e00000u) && R32(kBlk80 + 4) == kBlk20 + 0x50);
            // a counter word that points the accumulator at the packet state
            initState();
            W32(kData_AccumCounter_2cf958, (kBlk20 + 0x10u - kData_AccumTable_2cf940) / 12u);
            {
                const uint32_t slot = accum + R32(kData_AccumCounter_2cf958) * 12u;
                const uint32_t count = R32(slot + 4), bytes = R32(slot + 8);
                clear(kBuf0, 0x100);
                Axl_AddImageUploadPacket(gptr<void>(img));
                GA2T_CHECK(R32(slot + 4) == count + 1 && R32(slot + 8) == bytes + 0x40);
                GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 4, true, 0x00e00000u) && R32(kBlk80 + 4) == kBuf0 + 0x90);
            }

            // the same from arguments: sizes by format
            struct Case { uint32_t psm, dsax, width, height, size; };
            const Case ok[] = {{0, 2, 16, 4, 256}, {1, 0, 16, 4, 192}, {2, 6, 16, 4, 128}, {3, 4, 16, 4, 64}, {4, 4, 16, 4, 32}, {5, 0, 16, 4, 0}, {0x20, 2, 6, 4, 96}};
            for (const Case &c : ok)
            {
                initState();
                clear(kBuf0, 0x400);
                clear(accum, 24);
                GA2T_CHECK(AxlTexMgrAddUploadImagePacket(0x20, 4, c.psm, c.dsax, 9, c.width, c.height, 0x00e80000u) == 1);
                GA2T_CHECK(uploadHeader(kBuf0, (0x20ull << 32) | (4ull << 48) | (static_cast<uint64_t>(c.psm) << 56),
                                        (static_cast<uint64_t>(c.dsax) << 32) | (9ull << 48), c.width | (static_cast<uint64_t>(c.height) << 32)));
                GA2T_CHECK(R32(accum + 8) == c.size);
                if (c.size != 0)
                    GA2T_CHECK(uploadChunk(kBuf0 + 0x60, c.size / 16, true, 0x00e80000u) && R32(kBlk80 + 4) == kBuf0 + 0x90);
                else
                    GA2T_CHECK(R32(kBlk80 + 4) == kBuf0 + 0x60);
            }
            // the three error reports: two printf calls, nothing written, result 0
            initState();
            {
                struct Bad { uint32_t psm, dsax, width, height; const char *text; };
                const Bad bad[] = {{0, 0, 3, 4, "E:up:W n0 3;"},       // width of format 0 odd
                                   {2, 0, 6, 4, "E:up:W n16 6;"},      // width of format 2 not a multiple of 4
                                   {3, 0, 12, 4, "E:up:W n24 12;"},    // width of format 3 not a multiple of 8
                                   {0x0a, 0, 6, 4, "E:up:W n17 6;"},   // the name's column is psm bits 3-5
                                   {0x40, 0, 3, 4, "E:up:W (null) 3;"}, // psm above 0x3f: no name
                                   {5, 0, 4, 4, "E:up:W (null) 4;"},   // formats 5..7: no name
                                   {3, 0, 8, 3, "E:up:S 24;"},         // size 24
                                   {3, 1, 8, 4, "E:up:P 1;"},          // dsax odd for format 3
                                   {4, 2, 16, 4, "E:up:P 2;"}};        // dsax not a multiple of 4 for format 4
                for (const Bad &c : bad)
                {
                    fp::Machine m;
                    fp::seedReportStrings();
                    const World seeded;
                    GA2T_CHECK(AxlTexMgrAddUploadImagePacket(0, 1, c.psm, c.dsax, 0, c.width, c.height, 0) == 0);
                    m.finish();
                    GA2T_CHECK(m.out == c.text && m.breaks.empty());
                    GA2T_CHECK(seeded == World());
                }
            }
            busyState();
            fp::waitsForDma([] { AxlTexMgrAddUploadImagePacket(0, 1, 0, 0, 0, 16, 4, 0); });
            GA2T_CHECK(uploadHeader(kBuf0, 1ull << 48, 0, 16ull | (4ull << 32)));
            GA2T_CHECK(uploadChunk(kBuf0 + 0x60, 16, true, 0) && R32(kBlk80 + 4) == kBuf0 + 0x90);
        }

        void testTextureState()
        {
            setup();
            const uint32_t tex = kObj + 0x700;
            auto texture = [&](uint64_t tex0, uint64_t tex1, uint64_t clamp, uint32_t count, uint32_t array) {
                clear(tex, 0x80);
                W64(tex, tex0);
                W64(tex + 8, tex1);
                W64(tex + 0x10, clamp);
                W32(tex + 0x30, array);
                W8(tex + 0x5b, count);
            };
            const uint64_t t0 = 0x1122334455667788ull, t1plain = 0x3a3a3a3a3a3a3a01ull & ~0x1fcull, clamp = 0x0102030405060708ull;
            // the plain packet (count 0, or MMIN < 2, or MXL = 0)
            for (uint32_t ctx = 0; ctx < 2; ++ctx)
            {
                const uint64_t cases[3][2] = {{t1plain, 0}, {(t1plain | 0x40u | 0x4u), 3}, {(t1plain | 0x100u), 5}}; // {tex1, count}
                for (const auto &cs : cases)
                {
                    initState();
                    openPacket();
                    texture(t0, cs[0], clamp, static_cast<uint32_t>(cs[1]), kObj + 0x780);
                    GA2T_CHECK(AxlTexSetTextureStateRaw(gptr<void>(tex), static_cast<int32_t>(ctx)) == 5);
                    const uint32_t p = kBuf0 + 0x10;
                    GA2T_CHECK(Qeq(p, 0x1000000000008004ull, 0xe) && Qeq(p + 0x10, 0, 0x3f) && Qeq(p + 0x20, cs[0], 0x14 + ctx) &&
                               Qeq(p + 0x30, t0, 6 + ctx) && Qeq(p + 0x40, clamp, 8 + ctx) && R32(kBlk80 + 0xc) == p + 0x50);
                }
            }
            // the mipmap packet: MMIN = 2, MXL = 1 and levels
            {
                const uint32_t array = kObj + 0x780;
                struct Level { uint32_t base, extra, width; };
                const Level levels[3] = {{0x100, 7, 8}, {0x240, 9, 4}, {0x3c0, 1, 2}};
                for (uint32_t i = 0; i < 3; ++i)
                {
                    const uint32_t t = kObj + 0x800 + 0x80 * i, d = kObj + 0xa00 + 0x40 * i;
                    clear(t, 0x40);
                    clear(d, 0x20);
                    W32(array + 4 * i, t);
                    W32(t + 0x24, d);
                    W16(t + 0x2c, levels[i].extra);
                    W16(d + 0x10, levels[i].base);
                    W8(d + 0x15, levels[i].width);
                }
                uint64_t pointer[6] = {}, width[6] = {};
                for (uint32_t i = 0; i < 3; ++i)
                {
                    pointer[i] = levels[i].base + levels[i].extra;
                    width[i] = levels[i].width;
                }
                for (uint32_t count : {3u, 6u})
                {
                    if (count == 6)
                        for (uint32_t i = 3; i < 6; ++i) // the same textures again
                        {
                            W32(array + 4 * i, R32(array + 4 * (i - 3)));
                            pointer[i] = pointer[i - 3];
                            width[i] = width[i - 3];
                        }
                    const uint64_t tex1 = t1plain | (2u << 6) | (1u << 2);
                    const uint64_t mip1 = pointer[0] | (width[0] << 14) | (pointer[1] << 20) | (width[1] << 34) | (pointer[2] << 40) | (width[2] << 54);
                    const uint64_t mip2 = pointer[3] | (width[3] << 14) | (pointer[4] << 20) | (width[4] << 34) | (pointer[5] << 40) | (width[5] << 54);
                    for (uint32_t ctx = 0; ctx < 2; ++ctx)
                    {
                        initState();
                        openPacket();
                        texture(t0, tex1, clamp, count, array);
                        GA2T_CHECK(AxlTexSetTextureStateRaw(gptr<void>(tex), static_cast<int32_t>(ctx)) == 7);
                        const uint32_t p = kBuf0 + 0x10;
                        GA2T_CHECK(Qeq(p, 0x1000000000008006ull, 0xe) && Qeq(p + 0x10, 0, 0x3f) && Qeq(p + 0x20, tex1, 0x14 + ctx) &&
                                   Qeq(p + 0x30, t0, 6 + ctx) && Qeq(p + 0x40, mip1, 0x34 + ctx) && Qeq(p + 0x50, mip2, 0x36 + ctx) &&
                                   Qeq(p + 0x60, clamp, 8 + ctx) && R32(kBlk80 + 0xc) == p + 0x70);
                        // the same packet through the modifying function with no flags
                        initState();
                        openPacket();
                        GA2T_CHECK(Axl_TexSetTextureStateModified(gptr<void>(tex), static_cast<int32_t>(ctx), 0, 0, 0, 0, 0) == 7);
                        GA2T_CHECK(Qeq(p + 0x40, mip1, 0x34 + ctx) && Qeq(p + 0x60, clamp, 8 + ctx));
                    }
                }
                // more than eight levels: the original overruns its frame
                initState();
                openPacket();
                texture(t0, t1plain | (2u << 6) | (1u << 2), clamp, 9, array);
                // nine levels overrun the frame's arrays: the ninth page base lands in the first width (more in w_fp_tests.cpp)
                for (uint32_t i = 3; i < 9; ++i)
                    W32(array + 4 * i, R32(array + 4 * (i % 3)));
                GA2T_CHECK(AxlTexSetTextureStateRaw(gptr<void>(tex), 0) == 7);
                GA2T_CHECK((R64(kBuf0 + 0x50) >> 14 & 0x3f) == ((levels[2].base + levels[2].extra) & 0x3f));
                initState();
                openPacket();
                texture(t0, t1plain | (2u << 6) | (1u << 2), clamp, 3, array);
                busyState();
                fp::waitsForDma([&] { GA2T_CHECK(AxlTexSetTextureStateRaw(gptr<void>(tex), 0) == 7); });
                GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008006ull, 0xe) && Qeq(kBuf0 + 0x30, t1plain | (2u << 6) | (1u << 2), 0x14) &&
                           Qeq(kBuf0 + 0x70, clamp, 8) && R32(kBlk80 + 0xc) == kBuf0 + 0x80);
                busyState();
                const uint64_t mipTex1 = t1plain | (2u << 6) | (1u << 2);
                texture(t0, mipTex1, clamp, 3, array);
                fp::waitsForDma([&] { GA2T_CHECK(Axl_TexSetTextureStateModified(gptr<void>(tex), 0, 0, 0, 0, 0, 0) == 7); });
                GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008006ull, 0xe) && Qeq(kBuf0 + 0x30, mipTex1, 0x14) && Qeq(kBuf0 + 0x40, t0, 6) &&
                           Qeq(kBuf0 + 0x70, clamp, 8));
                // AxlTexSetMipmapTextureStateRaw directly (the arguments, the textures array)
                initState();
                openPacket();
                GA2T_CHECK(AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>>(array), 2, 1, 0x11, 0x22, 0x33) == 7);
                const uint64_t miptbp1 = pointer[0] | (width[0] << 14) | (pointer[1] << 20) | (width[1] << 34);
                GA2T_CHECK(Qeq(kBuf0 + 0x10, 0x1000000000008006ull, 0xe) && Qeq(kBuf0 + 0x30, 0x22, 0x15) && Qeq(kBuf0 + 0x40, 0x11, 7) &&
                           Qeq(kBuf0 + 0x50, miptbp1, 0x35) && Qeq(kBuf0 + 0x60, 0, 0x37) && Qeq(kBuf0 + 0x70, 0x33, 9));
                // a count of 0 or less leaves the arrays zero
                initState();
                openPacket();
                GA2T_CHECK(AxlTexSetMipmapTextureStateRaw(gptr<gptr<void>>(array), 0, 0, 1, 2, 3) == 7);
                GA2T_CHECK(Qeq(kBuf0 + 0x50, 0, 0x34) && Qeq(kBuf0 + 0x60, 0, 0x36));
            }
            // the modifying function: flags bit by bit
            {
                const uint64_t tex1 = 0xffffffffffffffffull, tex0 = 0x0000000000000000ull;
                struct F { uint32_t flags, filter, function, cc; uint64_t clamp; };
                const F fs[] = {{1, 0, 0, 0, 0}, {1, 1, 0, 0, 0}, {1, 2, 0, 0, 0}, {1, 3, 0, 0, 0}, {1, 5, 0, 0, 0}, {2, 0, 3, 0, 0}, {2, 0, 1, 0, 0},
                                {4, 0, 0, 1, 0}, {4, 0, 0, 0, 0}, {8, 0, 0, 0, 0xabcdef}, {0xf, 1, 2, 1, 0x1234}};
                for (const F &f : fs)
                {
                    initState();
                    openPacket();
                    texture(tex0, tex1, clamp, 0, kObj + 0x780);
                    GA2T_CHECK(Axl_TexSetTextureStateModified(gptr<void>(tex), 1, f.flags, f.filter, f.function, f.cc, f.clamp) == 5);
                    uint64_t w1 = tex1, w0 = tex0, wc = clamp;
                    if (f.flags & 1)
                        w1 = (tex1 & ~0x1e0ull) | ((f.filter != 0 && f.filter != 2 && f.filter != 3 ? 1ull : 0ull) << 5) | (static_cast<uint64_t>(f.filter) << 6);
                    if (f.flags & 2)
                        w0 = (w0 & ~(0x18ull << 32)) | (static_cast<uint64_t>(f.function) << 35);
                    if (f.flags & 4)
                        w0 = f.cc ? (w0 | (1ull << 34)) : (w0 & ~(1ull << 34));
                    if (f.flags & 8)
                        wc = f.clamp;
                    GA2T_CHECK(Qeq(kBuf0 + 0x20 + 0x10, w1, 0x15) && Qeq(kBuf0 + 0x40, w0, 7) && Qeq(kBuf0 + 0x50, wc, 9));
                    // the object is not written
                    GA2T_CHECK(R64(tex) == tex0 && R64(tex + 8) == tex1 && R64(tex + 0x10) == clamp);
                }
            }
        }

        void testCopies()
        {
            setup();
            const uint32_t src = kObj + 0x900;
            putPacket(src, 0x99, 0x80);
            initState();
            openPacket();
            GA2T_CHECK(Axl_CopyToPacket(gptr<void>(src), 3).addr == kBuf0 + 0x10);
            GA2T_CHECK(sameBytes(kBuf0 + 0x10, src, 0x30) && R32(kBlk80 + 0xc) == kBuf0 + 0x40);
            // nothing open: the buffer flipped, the packet behind a tag quadword
            initState();
            clear(kBuf0, 0x100);
            GA2T_CHECK(Axl_CopyToPacket(gptr<void>(src), 2).addr == kBuf0 + 0x10);
            GA2T_CHECK(sameBytes(kBuf0 + 0x10, src, 0x20) && R32(kBlk80 + 8) == kBuf0 && R32(kBlk80 + 0xc) == kBuf0 + 0x30);
            // overflowing the packet: close, flip, new packet
            initState();
            openPacket();
            W32(kBlk80 + 0xc, kBuf0 + 0x10 + 0x10 * 0xfffe);
            const gptr<void> r = Axl_CopyToPacket(gptr<void>(src), 4);
            GA2T_CHECK(r.addr == kBuf0 + 0x10 + 0x10 * 0xfffe + 0x10 && sameBytes(r.addr, src, 0x40));
            busyState();
            fp::waitsForDma([&] { Axl_CopyToPacket(gptr<void>(src), 3); });
            GA2T_CHECK(sameBytes(kBuf0 + 0x10, src, 0x30) && R32(kBlk80 + 0xc) == kBuf0 + 0x40);
            initState();
            openPacket();
            W32(kBlk80 + 4, 0);
            W32(kBlk80 + 0xc, kBuf0 + 0x10 + 0x10 * 0xfffe);
            {
                // the close asserts, goes on and makes the cursor the buffer; the new packet starts there
                const uint32_t cursor = kBuf0 + 0x10 + 0x10 * 0xfffe;
                fp::Machine m;
                GA2T_CHECK(Axl_CopyToPacket(gptr<void>(src), 4).addr == cursor + 0x10);
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_ClosePacket + 0x94u}));
                GA2T_CHECK(Qeq(kBuf0, 0x1000fffeull, (0x5000fffeull << 32) | 0x11000000u) && R32(kBlk80 + 4) == cursor);
                GA2T_CHECK(R32(kBlk80 + 8) == cursor && R32(kBlk80 + 0xc) == cursor + 0x50 && sameBytes(cursor + 0x10, src, 0x40));
            }
            // the two float block copies
            initState();
            openPacket();
            for (uint32_t i = 0; i < 0x60; ++i)
                W8(kData_FloatBlock_2cf690 + i, 0x10 + i);
            GA2T_CHECK(Axl_CopyFloatBlock6ToPacket().addr == kBuf0 + 0x10 && sameBytes(kBuf0 + 0x10, kData_FloatBlock_2cf690, 0x60));
            GA2T_CHECK(R32(kBlk80 + 0xc) == kBuf0 + 0x70);
            initState();
            openPacket();
            for (uint32_t i = 0; i < 0x30; ++i)
                W8(kData_FloatBlock_2cf4e0 + i, 0x80 + i);
            GA2T_CHECK(Axl_CopyFloatBlock3ToPacket().addr == kBuf0 + 0x10 && sameBytes(kBuf0 + 0x10, kData_FloatBlock_2cf4e0, 0x30));
            busyState();
            fp::waitsForDma([] { GA2T_CHECK(Axl_CopyFloatBlock6ToPacket().addr == kBuf0 + 0x10); });
            GA2T_CHECK(sameBytes(kBuf0 + 0x10, kData_FloatBlock_2cf690, 0x60));
            busyState();
            fp::waitsForDma([] { GA2T_CHECK(Axl_CopyFloatBlock3ToPacket().addr == kBuf0 + 0x10); });
            GA2T_CHECK(sameBytes(kBuf0 + 0x10, kData_FloatBlock_2cf4e0, 0x30));
        }

        // ---------------------------------------------------------------------------------------- sprites and vertices

        uint64_t sxi(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }

        void testSprites()
        {
            setup();
            const uint32_t p = kBuf0 + 0x10;
            struct S { int32_t flag; float x0, y0, x1, y1, u0, v0, u1, v1, alpha; };
            const S cases[] = {{0, 1.5f, 2.5f, 10.25f, 20.75f, 0.5f, 0.25f, 64.0f, 32.0f, 0.5f},
                               {1, -1.0f, -2.0f, 100.0f, 50.0f, 0.0f, 0.0f, 256.0f, 128.0f, 1.0f},
                               {3, 3.0f, -0.5f, 7.0f, 8.0f, -4.0f, 4.0f, 3.5f, -3.5f, -1.0f}};
            for (const S &c : cases)
            {
                initState();
                openPacket();
                Common_DrawSprite(c.flag, c.x0, c.y0, c.x1, c.y1, c.u0, c.v0, c.u1, c.v1, c.alpha);
                const uint64_t t7 = 0x00ffffff00000000ull;
                const int32_t x0 = static_cast<int32_t>(c.x0 * 16.0f), y0 = static_cast<int32_t>(c.y0 * 16.0f), x1 = static_cast<int32_t>(c.x1 * 16.0f),
                              y1 = static_cast<int32_t>(c.y1 * 16.0f), u0 = static_cast<int32_t>(c.u0 * 16.0f), v0 = static_cast<int32_t>(c.v0 * 16.0f),
                              u1 = static_cast<int32_t>(c.u1 * 16.0f), v1 = static_cast<int32_t>(c.v1 * 16.0f), a = static_cast<int32_t>(c.alpha * 128.0f);
                GA2T_CHECK(Qeq(p, (1ull << 60) | 0x8006u, 0xe));
                GA2T_CHECK(Qeq(p + 0x10, c.flag == 0 ? 0x116 : 0x156, 0));
                GA2T_CHECK(Qeq(p + 0x20, (sxi(a) << 24) | 0x3f80000000808080ull, 1));
                GA2T_CHECK(Qeq(p + 0x30, sxi(u0) | (sxi(v0) << 16), 3));
                GA2T_CHECK(Qeq(p + 0x40, (sxi(x0) | (sxi(y0) << 16)) | t7, 5));
                GA2T_CHECK(Qeq(p + 0x50, sxi(u1) | (sxi(v1) << 16), 3));
                GA2T_CHECK(Qeq(p + 0x60, (sxi(x1) | (sxi(y1) << 16)) | t7, 5));
                GA2T_CHECK(R32(kBlk80 + 0xc) == p + 0x70);
            }
            busyState();
            fp::waitsForDma([] { Common_DrawSprite(0, 1, 2, 3, 4, 5, 6, 7, 8, 9); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, (1ull << 60) | 0x8006u, 0xe) && Qeq(kBuf0 + 0x20, 0x116, 0) && Qeq(kBuf0 + 0x30, (1152ull << 24) | 0x3f80000000808080ull, 1));
            GA2T_CHECK(Qeq(kBuf0 + 0x40, 80 | (96 << 16), 3) && Qeq(kBuf0 + 0x50, 16 | (32 << 16) | 0x00ffffff00000000ull, 5));
            GA2T_CHECK(Qeq(kBuf0 + 0x60, 112 | (128 << 16), 3) && Qeq(kBuf0 + 0x70, 48 | (64 << 16) | 0x00ffffff00000000ull, 5));

            // vertices: x y z color s t
            const uint32_t v = kObj + 0xb00;
            initState();
            openPacket();
            WF(v + 0x00, 1.5f); WF(v + 0x04, 2.25f); WF(v + 0x08, 7.0f); W32(v + 0x0c, 0x80402010u); WF(v + 0x10, 0.25f); WF(v + 0x14, 0.75f);
            WF(v + 0x18, -3.0f); WF(v + 0x1c, 100.5f); WF(v + 0x20, 1e10f); W32(v + 0x24, 0x01020304u); WF(v + 0x28, 1.0f); WF(v + 0x2c, -2.0f);
            Common_DrawVertices(6, gptr<void>(v), 2, 0.5f, -0.25f);
            GA2T_CHECK(Qeq(p, 6u | 0x8000u | (6ull << 47) | (0x8002ull << 45), 0xe));
            GA2T_CHECK(Qeq(p + 0x10, static_cast<uint64_t>(R32(v + 0x10)) | (static_cast<uint64_t>(R32(v + 0x14)) << 32), 2));
            GA2T_CHECK(Qeq(p + 0x20, 0x80402010ull | 0x3f80000000000000ull, 1));
            GA2T_CHECK(Qeq(p + 0x30, static_cast<uint32_t>(32) | (static_cast<uint32_t>(32) << 16), 5));
            GA2T_CHECK(Qeq(p + 0x40, static_cast<uint64_t>(R32(v + 0x28)) | (static_cast<uint64_t>(R32(v + 0x2c)) << 32), 2));
            GA2T_CHECK(Qeq(p + 0x50, 0x01020304ull | 0x3f80000000000000ull, 1));
            GA2T_CHECK(Qeq(p + 0x60, static_cast<uint32_t>(-40) | (static_cast<uint32_t>(1604) << 16), 5));
            GA2T_CHECK(R32(kBlk80 + 0xc) == p + 0x70);
            // no vertex: the header only (3 * 0 | 0x8000)
            initState();
            openPacket();
            Common_DrawVertices(1, gptr<void>(v), 0, 0, 0);
            GA2T_CHECK(Qeq(p, 0x8000u | (1ull << 47) | (0x8002ull << 45), 0xe) && R32(kBlk80 + 0xc) == p + 0x10);
            busyState();
            fp::waitsForDma([&] { Common_DrawVertices(6, gptr<void>(v), 2, 0, 0); });
            GA2T_CHECK(Qeq(kBuf0 + 0x10, 6u | 0x8000u | (6ull << 47) | (0x8002ull << 45), 0xe) && R32(kBlk80 + 0xc) == kBuf0 + 0x80);
            GA2T_CHECK(Qeq(kBuf0 + 0x40, 24u | (36u << 16), 5) && Qeq(kBuf0 + 0x70, static_cast<uint32_t>(-48) | (1608u << 16), 5));
        }

        // ---------------------------------------------------------------------------------------- the beam

        constexpr uint32_t kPk = kObj + 0xc00; // the Sce packet structure
        constexpr uint32_t kPoint = kObj + 0xd00;

        void beamSetup()
        {
            setup();
            initState();
            clear(kBuf0, 0x400);
            clear(kPk, 0x20);
            W32(kData_AxlBss - 0x370u, kData_BeamObject_2cede0); // Axl_GetObjectPtr: the object the beam functions expect
            W32(kData_BeamPacket_2cedbc, kPk);
            W32(kData_BeamActive_2cedd0, 0);
            W32(kData_BeamPointCount_2cedc4, 0);
            W32(kData_BeamSegmentCount_2cedc8, 0);
            W32(kData_BeamParamA_2cedcc, 0);
            W32(kData_BeamFlagD4_2cedd4, 0);
            W32(kData_BeamFlagD8_2cedd8, 0);
            W32(kData_BeamTagStart_2cedc0, 0);
            WF(kData_BeamStart_2cedb8, 0.0f);
            WF(kData_SubmitBlock_7f8c20 + 0x24, 0.25f);
            WF(kData_SubmitBlock_7f8c20 + 0x18, 0.5f);
        }
        void putMatrix(uint32_t a, float base, float step)
        {
            for (uint32_t i = 0; i < 16; ++i)
                WF(a + 4 * i, base + step * static_cast<float>(i));
        }

        void testBeamBeginEnd()
        {
            beamSetup();
            GA2T_CHECK(l_BeamBegin() == kBuf0 + 8);
            GA2T_CHECK(R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamPointCount_2cedc4) == 0 && R32(kData_BeamTagStart_2cedc0) == kBuf0 + 8);
            GA2T_CHECK(R32(kPk) == kBuf0 + 8 + 0x24 && R32(kPk + 4) == kBuf0 && R32(kPk + 8) == kBuf0);
            GA2T_CHECK(R32(kBuf0) == 0x10000000u && R32(kBuf0 + 4) == 0);
            GA2T_CHECK(l_BeamBegin() == 1); // already open: nothing
            GA2T_CHECK(R32(kPk) == kBuf0 + 8 + 0x24);
            // with parameters
            beamSetup();
            GA2T_CHECK(Axl_BeamBegin(7, 8, 9) == kBuf0 + 8);
            GA2T_CHECK(R32(kData_BeamParamA_2cedcc) == 7 && R32(kData_BeamFlagD4_2cedd4) == 8 && R32(kData_BeamFlagD8_2cedd8) == 9 && R32(kData_BeamSegmentCount_2cedc8) == 0);
            W32(kData_BeamSegmentCount_2cedc8, 5);
            GA2T_CHECK(Axl_BeamBegin(1, 2, 3) == 1 && R32(kData_BeamParamA_2cedcc) == 1 && R32(kData_BeamSegmentCount_2cedc8) == 0);
            // the plug-in check, a busy buffer
            beamSetup();
            W32(kData_AxlBss - 0x370u, 0);
            {
                // a differing plug-in: two printf calls and a return; only Axl_BeamBegin has stored its arguments before
                const std::string message = "Plugin is diffrent.";
                fp::Machine m;
                fp::seedReportStrings();
                const World before;
                GA2T_CHECK(l_BeamBegin() == message.size());
                GA2T_CHECK(m.out == "WARNING: l_BeamBegin: " + message && before == World());
                m.clear();
                l_BeamEnd(1);
                Axl_BeamEnd();
                GA2T_CHECK(m.out == "WARNING: l_BeamEnd: " + message + "WARNING: l_BeamEnd: " + message && before == World());
                m.clear();
                AxlBeamAddPoint(gptr<void>(kPoint), 0, 1.0f);
                GA2T_CHECK(m.out == "WARNING: AxlBeamAddPoint: " + message && before == World());
                m.clear();
                GA2T_CHECK(Axl_BeamBegin(1, 2, 3) == message.size());
                GA2T_CHECK(m.out == "WARNING: l_BeamBegin: " + message);
                m.finish();
                GA2T_CHECK(m.breaks.empty());
                GA2T_CHECK(R32(kData_BeamParamA_2cedcc) == 1 && R32(kData_BeamFlagD4_2cedd4) == 2 && R32(kData_BeamFlagD8_2cedd8) == 3);
                GA2T_CHECK(R32(kData_BeamActive_2cedd0) == 0);
            }
            beamSetup();
            busyState();
            fp::waitsForDma([] { GA2T_CHECK(l_BeamBegin() == kBuf0 + 8); });
            GA2T_CHECK(R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamTagStart_2cedc0) == kBuf0 + 8);
            beamSetup();
            busyState();
            fp::waitsForDma([] { GA2T_CHECK(Axl_BeamBegin(1, 2, 3) == kBuf0 + 8); });
            GA2T_CHECK(R32(kData_BeamParamA_2cedcc) == 1 && R32(kData_BeamFlagD4_2cedd4) == 2 && R32(kData_BeamFlagD8_2cedd8) == 3);
            beamSetup();
            busyState();
            W32(kBuf0 - 4, 0x10);
            fp::waitsForDma([] { l_BeamEnd(1); });
            GA2T_CHECK(R32(kBuf0 - 4) == 0x12);

            // no beam open: End(0) does nothing, End(1) sets bit 1 in the word before the buffer
            beamSetup();
            W32(kBuf0 - 4, 0x10);
            const World before;
            l_BeamEnd(0);
            GA2T_CHECK(before == World() && R32(kBuf0 - 4) == 0x10);
            Axl_BeamEnd();
            GA2T_CHECK(R32(kBuf0 - 4) == 0x12);

            // one point, then the end
            beamSetup();
            putMatrix(kPoint, 0.5f, 1.0f);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            GA2T_CHECK(RF(kData_BeamStart_2cedb8) == 12.0f && R32(kData_BeamPointCount_2cedc4) == 1);
            const uint32_t block = kBuf0 + 0x2c;
            GA2T_CHECK(sameBytes(block, kPoint, 0x40) && R32(block + 0x40) == 0 && RF(block + 0x44) == 0.75f && R32(block + 0x48) == 0 && R32(block + 0x4c) == 0);
            GA2T_CHECK(R32(kPk) == block + 0x50);
            Axl_BeamEnd();
            const uint32_t start = kBuf0 + 8;
            GA2T_CHECK(R32(kData_BeamActive_2cedd0) == 0 && R32(block + 0x50) == 0x14000000u); // the first beam: closing word 0x14000000
            GA2T_CHECK(R32(start) == ((1u * 5 + 2) << 16 | 0x6c008000u) && R32(start + 4) == (1u << 1 | 0x8000u) && R32(start + 8) == 0x302e4000u);
            GA2T_CHECK(R32(start + 0xc) == 3 && R32(start + 0x10) == 1);
            GA2T_CHECK(R32(start + 0x14) == (1u | 0x8000u) && R32(start + 0x18) == 0x60254000u && R32(start + 0x1c) == 0x00fff41fu && R32(start + 0x20) == 0);
            GA2T_CHECK(R32(kBuf0) == 0x10000000u + 7 && R32(kBlk80 + 4) == block + 0x54 && R32(kData_BeamSegmentCount_2cedc8) == 1);
            // the second beam of the frame: the segment word is not 0 now (closing word 0x17000000, no first-beam flag), flag word 1
            beamSetup();
            W32(kData_BeamSegmentCount_2cedc8, 1);
            W32(kData_BeamFlagD8_2cedd8, 1);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            l_BeamEnd(0);
            GA2T_CHECK(R32(block + 0x50) == 0x17000000u && R32(start + 0xc) == 0 && R32(start + 0x14) == 0x8000u && R32(start + 0x18) == 0 && R32(start + 0x1c) == 0);
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 2);
            // a beam without points: End writes the header words but does not flip or count
            beamSetup();
            l_BeamBegin();
            const uint32_t base0 = R32(kBlk80 + 4);
            l_BeamEnd(1);
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 0 && R32(kBlk80 + 4) == base0 && R32(kData_BeamActive_2cedd0) == 0);
            // End waits for a busy buffer with points (the flip); its header stores may reach the packet state
            beamSetup();
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            busyState();
            fp::waitsForDma([] { Axl_BeamEnd(); }, true);
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 1 && R32(kData_BeamActive_2cedd0) == 0 && R32(kBlk80 + 4) == kBuf0 + 0x2c + 0x54);
            beamSetup();
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            W32(kData_BeamTagStart_2cedc0, kBlk20 - 0x10);
            Axl_BeamEnd();
            GA2T_CHECK(R32(kBlk20) == 1 && R32(kBlk20 + 4) == 0x8001 && R32(kBlk20 + 8) == 0x60254000u && R32(kBlk20 + 0xc) == 0x00fff41fu);
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 1 && R32(kBlk80 + 4) == kBuf0 + 0x2c + 0x54);
            beamSetup();
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            W32(kBlk80 + 4, 0);
            {
                fp::Machine m;
                Axl_BeamEnd();
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(R32(kBlk80 + 4) == 0x2c + 0x54 && R32(kData_BeamSegmentCount_2cedc8) == 1);
            }
        }

        void testBeamPoints()
        {
            const uint32_t block0 = kBuf0 + 0x2c;
            // mode 1: blended with the previous point
            beamSetup();
            putMatrix(kPoint, 1.0f, 1.0f); // previous point: position (13, 14, 15)
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            const uint32_t p1 = kObj + 0xe00;
            putMatrix(p1, 0.0f, 2.0f); // position (24, 26, 28, 30)
            float prev[16], cur[16];
            for (int i = 0; i < 16; ++i)
            {
                prev[i] = RF(kPoint + 4 * i);
                cur[i] = RF(p1 + 4 * i);
            }
            const float t = 13.5f;
            AxlBeamAddPoint(gptr<void>(p1), 1, t);
            // the model
            const float q = ::ga2::vu0::sqrt(11.0f * 11.0f + 12.0f * 12.0f + 13.0f * 13.0f);
            const float f6 = 0.25f + 0.25f;
            GA2T_CHECK(f6 < q);
            const float r = ::ga2::fdivS(f6, q);
            const float B = r, A = Libgcc_truncdfsf2(Libgcc_subdf3(0x3ff0000000000000ull, Libgcc_extendsfdf2(r)));
            for (int i = 0; i < 16; ++i)
                GA2T_CHECK(RF(block0 + 0x50 + 4 * i) == prev[i] * A + cur[i] * B);
            const float W = 0.75f * A + (t - 12.0f) * B;
            GA2T_CHECK(R32(block0 + 0x50 + 0x40) == 0 && RF(block0 + 0x50 + 0x44) == W && R32(block0 + 0x50 + 0x48) == 0 && R32(block0 + 0x50 + 0x4c) == 0);
            GA2T_CHECK(sameBytes(block0 + 0xa0, p1, 0x40) && RF(block0 + 0xa0 + 0x44) == t - 12.0f && R32(kPk) == block0 + 0xf0);
            GA2T_CHECK(R32(kData_BeamPointCount_2cedc4) == 3);
            GA2T_CHECK(::ga2::vu0::q() == q && ::ga2::vu0::lane<0>(::ga2::vu0::reg(5)) == 11.0f * 11.0f + 12.0f * 12.0f + 13.0f * 13.0f);
            GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(4)) == 13.0f && ::ga2::vu0::lane<3>(::ga2::vu0::reg(4)) == 16.0f);
            // points that are close together are only appended
            beamSetup();
            putMatrix(kPoint, 1.0f, 1.0f);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            putMatrix(p1, 1.0f, 1.0f);
            AxlBeamAddPoint(gptr<void>(p1), 1, 13.0f);
            GA2T_CHECK(R32(kData_BeamPointCount_2cedc4) == 2 && R32(kPk) == block0 + 0xa0 && sameBytes(block0 + 0x50, p1, 0x40));
            // the last parameter's mode with the velocity: the point moves on, the matrix is not blended (A = 1, B = 0)
            beamSetup();
            W32(kData_BeamParamA_2cedcc, 3);
            W32(kData_BeamFlagD4_2cedd4, 0);
            putMatrix(kPoint, 1.0f, 1.0f);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            putMatrix(p1, 0.0f, 2.0f);
            for (int i = 0; i < 16; ++i)
                cur[i] = RF(p1 + 4 * i);
            AxlBeamAddPoint(gptr<void>(p1), 2, t);
            float moved[16];
            for (int i = 0; i < 16; ++i)
                moved[i] = cur[i];
            for (int i = 0; i < 4; ++i)
                moved[12 + i] = cur[12 + i] + cur[8 + i] * 0.25f;
            for (int i = 0; i < 16; ++i)
                GA2T_CHECK(RF(p1 + 4 * i) == moved[i]);
            // the previous position row of the blended matrix is this point's old position: (24, 26, 28, 30) * 1 + moved * 0
            float expect[16];
            for (int i = 0; i < 16; ++i)
                expect[i] = (i >= 12 ? cur[i] : prev[i]) * 1.0f + moved[i] * 0.0f;
            for (int i = 0; i < 16; ++i)
                GA2T_CHECK(RF(block0 + 0x50 + 4 * i) == expect[i]);
            GA2T_CHECK(RF(block0 + 0x50 + 0x44) == (t - 12.0f) * 1.0f + (t + 0.5f) * 0.0f);
            GA2T_CHECK(R32(kData_BeamPointCount_2cedc4) == 3);
            // the same with the velocity flag set: no motion, the blend with the weights from the distance
            beamSetup();
            W32(kData_BeamParamA_2cedcc, 3);
            W32(kData_BeamFlagD4_2cedd4, 1);
            putMatrix(kPoint, 1.0f, 1.0f);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            putMatrix(p1, 0.0f, 2.0f);
            AxlBeamAddPoint(gptr<void>(p1), 2, t);
            const float r2 = ::ga2::fdivS(0.25f, q);
            const float A2 = r2, B2 = Libgcc_truncdfsf2(Libgcc_subdf3(0x3ff0000000000000ull, Libgcc_extendsfdf2(r2)));
            for (int i = 0; i < 16; ++i)
                GA2T_CHECK(RF(block0 + 0x50 + 4 * i) == prev[i] * A2 + cur[i] * B2);
            // another mode: just appended
            beamSetup();
            putMatrix(kPoint, 1.0f, 1.0f);
            AxlBeamAddPoint(gptr<void>(kPoint), 4, 0.5f); // neither 0, 1 nor the last parameter's: appended (no start recorded)
            GA2T_CHECK(R32(kData_BeamPointCount_2cedc4) == 1 && sameBytes(block0, kPoint, 0x40) && RF(block0 + 0x44) == 0.5f);

            // a full strip: the beam is closed and opened again with the point
            beamSetup();
            putMatrix(kPoint, 1.0f, 1.0f);
            putMatrix(p1, 3.0f, 0.5f);
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            W32(kData_BeamPointCount_2cedc4, 0x18);
            W32(kData_BeamFlagD8_2cedd8, 1);
            AxlBeamAddPoint(gptr<void>(p1), 5, 12.9f);
            const uint32_t start = kBuf0 + 8;
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 1 && R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamPointCount_2cedc4) == 1);
            GA2T_CHECK(R32(start) == (((0x19u * 5 + 2) << 16) | 0x6c008000u) && R32(start + 4) == ((0x19u << 1) | 0x8000u) && R32(start + 0xc) == 1 &&
                       R32(start + 0x10) == 0x19 && R32(start + 0x14) == 0x8000u);
            const uint32_t endOfFirst = block0 + 0x50 + 0x50; // two blocks (the real one and the appended one)
            GA2T_CHECK(R32(kBuf0) == 0x10000000u + ((endOfFirst + 4 - kBuf0) >> 4) - 1 && R32(kBlk80 + 4) == R32(kPk + 4));
            GA2T_CHECK(R32(kPk + 4) == kBuf0 + ((endOfFirst + 4 + 15u) & ~15u) - kBuf0);
            GA2T_CHECK(RF(kData_BeamStart_2cedb8) == 12.0f && sameBytes(R32(kData_BeamTagStart_2cedc0) + 0x24, p1, 0x40));
            // a full strip with a busy buffer waits; with a beam about to be opened and no buffer the closing flip asserts
            beamSetup();
            AxlBeamAddPoint(gptr<void>(kPoint), 0, 12.75f);
            W32(kData_BeamPointCount_2cedc4, 0x18);
            busyState();
            fp::waitsForDma([&] { AxlBeamAddPoint(gptr<void>(p1), 5, 12.9f); }, true);
            GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 1 && R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamPointCount_2cedc4) == 1);
            beamSetup();
            W32(kBlk80 + 4, 0);
            {
                // the beam opens on address 0, the strip is over its time span at once: closed (assert) and opened again
                fp::Machine m;
                AxlBeamAddPoint(gptr<void>(kPoint), 5, 30.0f);
                m.finish();
                GA2T_CHECK(m.out == fp::packetAssertText());
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u}));
                GA2T_CHECK(R32(kData_BeamSegmentCount_2cedc8) == 1 && R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamPointCount_2cedc4) == 1);
                GA2T_CHECK(RF(kData_BeamStart_2cedb8) == 30.0f);
            }
            // opening the beam with a busy buffer
            beamSetup();
            busyState();
            fp::waitsForDma([&] { AxlBeamAddPoint(gptr<void>(kPoint), 0, 1.0f); });
            GA2T_CHECK(R32(kData_BeamActive_2cedd0) == 1 && R32(kData_BeamPointCount_2cedc4) == 1 && sameBytes(kBuf0 + 0x2c, kPoint, 0x40));
        }

    } // namespace

    int runN6P()
    {
        installArena();
        const int before = counters().failures;
        testFlipResult();
        testGsRegisters();
        testRegisterLists();
        testSubmit();
        testUploads();
        testTextureState();
        testCopies();
        testSprites();
        testBeamBeginEnd();
        testBeamPoints();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
