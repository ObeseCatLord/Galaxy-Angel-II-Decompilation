// Art-free synthetic tests for wave t69, part 1: the generated addresses against the listings' lui/addiu pairs, the
// CScreamSoundServiceMngImp constructor (C00819), the path copy (C00178), the wrapped interpolation (C00757), the named node
// lookup (C00740) and the path entry name copy (C00188). Expected values are worked out from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t47.h"
#include "ga2/data_addr_wave_t69.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        uint32_t fb69(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void putStr(uint32_t at, const std::string &text) { std::memcpy(mem(at), text.c_str(), text.size() + 1); }
        // The served context is taken away again when the test is done.
        struct CtxGuard
        {
            R5900Context *old = ::ga2::g_env.ctx;
            CtxGuard() { installArena(); }
            ~CtxGuard() { ::ga2::g_env.ctx = old; }
        };
    }

    // The lui / addiu (lw) pairs of each listing against the generated addresses, in the order zettai, mugen-1, mugen-2,
    // eigou-1, eigou-2 (the immediates are the listings' numbers, sign extended).
    int runW69Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        // C00819: lui v0 / addiu v0 (vtable)
        constexpr uint32_t vtblScream[]{0x2D0000u + 0x4038u, 0x2F0000u + 0x638u, 0x2D0000u + 0x5B38u, 0x300000u - 0x18C8u, 0x2F0000u + 0x16F8u};
        // C00866: lui v0 / lw v1
        constexpr uint32_t ptr866[]{0x2C0000u - 0x5210u, 0x2D0000u + 0x72F0u, 0x2C0000u - 0x3710u, 0x2E0000u + 0x5370u, 0x2E0000u - 0x7C90u};
        // C00413: the two vtable stores
        constexpr uint32_t vtblDisplay[]{0x2D0000u + 0x3EC0u, 0x2F0000u + 0x4C0u, 0x2D0000u + 0x59C0u, 0x300000u - 0x1A40u, 0x2F0000u + 0x1580u};
        constexpr uint32_t vtblDraw[]{0x2D0000u + 0x3EA0u, 0x2F0000u + 0x4A0u, 0x2D0000u + 0x59A0u, 0x300000u - 0x1A60u, 0x2F0000u + 0x1560u};
        // C04488: a0 (heap), a3 (name), t0 (file), v1 (counter)
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        constexpr uint32_t name4488[]{0x2F0000u - 0x6CD8u, 0x300000u + 0x6AC8u, 0x2F0000u - 0x5038u, 0x310000u + 0x5338u, 0x300000u + 0x7F58u};
        constexpr uint32_t file4488[]{0x2F0000u - 0x6CC8u, 0x300000u + 0x6AD8u, 0x2F0000u - 0x5028u, 0x310000u + 0x5348u, 0x300000u + 0x7F68u};
        constexpr uint32_t count4488[]{0x2D0000u - 0x1250u, 0x2F0000u - 0x4C50u, 0x2D0000u + 0x8B0u, 0x300000u - 0x6B50u, 0x2F0000u - 0x3B90u};
        // C00757: the constant block
        constexpr uint32_t consts[]{0x2E0000u - 0x42E0u, 0x300000u - 0x7AD0u, 0x2E0000u - 0x2760u, 0x300000u + 0x67B0u, 0x300000u - 0x69D0u};
        // C00495: vtable (v0), file (a2)
        constexpr uint32_t vtblAsm[]{0x2D0000u + 0x3FF0u, 0x2F0000u + 0x5F0u, 0x2D0000u + 0x5AF0u, 0x300000u - 0x1910u, 0x2F0000u + 0x16B0u};
        constexpr uint32_t file495[]{0x2E0000u - 0x5EB0u, 0x2F0000u + 0x6960u, 0x2E0000u - 0x4330u, 0x300000u + 0x4BE0u, 0x2F0000u + 0x7A60u};
        // C00733: the name (s0) and the file (t0)
        constexpr uint32_t name733[]{0x2E0000u - 0x4310u, 0x300000u - 0x7B00u, 0x2E0000u - 0x2790u, 0x300000u + 0x6780u, 0x300000u - 0x6A00u};
        constexpr uint32_t file733[]{0x2E0000u - 0x4328u, 0x300000u - 0x7B18u, 0x2E0000u - 0x27A8u, 0x300000u + 0x6768u, 0x300000u - 0x6A18u};
        // C00188: the path (a1)
        constexpr uint32_t path188[]{0x2E0000u - 0x7108u, 0x2F0000u + 0x5708u, 0x2E0000u - 0x5588u, 0x300000u + 0x3988u, 0x2F0000u + 0x6808u};
        // C00027: the debug word (lw v1)
        constexpr uint32_t flag27[]{0x2B0000u + 0x6410u, 0x2D0000u + 0x2910u, 0x2B0000u + 0x7F10u, 0x2E0000u + 0x990u, 0x2D0000u + 0x3990u};
        GA2T_CHECK(kData_Vtbl_CScreamSoundServiceMngImp_C00819 == vtblScream[d]);
        GA2T_CHECK(kData_Ptr_C00866 == ptr866[d] && kData_Ptr_C00866 == kData_Ptr_C00859_Holder);
        GA2T_CHECK(kData_Vtbl_CDisplaylistObj_C00413 == vtblDisplay[d] && kData_Vtbl_CDrawObj_C00413 == vtblDraw[d]);
        GA2T_CHECK(kData_Heap_C04488 == heap[d] && kData_Name_C04488 == name4488[d] && kData_File_C04488 == file4488[d]);
        GA2T_CHECK(kData_Count_C04488 == count4488[d]);
        GA2T_CHECK(kData_Consts_C00757 == consts[d]);
        GA2T_CHECK(kData_Vtbl_CAsmSeqManager_C00495 == vtblAsm[d] && kData_File_C00495 == file495[d] && kData_Heap_C00495 == heap[d]);
        GA2T_CHECK(kData_Heap_C00733 == heap[d] && kData_Name_C00733 == name733[d] && kData_File_C00733 == file733[d]);
        GA2T_CHECK(kData_Path_C00188 == path188[d]);
        GA2T_CHECK(kData_Flag_C00027 == flag27[d] && kData_Flag_C00027 == kData_Heap_Default - 0x10u);
        GA2T_CHECK(kData_Heap_Default == heap[d]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69Addresses);

    // C00819: +4 = 0, +0 = vtable, 24 words from +8 cleared (C00826 with -1 clears its out word and returns); nothing else.
    int runW69ScreamCtor()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t obj = 0x00c00000u;
        std::memset(mem(obj), 0xAA, 0x100);
        CScreamSoundServiceMngImp_Ctor_C00819(gptr<void>(obj));
        GA2T_CHECK(get32(obj) == kData_Vtbl_CScreamSoundServiceMngImp_C00819);
        GA2T_CHECK(get32(obj + 4) == 0u);
        for (uint32_t o = 8; o <= 0x64; o += 4)
            GA2T_CHECK(get32(obj + o) == 0u);
        GA2T_CHECK(get32(obj + 0x68) == 0xAAAAAAAAu && get32(obj + 0x6c) == 0xAAAAAAAAu && get32(obj + 0xFC) == 0xAAAAAAAAu);
        GA2T_CHECK(*mem(obj - 1) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69ScreamCtor);

    // C00178
    int runW69PathCopy()
    {
        CtxGuard guard;
        installContext();
        const int before = counters().failures;
        constexpr uint32_t dst = 0x00c10000u, src = 0x00c11000u;
        struct Case
        {
            std::string text;
            std::string expectedPath; // the text without the leading ./
        };
        const std::vector<Case> cases = {{"./abc", "abc"}, {"../abc", "../abc"}, {"./", ""}, {".", "."}, {".x", ".x"}, {"a/b", "a/b"},
                                         {"", ""}, {"././/x", ".//x"}, {"abc", "abc"}, {"/./a", "/./a"}, {"\x80x", "\x80x"}};
        const int64_t sizes[] = {0, 1, 2, 3, 4, 5, 6, 7, 100, -1, -100, 0x100000000ll, 0x100000003ll, 0x100000100ll, -0x100000000ll,
                                 static_cast<int64_t>(0xffffffff00000010ull), INT64_MAX, INT64_MIN, 0x80000000ll, 0x7fffffffll};
        for (const Case &c : cases)
            for (const int64_t size : sizes)
            {
                std::memset(mem(dst), 0x77, 0x40);
                putStr(src, c.text);
                const int32_t result = Common_CopyPathSkipDotSlash_C00178(gptr<char>(dst), gptr<const char>(src), size);
                const int64_t length = static_cast<int64_t>(c.expectedPath.size());
                if (length < size)
                {
                    GA2T_CHECK(result == static_cast<int32_t>(length));
                    GA2T_CHECK(std::memcmp(mem(dst), c.expectedPath.c_str(), c.expectedPath.size() + 1) == 0);
                    for (uint32_t i = static_cast<uint32_t>(length) + 1; i < 0x40; ++i)
                        GA2T_CHECK(*mem(dst + i) == 0x77);
                }
                else
                {
                    GA2T_CHECK(result == -1);
                    for (uint32_t i = 0; i < 0x40; ++i)
                        GA2T_CHECK(*mem(dst + i) == 0x77);
                }
                // the source is never written
                GA2T_CHECK(std::memcmp(mem(src), c.text.c_str(), c.text.size() + 1) == 0);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69PathCopy);

    namespace
    {
        struct K4
        {
            float x, y, z, w;
        };
        // one reduction as the listing orders it (vaddy, vmulz, vaddx, vftoi0, vitof0, vsubx, vmulw, vsub), in scalar floats;
        // x8 is what vf8 holds afterwards and r7 what vf7 holds
        float reduction(float v, const K4 &k, float *x8, float *r7)
        {
            float t = v + k.y;
            t = t * k.z;
            t = t + k.x;
            *x8 = t;
            const int32_t i = static_cast<int32_t>(t);
            float r = static_cast<float>(i);
            r = r - k.x;
            r = r * k.w;
            *r7 = r;
            return v - r;
        }
        void lanes(__m128 v, float out[4]) { _mm_storeu_ps(out, v); }
    }

    // C00757
    int runW69LerpWrapped()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t a = 0x00c20000u, b = 0x00c20100u;
        const uint32_t frame = kStack57 - 0x20u;
        const K4 ks[] = {{0.5f, 180.0f, 0.00277777789f, 360.0f}, {0.25f, 3.0f, 0.5f, 2.0f}, {0.0f, 0.0f, 1.0f, 1.0f}, {0.75f, 20.0f, 0.125f, 8.0f}};
        const K4 as[] = {{10.0f, 350.0f, -170.0f, 1.5f}, {0.0f, 1.0f, 2.0f, 3.0f}, {-300.0f, 17.25f, 99.0f, -4.0f}};
        const K4 bs[] = {{350.0f, 10.0f, 200.0f, 7.5f}, {-90.0f, 0.5f, 3.0f, 2.0f}, {5.0f, -17.0f, 1.0f, 9.0f}};
        const float ts[] = {0.0f, 0.5f, 1.0f, 0.25f, -0.5f, 2.0f};
        int combos = 0;
        for (const K4 &k : ks)
            for (int i = 0; i < 3; ++i)
                for (const float t : ts)
                {
                    env.reseed();
                    ++combos;
                    const K4 &av = as[i];
                    const K4 &bv = bs[(i + combos) % 3];
                    const float aIn[4] = {av.x, av.y, av.z, av.w};
                    const float bIn[4] = {bv.x, bv.y, bv.z, bv.w};
                    const float kIn[4] = {k.x, k.y, k.z, k.w};
                    for (int l = 0; l < 4; ++l)
                    {
                        put32(a + 4u * l, fb69(aIn[l]));
                        put32(b + 4u * l, fb69(bIn[l]));
                        put32(kData_Consts_C00757 + 4u * l, fb69(kIn[l]));
                    }
                    put32(frame + 0x14u, 0x11112222u);
                    put32(frame + 0x18u, 0x33334444u);
                    put32(frame + 0x1cu, 0x55556666u);
                    env.ctx.vu0_vf[7] = _mm_set_ps(70.5f, 71.5f, 72.5f, 73.5f);
                    env.ctx.vu0_vf[8] = _mm_set_ps(80.5f, 81.5f, 82.5f, 83.5f);
                    const uint64_t spBefore = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[29]));
                    Vu0_LerpWrapped_C00757(gptr<void>(a), gptr<const void>(b), t);
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[29])) == spBefore);
                    // the model, lane by lane
                    float out[4], x8b[4], r7b[4];
                    for (int l = 0; l < 3; ++l)
                    {
                        float d = bIn[l] - aIn[l];
                        float firstX, firstR;
                        d = reduction(d, k, &firstX, &firstR);
                        float q = d * t;
                        q = q + aIn[l];
                        out[l] = reduction(q, k, &x8b[l], &r7b[l]);
                    }
                    out[3] = bIn[3];
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(get32(a + 4u * l) == fb69(out[l]));
                    // the registers the original leaves
                    float f[4];
                    lanes(env.ctx.vu0_vf[3], f);
                    GA2T_CHECK(fb69(f[0]) == fb69(t) && fb69(f[1]) == 0x11112222u && fb69(f[2]) == 0x33334444u && fb69(f[3]) == 0x55556666u);
                    lanes(env.ctx.vu0_vf[4], f);
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(fb69(f[l]) == fb69(kIn[l]));
                    lanes(env.ctx.vu0_vf[5], f);
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(fb69(f[l]) == fb69(aIn[l]));
                    lanes(env.ctx.vu0_vf[6], f);
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(fb69(f[l]) == fb69(out[l]));
                    lanes(env.ctx.vu0_vf[7], f);
                    for (int l = 0; l < 3; ++l)
                        GA2T_CHECK(fb69(f[l]) == fb69(r7b[l]));
                    GA2T_CHECK(fb69(f[3]) == fb69(70.5f));
                    lanes(env.ctx.vu0_vf[8], f);
                    for (int l = 0; l < 3; ++l)
                        GA2T_CHECK(fb69(f[l]) == fb69(x8b[l]));
                    GA2T_CHECK(fb69(f[3]) == fb69(80.5f));
                    // the frame: the constants at +0, the float at +0x10
                    for (int l = 0; l < 4; ++l)
                        GA2T_CHECK(get32(frame + 4u * l) == fb69(kIn[l]));
                    GA2T_CHECK(get32(frame + 0x10u) == fb69(t));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69LerpWrapped);

    // C00740
    int runW69NamedNode()
    {
        CtxGuard guard;
        installContext();
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c30000u, node0 = 0x00c31000u, nameBuf = 0x00c3f000u;
        struct Node
        {
            const char *name;
            uint32_t flags;
        };
        const Node nodes[] = {{"alpha", 0u}, {"beta", 1u}, {"gamma", 4u}, {"beta", 4u}, {"", 0u}, {"alphabet", 5u}};
        auto link = [&](unsigned i) { return node0 + 0x100u * i + 0x88u; };
        auto build = [&](unsigned count) {
            std::memset(mem(self), 0, 0x100);
            const uint32_t head = self + 0x78u;
            put32(head, count == 0 ? head : link(0));
            for (unsigned i = 0; i < count; ++i)
            {
                std::memset(mem(node0 + 0x100u * i), 0x6b, 0x100);
                putStr(node0 + 0x100u * i, nodes[i].name);
                put32(link(i), i + 1 < count ? link(i + 1) : head);
                put32(node0 + 0x100u * i + 0x90u, nodes[i].flags);
            }
        };
        auto state = [](uint32_t flags) { return (flags & 1u) ? 2u : (flags & 4u) ? 3u : 1u; };
        build(6);
        for (unsigned i = 0; i < 6; ++i)
        {
            putStr(nameBuf, nodes[i].name);
            unsigned first = i;
            for (unsigned j = 0; j < i; ++j)
                if (std::string(nodes[j].name) == nodes[i].name)
                {
                    first = j;
                    break;
                }
            GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == state(nodes[first].flags));
        }
        for (const char *miss : {"delta", "alph", "alphabets", "Alpha", "gamm"})
        {
            putStr(nameBuf, miss);
            GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == 0u);
        }
        // only the first nodes of the ring are searched when an earlier one matches; a ring of one
        build(1);
        putStr(nameBuf, "alpha");
        GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == 1u);
        putStr(nameBuf, "beta");
        GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == 0u);
        // the empty ring
        build(0);
        putStr(nameBuf, "alpha");
        GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == 0u);
        // a match whose node is address 0 gives 0 without asking C00746 (its state word at 0x90 is set)
        build(0);
        put32(self + 0x78u, 0x88u);
        put32(0x88u, self + 0x78u);
        put32(0x90u, 1u);
        putStr(0u, "zero");
        putStr(nameBuf, "zero");
        GA2T_CHECK(Common_GetNamedNodeState90_C00740(gptr<void>(self), gptr<const char>(nameBuf)) == 0u);
        std::memset(mem(0), 0, 0x100);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69NamedNode);

    // C00188
    int runW69PathEntryNames()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t tbl = 0x00c50000u, names = 0x00c51000u;
        const uint32_t frame = kStack57 - 0x130u;
        auto entry = [&](uint32_t i, uint32_t kind, const std::string &name, uint32_t count, uint32_t first) {
            putStr(names + i * 0x120u, name);
            put32(tbl + i * 0x18u + 0, kind);
            put32(tbl + i * 0x18u + 4, names + i * 0x120u);
            put32(tbl + i * 0x18u + 8, count);
            put32(tbl + i * 0x18u + 0xc, first);
        };
        auto setup = [&](uint32_t dirCount) {
            env.reseed();
            std::memset(mem(tbl), 0, 0x100);
            std::memset(mem(names), 0, 0x800);
            entry(0, 1, "A", dirCount, 2);
            entry(1, 0, "B", 0, 0);
            entry(2, 0, "first-name", 0, 0);
            entry(3, 0, "second", 0, 0);
            entry(4, 0, std::string(0x120 - 1, 'z'), 0, 0);
            put32(kData_PathTableBase, tbl);
            put32(kData_PathTableCount, 2u);
            putStr(kData_Path_C00188, "A");
            std::memset(mem(frame), 0x77, 0x130);
        };
        // the directory A holds three entries: the buffer ends up with the last one, cut at 0x100 bytes with the last byte cleared
        setup(3);
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(get32(frame) == tbl + 2u * 0x18u && get32(frame + 4) == 3u);
        GA2T_CHECK(*mem(frame + 0x10) == 'z' && *mem(frame + 0x10 + 0xfe) == 'z' && *mem(frame + 0x10 + 0xff) == 0u);
        GA2T_CHECK(*mem(frame + 0x110) == 0x77 && *mem(frame + 0x12f) == 0x77 && *mem(frame + 0x0f) == 0x77 && *mem(frame + 8) == 0x77);
        // two entries: the last is "second", zero padded over the whole buffer
        setup(2);
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(get32(frame + 4) == 2u);
        GA2T_CHECK(std::memcmp(mem(frame + 0x10), "second", 7) == 0);
        for (uint32_t i = 7; i < 0x100; ++i)
            GA2T_CHECK(*mem(frame + 0x10 + i) == 0u);
        GA2T_CHECK(*mem(frame + 0x110) == 0x77);
        // one entry
        setup(1);
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(std::memcmp(mem(frame + 0x10), "first-name", 11) == 0 && *mem(frame + 0x10 + 11) == 0u && *mem(frame + 0x10 + 0xff) == 0u);
        // no entry: the pair is stored (count 0) and the buffer stays as it was
        setup(0);
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(get32(frame + 4) == 0u && *mem(frame + 0x10) == 0x77 && *mem(frame + 0x10 + 0xff) == 0x77);
        // a path that is not in the table (C00180 gives 0): nothing is written but the callee's own effects (none)
        setup(3);
        putStr(kData_Path_C00188, "Q");
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(get32(frame) == 0x77777777u && get32(frame + 4) == 0x77777777u && *mem(frame + 0x10) == 0x77);
        // an empty path table
        setup(3);
        put32(kData_PathTableBase, 0u);
        Common_CopyPathEntryNames_C00188();
        GA2T_CHECK(get32(frame) == 0x77777777u && *mem(frame + 0x10) == 0x77);
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[29])) == kStack57);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW69PathEntryNames);
}
GA2_END_DISC_NS
