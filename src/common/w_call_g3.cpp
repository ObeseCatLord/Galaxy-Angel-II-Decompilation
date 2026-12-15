#include "ga2gen.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t g3Word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    using ReleaseTree = void (*)(gptr<void>, gptr<void>);

    void releaseTree(uint32_t entry, uint32_t file, gptr<void> heap, gptr<void> node, ReleaseTree recurse)
    {
        constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t sp = 29u, ra = 31u, v0 = 2u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
        constexpr uint32_t s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u;
        constexpr uint32_t defaultHeap = heaps[GA2_DISC];
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        std::array<uint64_t, 32> local{};
        local[a0] = g3Word(heap.addr);
        local[a1] = g3Word(node.addr);
        const auto get = [&](uint32_t reg) {
            return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
        };
        const auto put = [&](uint32_t reg, uint64_t value) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
            else
                local[reg] = value;
        };
        const auto loadWord = [](uint32_t address) {
            return g3Word(::ga2::load<uint32_t>(address));
        };
        // Each direct JAL target is entered after its eight-cycle guest dispatch charge.
        const auto dispatch = [&](uint32_t site, uint32_t target) {
            if (ctx)
            {
                put(ra, entry + site + 8u);
                ctx->branch_pc = entry + site;
                ctx->in_delay_slot = false;
                ctx->pc = target;
                ::ga2::abi::spin(8u);
                ctx = ::ga2::g_env.ctx;
            }
        };

        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(sp)) - 0x30u;
            put(sp, g3Word(frame));
            ::ga2::store<uint64_t>(frame + 0x00u, get(s0));
            ::ga2::store<uint64_t>(frame + 0x08u, get(s1));
            ::ga2::store<uint64_t>(frame + 0x10u, get(s2));
            ::ga2::store<uint64_t>(frame + 0x18u, get(s3));
            ::ga2::store<uint64_t>(frame + 0x20u, get(ra));
        }
        put(s0, get(a1));
        put(s1, get(a0));
        if (get(s0) != 0u)
        {
            constexpr uint32_t luiS3[]{0x002b0000u, 0x002d0000u, 0x002b0000u, 0x002e0000u, 0x002d0000u};
            put(s3, g3Word(luiS3[GA2_DISC]));
            put(s2, g3Word((file + 0x8000u) & 0xffff0000u));

            // lw a1, 0xc(s0), jal self; the load's sign extension feeds the recursive call.
            put(a1, loadWord(static_cast<uint32_t>(get(s0)) + 0x0cu));
            for (;;)
            {
                put(a0, get(s1));
                dispatch(0x30u, entry);
                recurse(gptr<void>(static_cast<uint32_t>(get(a0))),
                        gptr<void>(static_cast<uint32_t>(get(a1))));
                if (ctx)
                    ctx = ::ga2::g_env.ctx;

                // lw v0, 8(s0); prepare C00024's arguments, including its JAL delay slot.
                put(v0, loadWord(static_cast<uint32_t>(get(s0)) + 0x08u));
                put(a1, get(s0));
                put(a0, defaultHeap);
                put(s0, get(v0));
                put(a2, file);
                put(a3, 0x86u);
                dispatch(0x4cu, kAddr_C00024);
                C00024(gptr<void>(static_cast<uint32_t>(get(a0))),
                       gptr<void>(static_cast<uint32_t>(get(a1))), get(a2), get(a3));
                if (ctx)
                    ctx = ::ga2::g_env.ctx;

                // bnel s0,zero,loop; its likely delay slot loads the next node's left link.
                if (get(s0) == 0u)
                    break;
                if (ctx)
                {
                    ctx->branch_pc = entry + 0x54u;
                    ctx->in_delay_slot = false;
                }
                put(a1, loadWord(static_cast<uint32_t>(get(s0)) + 0x0cu));
                if (ctx)
                {
                    // bnel's taken delay load is now live; checkpoint at its loop target for 32 cycles.
                    ctx->pc = entry + 0x30u;
                    ::ga2::abi::spin(32u);
                    ctx = ::ga2::g_env.ctx;
                }
            }
        }

        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(sp));
            put(s0, ::ga2::load<uint64_t>(frame + 0x00u));
            put(s1, ::ga2::load<uint64_t>(frame + 0x08u));
            put(s2, ::ga2::load<uint64_t>(frame + 0x10u));
            put(s3, ::ga2::load<uint64_t>(frame + 0x18u));
            put(ra, ::ga2::load<uint64_t>(frame + 0x20u));
            const uint64_t returnAddress = get(ra);
            put(sp, g3Word(frame + 0x30u));
            ctx->branch_pc = entry + 0x70u;
            ctx->in_delay_slot = false;
            ctx->pc = static_cast<uint32_t>(returnAddress);
        }
    }
}

// orig zettai 0x280378, mugen-1 0x29bed8, mugen-2 0x281e38, eigou-1 0x2a8c58, eigou-2 0x29cf58; cluster C06121
// Recursively releases the left-linked nodes before releasing each current node.
void C06121(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2d8610u, 0x2f4e20u, 0x2da198u, 0x3030a0u, 0x2f5f20u};
    releaseTree(kAddr_C06121, files[GA2_DISC], heap, node, &C06121);
}

// orig zettai 0x28a188, mugen-1 0x2a6430, mugen-2 0x28bc98, eigou-1 0x2b41d0, eigou-2 0x2a74b0; cluster C06361
// Recursively releases the left-linked nodes before releasing each current node.
void C06361(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    releaseTree(kAddr_C06361, files[GA2_DISC], heap, node, &C06361);
}

// orig zettai 0x28d318, mugen-1 0x2a95a8, mugen-2 0x28ee28, eigou-1 0x2b7548, eigou-2 0x2aa628; cluster C06417
// Recursively releases the left-linked nodes before releasing each current node.
void C06417(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    releaseTree(kAddr_C06417, files[GA2_DISC], heap, node, &C06417);
}

// orig zettai 0x28ff50, mugen-1 0x2ac480, mugen-2 0x291a60, eigou-1 0x2ba4c8, eigou-2 0x2ad500; cluster C06487
// Recursively releases the left-linked nodes before releasing each current node.
void C06487(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2e2dd8u, 0x300348u, 0x2e4a78u, 0x30e8e8u, 0x301778u};
    releaseTree(kAddr_C06487, files[GA2_DISC], heap, node, &C06487);
}

// orig zettai 0x291988, mugen-1 0x2ade38, mugen-2 0x293498, eigou-1 0x2bbe80, eigou-2 0x2aeeb8; cluster C06530
// Recursively releases the left-linked nodes before releasing each current node.
void C06530(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2e43d0u, 0x301aa0u, 0x2e6070u, 0x310110u, 0x302ed0u};
    releaseTree(kAddr_C06530, files[GA2_DISC], heap, node, &C06530);
}

// orig zettai 0x294b48, mugen-1 0x2b0ff8, mugen-2 0x296658, eigou-1 0x2bf040, eigou-2 0x2b2078; cluster C06598
// Recursively releases the left-linked nodes before releasing each current node.
void C06598(gptr<void> heap, gptr<void> node)
{
    constexpr uint32_t files[]{0x2e5928u, 0x303028u, 0x2e75c8u, 0x311868u, 0x3044a8u};
    releaseTree(kAddr_C06598, files[GA2_DISC], heap, node, &C06598);
}

GA2_END_DISC_NS
