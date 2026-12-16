// Art-free tests of the t36 CFixString<64> keyed tree insertions (C06172, C06174, C06343) against an independent model.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_rb_model.h"
#include "w_t36_support.h"

#include <cstdio>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t tree = 0x00900000u, header = 0x00910000u, keySlot = 0x00920000u, resultSlot = 0x00920200u,
                           block = 0x00a00000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;

        using Fn = uint64_t (*)(uint64_t, gptr<void>, uint64_t, uint64_t, gptr<const void>);
        struct Case
        {
            Fn fn;
            uint32_t entry, jr;
        };

        void checkTree(Model<std::string> &m, uint32_t count)
        {
            bool ok = get32(tree + 8u) == count && get32(header + 4u) == m.root() && get32(header + 8u) == m.leftmost() &&
                      get32(header + 0xcu) == m.rightmost();
            for (const auto &[addr, n] : m.nodes)
            {
                if (addr == header)
                    continue;
                const std::string &key = m.keys[addr];
                ok = ok && get32(addr) == n.color && get32(addr + 4u) == n.parent && get32(addr + 8u) == n.left &&
                     get32(addr + 0xcu) == n.right;
                // the copied key: the string bytes (length + 1), the vtable at +0x44, the length byte at +0x41 and
                // the word at +0x48 of the 0x10 offset value
                ok = ok && std::memcmp(mem(addr + 0x10u), key.c_str(), key.size() + 1u) == 0 &&
                     get32(addr + 0x10u + 0x44u) == kData_Vtbl_FixString64 &&
                     ::ga2::load<uint8_t>(addr + 0x10u + 0x41u) == key.size() && get32(addr + 0x10u + 0x48u) == 0x5a5a0000u + key.size();
            }
            GA2T_CHECK(ok);
        }

        void insertAll(const Case &c, const std::string *keys, unsigned n, bool guest, R5900Context &ctx)
        {
            Model<std::string> m;
            m.header = header;
            m.nodes[header] = Node{0u, 0u, header, header};
            for (unsigned i = 0; i < n; ++i)
            {
                bool left = true;
                const uint32_t parent = m.find(keys[i], left);
                std::memset(mem(keySlot), 0, 0x60);
                std::memcpy(mem(keySlot), keys[i].c_str(), keys[i].size() + 1u);
                ::ga2::store<uint8_t>(keySlot + 0x41u, static_cast<uint8_t>(keys[i].size()));
                put32(keySlot + 0x48u, 0x5a5a0000u + static_cast<uint32_t>(keys[i].size()));
                put32(resultSlot, 0xfeedu);
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                set(ctx, 31u, returnAddress);
                for (unsigned r = 16; r <= 21; ++r)
                    set(ctx, r, 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
                set(ctx, 4u, 0x00000007'00000000ull | resultSlot);
                set(ctx, 5u, tree);
                set(ctx, 6u, 0u);
                set(ctx, 7u, parent);
                set(ctx, 8u, keySlot);
                ctx.pc = guest ? c.entry : 0u;
                ctx.branch_pc = 0x123456u;
                ::ga2::g_env.ctx = &ctx;
                const uint64_t result = 0x00000007'00000000ull | resultSlot;
                const uint64_t ret = c.fn(result, gptr<void>(tree), 0u, parent, gptr<const void>(keySlot));
                GA2T_CHECK(ret == result);
                const uint32_t node = get32(resultSlot);
                GA2T_CHECK(node >= block && node < block + 0x2000u);
                m.insert(node, parent, left, keys[i]);
                checkTree(m, i + 1u);
                if (guest)
                {
                    GA2T_CHECK(get(ctx, 2u) == result && get(ctx, 3u) == sx(i + 1u));
                    for (unsigned r = 16; r <= 21; ++r)
                    {
                        const uint64_t v = 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r;
                        GA2T_CHECK(get(ctx, r) == v);
                        GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x40u + (r == 16 ? 0u : 8u * (r - 16))) == v);
                    }
                    GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == returnAddress);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == c.entry + c.jr &&
                               !ctx.in_delay_slot);
                }
            }
        }
    }

    int runWT36FixStringTreeTests()
    {
        std::fprintf(stderr, "[t36] runWT36FixStringTreeTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const Case cases[] = {
            {&Common_FixStringTreeInsert_C06172, kAddr_Common_FixStringTreeInsert_C06172, 0x3d0u},
            {&Common_FixStringTreeInsert_C06174, kAddr_Common_FixStringTreeInsert_C06174, 0x3d0u},
            {&Common_FixStringTreeInsert_C06343, kAddr_Common_FixStringTreeInsert_C06343, 0x3d0u},
            {&Game_FixStringTreeInsert_C06376, kAddr_Game_FixStringTreeInsert_C06376, 0u},
        };
        std::string ascending[14], descending[14], mixed[14];
        for (int i = 0; i < 14; ++i)
        {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "item_%02d", i);
            ascending[i] = buf;
            std::snprintf(buf, sizeof(buf), "item_%02d", 13 - i);
            descending[i] = buf;
            std::snprintf(buf, sizeof(buf), "item_%02d", (i * 5 + 2) % 14);
            mixed[i] = buf;
        }
        for (const auto &c : cases)
            for (const bool guest : {false, true})
            {
                if (guest && c.jr == 0u)
                    continue; // C06376 has no guest-entry path
                auto &ctx = installContext();
                RuntimeScope scope(ctx);
                GA2T_CHECK(scope.ready);
                if (!scope.ready)
                    continue;
                const std::string *sets[] = {ascending, descending, mixed};
                for (const std::string *keys : sets)
                {
                    installArena();
                    seedHeap(kData_Heap_Default, block, 0x4000u);
                    put32(tree + 4u, header);
                    put32(tree + 8u, 0u);
                    put32(header + 8u, header);
                    put32(header + 0xcu, header);
                    insertAll(c, keys, 14u, guest, ctx);
                }
            }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36FixStringTreeTests);
}
GA2_END_DISC_NS
