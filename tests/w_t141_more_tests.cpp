// t141 (part 2): art-free tests of C02024 (src/game/w_t141_game2.cpp) and C04165 (src/game/w_t141_game3.cpp). Each case runs as a guest
// entry (through the call-in thunk) and as a C++ call on synthetic guest memory; the callees are the real natives. g_env.ctx is restored
// on every path (CtxScope).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t141.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::CtxScope;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
        std::vector<uint8_t> bytes141b(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint32_t bitsOf(float f) { return floatBitsOf(f); }
        // the quantiser's sort callback (C00985) is still recompiled: serve it with the native
        void compareHandler141(uint8_t *arena, R5900Context *c, PS2Runtime *rt)
        {
            ::ga2::abi::callin<&Common_CompareRecordWords_C00985, 0u>(arena, c, rt);
        }
    }

    // ---------------------------------------------------------------------------------------------- C02024
    int runW141RerollOffsetsFromRow()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00a50000u, kNode = 0x00a51000u, kHandles = 0x00a52000u;
        struct Case
        {
            const char *name;
            uint32_t flags, index;
            uint32_t node;
            uint32_t rngWords[4]; // state words +7 .. +10 (counter 5)
            uint32_t scaleBits;
        };
        const std::vector<Case> cases = {
            {"bit 0 set", 1u, 3u, kNode, {2u, 0xffffffffu, 0u, 0x80000000u}, 0x40800000u},
            {"flags with bit 0 among others", 0xfffffff3u, 7u, 0u, {2u, 4u, 6u, 8u}, 0x3f800000u},
            {"even flags, row 0", 0u, 0u, kNode, {2u, 0xffffffffu, 0u, 0x80000000u}, 0x40800000u},
            {"row 1", 2u, 1u, 0u, {0x12345678u, 0x9abcdef0u, 0x0fedcba8u, 0x7ffffffeu}, 0x41200000u},
            {"row 2", 0x10u, 2u, kNode, {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu}, 0x3dcccccdu},
            {"row 4", 0x1000u, 4u, 0u, {0u, 0u, 0u, 0u}, 0x40800000u},
            {"index 5 wraps to row 0", 4u, 5u, kNode, {0x00000002u, 0x00000004u, 0x00000006u, 0x00000008u}, 0x42c80000u},
            {"index 9 is row 4", 4u, 9u, 0u, {0x80000000u, 0x80000002u, 0xc0000000u, 0xfffffffeu}, 0x40a00000u},
            {"large index uses the unsigned remainder", 6u, 0xffffffffu, kNode, {0x1111u, 0x2222u, 0x3333u, 0x4444u}, 0x40800000u},
            {"unsigned remainder above 2^31", 6u, 0x80000001u, 0u, {0x1111u, 0x2222u, 0x3333u, 0x4444u}, 0x40800000u},
        };
        const float f21 = floatOf(0x4effffffu), half = floatOf(0x3f000000u);
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                // an empty handle table for the queue callee of C02041 (the node queued is not found)
                for (uint32_t o = 0; o < 0x1450u; o += 4u)
                    put32(kHandles + o, 0u);
                put32(kData_Ptr_C03487_Handles, kHandles);
                put32(kHandles + 4u, kHandles + 0x2000u);
                put32(kHandles + 8u, kHandles + 0x2020u);
                put32(kHandles + 0x14u, kHandles + 0x2040u);
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(kHandles + 0x2000u + o, 0u);
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(kNode + o, 0u);
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kSelf + o, 0x5a5a0000u + o);
                put32(kSelf + 0x50u, c.flags);
                put32(kSelf + 0x4Cu, c.index);
                put32(kSelf + 0x5Cu, c.node);
                put32(kSelf + 0x48u, 0x77u);
                float rows[20];
                for (uint32_t i = 0; i < 20u; ++i)
                {
                    rows[i] = static_cast<float>(static_cast<int32_t>(i * 7u)) - 30.5f;
                    put32(kData_Table_C02024_Rows_t141 + 4u * i, bitsOf(rows[i]));
                }
                put32(kData_Float_C02024_Scale_t141, c.scaleBits);
                const uint32_t st = kData_RngState_7fd890;
                for (uint32_t i = 0; i < 0x210u; ++i)
                    put32(st + 4u * i, 0x01000000u * (i + 1u) + i);
                put32(st, 5u);
                for (uint32_t k = 0; k < 4u; ++k)
                    put32(st + 4u * (7u + k), c.rngWords[k]);
                std::vector<uint8_t> self = bytes141b(kSelf, 0x100u);
                const uint32_t zero = 0u;
                std::memcpy(&self[0x5C], &zero, 4); // C02041 clears the node word
                if ((c.flags & 1u) != 0u)
                {
                    const uint32_t seven = 7u;
                    std::memcpy(&self[0x48], &seven, 4);
                }
                else
                {
                    const float scale = floatOf(c.scaleBits);
                    const uint32_t row = (c.index % 5u) * 4u;
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const int32_t r = static_cast<int32_t>(c.rngWords[i] >> 1);
                        const float v = ((rows[row + i] + (static_cast<float>(r) / f21) * scale)) - scale * half;
                        const uint32_t b = bitsOf(v);
                        std::memcpy(&self[0xD0 + 4 * i], &b, 4);
                    }
                    const int32_t r3 = static_cast<int32_t>(c.rngWords[3] >> 1);
                    const uint32_t b3 = bitsOf(static_cast<float>(r3) / f21 + half);
                    std::memcpy(&self[0xF4], &b3, 4);
                    const uint32_t two = 2u;
                    std::memcpy(&self[0x48], &two, 4);
                }
                invoke<&Game_RerollOffsetsFromRow_C02024>(env, guest, kAddr_Game_RerollOffsetsFromRow_C02024, gptr<void>(kSelf));
                if (bytes141b(kSelf, 0x100u) != self)
                    std::printf("t141 C02024 case '%s' self differs\n", c.name);
                GA2T_CHECK(bytes141b(kSelf, 0x100u) == self);
                // the random counter: not touched with bit 0, four draws otherwise
                GA2T_CHECK(get32(st) == ((c.flags & 1u) != 0u ? 5u : 9u));
                // frame 0x90: s0 +0x50 .. s4 +0x70, ra +0x78, f20 +0x80, f21 +0x88
                GA2T_CHECK(get64(kStack - 0x40u) == pattern(16) && get64(kStack - 0x38u) == pattern(17) && get64(kStack - 0x30u) == pattern(18) &&
                           get64(kStack - 0x28u) == pattern(19) && get64(kStack - 0x20u) == pattern(20) && get64(kStack - 0x18u) == kReturn);
                GA2T_CHECK(get32(kStack - 0x10u) == 0x3f000000u + 20u && get32(kStack - 8u) == 0x3f000000u + 21u);
                if ((c.flags & 1u) == 0u)
                    for (uint32_t i = 0; i < 20u; ++i) // the table copy at +0 .. +0x4f
                        GA2T_CHECK(get32(kStack - 0x90u + 4u * i) == bitsOf(rows[i]));
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW141RerollOffsetsFromRow);

    // ---------------------------------------------------------------------------------------------- C04165
    int runW141ThumbnailMakerVfn2()
    {
        EnvGuard guard;
        struct StubReset141
        {
            ~StubReset141() { stubs().reset(); }
        } stubReset141;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Heap_Default == 0x2b0000u + 0x6420u);
        GA2T_CHECK(kData_Str_C04165_File_t141 == 0x2e0000u + 0x64f0u && kData_Str_C04165_Name_t141 == 0x2e0000u + 0x6518u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Heap_Default == 0x2d0000u + 0x2920u);
        GA2T_CHECK(kData_Str_C04165_File_t141 == 0x300000u + 0x3c80u && kData_Str_C04165_Name_t141 == 0x300000u + 0x3ca8u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Heap_Default == 0x2b0000u + 0x7f20u);
        GA2T_CHECK(kData_Str_C04165_File_t141 == 0x2f0000u - 0x7e70u && kData_Str_C04165_Name_t141 == 0x2f0000u - 0x7e48u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Heap_Default == 0x2e0000u + 0x9a0u);
        GA2T_CHECK(kData_Str_C04165_File_t141 == 0x310000u + 0x24e0u && kData_Str_C04165_Name_t141 == 0x310000u + 0x2508u);
