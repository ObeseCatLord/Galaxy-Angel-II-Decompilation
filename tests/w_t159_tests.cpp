// t159: art-free tests of the clump accessors, the plug-in selector, two effectmodel.c functions, the sce wrappers over kernel
// leaves, snprintf and the script element lookup. Messages are observed through printf's string stream on stdout; assertions
// through the text they print (with synthetic format strings) and the breakpoint exception the runtime records.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t159.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kReent159 = 0x00900000u, kOut159 = 0x00901000u, kPoint159 = 0x00905000u, kText159 = 0x00906000u;
        constexpr uint32_t kBuffer159 = 0x00910000u, kObj159 = 0x00920000u, kArray159 = 0x00930000u, kOther159 = 0x00940000u;

        uint32_t disc(uint32_t zettai, uint32_t mugen1, uint32_t mugen2, uint32_t eigou1, uint32_t eigou2)
        {
            const uint32_t table[]{zettai, mugen1, mugen2, eigou1, eigou2};
            return table[GA2_DISC];
        }
        void str(uint32_t address, const char *text) { std::memcpy(mem(address), text, std::strlen(text) + 1u); }

        // A world in which printf writes into a string stream: stdout = reent +8.
        struct World
        {
            Env env;
            World()
            {
                if (!env.ok)
                    return;
                std::memset(mem(0), 0, 0x200u);
                std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
                std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
                str(kData_Str_Null_t151, "(null)");
                str(kData_Str_HexLower_t151, "0123456789abcdef");
                str(kData_Str_HexUpper_t151, "0123456789ABCDEF");
                str(kData_Str_Zero_t151, "0");
                put32(kData_Word_MbCurMax_t151, 1u);
                put32(kData_Ptr_Reent_t151, kReent159);
                put32(disc(0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u), kPoint159);
                str(kPoint159, ".");
                strtodenv::seedDivisionTables();
                std::memset(mem(kReent159), 0, 0x100u);
                put32(kReent159 + 8u, kOut159);
                put32(kReent159 + 0x38u, 1u);
                std::memset(mem(kBuffer159), 0, 0x1000u);
                std::memset(mem(kOut159), 0, 0x60u);
                put32(kOut159, kBuffer159);
                put32(kOut159 + 8u, 0x1000u);
                put16(kOut159 + 0xcu, 0x208u);
                put32(kOut159 + 0x10u, kBuffer159);
                put32(kOut159 + 0x14u, 0x1000u);
                env.prepare();
                env.ctx.cop0_status = 0u;
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
            }
            std::string out() const
            {
                return std::string(reinterpret_cast<const char *>(mem(kBuffer159)), get32(kOut159) - kBuffer159);
            }
            void again()
            {
                put32(kOut159, kBuffer159);
                put32(kOut159 + 8u, 0x1000u);
                env.prepare();
                env.ctx.cop0_status = 0u;
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
                stubs().reset();
            }
            bool broke(uint32_t address) const
            {
                return ((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u && env.ctx.cop0_epc == address;
            }
            bool quiet() const { return env.ctx.cop0_cause == 0u; }
        };

        // ---- the clump assertions: "C<file:line:function:expression>" ----
        void seedClumpStrings()
        {
            str(kData_Str_ClumpAssert_t159, "C<%s:%u:%s:%s>");
            str(kData_Str_ClumpFile_t159, "f");
            str(kData_Str_ClumpGetAtomic_t159, "get");
            str(kData_Str_ClumpNotNull_t159, "nn");
            str(kData_Str_ClumpIndex_t159, "idx");
            str(kData_Str_ClumpRender_t159, "render");
            str(kData_Str_FrameRestruct_t159, "restruct");
            str(kData_Str_FrameTop_t159, "top");
            put32(kData_Word_AtomicStride_t159, 0x30u);
        }
        std::string clumpText(uint32_t line, const char *function, const char *expression)
        {
            return "C<f:" + std::to_string(line) + ":" + function + ":" + expression + ">";
        }
    }

    int runW159GetAtomic()
    {
        const int before = counters().failures;
        const uint32_t nullLine = disc(1176u, 1179u, 1176u, 1179u, 1179u); // 0x498 / 0x49B
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedClumpStrings();
            put32(kObj159 + 0x18u, kArray159);
            put32(kObj159 + 0x1Cu, 5u);
            auto call = [&](uint64_t clump, uint64_t index)
            {
                return static_cast<uint32_t>(invoke<&AxlClumpGetAtomic>(w.env, guest, kAddr_AxlClumpGetAtomic, clump, index));
            };
            GA2T_CHECK(call(kObj159, 4u) == kArray159 + 0xC0u && w.out().empty() && w.quiet());
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            w.again();
            GA2T_CHECK(call(kObj159, 5u) == kArray159 + 0xF0u);
            GA2T_CHECK(w.out() == clumpText(nullLine + 1u, "get", "idx") && w.broke(kAddr_AxlClumpGetAtomic + 0x80u));
            // the whole index register is compared; the multiply takes its low word
            w.again();
            GA2T_CHECK(call(kObj159, 0x100000002ull) == kArray159 + 0x60u);
            GA2T_CHECK(w.out() == clumpText(nullLine + 1u, "get", "idx"));
            // a negative count word sign-extends to a huge unsigned bound
            w.again();
            put32(kObj159 + 0x1Cu, 0x80000000u);
            GA2T_CHECK(call(kObj159, 0x90000000u) == kArray159 + 0x90000000u * 0x30u && w.out().empty());
            // no clump: the assertion, then the words at 0x18 / 0x1c
            w.again();
            put32(0x18u, kOther159);
            put32(0x1Cu, 3u);
            GA2T_CHECK(call(0u, 2u) == kOther159 + 0x60u);
            GA2T_CHECK(w.out() == clumpText(nullLine, "get", "nn") && w.broke(kAddr_AxlClumpGetAtomic + 0x44u));
            // both assertions
            w.again();
            GA2T_CHECK(call(0u, 3u) == kOther159 + 0x90u);
            GA2T_CHECK(w.out() == clumpText(nullLine, "get", "nn") + clumpText(nullLine + 1u, "get", "idx"));
            // a clump register with a zero low word only is not null
            w.again();
            GA2T_CHECK(call(0x100000000ull, 1u) == kOther159 + 0x30u && w.out().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159GetAtomic);

    int runW159Render()
    {
        const int before = counters().failures;
        const uint32_t renderLine = disc(1325u, 1328u, 1325u, 1328u, 1328u); // 0x52D / 0x530
        const uint32_t nullLine = disc(1176u, 1179u, 1176u, 1179u, 1179u);
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedClumpStrings();
            auto call = [&](uint64_t clump) { invoke<&AxlClumpRender>(w.env, guest, kAddr_AxlClumpRender, clump); };
            auto atomics = [&](uint32_t base)
            {
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(base + 0x30u * i + 4u, stubAddress(3u - i));
            };
            atomics(kArray159);
            put32(kObj159 + 0x18u, kArray159);
            put32(kObj159 + 0x1Cu, 3u);
            call(kObj159);
            GA2T_CHECK(stubs().seen.size() == 3u && w.out().empty() && w.quiet());
            for (uint32_t i = 0; i < stubs().seen.size() && i < 3u; ++i)
            {
                const Seen &s = stubs().seen[i];
                GA2T_CHECK(s.stub == 3u - i && s.a0 == kArray159 + 0x30u * i);
                GA2T_CHECK(s.sp == kStack - 0x50u - kCalloutGap);
                if (guest)
                {
                    for (uint32_t r = 0; r < 8u; ++r)
                        GA2T_CHECK(s.frame[r] == pattern(16u + r));
                    GA2T_CHECK(s.frame[8] == kReturn);
                }
            }
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            // no atomics: no call
            w.again();
            put32(kObj159 + 0x1Cu, 0u);
            call(kObj159);
            GA2T_CHECK(stubs().seen.empty() && w.out().empty());
            // the count is read again after every call
            w.again();
            put32(kObj159 + 0x1Cu, 2u);
            stubs().effect = [](unsigned, R5900Context *)
            {
                if (stubs().seen.size() == 1u)
                    put32(kObj159 + 0x1Cu, 4u);
            };
            call(kObj159);
            GA2T_CHECK(stubs().seen.size() == 4u);
            // no clump: the render assertion, then the inlined accessor asserts on every turn
            w.again();
            put32(0x18u, kArray159);
            put32(0x1Cu, 2u);
            call(0u);
            GA2T_CHECK(stubs().seen.size() == 2u);
            GA2T_CHECK(w.out() == clumpText(renderLine, "render", "nn") + clumpText(nullLine, "get", "nn") +
                                      clumpText(nullLine, "get", "nn"));
            // the runtime records the last breakpoint: the inner one
            GA2T_CHECK(w.broke(kAddr_AxlClumpRender + 0xA0u));
            // with no atomics only the render assertion's breakpoint is raised
            w.again();
            put32(0x1Cu, 0u);
            call(0u);
            GA2T_CHECK(w.out() == clumpText(renderLine, "render", "nn") && w.broke(kAddr_AxlClumpRender + 0x58u));
            GA2T_CHECK(stubs().seen.empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159Render);

    int runW159Restruct()
    {
        const int before = counters().failures;
        const uint32_t line = disc(1690u, 1693u, 1690u, 1693u, 1693u); // 0x69A / 0x69D
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedClumpStrings();
            auto call = [&](uint64_t frames, uint64_t count)
            {
                return static_cast<uint32_t>(invoke<&AxlFrameRestruct>(w.env, guest, kAddr_AxlFrameRestruct, frames, count));
            };
            Rng rng(1590);
            for (int round = 0; round < 60; ++round)
            {
                const uint32_t n = 1u + rng.below(6u);
                std::vector<uint32_t> id(n), up(n), next(n), child(n);
                std::memset(mem(kArray159), 0xee, 0xC0u * 8u);
                for (uint32_t i = 0; i < n; ++i)
                {
                    id[i] = 100u + rng.below(5u); // duplicates: the first one wins
                    up[i] = 99u + rng.below(7u);
                    next[i] = 99u + rng.below(7u);
                    child[i] = 99u + rng.below(7u);
                    const uint32_t f = kArray159 + 0xC0u * i;
                    put32(f, id[i]);
                    put32(f + 0xCu, up[i]);
                    put32(f + 0x14u, child[i]);
                    put32(f + 0x1Cu, next[i]);
                }
                auto find = [&](uint32_t key)
                {
                    for (uint32_t i = 0; i < n; ++i)
                        if (id[i] == key)
                            return kArray159 + 0xC0u * i;
                    return 0u;
                };
                uint32_t root = 0u;
                for (uint32_t i = 0; i < n && root == 0u; ++i)
                    if (find(up[i]) == 0u)
                        root = kArray159 + 0xC0u * i;
                w.again();
                GA2T_CHECK(call(kArray159, n) == root && w.out().empty());
                for (uint32_t i = 0; i < n; ++i)
                {
                    const uint32_t f = kArray159 + 0xC0u * i;
                    GA2T_CHECK(get32(f + 0x10u) == find(up[i]));
                    GA2T_CHECK(get32(f + 0x20u) == find(next[i]));
                    GA2T_CHECK(get32(f + 0x18u) == find(child[i]));
                    GA2T_CHECK(get32(f + 0x24u) == 0xeeeeeeeeu && get32(f) == id[i]);
                }
                GA2T_CHECK(get32(kArray159 + 0xC0u * n + 0x10u) == 0xeeeeeeeeu);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            }
            // no frames
            w.again();
            GA2T_CHECK(call(kArray159, 0u) == 0u && w.out().empty());
            w.again();
            GA2T_CHECK(call(0u, 0u) == 0u);
            GA2T_CHECK(w.out() == clumpText(line, "restruct", "top") && w.broke(kAddr_AxlFrameRestruct + 0x4Cu));
            // no frame table but a count: the assertion, then the frame at address 0 is processed
            w.again();
            put32(0u, 7u);
            put32(0xCu, 8u);
            put32(0x14u, 9u);
            put32(0x1Cu, 10u);
            put32(0x10u, 0x1234u);
            put32(0x18u, 0x1234u);
            put32(0x20u, 0x1234u);
            GA2T_CHECK(call(0u, 1u) == 0u && w.out() == clumpText(line, "restruct", "top"));
            GA2T_CHECK(get32(0x10u) == 0u && get32(0x18u) == 0u && get32(0x20u) == 0u);
            // only the upper half set: not null
            w.again();
            GA2T_CHECK(call(0x100000000ull, 0u) == 0u && w.out().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159Restruct);

    int runW159PlugIn()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            str(kData_Str_PlgWarning_t159, "W<%s>");
            str(kData_Str_PlgSetPlugInID_t159, "set");
            str(kData_Str_PlgNotFound_t159, "M<%d>");
            const uint32_t table = kData_PlugInTable_t159;
            const uint32_t a = kObj159, b = kObj159 + 0x40u, c = kObj159 + 0x80u;
            auto seed = [&](uint32_t current, int32_t count, uint32_t flag)
            {
                w.again();
                put32(table, current);
                put32(table + 4u, static_cast<uint32_t>(count));
                put32(table + 8u, a);
                put32(table + 12u, b);
                put32(table + 16u, c);
                put32(table + 0x4Cu, flag);
                put32(a, 5u);
                put32(b, 0xFFFFFFFEu);
                put32(c, 7u);
                put32(a + 0x18u, stubAddress(0));
                put32(b + 0x18u, stubAddress(1));
                put32(c + 0x18u, stubAddress(2));
            };
            auto call = [&](uint64_t id) { invoke<&AxlPlgSetPlugInID>(w.env, guest, kAddr_AxlPlgSetPlugInID, id); };
            seed(a, 3, 0u);
            call(7u);
            GA2T_CHECK(stubs().seen.size() == 1u && w.out().empty());
            if (stubs().seen.size() == 1u)
            {
                const Seen &s = stubs().seen[0];
                GA2T_CHECK(s.stub == 2u && s.a0 == c && s.a1 == table && s.a2 == 2u && s.sp == kStack - 0x10u - kCalloutGap);
                GA2T_CHECK(!guest || (s.frame[0] == pattern(16u) && s.frame[1] == kReturn));
            }
            GA2T_CHECK(get32(table) == c && get32(table + 0x4Cu) == 0u);
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            // already current and the flag clear: nothing
            seed(a, 3, 0u);
            call(5u);
            GA2T_CHECK(stubs().seen.empty() && get32(table) == a);
            // already current with the flag set: called again, flag cleared
            seed(a, 3, 1u);
            call(5u);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].stub == 0u && get32(table + 0x4Cu) == 0u);
            // a negative id matches the sign-extended word; flag set and another entry current
            seed(a, 3, 9u);
            call(0xFFFFFFFFFFFFFFFEull);
            GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == b && stubs().seen[0].a2 == 1u);
            GA2T_CHECK(get32(table) == b && get32(table + 0x4Cu) == 0u);
            // the whole register is compared
            seed(a, 3, 0u);
            call(0xFFFFFFFEull);
            GA2T_CHECK(stubs().seen.empty() && w.out() == "W<set>M<-2>" && get32(table) == a);
            seed(a, 2, 0u);
            call(7u);
            GA2T_CHECK(stubs().seen.empty() && w.out() == "W<set>M<7>" && w.quiet());
            seed(a, 0, 1u);
            call(5u);
            GA2T_CHECK(stubs().seen.empty() && w.out() == "W<set>M<5>" && get32(table + 0x4Cu) == 1u);
            seed(a, -1, 1u);
            call(5u);
            GA2T_CHECK(stubs().seen.empty() && w.out() == "W<set>M<5>");
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159PlugIn);

    // ---- effectmodel.c ----
    namespace
    {
        void seedEffectStrings()
        {
            str(kData_Str_EffectAssert_t159, "E<%s:%u:%s:%s>");
            str(kData_Str_EffectFile_t159, "e");
            str(kData_Str_EffectUpdateFrame_t159, "update");
            str(kData_Str_EffectNotNull_t159, "nn");
            str(kData_Str_EffectCalcKey_t159, "calc");
            str(kData_Str_EffectFalse_t159, "no");
        }
        using Matrix = std::vector<float>;
        void putMatrix(uint32_t address, const Matrix &m) { std::memcpy(mem(address), m.data(), 64u); }
        Matrix getMatrix(uint32_t address)
        {
            Matrix m(16);
            std::memcpy(m.data(), mem(address), 64u);
            return m;
        }
        // world row i = sum over k of parent row k * local[i][k] (small integers: exact)
        Matrix matrixProduct(const Matrix &parent, const Matrix &local)
        {
            Matrix m(16, 0.0f);
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                    for (int k = 0; k < 4; ++k)
                        m[4 * i + j] += parent[4 * k + j] * local[4 * i + k];
            return m;
        }
    }

    int runW159UpdateFrame()
    {
        const int before = counters().failures;
        const uint32_t line = disc(1668u, 1677u, 1668u, 1677u, 1677u); // 0x684 / 0x68D
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedEffectStrings();
            const uint32_t root = kArray159, sibling = kArray159 + 0x100u, child = kArray159 + 0x200u;
            const uint32_t matrix = kOther159;
            Rng rng(1591);
            auto random = [&]
            {
                Matrix m(16);
                for (float &v : m)
                    v = static_cast<float>(static_cast<int>(rng.below(7u)) - 3);
                return m;
            };
            const Matrix parent = random(), a = random(), b = random(), c = random();
            auto seed = [&]
            {
                std::memset(mem(kArray159), 0, 0x300u);
                putMatrix(matrix, parent);
                putMatrix(root + 0x30u, a);
                putMatrix(sibling + 0x30u, b);
                putMatrix(child + 0x30u, c);
                put32(root + 0x18u, sibling);
                put32(sibling + 0x20u, child);
                put32(kObj159 + 0xCu, root);
            };
            auto call = [&](uint64_t clump)
            {
                return invoke<&EffectModelClumpUpdateFrame>(w.env, guest, kAddr_EffectModelClumpUpdateFrame, clump,
                                                            gptr<float>(matrix));
            };
            seed();
            GA2T_CHECK(call(kObj159) == 1u && w.out().empty() && w.quiet());
            GA2T_CHECK(getMatrix(root + 0x70u) == matrixProduct(parent, a));
            GA2T_CHECK(getMatrix(sibling + 0x70u) == matrixProduct(parent, b));
            GA2T_CHECK(getMatrix(child + 0x70u) == matrixProduct(matrixProduct(parent, b), c));
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            // no clump: the assertion, then the root word at 0xc
            w.again();
            seed();
            put32(0xCu, child);
            GA2T_CHECK(call(0u) == 1u);
            GA2T_CHECK(w.out() == "E<e:" + std::to_string(line) + ":update:nn>" &&
                       w.broke(kAddr_EffectModelClumpUpdateFrame + 0x44u));
            GA2T_CHECK(getMatrix(child + 0x70u) == matrixProduct(parent, c));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159UpdateFrame);

    namespace
    {
        struct Key
        {
            uint16_t type, time;
            float value, in, out; // in: +8 (arriving tangent), out: +0xc (leaving tangent)
        };
        float sec(uint16_t time) { return static_cast<float>(time) / 60.0f; }
        // Independent model of the listing's evaluation; `assertion` is set for a type above 2.
        float model(const std::vector<Key> &keys, float t, bool &assertion)
        {
            assertion = false;
            const int n = static_cast<int>(keys.size());
            int found = 0;
            if (n != 1 && !(t <= sec(keys[0].time)))
            {
                if (sec(keys[n - 1].time) <= t)
                    found = n - 1;
                else
                {
                    int low = 0, high = n - 1;
                    for (;;)
                    {
                        const int middle = (low + high) / 2;
                        found = middle;
                        if (t < sec(keys[middle].time))
                            high = middle - 1;
                        else if (sec(keys[middle].time) < t)
                            low = middle + 1;
                        else
                            break;
                        if (high < low)
                        {
                            found = low;
                            break;
                        }
                    }
                }
            }
            const Key &k = keys[found];
            if (found == 0 || (found == n - 1 && sec(k.time) <= t))
                return k.value;
            const Key &p = keys[found - 1];
            const float span = sec(k.time) - sec(p.time);
            const float u = (t - sec(p.time)) / span;
            if (k.type == 0)
                return p.value + (k.value - p.value) * u;
            if (k.type == 2)
                return p.value;
            if (k.type != 1)
            {
                assertion = true;
                return 0.0f;
            }
            float leave = p.out, arrive = k.in;
            if (found > 1)
                leave = leave * (span / (sec(k.time) - sec(keys[found - 2].time)));
            if (found < n - 1)
                arrive = arrive * (span / (sec(keys[found + 1].time) - sec(p.time)));
            const float u2 = u * u;
            const float u3 = u * u2;
            const float h1 = ((u3 + u3) - u2 * 3.0f) + 1.0f;
            const float h2 = u3 * -2.0f + u2 * 3.0f;
            const float h3 = (u3 - (u2 + u2)) + u;
            const float h4 = u3 - u2;
            float sum = h1 * p.value + h2 * k.value;
            sum = sum + h3 * leave;
            sum = sum + h4 * arrive;
            return sum;
        }
    }

    int runW159CalcKey()
    {
        const int before = counters().failures;
        const uint32_t line = disc(526u, 527u, 526u, 527u, 527u); // 0x20E / 0x20F
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            seedEffectStrings();
            const uint32_t chan = kObj159, records = kArray159, out = kOther159;
            auto evaluate = [&](const std::vector<Key> &keys, float t)
            {
                w.again();
                put16(chan + 2u, static_cast<uint16_t>(keys.size()));
                for (uint32_t i = 0; i < keys.size(); ++i)
                {
                    const uint32_t r = records + 16u * i;
                    put16(r, keys[i].type);
                    put16(r + 2u, keys[i].time);
                    put32(r + 4u, floatBitsOf(keys[i].value));
                    put32(r + 8u, floatBitsOf(keys[i].in));
                    put32(r + 12u, floatBitsOf(keys[i].out));
                }
                put32(out, 0x7fc00001u);
                invoke<&_CalcChannelKey_C00637>(w.env, guest, kAddr__CalcChannelKey_C00637, gptr<float>(out), gptr<void>(chan),
                                                gptr<void>(records), t);
                bool assertion = false;
                const float expected = model(keys, t, assertion);
                GA2T_CHECK(get32(out) == floatBitsOf(expected));
                if (assertion)
                    GA2T_CHECK(w.out() == "E<e:" + std::to_string(line) + ":calc:no>" &&
                               w.broke(kAddr__CalcChannelKey_C00637 + 0x30Cu));
                else
                    GA2T_CHECK(w.out().empty() && w.quiet());
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                return floatOf(get32(out));
            };
            // fixed cases, values by hand
            const std::vector<Key> line2{{0, 0, 2.0f, 0.0f, 0.0f}, {0, 60, 6.0f, 0.0f, 0.0f}, {2, 120, 9.0f, 0.0f, 0.0f},
                                         {3, 180, 1.0f, 0.0f, 0.0f}, {0, 240, 4.0f, 0.0f, 0.0f}};
            GA2T_CHECK(evaluate(line2, -1.0f) == 2.0f);
            GA2T_CHECK(evaluate(line2, 0.0f) == 2.0f);
            GA2T_CHECK(evaluate(line2, 0.5f) == 4.0f);
            GA2T_CHECK(evaluate(line2, 1.0f) == 6.0f);
            GA2T_CHECK(evaluate(line2, 1.5f) == 6.0f);
            GA2T_CHECK(evaluate(line2, 2.5f) == 0.0f); // type 3: the assertion, *out stays 0
            GA2T_CHECK(evaluate(line2, 4.0f) == 4.0f);
            GA2T_CHECK(evaluate(line2, 9.0f) == 4.0f);
            GA2T_CHECK(evaluate({{7, 30, 5.0f, 0.0f, 0.0f}}, 3.0f) == 5.0f);
            // hermite with zero tangents at the middle of its span
            GA2T_CHECK(evaluate({{0, 0, 2.0f, 0.0f, 0.0f}, {1, 60, 6.0f, 0.0f, 0.0f}}, 0.5f) == 4.0f);
            Rng rng(1592);
            for (int round = 0; round < 1500; ++round)
            {
                std::vector<Key> keys(1u + rng.below(7u));
                uint16_t time = static_cast<uint16_t>(rng.below(30u));
                for (Key &k : keys)
                {
                    k.type = static_cast<uint16_t>(rng.below(16u) == 0u ? 3u + rng.below(3u) : rng.below(3u));
                    k.time = time;
                    time = static_cast<uint16_t>(time + 1u + rng.below(50u));
                    k.value = static_cast<float>(static_cast<int>(rng.below(2001u)) - 1000) / 7.0f;
                    k.in = static_cast<float>(static_cast<int>(rng.below(2001u)) - 1000) / 11.0f;
                    k.out = static_cast<float>(static_cast<int>(rng.below(2001u)) - 1000) / 13.0f;
                }
                const float t = rng.below(4u) == 0u ? sec(keys[rng.below(static_cast<uint32_t>(keys.size()))].time)
                                                    : static_cast<float>(rng.below(400u)) / 61.0f;
                evaluate(keys, t);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159CalcKey);

    // ---- sce ----
    int runW159GsImr()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            GsPutIMR(0x1234u);
            w.again();
            GA2T_CHECK(invoke<&Sce_SwapGsImr_C05126>(w.env, guest, kAddr_Sce_SwapGsImr_C05126, uint64_t{0x7F00u}) == 0x1234u);
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
            w.again();
            GA2T_CHECK(invoke<&Sce_GetGsImr_C05127>(w.env, guest, kAddr_Sce_GetGsImr_C05127) == 0x7F00u);
            GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159GsImr);

    int runW159CopyArgs()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            const uint32_t area = kArray159, name = kText159, argv = kObj159, texts = kText159 + 0x100u;
            const uint32_t number = 0xF0u, handler = stubAddress(0);
            auto run = [&](int64_t count, int64_t expectedCount)
            {
                w.again();
                std::memset(mem(area), 0xee, 0x200u);
                put32(kData_Word_KernelArgBase_t159, area);
                put32(kData_Syscall_CopyPatch_t159, number);
                put32(kData_Syscall_CopyPatch_t159 + 4u, handler);
                w.env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, number, 0u);
                str(name, "boot");
                std::vector<std::string> strings{"boot"};
                uint32_t at = texts;
                for (uint32_t i = 0; i < 20u; ++i)
                {
                    const std::string arg = i == 2u ? std::string() : "a" + std::to_string(i);
                    put32(argv + 4u * i, at);
                    str(at, arg.c_str());
                    at += static_cast<uint32_t>(arg.size()) + 1u;
                    if (static_cast<int64_t>(i) < expectedCount)
                        strings.push_back(arg);
                }
                const uint64_t got = invoke<&Sce_CopyArgsToKernel_C05979>(
                    w.env, guest, kAddr_Sce_CopyArgsToKernel_C05979, uint64_t{name}, count, gptr<void>(argv));
                GA2T_CHECK(got == area + 0x40u);
                uint32_t found = 0u;
                GA2T_CHECK(w.env.scope.runtime.findEeSyscallOverride(number, found) && found == handler);
                uint32_t next = area + 0x40u;
                for (uint32_t i = 0; i < strings.size(); ++i)
                {
                    GA2T_CHECK(get32(area + 4u * i) == next);
                    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(next)), strings[i].c_str()) == 0);
                    next += static_cast<uint32_t>(strings[i].size()) + 1u;
                }
                if (strings.size() < 16u)
                    GA2T_CHECK(get32(area + 4u * static_cast<uint32_t>(strings.size())) == 0xeeeeeeeeu);
                GA2T_CHECK(*mem(next) == 0xeeu);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                w.env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, number, 0u);
            };
            run(3, 3);
            run(0, 0);
            run(-1, 0);
            run(1, 1);
            run(15, 15);
            run(16, 15);
            run(0x100000000ll, 15); // the whole register is compared
            run(INT64_MIN, 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159CopyArgs);

    int runW159PendingResult()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            auto &scheduler = w.env.scope.runtime.eeScheduler();
            const uint32_t pendingOut = kObj159, valueOut = kObj159 + 4u;
            int sema = 0, owner = 0;
            auto run = [&](uint32_t pending, int count, uint64_t poll, uint64_t out1, uint64_t out2, bool badSema = false)
            {
                w.again();
                sema = scheduler.createSemaphore(count, 4, 0u, 0u);
                owner = scheduler.createSemaphore(0, 4, 0u, 0u);
                GA2T_CHECK(sema > 0 && owner > 0);
                put32(kData_Word_ResultPending_t159, pending);
                put32(kData_Word_ResultSema_t159, badSema ? 0x7fffu : static_cast<uint32_t>(sema));
                put32(kData_Word_ResultSemaOwner_t159, static_cast<uint32_t>(owner));
                put32(kData_Word_ResultValue_t159, 0xabcd0123u);
                put32(pendingOut, 0x11111111u);
                put32(valueOut, 0x22222222u);
                const uint64_t got = invoke<&Sce_TakePendingResult_C05352>(
                    w.env, guest, kAddr_Sce_TakePendingResult_C05352, poll, out1, out2);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                return static_cast<int32_t>(got);
            };
            GA2T_CHECK(run(0u, 1, 1u, pendingOut, valueOut) == -1);
            GA2T_CHECK(get32(pendingOut) == 0x11111111u && get32(valueOut) == 0x22222222u);
            GA2T_CHECK(scheduler.semaphore(sema)->count == 1 && scheduler.semaphore(owner)->count == 0);
            for (const uint64_t poll : {uint64_t{1}, uint64_t{0}})
            {
                GA2T_CHECK(run(0x55u, 1, poll, pendingOut, valueOut) == 1);
                GA2T_CHECK(get32(pendingOut) == 0x55u && get32(valueOut) == 0xabcd0123u);
                GA2T_CHECK(get32(kData_Word_ResultPending_t159) == 0u);
                GA2T_CHECK(scheduler.semaphore(sema)->count == 0 && scheduler.semaphore(owner)->count == 1);
            }
            // the poll fails and the caller polls: not taken
            for (const uint64_t poll : {uint64_t{1}, uint64_t{0x100000000ull}})
            {
                GA2T_CHECK(run(0x55u, 0, poll, pendingOut, valueOut) == 0);
                GA2T_CHECK(get32(pendingOut) == 0x55u && get32(valueOut) == 0x22222222u);
                GA2T_CHECK(get32(kData_Word_ResultPending_t159) == 0x55u && scheduler.semaphore(owner)->count == 0);
            }
            GA2T_CHECK(run(0x55u, 0, 1u, 0u, 0u) == 0 && get32(pendingOut) == 0x11111111u);
            // the poll fails and the caller waits (an unknown semaphore: both calls return at once)
            GA2T_CHECK(run(0x66u, 0, 0u, pendingOut, 0u, true) == 1);
            GA2T_CHECK(get32(pendingOut) == 0x66u && get32(valueOut) == 0x22222222u);
            GA2T_CHECK(get32(kData_Word_ResultPending_t159) == 0u && scheduler.semaphore(owner)->count == 1);
            GA2T_CHECK(run(0x66u, 1, 1u, 0u, valueOut) == 1 && get32(valueOut) == 0xabcd0123u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159PendingResult);

    int runW159RpcDone()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            str(kData_Str_RpcNotBusy_t159, "Q<>");
            const uint32_t cd = kData_Sif_ClientData_t159, serve = kObj159, record = kArray159;
            auto run = [&](uint32_t pointer, bool busy, uint32_t head, uint32_t index, uint32_t entry, uint32_t quiet)
            {
                w.again();
                put32(kData_Word_RpcPending_t159, pointer);
                put32(kData_Word_RpcIndex_t159, index);
                put32(kData_Word_RpcQuiet_t159, quiet);
                put32(cd, busy ? serve : 0u);
                put32(cd + 4u, 3u);
                put32(serve + 0x10u, 1u);
                put32(serve + 0x18u, 3u);
                std::memset(mem(record), 0, 0x40u);
                put32(record, head);
                put32(record + 4u + 4u * index, entry);
                const uint64_t got = invoke<&Sce_ScreamRpcDone_C05379>(w.env, guest, kAddr_Sce_ScreamRpcDone_C05379);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                return static_cast<int32_t>(got);
            };
            GA2T_CHECK(run(0u, true, 0u, 0u, 0u, 0u) == 1 && w.out().empty());
            GA2T_CHECK(run(record, true, 0xFFFFFFFFu, 2u, 0xFFFFFFFFu, 0u) == 0 && w.out().empty());
            GA2T_CHECK(get32(kData_Word_RpcPending_t159) == record);
            GA2T_CHECK(run(record, false, 0xFFFFFFFFu, 2u, 0xFFFFFFFFu, 0u) == 1 && w.out().empty());
            GA2T_CHECK(get32(kData_Word_RpcPending_t159) == 0u);
            GA2T_CHECK(run(record, false, 0xFFFFFFFFu, 3u, 7u, 0u) == 0 && w.out() == "Q<>");
            GA2T_CHECK(get32(kData_Word_RpcPending_t159) == record);
            GA2T_CHECK(run(record, false, 1u, 0u, 0xFFFFFFFFu, 0u) == 0 && w.out() == "Q<>");
            GA2T_CHECK(run(record, false, 1u, 0u, 0xFFFFFFFFu, 1u) == 0 && w.out().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159RpcDone);

    int runW159Snprintf()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            const uint32_t dest = kOther159, format = kText159, text = kText159 + 0x80u;
            str(format, "%d,%s,%x,%u,%d!");
            str(text, "hey");
            const std::string full = "-4,hey,beef,7,12!";
            auto run = [&](uint64_t size)
            {
                w.again();
                std::memset(mem(dest), 0x7a, 0x80u);
                const uint64_t got = invoke<&Libc_snprintf>(
                    w.env, guest, kAddr_Libc_snprintf, gptr<void>(dest), size, gptr<const char>(format),
                    static_cast<uint64_t>(int64_t{-4}), uint64_t{text}, uint64_t{0xbeef}, uint64_t{7}, uint64_t{12}, 1.0f,
                    2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f);
                GA2T_CHECK(static_cast<int32_t>(got) == static_cast<int32_t>(full.size()));
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                const uint32_t frame = kStack - 0xC0u;
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x98u) == static_cast<uint64_t>(int64_t{-4}));
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0xB8u) == 12u);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(::ga2::load<uint32_t>(frame + 0x78u + 4u * i) == floatBitsOf(static_cast<float>(i + 1u)));
                GA2T_CHECK(!guest || ::ga2::load<uint64_t>(frame + 0x68u) == kReturn);
                return std::string(reinterpret_cast<const char *>(mem(dest)), 0x40u);
            };
            auto expect = [&](const std::string &head) { return head + std::string(0x40u - head.size(), 'z'); };
            const std::string nul(1u, '\0');
            GA2T_CHECK(run(64u) == expect(full + nul));
            GA2T_CHECK(run(6u) == expect(full.substr(0, 5) + nul));
            GA2T_CHECK(run(1u) == expect(nul));
            GA2T_CHECK(run(0u) == expect(""));
            GA2T_CHECK(run(0x100000000ull) == expect(full + nul));
            GA2T_CHECK(w.out().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159Snprintf);

    int runW159ScriptElement()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                break;
            str(kData_Str_Script_t159, "S<%s>");
            str(kData_Str_ScriptRmb_t159, "R<%d-%d>");
            str(kData_Str_ScriptNext_t159, "N<%d>");
            const uint32_t table = kObj159, entries = kArray159, elements = kOther159;
            std::memset(mem(entries), 0, 0x38u * 4u);
            put32(table + 4u, entries);
            put32(table + 8u, entries + 0x38u * 3u);
            const uint32_t keys[3][2]{{1u, 2u}, {0xFFFFFFFFu, 5u}, {1u, 3u}};
            for (uint32_t e = 0; e < 3u; ++e)
            {
                put32(entries + 0x38u * e, keys[e][0]);
                put32(entries + 0x38u * e + 4u, keys[e][1]);
            }
            // entry 1 has the three lists, 4 elements each, at +0xc, +0x1c, +0x2c
            const uint32_t types[4]{0u, 1u, 2u, 3u};
            for (uint32_t list = 0; list < 3u; ++list)
            {
                const uint32_t begin = elements + 0x100u * list;
                put32(entries + 0x38u + 0xCu + 0x10u * list, begin);
                put32(entries + 0x38u + 0x10u + 0x10u * list, begin + 0x24u * 4u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    std::memset(mem(begin + 0x24u * i), 0, 0x24u);
                    put32(begin + 0x24u * i, types[i]);
                }
                str(begin + 4u, "hi");
                put32(begin + 0x24u + 4u, 0xFFFE0009u);
                put32(begin + 0x24u * 3u + 4u, 41u + list);
            }
            auto call = [&](int64_t kind, int64_t key0, int64_t key1, int64_t index)
            {
                w.again();
                const uint64_t got = invoke<&Game_FindScriptElement_C03259>(
                    w.env, guest, kAddr_Game_FindScriptElement_C03259, gptr<void>(table), kind, key0, key1, index);
                GA2T_CHECK(!guest || (w.env.preserved() && get(w.env.ctx, 29u) == kStack));
                return static_cast<uint32_t>(got);
            };
            for (int64_t kind = 0; kind < 3; ++kind)
            {
                const uint32_t begin = elements + 0x100u * static_cast<uint32_t>(kind);
                const int64_t base = kind == 0 ? 0 : 1;
                GA2T_CHECK(call(kind, -1, 5, base) == begin && w.out() == "S<hi>");
                GA2T_CHECK(call(kind, -1, 5, base + 1) == begin + 0x24u && w.out() == "R<-2-9>");
                GA2T_CHECK(call(kind, -1, 5, base + 2) == begin + 0x48u && w.out().empty());
                GA2T_CHECK(call(kind, -1, 5, base + 3) == begin + 0x6Cu && w.out() == "N<" + std::to_string(41 + kind) + ">");
                GA2T_CHECK(call(kind, -1, 5, base + 4) == 0u && w.out().empty());
                GA2T_CHECK(call(kind, -1, 5, base - 1) == 0u && w.out().empty());
                GA2T_CHECK(call(kind, -1, 5, -5) == 0u);
                GA2T_CHECK(call(kind, -1, 5, base + 0x80000000ll) == 0u);
            }
            // kind 0 compares the whole index; kinds 1 and 2 decrement its low word
            GA2T_CHECK(call(0, -1, 5, 0x100000000ll) == 0u);
            GA2T_CHECK(call(1, -1, 5, 0x100000002ll) == elements + 0x124u);
            GA2T_CHECK(call(3, -1, 5, 1) == 0u);
            GA2T_CHECK(call(-1, -1, 5, 1) == 0u);
            GA2T_CHECK(call(0x100000000ll, -1, 5, 1) == 0u);
            // key misses: absent, half matching, and upper bits
            GA2T_CHECK(call(0, 9, 9, 0) == 0u);
            GA2T_CHECK(call(0, -1, 2, 0) == 0u);
            GA2T_CHECK(call(0, 0xFFFFFFFFll, 5, 0) == 0u);
            GA2T_CHECK(call(0, -1, 0x100000005ll, 0) == 0u && w.out().empty());
            // entry 2 exists with empty lists; an empty table
            GA2T_CHECK(call(0, 1, 3, 0) == 0u);
            put32(table + 8u, entries);
            GA2T_CHECK(call(0, 1, 2, 0) == 0u && w.out().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW159ScriptElement);
}
GA2_END_DISC_NS
