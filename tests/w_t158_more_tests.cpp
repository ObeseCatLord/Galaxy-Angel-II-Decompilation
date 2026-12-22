// t158: art-free tests of AxlFrameDetach (C04868), the sphere classification (C03686) with their failing assertion arms,
// the two map insert_unique (C06485, C06600) and _sendDataToIPU (C05241).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t154.h"
#include "ga2/data_addr_wave_t158.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kReent158 = 0x00900000u, kOut158 = 0x00901000u, kBuffer158 = 0x00902000u;
        constexpr uint32_t kObjects158 = 0x00910000u;

        uint32_t get158m(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void put158m(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        uint64_t sign158(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct CtxRestore158
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxRestore158() { ::ga2::g_env.ctx = old; }
        };

        // stdout as a string stream, and an assertion's strings at their addresses: the format prints all four other arguments.
        void seedPrint158(uint32_t format, uint32_t file, uint32_t function, uint32_t expression)
        {
            std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            put158m(kData_Word_MbCurMax_t151, 1u);
            put158m(kData_Ptr_Reent_t151, kReent158);
            std::memset(mem(kReent158), 0, 0x100u);
            put158m(kReent158 + 8u, kOut158);
            put158m(kReent158 + 0x38u, 1u);
            std::memset(mem(kOut158), 0, 0x60u);
            put158m(kOut158, kBuffer158);
            put158m(kOut158 + 8u, 0x400u);
            put16(kOut158 + 0xcu, 0x208u);
            put16(kOut158 + 0xeu, 1u);
            put158m(kOut158 + 0x10u, kBuffer158);
            put158m(kOut158 + 0x14u, 0x400u);
            std::memcpy(mem(format), "%s,%d,%s,%s;", 13u);
            std::memcpy(mem(file), "File", 5u);
            std::memcpy(mem(function), "Func", 5u);
            std::memcpy(mem(expression), "Expr", 5u);
        }
        std::string printed158()
        {
            const uint32_t end = get158m(kOut158);
            return end < kBuffer158 ? std::string() : std::string(reinterpret_cast<const char *>(mem(kBuffer158)), end - kBuffer158);
        }
    }

    // ---------------------------------------------------------------- C04868
    int runW158FrameDetach()
    {
        const int before = counters().failures;
        CtxRestore158 restore;
        constexpr uint32_t kParent = kObjects158, kA = kObjects158 + 0x100u, kB = kObjects158 + 0x200u,
                           kC = kObjects158 + 0x300u, kD = kObjects158 + 0x400u;
        const auto seed = [&] {
            std::memset(mem(kObjects158), 0, 0x500u);
            put158m(kParent + 0x20u, kA);
            put158m(kParent + 0x1cu, 0x1111u);
            const uint32_t nodes[] = {kA, kB, kC};
            for (unsigned i = 0; i < 3u; ++i)
            {
                put158m(nodes[i] + 0x10u, kParent);
                put158m(nodes[i] + 0x14u, 0x2000u + i);
                put158m(nodes[i] + 0x0cu, 0x3000u + i);
                put158m(nodes[i] + 0x18u, i < 2u ? nodes[i + 1u] : 0u);
            }
        };
        const auto detached = [&](uint32_t node) {
            return get158m(node + 0x10u) == 0u && get158m(node + 0x14u) == 0xffffffffu && get158m(node + 0x0cu) == 0xffffffffu &&
                   get158m(node + 0x18u) == 0u;
        };
        for (const bool guest : {true, false})
        {
            const auto run = [&](Env &env, uint64_t frame) {
                invoke<&AxlFrameDetach>(env, guest, kAddr_AxlFrameDetach, frame);
                if (guest)
                {
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kReturn);
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            };
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            // the first child
            seed();
            env.prepare();
            run(env, kA);
            GA2T_CHECK(detached(kA) && get158m(kParent + 0x20u) == kB && get158m(kParent + 0x1cu) == 0x2000u);
            GA2T_CHECK(get158m(kB + 0x14u) == 0x2001u && get158m(kB + 0x18u) == kC);
            // the middle and the last child: the previous sibling takes next and the +0x14 word
            seed();
            env.prepare();
            run(env, kB);
            GA2T_CHECK(detached(kB) && get158m(kA + 0x18u) == kC && get158m(kA + 0x14u) == 0x2001u);
            GA2T_CHECK(get158m(kParent + 0x20u) == kA && get158m(kParent + 0x1cu) == 0x1111u);
            seed();
            env.prepare();
            run(env, kC);
            GA2T_CHECK(detached(kC) && get158m(kB + 0x18u) == 0u && get158m(kB + 0x14u) == 0x2002u);
            // not in the list: nothing is written
            seed();
            put158m(kD + 0x10u, kParent);
            put158m(kD + 0x14u, 7u);
            env.prepare();
            run(env, kD);
            GA2T_CHECK(get158m(kD + 0x10u) == kParent && get158m(kD + 0x14u) == 7u && get158m(kA + 0x18u) == kB);
            // no parent: nothing
            seed();
            put158m(kA + 0x10u, 0u);
            env.prepare();
            run(env, kA);
            GA2T_CHECK(get158m(kA + 0x14u) == 0x2000u && get158m(kParent + 0x20u) == kA);
            // upper bits: the frame is compared as a whole register, so the first child does not match, nor does any sibling
            seed();
            env.prepare();
            run(env, 0x100000000ull + kA);
            GA2T_CHECK(get158m(kA + 0x10u) == kParent && get158m(kParent + 0x20u) == kA && get158m(kC + 0x18u) == 0u);

            // the assertion on a null frame: printf, break, then the code goes on with the object at address 0
            seed();
            std::memset(mem(0u), 0, 0x40u);
            seedPrint158(kData_Str_AssertFmt_C04868_t158, kData_Str_AssertFile_C04868_t158, kData_Str_AssertFunc_C04868_t158,
                         kData_Str_AssertExpr_C04868_t158);
            put158m(0x10u, kParent);
            put158m(0x14u, 0x55u);
            put158m(kParent + 0x20u, 0u); // the first child is the null frame itself
            put158m(0x18u, kB);
            env.prepare();
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_epc = 0u;
            run(env, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(printed158() == "File,1799,Func,Expr;");
#else
            GA2T_CHECK(printed158() == "File,1802,Func,Expr;");
#endif
            GA2T_CHECK(env.ctx.cop0_epc == kAddr_AxlFrameDetach + 0x3cu);
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
            GA2T_CHECK(get158m(kParent + 0x20u) == kB && get158m(kParent + 0x1cu) == 0x55u);
            GA2T_CHECK(get158m(0x10u) == 0u && get158m(0x14u) == 0xffffffffu && get158m(0x0cu) == 0xffffffffu &&
                       get158m(0x18u) == 0u);
            std::memset(mem(0u), 0, 0x40u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158FrameDetach);

    // ---------------------------------------------------------------- C03686
    int runW158ClassifySphere()
    {
        const int before = counters().failures;
        CtxRestore158 restore;
        constexpr uint32_t kSelf = kObjects158, kSphere = kObjects158 + 0x100u, kNode = kObjects158 + 0x200u,
                           kPlanes = kObjects158 + 0x400u;
        // the matrix rows (vf4..vf7) and the centre; world = x * r0 + y * r1 + z * r2 + 1 * r3
        const float rows[4][4] = {{1.0f, 2.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 3.0f, 0.0f}, {4.0f, 0.0f, 1.0f, 0.0f},
                                  {10.0f, 20.0f, 30.0f, 1.0f}};
        const float centre[3] = {1.5f, -2.0f, 0.5f};
        float world[4];
        for (unsigned l = 0; l < 4u; ++l)
            world[l] = ((rows[0][l] * centre[0] + rows[1][l] * centre[1]) + rows[2][l] * centre[2]) + rows[3][l] * 1.0f;
        for (const bool guest : {true, false})
            for (const int assertion : {0, 1, 2})
                for (const float radius : {100.0f, 0.5f})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    std::memset(mem(kObjects158), 0, 0x600u);
                    std::memset(mem(0u), 0, 0x200u);
                    const uint32_t self = assertion == 1 ? 0u : kSelf;
                    const uint32_t node = assertion == 2 ? 0u : kNode;
                    put158m(self + 0x10u, node);
                    put158m(self + 0x18u, kSphere);
                    std::memcpy(mem(kSphere + 0x18u), centre, sizeof centre);
                    std::memcpy(mem(kSphere + 0x24u), &radius, 4u);
                    std::memcpy(mem(node + 0x70u), rows, sizeof rows);
                    // six planes {nx, ny, nz, d}: normals along +-x, +-y, +-z, all through the origin
                    float planes[6][4]{};
                    for (unsigned p = 0; p < 6u; ++p)
                        planes[p][p / 2u] = (p & 1u) ? -1.0f : 1.0f;
                    std::memcpy(mem(kPlanes), planes, sizeof planes);
                    if (assertion == 1)
                        seedPrint158(kData_Str_AssertFmt_C03686_t158, kData_Str_AssertFile_C03686_t158,
                                     kData_Str_AssertFunc1_C03686_t158, kData_Str_AssertExpr1_C03686_t158);
                    else
                        seedPrint158(kData_Str_AssertFmt_C03686_t158, kData_Str_AssertFile_C03686_t158,
                                     kData_Str_AssertFunc2_C03686_t158, kData_Str_AssertExpr2_C03686_t158);
                    env.prepare();
                    env.ctx.cop0_cause = 0u;
                    env.ctx.cop0_epc = 0u;
                    const uint64_t got = invoke<&Game_ClassifyWorldSphere_C03686>(
                        env, guest, kAddr_Game_ClassifyWorldSphere_C03686, uint64_t{self}, uint64_t{kPlanes});
                    const uint32_t sp = kStack - 0x30u;
                    float stored[4];
                    std::memcpy(stored, mem(sp), sizeof stored);
                    for (unsigned l = 0; l < 4u; ++l)
                        GA2T_CHECK(floatBitsOf(stored[l]) == floatBitsOf(world[l]));
                    GA2T_CHECK(static_cast<int32_t>(got) ==
                               Common_ClassifyAgainstSixPlanes_C00073(gptr<float>(kPlanes), gptr<float>(sp), radius));
                    float vf9[4];
                    _mm_storeu_ps(vf9, env.ctx.vu0_vf[9]);
                    GA2T_CHECK(floatBitsOf(vf9[1]) == floatBitsOf(world[1]) && floatBitsOf(vf9[3]) == floatBitsOf(world[3]));
                    float vf8[4];
                    _mm_storeu_ps(vf8, env.ctx.vu0_vf[8]);
                    GA2T_CHECK(vf8[0] == centre[0] && vf8[1] == centre[1] && vf8[2] == centre[2] && vf8[3] == 1.0f);
                    if (assertion == 0)
                        GA2T_CHECK(printed158().empty() && env.ctx.cop0_epc == 0u);
                    else
                    {
                        GA2T_CHECK(printed158() == (assertion == 1 ? "File,614,Func,Expr;" : "File,549,Func,Expr;"));
                        GA2T_CHECK(env.ctx.cop0_epc ==
                                   kAddr_Game_ClassifyWorldSphere_C03686 + (assertion == 1 ? 0x48u : 0xa4u));
                        GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
                    }
                    if (guest)
                    {
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x10u) == pattern(16u));
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x18u) == pattern(17u));
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x20u) == pattern(18u));
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x28u) == kReturn);
                        GA2T_CHECK(env.preserved());
                    }
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    std::memset(mem(0u), 0, 0x200u);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158ClassifySphere);

    // ---------------------------------------------------------------- C06485 / C06600
    namespace
    {
        constexpr uint32_t kTree = kObjects158, kHeader = kObjects158 + 0x40u, kResult = kObjects158 + 0x80u,
                           kKey = kObjects158 + 0x1000u, kBlock158 = 0x00a00000u;

        template <auto Fn>
        void mapCase158(uint32_t entry, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seedHeap(kData_Heap_Default_t154, kBlock158, 0x20000u);
            std::memset(mem(kObjects158), 0, 0x2000u);
            put158m(kTree + 4u, kHeader);
            put158m(kHeader + 8u, kHeader);
            put158m(kHeader + 0xcu, kHeader);
            std::map<int32_t, uint32_t> model; // key -> node
            // ascending, descending, between, duplicates at the leftmost, rightmost and inner nodes, signed extremes
            const int32_t keys[] = {50, 60, 70, 40, 30, 55, 65, 30, 70, 50, 65, -1, 0x7fffffff, static_cast<int32_t>(0x80000000u),
                                    -1, static_cast<int32_t>(0x80000000u), 45, 45};
            for (const int32_t key : keys)
            {
                std::memset(mem(kKey), 0, 0x120u);
                put158m(kKey, static_cast<uint32_t>(key));
                put158m(kKey + 4u, static_cast<uint32_t>(key) ^ 0x5a5a5a5au);
                put158m(kResult, 0xdddddddd);
                put158m(kResult + 4u, 0xdddddddd);
                env.prepare();
                const uint64_t got = invoke<Fn>(env, guest, entry, uint64_t{kResult}, gptr<void>(kTree), gptr<const void>(kKey));
                GA2T_CHECK(got == kResult);
                const uint32_t node = get158m(kResult);
                const auto found = model.find(key);
                GA2T_CHECK(get158m(kResult + 4u) == (found == model.end() ? 1u : 0u));
                if (found != model.end())
                    GA2T_CHECK(node == found->second);
                else
                {
                    GA2T_CHECK(node >= kBlock158 && get158m(node + 0x10u) == static_cast<uint32_t>(key));
                    GA2T_CHECK(get158m(node + 0x14u) == (static_cast<uint32_t>(key) ^ 0x5a5a5a5au));
                    model[key] = node;
                }
                if (guest)
                {
                    const uint32_t frame = kStack - 0x60u;
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x40u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x48u) == pattern(17u));
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x50u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
            // the tree in order: walk left children first
            std::vector<int32_t> order;
            const auto walk = [&](const auto &self, uint32_t node) -> void {
                if (node == 0u)
                    return;
                self(self, get158m(node + 8u));
                order.push_back(static_cast<int32_t>(get158m(node + 0x10u)));
                self(self, get158m(node + 0xcu));
            };
            walk(walk, get158m(kHeader + 4u));
            std::vector<int32_t> expect;
            for (const auto &entry2 : model)
                expect.push_back(entry2.first);
            GA2T_CHECK(order == expect);
            GA2T_CHECK(get158m(kHeader + 8u) == model.begin()->second && get158m(kHeader + 0xcu) == model.rbegin()->second);
        }
    }

    int runW158MapInsert()
    {
        const int before = counters().failures;
        CtxRestore158 restore;
        for (const bool guest : {true, false})
        {
            mapCase158<&Game_PairMapInsertUnique_C06485>(kAddr_Game_PairMapInsertUnique_C06485, guest);
            mapCase158<&Game_RecordMapInsertUnique_C06600>(kAddr_Game_RecordMapInsertUnique_C06600, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158MapInsert);

    // ---------------------------------------------------------------- C05241
    int runW158SendToIpu()
    {
        const int before = counters().failures;
        CtxRestore158 restore;
        constexpr uint32_t kWork = 0x00920000u, kTags = (kWork + 0x118fu) & ~0xfu;
        struct Tag
        {
            uint32_t address;
            uint32_t id;
            uint32_t qwc;
        };
        struct Case
        {
            uint32_t source;
            int64_t size;
            std::vector<Tag> tags;
        };
        const Case cases[] = {
            {0x00400000u, 0, {}},
            {0x00400000u, -5, {}},
            {0x00400000u, -0x100000000ll + 0x40, {}}, // the size is tested as a whole register
            {0x00400000u, 0x40, {{0x00400000u, 0u, 4u}}},
            {0x80400000u, 0x41, {{0x00400000u, 0u, 5u}}}, // the address is cut to 28 bits, the count rounds up
            {0x00400000u, 1, {{0x00400000u, 0u, 1u}}},
            {0x00400000u, 0xfff40, {{0x00400000u, 0u, 0xfff4u}}},
            {0x00400000u, 0xfff41, {{0x00400000u, 3u, 0xfff4u}, {0x004fff40u, 0u, 1u}}},
            {0x00400000u, 0x2ffdc0, {{0x00400000u, 3u, 0xfff4u}, {0x004fff40u, 3u, 0xfff4u}, {0x005ffe80u, 0u, 0xfff4u}}},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            for (const uint32_t eie : {0u, 0x10000u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                env.ctx.cop0_status = (env.ctx.cop0_status & ~0x10000u) | eie;
                std::memset(mem(kTags), 0xee, 0x60u);
                const uint64_t got = invoke<&_sendDataToIPU>(env, guest, kAddr__sendDataToIPU, kWork, c.source, c.size);
                // DIntr then EIntr: interrupts end as they started, and EIntr finds them disabled (v0 0)
                GA2T_CHECK(static_cast<int32_t>(got) == 0);
                GA2T_CHECK((env.ctx.cop0_status & 0x10000u) == eie);
                for (size_t i = 0; i < c.tags.size(); ++i)
                {
                    const Tag &t = c.tags[i];
                    const uint64_t word =
                        (static_cast<uint64_t>(t.address) << 32) | (static_cast<uint64_t>(t.id) << 28) | t.qwc;
                    GA2T_CHECK(::ga2::load<uint64_t>(kTags + 0x10u * static_cast<uint32_t>(i)) == word);
                    GA2T_CHECK(get158m(kTags + 0x10u * static_cast<uint32_t>(i) + 8u) == 0xeeeeeeeeu);
                }
                GA2T_CHECK(get158m(kTags + 0x10u * static_cast<uint32_t>(c.tags.size())) == 0xeeeeeeeeu);
                GA2T_CHECK(::ga2::load<uint32_t>(0x1000b430u) == kTags);
                GA2T_CHECK(::ga2::load<uint32_t>(0x1000b420u) == 0u);
                if (guest)
                {
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158SendToIpu);
}
GA2_END_DISC_NS
