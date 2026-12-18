// Art-free tests of the wave t79 plg natives (compiled once per disc): the input flag resolver (C04945), the two block
// builders (C04946, C04990) and the two packet loops (C04963, C04987). The flag resolver is compared with a model written
// from the Ghidra reading (a different structure than the listing transcription) on random flags and selector words; the
// block builders against a byte image; the packet loops against the same sequence of verified callee calls on a second
// packet (Sce_Packet_* and the t50 vertex writers) plus hand-computed packets for the cases that call no writer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "ga2/ee.h"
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

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eSel = 0x7f8df0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eSel = 0x516930u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eSel = 0x7faa70u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eSel = 0x5251b0u;
#else
        constexpr uint32_t eSel = 0x517db0u;
#endif
        // the words Axl_CopySelectedWord_C04624 gives for selectors 3, 6, 7, 8 and 0xb
        constexpr uint32_t sel3 = eSel + 0x110u, sel6 = eSel + 0x11cu, sel7 = eSel + 0x120u, sel8 = eSel + 0x124u, sel11 = eSel + 0x130u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        std::vector<uint8_t> grab(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return c;
        }

        // ---------------------------------------------------------------------------------------------- C04945
        // the Ghidra reading: three nested ifs on the original flags
        uint64_t modelFlags(uint64_t flags, uint32_t w6, uint32_t w7, uint32_t w8, uint32_t w11)
        {
            uint64_t r = flags;
            if ((flags & 1u) == 0u)
            {
                const uint64_t base = flags & 0xfffffffffffffffcull;
                r = base | 1u;
                if (w6 == 1u)
                {
                    r = base | 2u;
                    if (w7 == 1u)
                        r = base | 6u;
                }
            }
            uint64_t r2 = r;
            if ((flags & 0x800u) != 0u)
            {
                r2 = r & 0xfffffffffffff7ffull;
                if (w8 == 1u)
                    r2 |= 0x800u;
            }
            uint64_t r3 = r2;
            if ((flags & 0x100u) != 0u)
            {
                r3 = r2 & 0xfffffffffffffeffull;
                if (w11 == 1u)
                    r3 |= 0x100u;
            }
            return r3;
        }

        void testFlags()
        {
            Rng rng(45);
            const uint32_t out = kBuf + 0x100u, code = kBuf + 0x200u;
            const uint32_t words[] = {0u, 1u, 2u, 0xffffffffu, 0x100000001u & 0xffffffffu, 3u};
            for (uint32_t i = 0; i < 600; ++i)
            {
                begin();
                const uint64_t flags = (rng.below(4) == 0 ? static_cast<uint64_t>(rng.next()) << 32 : 0u) | rng.next();
                const uint32_t w6 = words[rng.below(6)], w7 = words[rng.below(6)], w8 = words[rng.below(6)], w11 = words[rng.below(6)];
                W32(sel6, w6);
                W32(sel7, w7);
                W32(sel8, w8);
                W32(sel11, w11);
                W32(out, 0xdeadbeefu);
                W32(code, 0xdeadbeefu);
                const uint64_t expect = modelFlags(flags, w6, w7, w8, w11);
                const uint32_t guard = R32(out + 4u);
                const bool withCode = (i % 3) != 0;
                const uint64_t codeArg = !withCode ? 0u : (i % 3 == 1 ? code : (0x5a5a5a5a00000000ull | code));
                const int32_t r = Axl_ResolveInputFlags_C04945(gptr<void>(out), flags, codeArg);
                GA2T_CHECK(r == 1);
                GA2T_CHECK(R32(out) == static_cast<uint32_t>(expect) && R32(out + 4u) == guard);
                GA2T_CHECK(R32(code) == (withCode ? Axl_MapInputCodeToIndex(static_cast<uint32_t>(expect)) : 0xdeadbeefu));
                GA2T_CHECK(R32(sel6) == w6 && R32(sel7) == w7 && R32(sel8) == w8 && R32(sel11) == w11);
            }
            // hand values: bit 0 clear, selector 6 and 7 words both 1 -> low bits 6; only 6 -> 2; neither -> 1
            begin();
            W32(sel6, 1u); W32(sel7, 1u); W32(sel8, 0u); W32(sel11, 0u);
            (void)Axl_ResolveInputFlags_C04945(gptr<void>(out), 0xf0u, 0u);
            GA2T_CHECK(R32(out) == 0xf6u);
            W32(sel7, 5u);
            (void)Axl_ResolveInputFlags_C04945(gptr<void>(out), 0xf0u, 0u);
            GA2T_CHECK(R32(out) == 0xf2u);
            W32(sel6, 9u);
            (void)Axl_ResolveInputFlags_C04945(gptr<void>(out), 0xffffffffffff0002ull, 0u);
            GA2T_CHECK(R32(out) == 0xffff0001u);
            // bit 0 set: the low bits stay, bit 11 and bit 8 are kept only for the selector words equal to 1
            W32(sel8, 1u); W32(sel11, 2u);
            (void)Axl_ResolveInputFlags_C04945(gptr<void>(out), 0x903u, 0u);
            GA2T_CHECK(R32(out) == 0x803u);
            // a whole-register codeOut with a zero low half stores the code at guest address 0
            begin();
            W32(0u, 0x11111111u);
            (void)Axl_ResolveInputFlags_C04945(gptr<void>(out), 0x401u, 0x100000000ull);
            GA2T_CHECK(R32(0u) == Axl_MapInputCodeToIndex(0x401u));
        }

        // ---------------------------------------------------------------------------------------------- C04946 / C04990
        void testBlocks()
        {
            Rng rng(46);
            const uint32_t out = kBuf + 0x1000u, src = kBuf + 0x2000u;
            const uint32_t selWords[] = {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu, 0x80000001u};
            const uint32_t modes[] = {5u, 4u, 6u, 0u, 0xffffffffu, 0x100000005ull & 0xffffffffu};
            for (const uint32_t oddOut : {0u, 3u})
                for (const uint32_t oddSrc : {0u, 5u})
                    for (uint32_t w : selWords)
                        for (uint32_t mode : modes)
                        {
                            for (const bool skin : {false, true})
                            {
                                begin();
                                const uint32_t o = out + oddOut, s = src + oddSrc;
                                const uint32_t prefixAddr = skin ? kData_Prefix_7fe1f0 : kData_Obj_7fe0d0;
                                for (uint32_t i = 0; i < 16; ++i)
                                    *mem(prefixAddr + i) = static_cast<uint8_t>(0xa0 + i);
                                for (uint32_t i = 0; i < 0x30; ++i)
                                    *mem(s + i) = static_cast<uint8_t>(rng.next());
                                W32(s + 0x04u, 0xffffffffu); // lands at +0x14
                                W32(s + 0x24u, 0u);          // lands at +0x34
                                W32(sel3, w);
                                W32(kData_InputWord_2cf7c8, mode);
                                for (uint32_t i = 0; i < 0x60; ++i)
                                    *mem(o - 0x10u + i) = 0xcc;
                                const int32_t r = skin ? Axl_BuildSkinBlock_C04990(gptr<void>(o), gptr<void>(s))
                                                       : Axl_BuildMultitexBlockShort_C04946(gptr<void>(o), gptr<void>(s));
                                std::vector<uint8_t> expect(0x40);
                                for (uint32_t i = 0; i < 16; ++i)
                                    expect[i] = static_cast<uint8_t>(0xa0 + i);
                                for (uint32_t i = 0; i < 0x30; ++i)
                                    expect[0x10 + i] = *mem(s + i);
                                const uint32_t bit = (w & 1u) << 20;
                                const bool patchSecond = skin || mode != 5u;
                                for (const uint32_t off : {0x14u, 0x34u})
                                {
                                    if (off == 0x34u && !patchSecond)
                                        continue;
                                    uint32_t v;
                                    std::memcpy(&v, &expect[off], 4);
                                    v = (v & 0xffefffffu) | bit;
                                    std::memcpy(&expect[off], &v, 4);
                                }
                                GA2T_CHECK(r == 0x10);
                                GA2T_CHECK(std::memcmp(mem(o), expect.data(), 0x40) == 0);
                                bool guards = true;
                                for (uint32_t i = 0; i < 0x10; ++i)
                                    guards = guards && *mem(o - 0x10u + i) == 0xcc;
                                for (uint32_t i = 0x40; i < 0x50; ++i)
                                    guards = guards && *mem(o + i) == 0xcc;
                                GA2T_CHECK(guards);
                                GA2T_CHECK(R32(sel3) == w);
                            }
                        }
        }

        // ---------------------------------------------------------------------------------------------- C04963 / C04987
        // an object with `n` records of 0x14 bytes at recs: word +4 = id, +8 = vertex array, +0xc = vertex count
        void makeObject(uint32_t obj, uint32_t recs, uint32_t verts, uint32_t n, uint32_t vertexCount, Rng &rng)
        {
            W32(obj + 4u, recs);
            W32(obj + 0x14u, n);
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t r = recs + i * 0x14u;
                W32(r + 0x4u, 0x1000u + i);
                W32(r + 0x8u, verts + i * 0x800u);
                W32(r + 0xcu, vertexCount);
            }
            for (uint32_t i = 0; i < 0x1000u; ++i)
                *mem(verts + i) = static_cast<uint8_t>(rng.next());
            // small float-like words for the float positions are random bytes: the writers convert any bit pattern
        }

        // the callee sequence of the original on a second packet
        int32_t modelLoop(uint32_t obj, uint32_t pk, uint32_t base, uint64_t flag, bool skin, int32_t mode)
        {
            Sce_Packet_Init(gptr<void>(pk), base);
            (void)Sce_Packet_Reset(gptr<void>(pk));
            (void)Sce_Packet_OpenTag(gptr<void>(pk), 0u);
            const uint32_t count = R32(obj + 0x14u);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t rec = R32(obj + 4u) + i * 0x14u;
                if (skin)
                {
                    if (mode == 1)
                        Axl_BuildPlgVertexPackets_C04973(gptr<void>(pk), gptr<void>(rec), flag);
                }
                else if (mode == 1)
                    Axl_BuildPlgVertexPackets_C04948(gptr<void>(pk), gptr<void>(rec), flag, 2);
                else if (mode == 2)
                    Axl_BuildPlgVertexPackets_C04948(gptr<void>(pk), gptr<void>(rec), flag, 1);
                flag = 1u;
            }
            (void)Sce_Packet_AlignQw(gptr<void>(pk));
            return static_cast<int32_t>(R32(pk) - R32(pk + 4u)) >> 2;
        }

        void testLoops()
        {
            Rng rng(63);
            const uint32_t obj = kBuf + 0x100u, recs = kBuf + 0x200u, verts = kBuf + 0x10000u;
            const uint32_t baseA = kBuf + 0x40000u, baseB = kBuf + 0x80000u, pkModel = kBuf + 0x300u;
            for (const bool skin : {false, true})
            {
                const uint32_t modeAddr = skin ? kData_Word_2cf8c8 : kData_Word_2cf848;
                for (const uint32_t n : {0u, 1u, 3u})
                    for (const uint32_t vc : {0u, 1u, 5u, 0x30u})
                        for (const int32_t mode : {0, 1, 2, 3, -1})
                            for (const uint64_t flag : {0ull, 1ull, 0x100000000ull, 0xffffffffffffffffull})
                            {
                                if (n == 3 && vc == 0x30u && mode == 3)
                                    continue; // trimmed: same path as mode 0
                                begin();
                                makeObject(obj, recs, verts, n, vc, rng);
                                W32(modeAddr, static_cast<uint32_t>(mode));
                                for (uint32_t i = 0; i < 0x20000u; ++i)
                                {
                                    *mem(baseA + i) = 0x5a;
                                    *mem(baseB + i) = 0x5a;
                                }
                                const int32_t expectReturn = modelLoop(obj, pkModel, baseB, flag, skin, mode);
                                const uint32_t wpB = R32(pkModel);
                                const int32_t r = skin ? Axl_BuildPlgPacketsSkin_C04987(gptr<void>(obj), baseA, flag)
                                                       : Axl_BuildPlgPacketsMultitex_C04963(gptr<void>(obj), baseA, flag);
                                GA2T_CHECK(r == expectReturn);
                                GA2T_CHECK(r == static_cast<int32_t>((wpB - baseB) >> 2));
                                const uint32_t bytes = (wpB - baseB) + 0x10u;
                                GA2T_CHECK(std::memcmp(mem(baseA), mem(baseB), bytes) == 0);
                                // bytes past the packet are untouched (the rounded end is within 0x10 of the write pointer)
                                bool tail = true;
                                for (uint32_t i = bytes; i < bytes + 0x20u; ++i)
                                    tail = tail && *mem(baseA + i) == 0x5a;
                                GA2T_CHECK(tail);
                            }
            }
            // hand packets: no writer runs (mode 0, or no records): tag word 0x10000000 + 0 qw, padded to 0x10 bytes
            for (const bool skin : {false, true})
                for (const uint32_t n : {0u, 2u})
                {
                    begin();
                    makeObject(obj, recs, verts, n, 4u, rng);
                    W32(skin ? kData_Word_2cf8c8 : kData_Word_2cf848, 0u);
                    for (uint32_t i = 0; i < 0x40u; ++i)
                        *mem(baseA + i) = 0x77;
                    const int32_t r = skin ? Axl_BuildPlgPacketsSkin_C04987(gptr<void>(obj), baseA, 0u)
                                           : Axl_BuildPlgPacketsMultitex_C04963(gptr<void>(obj), baseA, 0u);
                    GA2T_CHECK(r == 4);
                    GA2T_CHECK(R32(baseA) == 0x10000000u && R32(baseA + 4u) == 0u && R32(baseA + 8u) == 0u && R32(baseA + 12u) == 0u);
                    GA2T_CHECK(R32(baseA + 16u) == 0x77777777u);
                }
            // one record, mode word 1: the packet starts with the tag, then the writer's header with the record id
            begin();
            makeObject(obj, recs, verts, 1u, 1u, rng);
            W32(kData_Word_2cf848, 1u);
            (void)Axl_BuildPlgPacketsMultitex_C04963(gptr<void>(obj), baseA, 0u);
            GA2T_CHECK((R32(baseA) & 0xff000000u) == 0x10000000u && R32(baseA + 4u) == 0u && R32(baseA + 8u) == 0x01000404u);
            GA2T_CHECK(R32(baseA + 16u) == 0x1000u);
        }

        void runAll()
        {
            installArena();
            testFlags();
            testBlocks();
            testLoops();
        }
    } // namespace

    int runW79Plg()
    {
        const int before = counters().failures;
        runAll();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW79Plg);
} // namespace tests
GA2_END_DISC_NS
