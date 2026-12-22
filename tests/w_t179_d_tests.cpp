// t179: sceGsExecStoreImage (C05125) and GsExecStoreImageSleeping_C00937.
//
// Scripted devices (World::replay): every register access, FIFO quadword and system call in order, with the values the
// poll loops see. The transfer sizes of each case were worked out by hand from the listing. Destinations are in RAM (the
// quadword and byte stores are checked in memory) and in the scratchpad (they appear in the script).
// Not reached: the time-outs (the shared counter passes 0x1000000 only after 16 million reads of one device).
#include "ga2/data_addr_wave_t179.h"
#include "w_t179_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t179test;

    namespace t179d
    {
        constexpr uint32_t kImage = 0x00a80000u, kDest = 0x00c00000u, kScratch = 0x70001000u;
        constexpr uint64_t kBusyLimit = 0x1000000u;

        inline Effect sized(Effect e, unsigned bytes, uint64_t lo, uint64_t hi = 0u)
        {
            e.bytes = bytes;
            e.lo = lo;
            e.hi = hi;
            return e;
        }
        inline Effect L64(uint32_t a, uint64_t v) { return sized(L(a, 0u), 8u, v); }
        inline Effect S64(uint32_t a, uint64_t v) { return sized(S(a, 0u), 8u, v); }
        inline Effect L128(uint32_t a, uint64_t lo, uint64_t hi) { return sized(L(a, 0u), 16u, lo, hi); }
        inline Effect S8(uint32_t a, uint32_t v) { return sized(S(a, 0u), 1u, v); }

        struct Size
        {
            uint32_t psm, width, height;
            bool valid;
            uint32_t total, quads, rest, tail, rows, drain, jump;
        };
        constexpr Size kSizes[] = {
            {0x00, 16, 8, true, 512, 32, 0, 0, 8, 0, 156},    {0x00, 5, 7, true, 140, 8, 0, 12, 8, 1, 156},
            {0x30, 3, 3, true, 36, 0, 2, 4, 4, 0, 156},       {0x01, 7, 5, true, 105, 0, 6, 9, 16, 14, 212},
            {0x31, 16, 16, true, 768, 48, 0, 0, 16, 0, 212},  {0x02, 21, 3, true, 126, 0, 7, 14, 8, 13, 292},
            {0x3A, 8, 9, true, 144, 8, 1, 0, 9, 0, 292},      {0x13, 19, 9, true, 171, 8, 2, 11, 16, 8, 348},
            {0x1B, 40, 1, true, 40, 0, 2, 8, 8, 17, 348},     {0x14, 22, 13, true, 143, 8, 0, 15, 16, 2, 400},
            {0x2C, 64, 1, true, 32, 0, 2, 0, 1, 0, 400},      {0x05, 16, 8, false, 0, 0, 0, 0, 0, 0, 476},
            {0x3B, 16, 8, false, 0, 0, 0, 0, 0, 0, 0},        {0x3F, 9, 9, false, 0, 0, 0, 0, 0, 0, 0}};

        inline void seedImage(const Size &s)
        {
            for (uint32_t o = 0; o < 0x60u; o += 4u)
                put32(kImage + o, 0x11110000u + o);
            // other fields of the doublewords are set, so only the named bits count
            const uint64_t bitbltbuf = 0x1122000000000000ull | (static_cast<uint64_t>(s.psm) << 24u) |
                                       (0xC0ull << 24u) | 0x00abcdefu;
            const uint64_t trxreg = (static_cast<uint64_t>(0xABCDE000u | s.height) << 32u) | 0x55555000u | s.width;
            std::memcpy(mem(kImage + 0x20u), &bitbltbuf, 8);
            std::memcpy(mem(kImage + 0x40u), &trxreg, 8);
        }
        inline uint64_t load64(uint32_t a)
        {
            uint64_t v;
            std::memcpy(&v, mem(a), 8);
            return v;
        }
        inline uint64_t fifoLo(uint32_t n) { return 0x0807060504030201ull + 0x1010101010101010ull * n; }
        inline uint64_t fifoHi(uint32_t n) { return 0xf8f7f6f5f4f3f2f1ull - 0x0101010101010101ull * n; }
        inline uint8_t fifoByte(uint32_t n, uint32_t i)
        {
            const uint64_t half = i < 8u ? fifoLo(n) : fifoHi(n);
            return static_cast<uint8_t>(half >> (8u * (i & 7u)));
        }

        // the FIFO part, common to both functions. busy: the number of empty FIFO reads before every quadword.
        inline void readFifo(std::vector<Effect> &script, const Size &s, uint32_t dest, unsigned busy)
        {
            const bool scratch = (dest >> 28u) == 7u;
            uint32_t n = 0u;
            const auto one = [&] {
                for (unsigned i = 0; i < busy; ++i)
                    script.push_back(L(0x10003c00u, 0xe0ffffffu)); // only FQC counts
                script.push_back(L(0x10003c00u, 0x01000000u));
                script.push_back(L128(0x10005000u, fifoLo(n), fifoHi(n)));
            };
            for (uint32_t i = 0; i < s.rest; ++i, ++n)
            {
                one();
                if (scratch)
                    script.push_back(S128(dest + (s.quads + i) * 16u, fifoLo(n), fifoHi(n)));
            }
            if (s.tail == 0u)
                return;
            one();
            if (scratch)
                for (uint32_t i = 0; i < s.tail; ++i)
                    script.push_back(S8(dest + (s.quads + s.rest) * 16u + i, fifoByte(n, i)));
            ++n;
            for (uint32_t i = 0; i < s.drain; ++i, ++n)
                one();
        }

        inline bool checkDest(const Size &s, uint32_t dest)
        {
            if ((dest >> 28u) == 7u)
                return true;
            std::vector<uint8_t> want(0x800u, 0xEEu);
            uint32_t n = 0u;
            for (uint32_t i = 0; i < s.rest; ++i, ++n)
                for (uint32_t b = 0; b < 16u; ++b)
                    want[(s.quads + i) * 16u + b] = fifoByte(n, b);
            for (uint32_t b = 0; b < s.tail; ++b)
                want[(s.quads + s.rest) * 16u + b] = fifoByte(n, b);
            return std::memcmp(mem(dest), want.data(), want.size()) == 0;
        }

        inline uint32_t dmaAddress(uint32_t a) { return (a >> 28u) == 7u ? (0x80000000u | (a & 0x0fffffffu)) : a; }

        constexpr uint64_t kQuadLo = 0x0123456789abcdefull, kQuadHi = 0xfedcba9876543210ull;
        inline void seedQuad(uint32_t a)
        {
            std::memcpy(mem(a), &kQuadLo, 8);
            std::memcpy(mem(a + 8u), &kQuadHi, 8);
        }
    }

    int runW179StoreImage()
    {
        using namespace t179d;
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        seedQuad(kData_Quad_StoreImageFifo_t179);

        for (const Size &s : kSizes)
            for (const uint32_t dest : {kDest, kScratch})
                for (const unsigned busy : {0u, 2u})
                {
                    const uint32_t image = kImage; // a packet in the scratchpad: below
                    seedImage(s);
                    const uint64_t trxreg = load64(kImage + 0x40u);
                    std::memset(mem(kDest), 0xEE, 0x800u);
                    constexpr uint64_t kImr = 0xffffffff80007d00ull, kPrevious = 0x1234567800007f00ull, kEntryA2 = 0x2222333344445555ull;

                    uint64_t a0 = s.psm >= 0x3Bu ? s.psm : sx(kAddr_sceGsExecStoreImage + s.jump);
                    if (s.jump == 156u)
                        a0 = s.width * s.height;
                    if (s.jump == 212u)
                        a0 = s.total >> 4u;
                    uint64_t a1 = s.valid ? s.rows : 0u;
                    const uint64_t a2 = s.valid ? s.total : kEntryA2, a3 = s.height;
                    if (s.tail != 0u)
                        a0 = 0x20000000u, a1 = static_cast<uint64_t>(s.rows) << 32u;
                    std::vector<Effect> script;
                    if (busy != 0u)
                    {
                        for (unsigned i = 0; i < busy; ++i)
                            script.push_back(L(0x10009000u, 0x100u));
                        a0 = kBusyLimit;
                    }
                    script.push_back(L(0x10009000u, 0xfffffeffu));
                    append(script, {K(0x70, a0, a1, a2, a3, kImr), K(0x71, kImr | 0x200u, a1, a2, a3, kPrevious),
                                    S64(0x12001000u, 2u), S(0x10009020u, 7u), S(0x10009010u, dmaAddress(image)),
                                    S(0x10009000u, 0x101u)});
                    for (unsigned i = 0; i < busy; ++i)
                        script.push_back(L(0x10009000u, 0x101u));
                    script.push_back(L(0x10009000u, 0x001u));
                    for (unsigned i = 0; i < busy; ++i)
                        script.push_back(L64(0x12001000u, 0xfffffffffffffffdull));
                    append(script, {L64(0x12001000u, 2u), S(0x10003c00u, 0x800000u), S64(0x12001040u, 1u)});
                    if (s.quads != 0u)
                    {
                        append(script, {S(0x10009020u, s.quads), S(0x10009010u, dmaAddress(dest)), S(0x10009000u, 0x100u)});
                        for (unsigned i = 0; i < busy; ++i)
                            script.push_back(L(0x10009000u, 0x100u));
                        script.push_back(L(0x10009000u, 0u));
                    }
                    readFifo(script, s, dest, busy);

                    uint64_t f1 = 0u, f2 = a2, f3 = a3;
                    if (s.rest != 0u)
                    {
                        f1 = s.rest;
                        f2 = sx(dest + (s.quads + s.rest) * 16u);
                        if (busy != 0u)
                            f3 = kBusyLimit;
                    }
                    if (s.tail != 0u)
                    {
                        f1 = s.drain;
                        f2 = s.quads + s.rest;
                        if (busy != 0u && s.drain != 0u)
                            f2 = kBusyLimit;
                    }
                    append(script, {S(0x10003c00u, 0u), S64(0x12001040u, 0u), K(0x71, kPrevious, f1, f2, f3, 7u),
                                    S64(0x12001000u, 2u), S128(0x10005000u, kQuadLo, kQuadHi)});

                    set(c, 6u, kEntryA2);
                    set(c, 29u, kSp);
                    int32_t result = -5;
                    const bool replayed = replayKernel(world, script, [&] { result = sceGsExecStoreImage(image, dest); });
                    if (!replayed || result != 0)
                        std::fprintf(stderr, "t179 store image: psm %x %ux%u dest %x busy %u\n", s.psm, s.width, s.height, dest, busy);
                    GA2T_CHECK(replayed && result == 0);
                    GA2T_CHECK(checkDest(s, dest));
                    GA2T_CHECK(load64(kImage + 0x40u) ==
                               (s.tail != 0u ? (s.width | (static_cast<uint64_t>(s.rows) << 32u)) : trxreg));
                    GA2T_CHECK(get(c, 29u) == kSp);
                }
        // a packet in the scratchpad: the DMA address carries the SPR bit
        {
            const Size &s = kSizes[0];
            const uint32_t image = 0x70002000u;
            seedImage(s);
            std::memcpy(mem(image), mem(kImage), 0x60u);
            std::vector<Effect> script{L64(image + 0x40u, load64(kImage + 0x40u)), L64(image + 0x20u, load64(kImage + 0x20u)),
                                       L(0x10009000u, 0u),
                                       K(0x70, s.width * s.height, s.rows, s.total, s.height, 0u),
                                       K(0x71, 0x200u, s.rows, s.total, s.height, 0u), S64(0x12001000u, 2u),
                                       S(0x10009020u, 7u), S(0x10009010u, 0x80002000u), S(0x10009000u, 0x101u),
                                       L(0x10009000u, 0u), L64(0x12001000u, 2u), S(0x10003c00u, 0x800000u),
                                       S64(0x12001040u, 1u), S(0x10009020u, s.quads), S(0x10009010u, kDest),
                                       S(0x10009000u, 0x100u), L(0x10009000u, 0u), S(0x10003c00u, 0u),
                                       S64(0x12001040u, 0u), K(0x71, 0u, 0u, s.total, s.height, 0u), S64(0x12001000u, 2u),
                                       S128(0x10005000u, kQuadLo, kQuadHi)};
            set(c, 29u, kSp);
            int32_t result = -5;
            GA2T_CHECK(replayKernel(world, script, [&] { result = sceGsExecStoreImage(image, kDest); }));
            GA2T_CHECK(result == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179StoreImage);

    int runW179StoreImageSleeping()
    {
        using namespace t179d;
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        seedQuad(kData_Quad_StoreImageIntrFifo_t179);
#if GA2_DISC_IS(ZETTAI)
        const uint32_t gsHandler = 0x00134018u, dmaHandler = 0x00134058u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t gsHandler = 0x00134a70u, dmaHandler = 0x00134ab0u;
#elif GA2_DISC_IS(MUGEN_2)
        const uint32_t gsHandler = 0x001346d8u, dmaHandler = 0x00134718u;
#else
        const uint32_t gsHandler = 0x00134bd0u, dmaHandler = 0x00134c10u;
#endif
        for (const Size &s : kSizes)
            for (const uint32_t dest : {kDest, kScratch})
                for (const unsigned busy : {0u, 2u})
                {
                    seedImage(s);
                    const uint64_t trxreg = load64(kImage + 0x40u);
                    std::memset(mem(kDest), 0xEE, 0x800u);
                    put32(kData_Word_StoreImageFlag_t179, 0x99u);
                    constexpr uint64_t kImr = 0xffffffff80007f00ull, kPrevious = 0x1234567800007f00ull;
                    constexpr uint32_t kGsId = 5u, kDmaId = 9u;
                    const uint64_t a3 = s.height;

                    std::vector<Effect> script;
                    for (unsigned i = 0; i < busy; ++i)
                        script.push_back(L(0x10009000u, 0x100u));
                    script.push_back(L(0x10009000u, 0u));
                    const uint64_t masked = 0xffffffff80007d00ull;
                    append(script, {K(0x10, 0u, gsHandler, 0u, a3, kGsId), K(0x70, 0u, gsHandler, 0u, a3, kImr),
                                    K(0x70, masked, gsHandler, 0u, a3, kPrevious), K(0x71, masked, gsHandler, 0u, a3, 0u),
                                    S64(0x12001000u, 2u), S(0x10009020u, 7u), S(0x10009010u, kImage), S(0x10009000u, 0x101u),
                                    K(0x32, 7u, 0u, 1u, 2u, 0u), K(0x11, 0u, kGsId, 1u, 2u, 0u), S(0x10003c00u, 0x800000u),
                                    S64(0x12001040u, 1u), K(0x12, 1u, dmaHandler, 0u, 2u, kDmaId)});
                    uint64_t a2 = 0u;
                    if (s.quads != 0u)
                    {
                        a2 = 0x70000000u;
                        const uint64_t a0 = dest == kScratch ? sx(0x80000000u) : 0u;
                        append(script, {S(0x10009020u, s.quads), S(0x10009010u, dmaAddress(dest)), S(0x10009000u, 0x100u),
                                        K(0x32, a0, sx(kData_Word_StoreImageFlag_t179), 0x70000000u, 2u, 0u)});
                    }
                    script.push_back(K(0x13, 1u, kDmaId, a2, 2u, 0u));
                    readFifo(script, s, dest, busy);

                    uint64_t f0 = 1u, f1 = kDmaId, f2 = 0u, f3 = 2u;
                    if (s.rest != 0u)
                    {
                        f1 = sx(dest + (s.quads + s.rest) * 16u);
                        f2 = s.rest;
                        if (busy != 0u)
                            f0 = 0x1f000000u, f3 = kBusyLimit;
                    }
                    if (s.tail != 0u)
                    {
                        const uint32_t to = dest + (s.quads + s.rest) * 16u;
                        f0 = sx(to + s.tail - 1u);
                        f1 = sx(to);
                        f2 = 0u;
                        if (s.drain != 0u)
                        {
                            f2 = s.drain;
                            f3 = 0x10005000u;
                            if (busy != 0u)
                                f0 = 0x1f000000u, f1 = kBusyLimit;
                        }
                    }
                    append(script, {S(0x10003c00u, 0u), S64(0x12001040u, 0u), K(0x70, kPrevious, f1, f2, f3, kImr),
                                    K(0x71, kPrevious, f1, f2, f3, 0u), S64(0x12001000u, 2u),
                                    S128(0x10005000u, kQuadLo, kQuadHi)});

                    set(c, 29u, kSp);
                    int32_t result = -5;
                    const bool replayed =
                        replayKernel(world, script, [&] { result = GsExecStoreImageSleeping_C00937(kImage, dest); });
                    if (!replayed || result != 0)
                        std::fprintf(stderr, "t179 sleeping store image: psm %x %ux%u dest %x busy %u\n", s.psm, s.width, s.height,
                                     dest, busy);
                    GA2T_CHECK(replayed && result == 0);
                    GA2T_CHECK(checkDest(s, dest));
                    GA2T_CHECK(load64(kImage + 0x40u) ==
                               (s.tail != 0u ? (s.width | (static_cast<uint64_t>(s.rows) << 32u)) : trxreg));
                    GA2T_CHECK(get32(kData_Word_StoreImageFlag_t179) == (s.quads != 0u ? 2u : 1u));
                    GA2T_CHECK(get(c, 29u) == kSp);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179StoreImageSleeping);
}
GA2_END_DISC_NS