#else
        GA2T_CHECK(kData_Heap_Default == 0x2d0000u + 0x39a0u);
        GA2T_CHECK(kData_Str_C04165_File_t141 == 0x300000u + 0x5110u && kData_Str_C04165_Name_t141 == 0x300000u + 0x5138u);
#endif
        constexpr uint32_t kSelf = 0x00a60000u, kImage = 0x00b00000u, kImageSize = 0x13000u, kDest = 0x00b30000u, kDestSize = 0x20000u;
        constexpr uint32_t kPool = 0x00c00000u, kPoolSize = 0x30000u;
        const std::vector<Range> ranges = {{kData_Heap_Default - 0x100u, 0x300u}, {kPool, kPoolSize}, {kDest, kDestSize}, {kSelf, 0x100u},
                                           {kStack - 0x470u, 0x470u}};
        struct Case
        {
            const char *name;
            uint32_t state, callback, argument;
        };
        const std::vector<Case> cases = {
            {"state 3 with the callback", 3u, stubAddress(0), 0x00001234u},
            {"state 3 with a negative callback argument", 3u, stubAddress(0), 0xfffffff0u},
            {"state 3 without a callback", 3u, 0u, 0x55u},
            {"state 0", 0u, stubAddress(0), 1u},
            {"state 2", 2u, stubAddress(0), 1u},
            {"state 4", 4u, stubAddress(0), 1u},
            {"negative state", 0xffffffffu, stubAddress(0), 1u},
            {"state 0x80000003", 0x80000003u, stubAddress(0), 1u},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                stubs().reset();
                // the quantiser's native loops charge scheduler time: run on a runtime without an EE scheduler (as tests/w_t136_tests.cpp does)
                PS2Runtime plain;
                ::ga2::g_env.runtime = &plain;
                GA2T_CHECK(plain.registerFunction(stubAddress(0), &stubHandler<0>));
                ::t127test::Bind compareBind(plain, kAddr_Common_CompareRecordWords_C00985, &compareHandler141);
                GA2T_CHECK(compareBind.registered);
                seedHeap(kData_Heap_Default, kPool, kPoolSize);
                uint32_t x = 0x9e3779b9u;
                for (uint32_t o = 0; o < kImageSize; o += 4u)
                {
                    x ^= x << 13;
                    x ^= x >> 17;
                    x ^= x << 5;
                    put32(kImage + o, x);
                }
                for (uint32_t o = 0; o < kDestSize; o += 4u)
                    put32(kDest + o, 0x7e7e0000u + (o & 0xffffu));
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kSelf + o, 0x31415900u + o);
                put32(kSelf + 0x48u, c.state);
                put32(kSelf + 0x54u, kImage);
                put32(kSelf + 0x58u, kDest);
                put32(kSelf + 0x60u, c.callback);
                put32(kSelf + 0x64u, c.argument);
                const auto start = grab(ranges);
                // the listing's order on the same image (the callback is the stub, checked below)
                if (c.state == 3u)
                {
                    ::ga2::GuestFrame frame(0x470u);
                    const uint32_t base = frame.addr();
                    for (unsigned r = 0; r < 7u; ++r)
                        put64(base + 0x430u + 8u * r, pattern(16u + r));
                    put64(base + 0x468u, kReturn);
                    const int32_t bytes = Axl_ImageBytes(0x13u, 0xA0, 0x78);
                    const uint32_t block = C00023(gptr<void>(kData_Heap_Default), static_cast<uint64_t>(bytes) + 0x400u, 0x10u,
                                                  gptr<const char>(kData_Str_C04165_Name_t141), gptr<const char>(kData_Str_C04165_File_t141), 0xD0u).addr;
                    (void)Common_QuantizeColours_C00979(gptr<void>(base + 0x10u), gptr<const void>(kImage), 1, 0x4B00, 0x100, 0u);
                    put32(base + 0x410u, kImage);
                    put32(base + 0x414u, 1u);
                    put32(base + 0x418u, 0xA0u);
                    put32(base + 0x41Cu, 0x78u);
                    put32(base + 0x420u, block);
                    put32(base + 0x424u, 0x13u);
                    put32(base + 0x428u, 0xA0u);
                    put32(base + 0x42Cu, 0x78u);
                    put32(base, 0x78u);
                    Common_QuantizeImageToPalette_C00981(gptr<void>(base + 0x420u), gptr<void>(base + 0x410u), gptr<const void>(base + 0x10u), 0, 0, 0,
                                                         0, 0xA0, 0x78);
                    const uint32_t end = block + static_cast<uint32_t>(bytes);
                    Common_C00984(gptr<void>(end), gptr<const uint32_t>(base + 0x10u));
                    (void)Game_BuildThumbnailBlock_C04164(kDest, gptr<const void>(block), end, 0x13, 0xA0, 0x78);
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_Str_C04165_File_t141, 0xD6u);
                    put32(kSelf + 0x48u, 0u);
                }
                std::vector<uint8_t> expected = grab(ranges);
                restore(ranges, start);
                stubs().reset();
                if (guest)
                {
                    unsigned ints = 4u, floats = 12u;
                    pushArg(env.ctx, ints, floats, gptr<void>(kSelf));
                    env.ctx.pc = kAddr_AdvMode_CThumbnailMaker_vfn_2;
                    ::ga2::abi::callin<&AdvMode_CThumbnailMaker_vfn_2, 0u>(::ga2::g_arena, &env.ctx, &plain);
                }
                else
                {
                    env.ctx.pc = 0x00400100u;
                    AdvMode_CThumbnailMaker_vfn_2(gptr<void>(kSelf));
                }
                const auto got = grab(ranges);
                if (c.state == 3u)
                {
                    // the frame's saved registers (frame 0x470 at kStack - 0x470): s0 +0x430 .. s5 +0x458, s6 +0x460, ra +0x468
                    GA2T_CHECK(get64(kStack - 0x40u) == pattern(16) && get64(kStack - 0x38u) == pattern(17) && get64(kStack - 0x30u) == pattern(18) &&
                               get64(kStack - 0x28u) == pattern(19) && get64(kStack - 0x20u) == pattern(20) && get64(kStack - 0x18u) == pattern(21) &&
                               get64(kStack - 0x10u) == pattern(22) && get64(kStack - 8u) == kReturn);
                    GA2T_CHECK(stubs().seen.size() == (c.callback != 0u ? 1u : 0u));
                    if (c.callback != 0u && !stubs().seen.empty())
                    {
                        GA2T_CHECK(stubs().seen[0].a0 == sext32(c.argument));
                        GA2T_CHECK(stubs().seen[0].sp == kStack - 0x470u - kCalloutGap);
                    }
                }
                else
                {
                    GA2T_CHECK(stubs().seen.empty());
                }
                // the callee frames of the real natives are below the native's frame; the oracle's frame holds the same words
                if (got != expected)
                    std::printf("t141 C04165 case '%s' memory differs\n", c.name);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW141ThumbnailMakerVfn2);

    // ---------------------------------------------------------------------------------------------- C02977, C02978
    namespace
    {
        constexpr uint32_t kW = 0x00a70000u, kWSize = 0x6000u;
        constexpr uint32_t kSelfE = kW, kNodes = kW + 0x1000u, kActive = kW + 0x3000u, kEnts = kW + 0x3800u, kObj = kW + 0x4000u,
                           kSrc = kW + 0x5000u, kRec = kW + 0x5100u, kHandlesE = 0x00a90000u;
        constexpr uint32_t nodeAt(uint32_t i) { return kNodes + 0x200u * i; }
        constexpr uint32_t entAt(uint32_t i) { return kEnts + 0x40u * i; }
        const int16_t kAdjust[10] = {0x20, -0x10, 0, 0x7ff0, -0x8000, 0x44, 0x1c, -4, 0x100, 0x30};
        float F(uint32_t bits) { return floatOf(bits); }

        struct Image
        {
            std::vector<uint8_t> b = std::vector<uint8_t>(kWSize, 0);
            uint32_t rd(uint32_t a) const
            {
                uint32_t v;
                std::memcpy(&v, &b[a - kW], 4);
                return v;
            }
            void wr(uint32_t a, uint32_t v) { std::memcpy(&b[a - kW], &v, 4); }
            float rf(uint32_t a) const { return floatOf(rd(a)); }
            void wf(uint32_t a, float f) { wr(a, floatBitsOf(f)); }
        };

        struct EmitCase
        {
            const char *name;
            uint32_t state;
            uint32_t timer, second; // float bits of +0x10 and +0x14
            uint32_t poolSize;
            bool activeHead;
            uint32_t rng[24]; // the state words 6 .. 29 (index 5); words 8 .. 23 are derived from the first eight
        };

        float centredF(uint32_t r) { return static_cast<float>(static_cast<int32_t>(r)) / F(0x4effffffu) - F(0x3f000000u); }

        // the listing's behaviour on the image `im`; appends the expected stub calls (node + adjust) to `calls`
        void model(Image &im, bool is77, const uint32_t *rngWords, std::vector<uint64_t> &calls)
        {
            const uint32_t p = kSelfE + 0x60u;
            if (im.rd(p + 0x18u) != 1u)
                return;
            const float timer = im.rf(p + 0x10u);
            if (!(timer <= (is77 ? F(0x40000000u) : F(0x3f800000u))))
            {
                if (!(timer <= F(0x40200000u)))
                    im.wr(p + 0x18u, 2u);
                return;
            }
            if (is77 && !(F(0x3dccccccu) <= im.rf(p + 0x14u)))
                return;
            const int count = is77 ? 8 : 2;
            unsigned next = 0;
            for (int k = 0; k < count; ++k)
            {
                const uint32_t node = im.rd(p + 8u);
                if (node == 0u)
                    continue;
                const uint32_t head = im.rd(p + 0xCu);
                im.wr(p + 8u, im.rd(node + 0x74u));
                if (head != 0u)
                    im.wr(head + 0x70u, node);
                im.wr(node + 0x74u, head);
                im.wr(node + 0x70u, 0u);
                im.wr(p + 0xCu, node);
                const uint32_t entry = im.rd(node + 0x78u) + 0x10u;
                const int16_t adjust = static_cast<int16_t>(im.rd(entry) & 0xffffu);
                calls.push_back(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node + static_cast<uint32_t>(static_cast<int32_t>(adjust))))));
                if (is77)
                {
                    const float f20 = im.rf(kObj + 0x680u);
                    const float a = centredF(rngWords[next++] >> 1), b = centredF(rngWords[next++] >> 1), c = centredF(rngWords[next++] >> 1);
                    float s = a * a;
                    s = s + b * b;
                    s = s + c * c;
                    const float inv = 1.0f / sqrtf(fabsf(s));
                    float v[3] = {a * inv, b * inv, c * inv};
                    for (float &x : v)
                        x = x * f20;
                    for (int i = 0; i < 3; ++i)
                        im.wf(node + 4u * i, im.rf(p + 0x1Cu + 4u * i) + v[i]);
                    for (float &x : v)
                        x = x * F(0xc0555556u);
                    for (int i = 0; i < 3; ++i)
                        im.wf(node + 0x10u + 4u * i, v[i]);
                    for (float &x : v)
                        x = x * F(0xbf000000u);
                    for (int i = 0; i < 3; ++i)
                        im.wf(node + 0x20u + 4u * i, v[i]);
                }
                else
                {
                    const uint32_t rec = kRec;
                    for (int i = 0; i < 3; ++i)
                        im.wf(node + 4u * i, im.rf(rec + 0x30u + 4u * i));
                    float v[3];
                    for (float &x : v)
                        x = centredF(rngWords[next++] >> 1) * F(0x41700000u);
                    const float sign = (rngWords[next++] >> 1) & 1u ? 1.0f : -1.0f;
                    for (float &x : v)
                        x = x * sign;
                    for (int i = 0; i < 3; ++i)
                    {
                        const float t = im.rf(rec + 0x20u + 4u * i) * F(0x41c80000u) + v[i];
                        im.wf(node + 0x10u + 4u * i, t);
                        im.wf(node + 0x20u + 4u * i, t * F(0x40a00000u));
                    }
                }
            }
            if (is77)
                im.wf(p + 0x14u, im.rf(p + 0x14u) - F(0x3dccccccu));
        }

        template <auto Fn>
        int emitterCases(bool is77, uint32_t entry, const std::vector<EmitCase> &cases, uint32_t frameSize)
        {
            const int before = counters().failures;
            for (bool guest : {true, false})
                for (const EmitCase &c : cases)
                {
                    CtxScope scope;
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    stubs().reset();
                    // an empty handle table for the queue callee (state 2: nothing is queued)
                    for (uint32_t o = 0; o < 0x1450u; o += 4u)
                        put32(kHandlesE + o, 0u);
                    put32(kData_Ptr_C03487_Handles, kHandlesE);
                    put32(kHandlesE + 4u, kHandlesE + 0x2000u);
                    put32(kHandlesE + 8u, kHandlesE + 0x2020u);
                    put32(kHandlesE + 0x14u, kHandlesE + 0x2040u);
                    for (uint32_t o = 0; o < 0x80u; o += 4u)
                        put32(kHandlesE + 0x2000u + o, 0u);
                    Image im;
                    for (uint32_t o = 0; o < kWSize; o += 4u)
                        im.wr(kW + o, 0x2b3c0000u + o);
                    const uint32_t p = kSelfE + 0x60u;
                    im.wr(kSelfE + 0x30u, 0u);
                    im.wr(p + 0x18u, c.state);
                    im.wr(p + 0x10u, c.timer);
                    im.wr(p + 0x14u, c.second);
                    for (uint32_t i = 0; i < 3u; ++i)
                        im.wf(p + 0x1Cu + 4u * i, 10.0f + static_cast<float>(i) * 0.25f);
                    im.wr(p + 8u, c.poolSize != 0u ? nodeAt(0) : 0u);
                    im.wr(p + 0xCu, c.activeHead ? kActive : 0u);
                    im.wr(kActive + 0x70u, 0x55u);
                    for (uint32_t i = 0; i < 10u; ++i)
                    {
                        im.wr(nodeAt(i) + 0x74u, i + 1u < c.poolSize ? nodeAt(i + 1u) : 0u);
                        im.wr(nodeAt(i) + 0x78u, entAt(i) - 0x10u);
                        im.wr(entAt(i), static_cast<uint32_t>(static_cast<uint16_t>(kAdjust[i])) | 0x12340000u);
                        im.wr(entAt(i) + 4u, stubAddress(0));
                    }
                    // the source objects
                    im.wr(p + 0x28u, is77 ? kObj : kSrc);
                    im.wr(kSrc + 8u, kRec);
                    for (uint32_t i = 0; i < 6u; ++i)
                        im.wf(kRec + 0x20u + 4u * i, 1.5f + static_cast<float>(i) * 3.25f);
                    for (uint32_t i = 0; i < 3u; ++i)
                        im.wf(kRec + 0x30u + 4u * i, -2.5f * static_cast<float>(i + 1u));
                    // Game_GetFloatBy...: the object's range / state word and the float it returns (all discs' offsets)
                    im.wr(kObj + 0x168u, 0xAu);
                    im.wf(kObj + 0x680u, 3.5f);
                    im.wr(kObj + 0x16Cu, 
#if GA2_DISC_IS(EIGOU_1)
                          0x14u);
                    im.wf(kObj + 0x7C0u, 3.5f);
#else
                          0xAu);
                    im.wf(kObj + 0x6E0u, 3.5f);
#endif
                    for (uint32_t i = 0; i < 24u; ++i)
                        put32(kData_RandomState + 4u * (6u + i), c.rng[i]);
                    put32(kData_RandomIndex, 5u);
                    std::memcpy(mem(kW), im.b.data(), kWSize);
                    Image want = im;
                    std::vector<uint64_t> calls;
                    model(want, is77, c.rng, calls);
                    invoke<Fn>(env, guest, entry, gptr<void>(kSelfE));
                    const std::vector<uint8_t> got = bytes141b(kW, kWSize);
                    if (got != want.b)
                    {
                        std::printf("t141 emitter(%d) case '%s' memory differs\n", is77 ? 2977 : 2978, c.name);
                        int shown = 0;
                        for (uint32_t o = 0; o < kWSize && shown < 6; ++o)
                            if (got[o] != want.b[o])
                            {
                                std::printf("  +0x%x got %02x want %02x\n", o, got[o], want.b[o]);
                                ++shown;
                            }
                    }
                    GA2T_CHECK(got == want.b);
                    GA2T_CHECK(stubs().seen.size() == calls.size());
                    for (size_t i = 0; i < calls.size() && i < stubs().seen.size(); ++i)
                    {
                        GA2T_CHECK(stubs().seen[i].a0 == calls[i]);
                        GA2T_CHECK(stubs().seen[i].sp == kStack - frameSize - kCalloutGap);
                    }
                    // saved registers: s0 +0x10 .. (frame base kStack - frameSize), ra last integer slot
                    GA2T_CHECK(get64(kStack - frameSize + 0x10u) == pattern(16) && get64(kStack - frameSize + 0x18u) == pattern(17) &&
                               get64(kStack - frameSize + 0x20u) == pattern(18) && get64(kStack - frameSize + 0x28u) == pattern(19));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
        std::vector<EmitCase> emitCases(bool is77)
        {
            const uint32_t limitOk = is77 ? 0x3f800000u : 0x3f000000u;   // below the first limit (2.0 / 1.0)
            const uint32_t limitEq = is77 ? 0x40000000u : 0x3f800000u;   // exactly the limit
            const uint32_t rngA[8] = {0x20000002u, 0x7ffffffeu, 0x00000010u, 0x41234568u, 0xdeadbeefu, 0x13579bdfu, 0x80000000u, 0x2468ace0u};
            const uint32_t rngB[8] = {0xfffffffeu, 0x00000000u, 0x7fffffffu, 0x00000001u, 0x40000000u, 0x80000002u, 0x00000003u, 0xc0000000u};
            std::vector<EmitCase> all = {
                {"emitting, full pool", 1u, limitOk, 0x3f000000u, 10u, false, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"emitting with an active head", 1u, limitEq, 0x3f000000u, 10u, true, {rngB[0], rngB[1], rngB[2], rngB[3], rngB[4], rngB[5], rngB[6], rngB[7]}},
                {"short pool", 1u, limitOk, 0x3f000000u, 1u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"empty pool", 1u, limitOk, 0x3f000000u, 0u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"timer above the limit, below 2.5", 1u, (is77 ? 0x40100000u : 0x3fc00000u), 0x3f000000u, 10u, true,
                 {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"timer exactly 2.5", 1u, 0x40200000u, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"timer above 2.5", 1u, 0x40200001u, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"second timer below 0.1", 1u, limitOk, 0x3d4ccccdu, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"second timer exactly the limit", 1u, limitOk, 0x3dccccccu, 10u, true, {rngB[0], rngB[1], rngB[2], rngB[3], rngB[4], rngB[5], rngB[6], rngB[7]}},
                {"state 2", 2u, limitOk, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"state 0", 0u, limitOk, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"state 3", 3u, limitOk, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
                {"negative state", 0xffffffffu, limitOk, 0x3f000000u, 10u, true, {rngA[0], rngA[1], rngA[2], rngA[3], rngA[4], rngA[5], rngA[6], rngA[7]}},
            };
            for (EmitCase &c : all)
                for (uint32_t i = 8u; i < 24u; ++i)
                    c.rng[i] = c.rng[i - 8u] * 0x9e3779b1u + i;
            return all;
        }
    }

    int runW141StepEmitterBurst()
    {
        EnvGuard guard;
        struct StubReset141 { ~StubReset141() { stubs().reset(); } } stubReset141;
        return emitterCases<&Game_StepEmitterBurst_C02977>(true, kAddr_Game_StepEmitterBurst_C02977, emitCases(true), 0x60u);
    }
    GA2T_REGISTER(runW141StepEmitterBurst);

    int runW141StepEmitterPair()
    {
        EnvGuard guard;
        struct StubReset141 { ~StubReset141() { stubs().reset(); } } stubReset141;
        return emitterCases<&Game_StepEmitterPair_C02978>(false, kAddr_Game_StepEmitterPair_C02978, emitCases(false), 0x80u);
    }
    GA2T_REGISTER(runW141StepEmitterPair);
}
GA2_END_DISC_NS
