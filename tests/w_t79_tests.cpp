// Art-free tests of the wave t79 natives (compiled once per disc): the ring record unlink (C04880) and retagging move
// (C04920), the row vector copy (C04896), the frame counter that signals a semaphore (C04839), the state buffer size
// (C04657), the input flag resolver and the plg block / packet builders (C04945, C04946, C04990, C04963, C04987) and the
// slot run search (C04667). Per-disc data addresses are written out below from the lui/addiu pairs of each disc's
// listing and checked against the generated header. Expected values come from models written here (bit arithmetic in
// 64 bit integers, a transliteration of the Ghidra reading for the slot search, byte images of the touched regions); the
// two packet loops are compared with the same sequence of verified callee calls on a second packet.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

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
        constexpr uint32_t kStack = 0x01c00000u;
        constexpr uint32_t kBuf = 0x00c00000u;

        // addresses as the listings of each disc compute them
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eCounter = 0x7fe0b8u, eSnap = 0x7fe0c0u, eSema = 0x2cf77cu, eFlag = 0x2cf770u, eThr = 0x2cf774u;
        constexpr uint32_t eP0d0 = 0x7fe0d0u, eP1f0 = 0x7fe1f0u, eMode5 = 0x2cf7c8u, eMode848 = 0x2cf848u, eMode8c8 = 0x2cf8c8u;
        constexpr uint32_t eTable = 0x7f96e8u, eSel = 0x7f8df0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eCounter = 0x51bbf8u, eSnap = 0x51bc00u, eSema = 0x2ebd7cu, eFlag = 0x2ebd70u, eThr = 0x2ebd74u;
        constexpr uint32_t eP0d0 = 0x51bc10u, eP1f0 = 0x51bd30u, eMode5 = 0x2ebdc8u, eMode848 = 0x2ebe48u, eMode8c8 = 0x2ebec8u;
        constexpr uint32_t eTable = 0x517228u, eSel = 0x516930u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eCounter = 0x7ffd38u, eSnap = 0x7ffd40u, eSema = 0x2d127cu, eFlag = 0x2d1270u, eThr = 0x2d1274u;
        constexpr uint32_t eP0d0 = 0x7ffd50u, eP1f0 = 0x7ffe70u, eMode5 = 0x2d12c8u, eMode848 = 0x2d1348u, eMode8c8 = 0x2d13c8u;
        constexpr uint32_t eTable = 0x7fb368u, eSel = 0x7faa70u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eCounter = 0x52a478u, eSnap = 0x52a480u, eSema = 0x2f9e7cu, eFlag = 0x2f9e70u, eThr = 0x2f9e74u;
        constexpr uint32_t eP0d0 = 0x52a490u, eP1f0 = 0x52a5b0u, eMode5 = 0x2f9ec8u, eMode848 = 0x2f9f48u, eMode8c8 = 0x2f9fc8u;
        constexpr uint32_t eTable = 0x525aa8u, eSel = 0x5251b0u;
#else
        constexpr uint32_t eCounter = 0x51d078u, eSnap = 0x51d080u, eSema = 0x2ece3cu, eFlag = 0x2ece30u, eThr = 0x2ece34u;
        constexpr uint32_t eP0d0 = 0x51d090u, eP1f0 = 0x51d1b0u, eMode5 = 0x2ece88u, eMode848 = 0x2ecf08u, eMode8c8 = 0x2ecf88u;
        constexpr uint32_t eTable = 0x5186a8u, eSel = 0x517db0u;
