// Art-free tests of the t36 red-black node insertions (C06337, C06413, C06526). The expected tree is maintained by an
// independent model of the standard insertion (colours: red 0, black 1; header at tree+4: root +4, leftmost +8,
// rightmost +0xc; node: colour +0, parent +4, left +8, right +0xc, value +0x10).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_rb_model.h"
#include "w_t36_support.h"
#include <cstdio>


GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t tree = 0x00900000u, header = 0x00910000u, keySlot = 0x00920000u, resultSlot = 0x00920100u,
                           block = 0x00a00000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;

        using Fn = uint64_t (*)(uint64_t, gptr<void>, uint64_t, uint64_t, gptr<const void>);
        struct Case
        {
            Fn fn;
            uint32_t entry;
        };

        void seedTree(uint32_t label, uint32_t file)
        {
            installArena();
            seedHeap(kData_Heap_Default, block, 0x2000u);
            put32(tree + 4u, header);
            put32(tree + 8u, 0u);
            put32(header, 0u);
            put32(header + 4u, 0u);
            put32(header + 8u, header);
            put32(header + 0xcu, header);
            (void)label;
            (void)file;
        }

        void compare(Model<int32_t> &m, uint32_t count)
        {
            bool ok = get32(tree + 8u) == count && get32(header + 4u) == m.root() && get32(header + 8u) == m.leftmost() &&
                      get32(header + 0xcu) == m.rightmost();
            for (const auto &[addr, n] : m.nodes)
            {
                if (addr == header)
                    continue;
                ok = ok && get32(addr) == n.color && get32(addr + 4u) == n.parent && get32(addr + 8u) == n.left &&
                     get32(addr + 0xcu) == n.right && static_cast<int32_t>(get32(addr + 0x10u)) == m.keys[addr];
            }
            GA2T_CHECK(ok);
        }

        // inserts the keys with the original caller's search; every step compares the whole tree with the model
        void insertAll(const Case &c, const int32_t *keys, unsigned n, bool guest, R5900Context &ctx)
        {
            Model<int32_t> m;
            m.header = header;
            m.nodes[header] = Node{0u, 0u, header, header};
            for (unsigned i = 0; i < n; ++i)
            {
                bool left = true;
                const uint32_t parent = m.find(keys[i], left);
                put32(keySlot, static_cast<uint32_t>(keys[i]));
                put32(keySlot + 4u, 0x7777u + i);
                put32(resultSlot, 0xfeedu);
                // a nonzero x (existing child) forces a left insertion even when the key is larger
                const uint64_t x = 0u;
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                set(ctx, 31u, returnAddress);
                set(ctx, 16u, 0x1111222233334444ull);
                set(ctx, 17u, 0x5555666677778888ull);
                set(ctx, 18u, 0x99990000aaaabbbbull);
                set(ctx, 19u, 0x0123456789abcdefull);
                set(ctx, 4u, 0x00000007'00000000ull | resultSlot);
                set(ctx, 5u, tree);
                set(ctx, 6u, x);
                set(ctx, 7u, parent);
                set(ctx, 8u, keySlot);
                ctx.pc = guest ? c.entry : 0u;
                ctx.branch_pc = 0x123456u;
                ::ga2::g_env.ctx = &ctx;
                const uint64_t result = 0x00000007'00000000ull | resultSlot;
                const uint64_t ret = c.fn(result, gptr<void>(tree), x, parent, gptr<const void>(keySlot));
                GA2T_CHECK(ret == result);
                const uint32_t node = get32(resultSlot);
                GA2T_CHECK(node >= block && node < block + 0x2000u);
                m.insert(node, parent, left, keys[i]);
                compare(m, i + 1u);
                if (guest)
                {
                    GA2T_CHECK(get(ctx, 2u) == result);
                    GA2T_CHECK(get(ctx, 3u) == sx(i + 1u));
                    GA2T_CHECK(get(ctx, 16u) == 0x1111222233334444ull && get(ctx, 17u) == 0x5555666677778888ull &&
                               get(ctx, 18u) == 0x99990000aaaabbbbull && get(ctx, 19u) == 0x0123456789abcdefull);
                    GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == c.entry + 0x378u &&
                               !ctx.in_delay_slot);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x30u) == 0x1111222233334444ull);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x28u) == 0x5555666677778888ull);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x20u) == 0x99990000aaaabbbbull);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x18u) == 0x0123456789abcdefull);
                    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == returnAddress);
                }
            }
        }
    }

    int runWT36RbInsertTests()
    {
        std::fprintf(stderr, "[t36] runWT36RbInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const Case cases[] = {
            {&Game_UnitSectionNameTreeInsert_C06337, kAddr_Game_UnitSectionNameTreeInsert_C06337},
            {&Game_TexPairTreeInsert_C06413, kAddr_Game_TexPairTreeInsert_C06413},
            {&Game_CharResPairTreeInsert_C06526, kAddr_Game_CharResPairTreeInsert_C06526},
        };
        int32_t ascending[16], descending[16], zigzag[16], mixed[16];
        for (int i = 0; i < 16; ++i)
        {
            ascending[i] = i - 4; // includes negative keys: the key compare is signed
            descending[i] = 100 - i;
            zigzag[i] = (i % 2 ? 1 : -1) * (i / 2 + 1) * 3;
            mixed[i] = static_cast<int32_t>((i * 7 + 3) % 16) - 8;
        }
        for (const auto &c : cases)
        {
            for (const bool guest : {false, true})
            {
                auto &ctx = installContext();
                RuntimeScope scope(ctx);
                GA2T_CHECK(scope.ready);
                if (!scope.ready)
                    continue;
                const int32_t *sets[] = {ascending, descending, zigzag, mixed};
                for (const int32_t *keys : sets)
                {
                    seedTree(0u, 0u);
                    insertAll(c, keys, 16u, guest, ctx);
                }
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36RbInsertTests);
}
GA2_END_DISC_NS
