// t173: C00424, C00549, C04176.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/fpu.h"
#include "w_t115_support.h"

#include <cmath>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kPacket173 = 0x00b00000u;

        // an open Axl packet, so the drawing calls only append to it
        void openPacket173()
        {
            put32(kData_StateBlock_7f8d20 + 0x68u, kPacket173);
            put32(kData_StateBlock_7f8d20 + 0x6cu, kPacket173);
        }
        uint32_t cursor173() { return get32(kData_StateBlock_7f8d20 + 0x6cu); }
    }

    // ---------------------------------------------------------------- C00424
    int runW173FlushRenderQueues()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00c00000u, kEnd = 0x00c01000u, kNodes = 0x00c02000u, kObjects = 0x00c10000u,
                           kTables = 0x00c20000u, kRecords = 0x00c30000u;
        constexpr uint32_t kMask = 0x00ab00cdu;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kBudget = false;
        constexpr uint32_t kFrame = 0x70u, kSaved = 0x20u;
#else
        constexpr bool kBudget = true;
        constexpr uint32_t kFrame = 0x80u, kSaved = 0x30u;
#endif
        const uint32_t a = kObjects, b = kObjects + 0x200u, c = kObjects + 0x400u, d = kObjects + 0x600u,
                       e = kObjects + 0x800u, f = kObjects + 0xa00u, rec0 = kObjects + 0xc00u, rec1 = kObjects + 0xe00u;
        for (const bool guest : {true, false})
            for (const int32_t delta : {0x1000, 0, 0x100, -1})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                openPacket173();
                put32(kData_StateBlock_7f8d20 + 0x60u, kPacket173);
                put32(kData_StateBlock_7f8d20 + 0x30u, 0u);
                // the span before the first call of the second queue is 0x20 (one register write)
                put32(kData_StateBlock_7f8d20 + 0x14u, static_cast<uint32_t>(0x19000 + 0x20 + delta));
                put32(kSelf + 0x2cu, kEnd);
                put32(kSelf + 0x40u, kMask);
                const uint32_t listed[6] = {a, b, c, d, e, f};
                put32(kEnd, kNodes);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    put32(kNodes + 0x10u * i, i == 5u ? kEnd : kNodes + 0x10u * (i + 1u));
                    put32(kNodes + 0x10u * i + 8u, listed[i]);
                }
                for (const uint32_t object : {a, b, c, f})
                    put32(object, 1u);
                put32(b + 0x18u, 1u);
                put32(c + 0x14u, 1u);
                put32(f + 0x18u, 1u);
                put32(rec0 + 0x18u, 1u);
                // e: two records through the current entry
                put32(e + 0xd0u, 1u);
                put32(e + 0x44u, kRecords);
                put32(e + 0x50u, 1u);
                put32(kRecords + 4u, kRecords + 0x100u);
                put32(kRecords + 0x100u, 2u);
                put32(e + 0x24u, kRecords + 0x200u);
                put32(kRecords + 0x208u, kRecords + 0x300u);
                put32(kRecords + 0x304u, kRecords + 0x400u);
                put32(kRecords + 0x41cu, 2u);
                put32(e + 0x58u, kRecords + 0x500u);
                put32(kRecords + 0x508u, kRecords + 0x600u);
                put32(kRecords + 0x604u, kRecords + 0x700u);
                put32(kRecords + 0x700u, rec0);
                put32(kRecords + 0x704u, rec1);
                for (const uint32_t record : {rec0, rec1})
                {
                    put32(record + 0x24u, kRecords + 0x800u); // a model with word +0x14: depth 0, nothing else
                    put32(record + 0xcu, 0x5555u);
                }
                put32(kRecords + 0x814u, 1u);
                // the draw methods: object i has a this-adjustment of 0x10 * i (negative for i = 0)
                const uint32_t drawn[6] = {c, a, rec1, b, rec0, f};
                for (uint32_t i = 0; i < 6u; ++i)
                    vtableSlot(drawn[i] + 0x1cu, kTables + 0x40u * i, 0x10u, static_cast<int16_t>(i == 0u ? -8 : 0x10 * i),
                               stubAddress(i < 3u ? 0u : 1u));
                stubs().effect = [](unsigned stub, R5900Context *) {
                    if (stub == 1u)
                        put32(kData_StateBlock_7f8d20 + 0x6cu, cursor173() + 0x100u);
                };
                env.prepare();
                const uint64_t result = invoke<&Common_FlushRenderQueues_C00424>(env, guest, kAddr_Common_FlushRenderQueues_C00424,
                                                                                gptr<void>(kSelf));
                GA2T_CHECK(result == 1u);
                GA2T_CHECK(!guest || env.preserved());
                uint32_t second = 3u;
                if (kBudget)
                    second = delta >= 0x200 ? 3u : delta >= 0x100 ? 2u : delta >= 0 ? 1u : 0u;
                GA2T_CHECK(stubs().seen.size() == 3u + second);
                for (uint32_t i = 0; i < stubs().seen.size() && i < 3u + second; ++i)
                {
                    const Seen &s = stubs().seen[i];
                    const uint32_t object = drawn[i] + 0x1cu - 0x1cu;
                    const int32_t adjust = i == 0u ? -8 : static_cast<int32_t>(0x10u * i);
                    GA2T_CHECK(s.stub == (i < 3u ? 0u : 1u));
                    GA2T_CHECK(s.a0 == sx(object + static_cast<uint32_t>(adjust)) && s.a1 == sx(object));
                    GA2T_CHECK(s.sp == kStack - kFrame - kCalloutGap);
                }
                // the depth update of the two records
                GA2T_CHECK(get32(rec0 + 0xcu) == 0u && get32(rec1 + 0xcu) == 0u);
                // the frame mask writes: the mask before the calls, 0 after them
                const uint32_t shadowLow = static_cast<uint32_t>(get64(kPacket173 + 0x10u));
                GA2T_CHECK(get64(kPacket173 + 0x10u) == ((static_cast<uint64_t>(kMask) << 32) | shadowLow));
                GA2T_CHECK(get64(kPacket173 + 0x18u) == 0x4cu);
                const uint32_t last = cursor173() - 0x20u;
                GA2T_CHECK(last == kPacket173 + 0x20u + 0x100u * second);
                GA2T_CHECK(get64(last + 0x10u) == shadowLow && get64(last + 0x18u) == 0x4cu);
                if (guest)
                {
                    const unsigned saved[10] = {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u, 31u};
                    for (uint32_t i = 0; i < 10u; ++i)
                        GA2T_CHECK(get64(kStack - kFrame + kSaved + 8u * i) ==
                                   (saved[i] == 31u ? static_cast<uint64_t>(kReturn) : pattern(saved[i])));
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173FlushRenderQueues);

    // ---------------------------------------------------------------- C00549
    int runW173ReleaseCgNode()
    {
        const int before = counters().failures;
        constexpr uint32_t kCgNodes = 0x00c00000u, kCells = 0x00c80000u, kAllocator = 0x00c90000u, kArray = 0x00ca0000u,
                           kOwner = 0x00cb0000u, kPoolNodes = 0x00cc0000u;
        constexpr uint32_t kContext = 0x80001234u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kRelease0 = 0x00120a98u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRelease0 = 0x00120b18u;
#else
        constexpr uint32_t kRelease0 = 0x00120cb0u;
#endif
        enum Case { kNull, kThree, kEmptyThree, kOne, kOneEmpty, kTwo, kTwoEmpty, kOther, kNegative, kArrayLast, kArrayShared,
                    kArrayNone };
        for (const bool guest : {true, false})
            for (int which = kNull; which <= kArrayNone; ++which)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                const uint32_t pool = kData_Pool_CgNodes_t173;
                AxlFixedMemPool_Init(gptr<void>(pool), kCgNodes, 0x400, 0x40);
                put32(pool + 0xcu, 0u);
                put32(pool + 0x10u, 0u);
                const uint32_t entryPool = kData_Obj_NodePool_t173;
                put32(entryPool + 8u, kPoolNodes);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kPoolNodes + 0x20u * i + 0x10u, i == 3u ? 0u : kPoolNodes + 0x20u * (i + 1u));
                put32(kData_Word_CgAllocator_t173, kAllocator);
                put32(kAllocator, kContext);
                put32(kAllocator + 8u, stubAddress(0u));
                const uint32_t node = kCgNodes + 0x40u, child1 = kCgNodes + 0x80u, child2 = kCgNodes + 0xc0u;
                const uint32_t nextCell = kCells, prevCell = kCells + 0x100u;
                put32(node, nextCell);
                put32(node + 4u, prevCell);
                for (const uint32_t child : {child1, child2})
                {
                    put32(child, child);
                    put32(child + 4u, child);
                }
                int32_t type = 3;
                uint32_t held[3] = {0x80000010u, 0x00d00020u, 0x00d00030u};
                switch (which)
                {
                case kThree: type = 0; held[1] = 0u; break;
                case kEmptyThree: type = 0; held[0] = held[1] = held[2] = 0u; break;
                case kOne: type = 1; break;
                case kOneEmpty: type = 1; held[0] = 0u; break;
                case kTwo: type = 2; break;
                case kTwoEmpty: type = 2; held[0] = 0u; break;
                case kNegative: type = -1; break;
                case kArrayLast:
                case kArrayShared:
                case kArrayNone: type = 4; held[0] = kOwner; held[1] = kArray; break;
                default: break;
                }
                put32(node + 8u, static_cast<uint32_t>(type));
                for (uint32_t i = 0; i < 3u; ++i)
                    put32(node + 0x28u + 4u * i, held[i]);
                put32(kOwner, which == kArrayShared ? 2u : 1u);
                put32(kOwner + 0x14u, which == kArrayNone ? 0u : 3u);
                put32(kArray, child1);
                put32(kArray + 4u, 0u);
                put32(kArray + 8u, child2);
                put32(child1 + 8u, 3u);
                put32(child2 + 8u, 1u);
                put32(child2 + 0x28u, 0x80000040u);
                env.prepare();
                invoke<&Common_ReleaseCgNode_C00549>(env, guest, kAddr_Common_ReleaseCgNode_C00549, gptr<void>(0x1234u),
                                                     gptr<void>(which == kNull ? 0u : node));
                GA2T_CHECK(!guest || env.preserved());
                if (which == kNull)
                {
                    GA2T_CHECK(stubs().seen.empty() && get32(node) == nextCell && get32(pool + 0xcu) == 0u);
                    continue;
                }
                GA2T_CHECK(get32(prevCell) == nextCell && get32(nextCell + 4u) == prevCell && get32(node + 4u) == 0u);
                // the calls of the module's free function
                struct Freed
                {
                    uint32_t block, line;
                    uint32_t depth;
                };
                std::vector<Freed> freed;
                if (which == kOne)
                    freed = {{held[0], 0x8c7u, 1u}};
                if (which == kArrayLast || which == kArrayShared)
                    freed = {{0x80000040u, 0x8c7u, 2u}, {kArray, 0x8e1u, 1u}};
                if (which == kArrayNone)
                    freed = {{kArray, 0x8e1u, 1u}};
                if (which == kArrayLast || which == kArrayNone)
                    freed.push_back({kOwner, 0x8e5u, 1u});
                if (which == kArrayNone)
                    put32(kOwner + 0x14u, 0u);
                GA2T_CHECK(stubs().seen.size() == freed.size());
                for (size_t i = 0; i < freed.size() && i < stubs().seen.size(); ++i)
                {
                    const Seen &s = stubs().seen[i];
                    GA2T_CHECK(s.a0 == sx(kContext) && s.a1 == sx(freed[i].block) && s.a2 == sx(kData_Str_CgManFile_t173) &&
                               s.a3 == freed[i].line);
                    GA2T_CHECK(s.sp == kStack - 0x30u * freed[i].depth - kCalloutGap);
                }
                // the entries pushed on the entry pool: {a3, function, held, 2}
                struct Pushed
                {
                    uint32_t function, value, argument;
                };
                std::vector<Pushed> pushed;
                if (which == kThree)
                    pushed = {{kRelease0, held[0], 0u}, {kRelease0, held[2], 0u}};
                if (which == kTwo)
                    pushed = {{kAddr_Common_FreeViaRecord_C00563, held[0], kAllocator}};
                GA2T_CHECK(get32(entryPool + 0x10u) == pushed.size());
                for (uint32_t i = 0; i < pushed.size(); ++i)
                {
                    const uint32_t entry = kPoolNodes + 0x20u * i;
                    GA2T_CHECK(get32(entry) == pushed[i].argument && get32(entry + 4u) == pushed[i].function &&
                               get32(entry + 8u) == pushed[i].value && get32(entry + 0xcu) == 2u);
                }
                // the cg nodes returned to their pool, the node itself last
                const bool children = which == kArrayLast || which == kArrayShared;
                GA2T_CHECK(get32(pool + 0xcu) == (children ? 3u : 1u) && get32(pool + 0x10u) == node);
                GA2T_CHECK(get32(node) == (children ? child2 : 0u));
                if (children)
                    GA2T_CHECK(get32(child2) == child1 && get32(child1) == 0u && get32(child2 + 4u) == 0u);
                if (which == kArrayLast || which == kArrayNone)
                    GA2T_CHECK(get32(kOwner) == 0u);
                if (which == kArrayShared)
                    GA2T_CHECK(get32(kOwner) == 1u);
                if (guest)
                {
                    for (uint32_t i = 0; i < 5u; ++i)
                        GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(get64(kStack - 0x30u + 0x28u) == kReturn);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173ReleaseCgNode);

    // ---------------------------------------------------------------- C04176
    namespace
    {
        struct Fade173
        {
            float x, y, radius, thickness, scale;
            uint32_t width, height;
            float screenWidth, screenHeight; // the unsigned words as floats
            uint32_t opacity;
            bool twoRings;
        };
        // one ring's 34 vertices in the packet at p (3 quadwords each)
        void checkRing173(uint32_t p, float x, float y, float from, float to, uint32_t fromColor, uint32_t toColor)
        {
            const float step = floatOf(0x3ec90fdau);
            for (uint32_t i = 0; i < 17u; ++i)
            {
                const float angle = static_cast<float>(static_cast<int32_t>(i)) * step;
                const float sine = Axl_Sin(angle), cosine = Axl_Cos(angle);
                for (uint32_t side = 0; side < 2u; ++side)
                {
                    const float r = side == 0u ? from : to;
                    const float vx = x + r * cosine, vy = y + r * sine;
                    const uint32_t q = p + 0x60u * i + 0x30u * side;
                    const uint32_t x16 = static_cast<uint32_t>(::ga2::cvtWS((0x6c00 * 0.0625f + vx) * 16.0f));
                    const uint32_t y16 = static_cast<uint32_t>(::ga2::cvtWS((0x7200 * 0.0625f + vy) * 16.0f));
                    GA2T_CHECK(get64(q) == 0u && get64(q + 8u) == 2u);
                    GA2T_CHECK(get64(q + 0x10u) == ((side == 0u ? fromColor : toColor) | 0x3f80000000000000ull));
                    GA2T_CHECK(get64(q + 0x18u) == 1u);
                    GA2T_CHECK(get64(q + 0x20u) == static_cast<uint64_t>(x16 | (y16 << 16)) && get64(q + 0x28u) == 5u);
                }
            }
        }
    }

    int runW173DrawFadeRing()
    {
        const int before = counters().failures;
        const Fade173 cases[] = {
            {320.0f, 240.0f, 20.0f, 10.0f, 1.0f, 640u, 448u, 640.0f, 448.0f, 0u, true},
            {320.0f, 240.0f, 10.0f, 40.0f, 0.25f, 640u, 448u, 640.0f, 448.0f, 88u, true},
            {320.0f, 240.0f, 600.0f, 10.0f, 1.0f, 640u, 448u, 640.0f, 448.0f, 0u, false},
            {320.0f, 240.0f, 0.0f, 10.0f, 1.0f, 640u, 448u, 640.0f, 448.0f, 0u, true},
            {320.0f, 240.0f, 0.0f, 2.0f, -1.0f, 640u, 448u, 640.0f, 448.0f, 0u, true},          // alpha 256: shifted out
            {320.0f, 240.0f, 0.0f, 2.0f, -1.0e9f, 640u, 448u, 640.0f, 448.0f, 0xffu, true},     // alpha >= 2^31
            {3.0f, 4.0f, 27.0f, 10.0f, 1.0f, 1000u, 1000u, 1000.0f, 1000.0f, 0u, false},       // outer == distance + 32
            {2147483648.0f, 5.0f, 1.0f, 1.0f, 1.0f, 0x80000001u, 0x100u, 2147483648.0f, 256.0f, 0u, true},
        };
        for (const bool guest : {true, false})
            for (const Fade173 &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                openPacket173();
                const uint32_t state = kData_AxlBss - 0x2460u;
                put32(state + 8u, c.width);
                put32(state + 0xcu, c.height);
                put16(kData_AxlBss - 0x2cc0u, 0x6c00u);
                put16(kData_AxlBss - 0x2cc0u + 4u, 0x7200u);
                put32(kData_Word_RingFarDistance_t173, 0x7f7fffffu);
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                env.ctx.vu0_q = 1.0f;
                const uint32_t color = 0x5a3c2b1au;
                invoke<&Game_DrawFadeRing_C04176>(env, guest, kAddr_Game_DrawFadeRing_C04176, color, c.x, c.y, c.radius,
                                                  c.thickness, c.scale);
                GA2T_CHECK(!guest || env.preserved());
                float nearest = 3.4028234663852886e+38f;
                for (const float cx : {0.0f, c.screenWidth})
                    for (const float cy : {0.0f, c.screenHeight})
                    {
                        const float dx = cx - c.x, dy = cy - c.y;
                        nearest = std::fmin(nearest, dx * dx + dy * dy);
                    }
                const float fill = std::sqrt(nearest) + 32.0f;
                const float outer = c.scale * (c.radius + c.thickness);
                float inner = outer - c.thickness;
                if (inner <= 0.0f)
                    inner = 0.0f;
                GA2T_CHECK((outer < fill) == c.twoRings);
                const uint32_t edge = (color & 0x00ffffffu) | (c.opacity << 24);
                // the alpha register, then one or two strips of 34 vertices
                GA2T_CHECK(get64(kPacket173 + 0x10u) == 0x44u && get64(kPacket173 + 0x18u) == 0x42u);
                constexpr uint32_t kStrip = 0x10u + 34u * 0x30u;
                const uint32_t first = kPacket173 + 0x20u;
                GA2T_CHECK((get64(first) & 0xffffu) == (102u | 0x8000u) && ((get64(first) >> 47) & 0x7ffu) == 0x4cu);
                checkRing173(first + 0x10u, c.x, c.y, inner, outer, edge, color);
                GA2T_CHECK(cursor173() == first + (c.twoRings ? 2u : 1u) * kStrip);
                if (c.twoRings)
                    checkRing173(first + kStrip + 0x10u, c.x, c.y, outer, fill, color, color);
            }
        // the angle step really is pi / 8: vertex 4 of the outer edge is straight below the centre
        GA2T_CHECK(std::fabs(4.0f * floatOf(0x3ec90fdau) - 1.5707963f) < 1.0e-5f);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173DrawFadeRing);
}
GA2_END_DISC_NS