#endif
        static_assert(kData_Counter_7fe0b8 == eCounter && kData_Word_7fe0c0 == eSnap && kData_Word_2cf77c == eSema, "data header");
        static_assert(kData_Word_2cf770 == eFlag && kData_Word_2cf774 == eThr && kData_Obj_7fe0d0 == eP0d0, "data header");
        static_assert(kData_Prefix_7fe1f0 == eP1f0 && kData_InputWord_2cf7c8 == eMode5, "data header");
        static_assert(kData_Word_2cf848 == eMode848 && kData_Word_2cf8c8 == eMode8c8 && kData_Obj_7f96e8 == eTable, "data header");

        uint8_t R8(uint32_t a) { return *mem(a); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        bool same(uint32_t a, const std::vector<uint8_t> &e)
        {
            return std::memcmp(mem(a), e.data(), e.size()) == 0;
        }
        std::vector<uint8_t> grab(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return c;
        }

        // ------------------------------------------------------------------------------------------------ C04880
        void testUnlink()
        {
            const uint32_t owner = kBuf, link = kBuf + 0x100u, prev = kBuf + 0x200u, next = kBuf + 0x300u;
            // general case: prev word 0 takes next, next word 4 takes prev, the count drops by one
            W32(link + 0x10u, next);
            W32(link + 0x14u, prev);
            W32(owner + 0x58u, 5u);
            Axl_UnlinkRingRecord_C04880(gptr<void>(owner), gptr<void>(link));
            GA2T_CHECK(R32(prev) == next && R32(next + 4u) == prev && R32(owner + 0x58u) == 4u);
            GA2T_CHECK(R32(prev + 4u) == 0u && R32(next) == 0u && R32(link + 0x10u) == next && R32(link + 0x14u) == prev);
            // the count wraps and a single record ring (prev == next) gets both stores
            W32(link + 0x10u, next);
            W32(link + 0x14u, next);
            W32(owner + 0x58u, 0u);
            Axl_UnlinkRingRecord_C04880(gptr<void>(owner), gptr<void>(link));
            GA2T_CHECK(R32(next) == next && R32(next + 4u) == next && R32(owner + 0x58u) == 0xffffffffu);
            // the previous pointer is the link's own +0x14 word: the first store changes it, the second load sees that
            const uint32_t n2 = kBuf + 0x400u;
            W32(link + 0x10u, n2);
            W32(link + 0x14u, link + 0x14u);
            W32(n2 + 4u, 0u);
            W32(owner + 0x58u, 9u);
            Axl_UnlinkRingRecord_C04880(gptr<void>(owner), gptr<void>(link));
            GA2T_CHECK(R32(link + 0x14u) == n2); // [link+0x14] = next
            GA2T_CHECK(R32(n2 + 4u) == n2);      // second store: [next + 4] = reloaded previous = next
            GA2T_CHECK(R32(owner + 0x58u) == 8u);
        }

        // ------------------------------------------------------------------------------------------------ C04920
        uint32_t modelTag(uint32_t word, uint32_t sh)
        {
            const uint32_t s = sh & 31u;
            const uint32_t neg = static_cast<uint32_t>(-static_cast<int32_t>(sh)) & 31u;
            const uint64_t lowMask = (uint64_t{1} << s) - 1u;
            const uint64_t topMask = (uint64_t{1} << neg) - 1u;
            const uint64_t field = word >> s;
            const uint64_t nxt = (field == topMask) ? 1u : field + 1u;
            return static_cast<uint32_t>((nxt << s) | (word & lowMask));
        }

        void testRetag()
        {
            const uint32_t pool = kBuf + 0x1000u, tagOut = kBuf + 0x2000u;
            const uint32_t r1 = kBuf + 0x3000u, r2 = kBuf + 0x3100u;
            const uint32_t s1 = pool + 0x1cu, s2 = pool + 0x24u;
            // empty ring: returns 0, writes nothing
            W32(s1, s1);
            W32(pool + 0x4u, 7u);
            const auto before = grab(kBuf, 0x4000);
            GA2T_CHECK(Axl_TakeRingRecordRetag_C04920(gptr<void>(pool), gptr<uint32_t>(tagOut)).addr == 0u);
            GA2T_CHECK(same(kBuf, before));

            struct Case { uint32_t sh, word; };
            const Case cases[] = {{8, 0x00000123u}, {8, 0xffffff12u}, {8, 0xfffffe12u}, {4, 0x0000fff5u}, {0, 0u}, {0, 5u},
                                  {12, 0xfffff000u}, {31, 0x80000001u}, {31, 0x00000001u}, {32, 0x0u}, {33, 0x12345678u},
                                  {16, 0x0000ffffu}, {16, 0xffff0000u}};
            for (const Case &c : cases)
            {
                for (uint32_t i = 0; i < 0x4000u; ++i)
                    *mem(kBuf + i) = 0;
                // ring one: head s1 -> r1 -> r2 -> head; ring two (head s2) is empty with its tail word pointing at the head
                W32(s1, r1);
                W32(s1 + 4u, r2);
                W32(r1, r2);
                W32(r1 + 4u, s1);
                W32(r2, s1);
                W32(r2 + 4u, r1);
                W32(r1 + 8u, c.word);
                W32(s2, s2);
                W32(pool + 0x28u, s2);
                W32(pool + 0x4u, 3u);
                W32(pool + 0x10u, 0x40u);
                W32(pool + 0x18u, c.sh);
                const gptr<void> got = Axl_TakeRingRecordRetag_C04920(gptr<void>(pool), gptr<uint32_t>(tagOut));
                const uint32_t tag = modelTag(c.word, c.sh);
                GA2T_CHECK(got.addr == r1 + 0x40u);
                GA2T_CHECK(R32(s1) == r2 && R32(r2 + 4u) == s1); // unlinked from ring one
                GA2T_CHECK(R32(r1 + 4u) == s2 && R32(r1) == s2); // old tail (the head) was s2: r1's previous is s2, next is s2
                GA2T_CHECK(R32(s2) == r1 && R32(pool + 0x28u) == r1); // head's next and the tail pointer
                GA2T_CHECK(R32(pool + 0x4u) == 4u);
                GA2T_CHECK(R32(r1 + 8u) == tag && R32(tagOut) == tag);
                GA2T_CHECK(R32(pool + 0x18u) == c.sh && R32(pool + 0x10u) == 0x40u);
            }
            // a second record appended behind the first: its previous is the old tail record
            for (uint32_t i = 0; i < 0x4000u; ++i)
                *mem(kBuf + i) = 0;
            W32(s1, r1);
            W32(s1 + 4u, r2);
            W32(r1, r2);
            W32(r1 + 4u, s1);
            W32(r2, s1);
            W32(r2 + 4u, r1);
            W32(s2, s2);
            W32(pool + 0x28u, s2);
            W32(pool + 0x18u, 8u);
            W32(r2 + 8u, 0x41u);
            (void)Axl_TakeRingRecordRetag_C04920(gptr<void>(pool), gptr<uint32_t>(tagOut));
            (void)Axl_TakeRingRecordRetag_C04920(gptr<void>(pool), gptr<uint32_t>(tagOut));
            GA2T_CHECK(R32(s1) == s1 && R32(s1 + 4u) == s1 && R32(pool + 0x4u) == 2u);
            GA2T_CHECK(R32(r2 + 4u) == r1 && R32(r1) == r2 && R32(r2) == s2 && R32(pool + 0x28u) == r2 && R32(s2) == r1);
            GA2T_CHECK(R32(r1 + 8u) == 0x100u && R32(r2 + 8u) == 0x141u && R32(tagOut) == 0x141u);
        }

        // ------------------------------------------------------------------------------------------------ C04896
        void testRows()
        {
            R5900Context &cpu = begin();
            (void)cpu;
            Rng rng(79);
            const uint32_t dstObj = kBuf, srcObj = kBuf + 0x100u, dstRows = kBuf + 0x1000u, srcRows = kBuf + 0x2000u;
            for (uint32_t rows : {0u, 1u, 2u, 5u})
            {
                for (uint32_t i = 0; i < 0x3000u; ++i)
                    *mem(kBuf + i) = static_cast<uint8_t>(rng.next());
                W32(dstObj + 0x14u, dstRows);
                W32(srcObj + 0x14u, srcRows);
                // the count is the halfword at +8: garbage in the upper halfword must not matter
                W32(srcObj + 8u, 0xabcd0000u | rows);
                std::vector<uint8_t> expect = grab(dstRows, 0x400);
                for (uint32_t r = 0; r < rows; ++r)
                    for (uint32_t v : {0x10u, 0x20u, 0x30u, 0x40u})
                        std::memcpy(&expect[r * 0x50u + v], mem(srcRows + r * 0x50u + v), 16);
                const auto srcBefore = grab(srcRows, 0x400);
                const auto objBefore = grab(srcObj, 0x20);
                Axl_CopyRowVectors_C04896(gptr<void>(dstObj), gptr<void>(srcObj));
                GA2T_CHECK(same(dstRows, expect));
                GA2T_CHECK(same(srcRows, srcBefore) && same(srcObj, objBefore));
            }
        }

        // ------------------------------------------------------------------------------------------------ C04657
        uint32_t modelBuffer(uint32_t fmt, uint32_t w, uint32_t h)
        {
            if (fmt != 2u && fmt != 10u && fmt >= 2u)
                return 0u;
            const uint64_t bpp = (fmt == 2u || fmt == 10u) ? 2u : 3u;
            const uint64_t M = 0xffffffffull;
            const uint64_t bytes = (static_cast<uint64_t>(w) * h * bpp) & M;
            const uint64_t a = ((bytes + 0x3f) & M) >> 6;
            const uint64_t groups = ((static_cast<uint64_t>(w) * 3u + 3u) & M) >> 2;
            const uint64_t b = ((((groups * h) & M) * 4u + 0x75u) & M) >> 6;
            return static_cast<uint32_t>(((a + b) & M) << 6);
        }

        void testBufferBytes()
        {
            const uint32_t state = Axl_GetStateMember().addr;
            Rng rng(5);
            for (uint32_t i = 0; i < 400; ++i)
            {
                const uint32_t fmts[] = {0, 1, 2, 10, 3, 4, 9, 11, 0x12, 0x80000002u, 0xffffffffu, 0x7fffffffu};
                const uint32_t f0 = fmts[rng.below(12)], f1 = fmts[rng.below(12)];
                const uint32_t w0 = (i % 10 == 9) ? rng.next() : rng.below(4097), h0 = (i % 10 == 9) ? rng.next() : rng.below(4097);
                const uint32_t w1 = rng.below(1025), h1 = rng.below(1025);
                W32(state + 0x4u, f0);
                W32(state + 0x8u, w0);
                W32(state + 0xcu, h0);
                W32(state + 0x14u, f1);
                W32(state + 0x18u, w1);
                W32(state + 0x1cu, h1);
                GA2T_CHECK(static_cast<uint32_t>(Axl_GetStateBufferBytes_C04657(0u)) == modelBuffer(f0, w0, h0));
                GA2T_CHECK(static_cast<uint32_t>(Axl_GetStateBufferBytes_C04657(1u)) == modelBuffer(f1, w1, h1));
                GA2T_CHECK(static_cast<uint32_t>(Axl_GetStateBufferBytes_C04657(0x100000000ull)) == modelBuffer(f1, w1, h1));
                GA2T_CHECK(static_cast<uint32_t>(Axl_GetStateBufferBytes_C04657(0x8000000000000000ull)) == modelBuffer(f1, w1, h1));
            }
            // worked values: 640 x 224 at 2 bytes per pixel: 286720 bytes -> 4480 blocks; clut part (3*640+3)>>2 = 480,
            // 480*224*4 + 0x75 = 430197 -> 6721; (4480 + 6721) * 64
            W32(state + 0x4u, 2u);
            W32(state + 0x8u, 640u);
            W32(state + 0xcu, 224u);
            GA2T_CHECK(Axl_GetStateBufferBytes_C04657(0u) == (4480 + 6721) * 64);
            W32(state + 0x4u, 3u);
            GA2T_CHECK(Axl_GetStateBufferBytes_C04657(0u) == 0);
        }

        void runSmall()
        {
            installArena();
            testUnlink();
            testRetag();
            testRows();
            testBufferBytes();
        }
    } // namespace

    int runW79Small()
    {
        const int before = counters().failures;
        runSmall();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW79Small);
} // namespace tests
GA2_END_DISC_NS
