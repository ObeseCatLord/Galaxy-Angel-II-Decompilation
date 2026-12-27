#include "ga2gen.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void insertWord(uint32_t entry, uint32_t label, uint32_t file, gptr<void> self, gptr<void> position,
                    gptr<const uint32_t> value)
    {
        constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t heap = heaps[GA2_DISC];
        constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
        constexpr unsigned end = 16u, object = 17u, buffer = 18u, where = 19u, capacity = 20u, source = 21u;
        constexpr unsigned sp = 29u, ra = 31u;
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        std::array<uint64_t, 32> local{};
        local[object] = word(self.addr);
        // With spare capacity the guest keeps the insertion point in a1
        // as the source of the overlapping move. Direct calls need it too.
        local[a1] = word(position.addr);
        local[where] = word(position.addr);
        local[source] = word(value.addr);
        const auto get = [&](unsigned reg) {
            return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
        };
        const auto put = [&](unsigned reg, uint64_t data) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
            else
                local[reg] = data;
        };
        const auto load = [](uint64_t address) { return word(::ga2::load<uint32_t>(static_cast<uint32_t>(address))); };
        const auto store = [](uint64_t address, uint64_t data) {
            ::ga2::store<uint32_t>(static_cast<uint32_t>(address), static_cast<uint32_t>(data));
        };
        const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
        const auto dispatch = [&](uint32_t site, uint32_t callee) {
            if (ctx)
            {
                put(ra, entry + site + 8u);
                ctx->branch_pc = entry + site;
                ctx->pc = callee;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(8u);
                ctx = ::ga2::g_env.ctx;
            }
        };
        const auto spill = [&](unsigned reg) {
            if (ctx)
                store(addr(sp), get(reg));
        };
        const auto copy = [&](uint32_t site) {
            dispatch(site, kAddr_Libc_memmove);
            Libc_memmove(gptr<void>(addr(a0)), gptr<const void>(addr(a1)), addr(a2));
            if (ctx)
                ctx = ::ga2::g_env.ctx;
        };

        if (ctx)
        {
            const uint32_t frame = addr(sp) - 0x50u;
            put(sp, word(frame));
            for (unsigned i = 0; i < 6u; ++i)
                ::ga2::store<uint64_t>(frame + 0x10u + 8u * i, get(end + i));
            ::ga2::store<uint64_t>(frame + 0x40u, get(ra));
            put(object, get(a0));
            put(where, get(a1));
            put(source, get(a2));
        }
        put(a0, load(get(object) + 8u));
        put(v0, load(get(object) + 0x0cu));
        if (get(a0) != get(v0))
        {
            put(a2, word(addr(a0) - 4u));
            if (get(a0))
            {
                put(v0, load(get(a2)));
                store(get(a0), get(v0));
            }
            put(v0, word(addr(a0) + 4u));
            put(end, load(get(source)));
            const auto displacement = static_cast<int32_t>(addr(a2) - addr(where));
            put(a2, word(static_cast<uint32_t>(displacement >> 2) * 4u));
            store(get(object) + 8u, get(v0));
            put(a0, word(addr(a0) - addr(a2)));
            copy(0x60u);
            store(get(where), get(end));
        }
        else
        {
            put(a1, load(get(object) + 4u));
            const auto count = static_cast<int32_t>(addr(a0) - addr(a1)) >> 2;
            put(v1, word(static_cast<uint32_t>(count) * 2u));
            put(a2, count ? get(v1) : 1u);
            put(v0, (label + 0x8000u) & 0xffff0000u);
            if (get(a2))
            {
                put(capacity, word(addr(a2) * 4u));
                put(a3, load(label));
                put(a1, get(capacity));
                put(a0, heap);
                put(t0, file);
                put(a2, 0x10u);
                put(t1, 0x7bu);
                dispatch(0xb0u, kAddr_C00022);
                const auto allocated = C00022(gptr<void>(heap), get(a1), get(a2),
                                                gptr<const char>(addr(a3)), gptr<const char>(file), 0x7bu);
                if (ctx)
                    ctx = ::ga2::g_env.ctx;
                put(a1, load(get(object) + 4u));
                put(buffer, word(allocated.addr));
            }
            else
            {
                put(buffer, 0u);
                put(capacity, 0u);
            }
            put(a2, word(addr(where) - addr(a1)));
            put(a0, get(buffer));
            put(end, word(addr(buffer) + addr(a2)));
            spill(buffer);
            copy(0xdcu);
            put(v1, get(end));
            if (get(end))
            {
                put(v0, load(get(source)));
                store(get(end), get(v0));
            }
            put(v0, load(get(object) + 8u));
            put(end, word(addr(v1) + 4u));
            put(a1, get(where));
            put(a0, get(end));
            put(v0, word(addr(v0) - addr(where)));
            spill(end);
            put(a2, get(v0));
            put(end, word(addr(end) + addr(v0)));
            copy(0x110u);
            put(a1, load(get(object) + 4u));
            spill(a1);
            if (get(a1))
            {
                put(a0, heap);
                put(a2, file);
                put(a3, 0x86u);
                dispatch(0x134u, kAddr_C00024);
                C00024(gptr<void>(heap), gptr<void>(addr(a1)), file, 0x86u);
                if (ctx)
                    ctx = ::ga2::g_env.ctx;
            }
            put(v0, word(addr(buffer) + addr(capacity)));
            store(get(object) + 8u, get(end));
            store(get(object) + 0x0cu, get(v0));
            store(get(object) + 4u, get(buffer));
        }
        if (ctx)
        {
            const uint32_t frame = addr(sp);
            for (unsigned i = 0; i < 6u; ++i)
                put(end + i, ::ga2::load<uint64_t>(frame + 0x10u + 8u * i));
            put(ra, ::ga2::load<uint64_t>(frame + 0x40u));
            put(sp, word(frame + 0x50u));
            ctx->pc = addr(ra);
            ctx->branch_pc = entry + 0x168u;
            ctx->in_delay_slot = false;
        }
    }

    constexpr uint32_t commonLabels[]{0x2b6650u, 0x2d2b50u, 0x2b8150u, 0x2e0bd0u, 0x2d3bd0u};
    constexpr uint32_t commonFiles[]{0x2d9d90u, 0x2f65a0u, 0x2db910u, 0x304820u, 0x2f76a0u};
}

// orig zettai 0x280910, mugen-1 0x29c470, mugen-2 0x2823d0, eigou-1 0x2a91f0, eigou-2 0x29d4f0; cluster C06134
// Inserts a four-byte element with this entry's allocation label.
void C06134(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    insertWord(kAddr_C06134, commonLabels[GA2_DISC] + 4u, commonFiles[GA2_DISC], self, position, value);
}

// orig zettai 0x280a80, mugen-1 0x29c5e0, mugen-2 0x282540, eigou-1 0x2a9360, eigou-2 0x29d660; cluster C06135
// Inserts a four-byte element with this entry's allocation label.
void C06135(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    insertWord(kAddr_C06135, commonLabels[GA2_DISC] + 16u, commonFiles[GA2_DISC], self, position, value);
}

// orig zettai 0x280bf0, mugen-1 0x29c750, mugen-2 0x2826b0, eigou-1 0x2a94d0, eigou-2 0x29d7d0; cluster C06136
// Inserts a four-byte element with this entry's allocation label.
void C06136(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    insertWord(kAddr_C06136, commonLabels[GA2_DISC] + 12u, commonFiles[GA2_DISC], self, position, value);
}

// orig zettai 0x280d60, mugen-1 0x29c8c0, mugen-2 0x282820, eigou-1 0x2a9640, eigou-2 0x29d940; cluster C06137
// Inserts a four-byte element with this entry's allocation label.
void C06137(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    insertWord(kAddr_C06137, commonLabels[GA2_DISC] + 8u, commonFiles[GA2_DISC], self, position, value);
}

// orig zettai 0x280ed0, mugen-1 0x29ca30, mugen-2 0x282990, eigou-1 0x2a97b0, eigou-2 0x29dab0; cluster C06138
// Inserts a four-byte element with this entry's allocation label.
void C06138(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    insertWord(kAddr_C06138, commonLabels[GA2_DISC], commonFiles[GA2_DISC], self, position, value);
}

// orig zettai 0x27df20, mugen-1 0x299a80, mugen-2 0x27f9e0, eigou-1 0x2a6800, eigou-2 0x29ab00; cluster C06084
// Inserts a four-byte element with this entry's allocation metadata.
void C06084(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2b64b4u, 0x2d29b4u, 0x2b7fb4u, 0x2e0a34u, 0x2d3a34u};
    constexpr uint32_t files[]{0x2d8518u, 0x2f4d28u, 0x2da0a0u, 0x302fa8u, 0x2f5e28u};
    insertWord(kAddr_C06084, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x27e090, mugen-1 0x299bf0, mugen-2 0x27fb50, eigou-1 0x2a6970, eigou-2 0x29ac70; cluster C06085
// Inserts a four-byte element with this entry's allocation metadata.
void C06085(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2b64b8u, 0x2d29b8u, 0x2b7fb8u, 0x2e0a38u, 0x2d3a38u};
    constexpr uint32_t files[]{0x2d8518u, 0x2f4d28u, 0x2da0a0u, 0x302fa8u, 0x2f5e28u};
    insertWord(kAddr_C06085, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x27e6b8, mugen-1 0x29a218, mugen-2 0x280178, eigou-1 0x2a6f98, eigou-2 0x29b298; cluster C06103
// Inserts a four-byte element with this entry's allocation metadata.
void C06103(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2b64bcu, 0x2d29bcu, 0x2b7fbcu, 0x2e0a3cu, 0x2d3a3cu};
    constexpr uint32_t files[]{0x2d8518u, 0x2f4d28u, 0x2da0a0u, 0x302fa8u, 0x2f5e28u};
    insertWord(kAddr_C06103, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x2807a0, mugen-1 0x29c300, mugen-2 0x282260, eigou-1 0x2a9080, eigou-2 0x29d380; cluster C06133
// Inserts a four-byte element with this entry's allocation metadata.
void C06133(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2b6644u, 0x2d2b44u, 0x2b8144u, 0x2e0bc4u, 0x2d3bc4u};
    constexpr uint32_t files[]{0x2d9c90u, 0x2f64a0u, 0x2db810u, 0x304720u, 0x2f75a0u};
    insertWord(kAddr_C06133, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x290880, mugen-1 0x2a3118, mugen-2 0x292390, eigou-1 0x2b0088, eigou-2 0x2a4198; cluster C06316
// Inserts a four-byte element with this entry's allocation metadata.
void C06316(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cd960u, 0x2e8f60u, 0x2cf480u, 0x2f7000u, 0x2ea010u};
    constexpr uint32_t files[]{0x2e4318u, 0x2fbab0u, 0x2e5fb8u, 0x309e68u, 0x2fcec8u};
    insertWord(kAddr_C06316, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x288308, mugen-1 0x2a43f0, mugen-2 0x289e18, eigou-1 0x2b13b0, eigou-2 0x2a5470; cluster C06326
// Inserts a four-byte element with this entry's allocation metadata.
void C06326(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca48u, 0x2e8f98u, 0x2ce568u, 0x2f7040u, 0x2ea048u};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06326, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x288638, mugen-1 0x2a4720, mugen-2 0x28a148, eigou-1 0x2b16e0, eigou-2 0x2a57a0; cluster C06328
// Inserts a four-byte element with this entry's allocation metadata.
void C06328(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca34u, 0x2e8f84u, 0x2ce554u, 0x2f702cu, 0x2ea034u};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06328, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x2887a8, mugen-1 0x2a4890, mugen-2 0x28a2b8, eigou-1 0x2b1850, eigou-2 0x2a5910; cluster C06329
// Inserts a four-byte element with this entry's allocation metadata.
void C06329(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca3cu, 0x2e8f8cu, 0x2ce55cu, 0x2f7034u, 0x2ea03cu};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06329, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x288918, mugen-1 0x2a4a00, mugen-2 0x28a428, eigou-1 0x2b19c0, eigou-2 0x2a5a80; cluster C06330
// Inserts a four-byte element with this entry's allocation metadata.
void C06330(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca38u, 0x2e8f88u, 0x2ce558u, 0x2f7030u, 0x2ea038u};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06330, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x28a538, mugen-1 0x2a67c8, mugen-2 0x28c048, eigou-1 0x2b4678, eigou-2 0x2a7848; cluster C06370
// Inserts a four-byte element with this entry's allocation metadata.
void C06370(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca40u, 0x2e8f90u, 0x2ce560u, 0x2f7038u, 0x2ea040u};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06370, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x28a6a8, mugen-1 0x2a6938, mugen-2 0x28c1b8, eigou-1 0x2b47e8, eigou-2 0x2a79b8; cluster C06371
// Inserts a four-byte element with this entry's allocation metadata.
void C06371(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cca54u, 0x2e8fa4u, 0x2ce574u, 0x2f704cu, 0x2ea054u};
    constexpr uint32_t files[]{0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u, 0x2fcfe8u};
    insertWord(kAddr_C06371, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x28f208, mugen-1 0x2ab768, mugen-2 0x290d18, eigou-1 0x2b97b0, eigou-2 0x2ac7e8; cluster C06462
// Inserts a four-byte element with this entry's allocation metadata.
void C06462(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cd218u, 0x2e97a0u, 0x2ced38u, 0x2f7850u, 0x2ea850u};
    constexpr uint32_t files[]{0x2e1cc8u, 0x2ff2f8u, 0x2e3968u, 0x30d848u, 0x300728u};
    insertWord(kAddr_C06462, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

// orig zettai 0x28f408, mugen-1 0x2ab968, mugen-2 0x290f18, eigou-1 0x2b99b0, eigou-2 0x2ac9e8; cluster C06465
// Inserts a four-byte element with this entry's allocation metadata.
void C06465(gptr<void> self, gptr<void> position, gptr<const uint32_t> value)
{
    constexpr uint32_t labels[]{0x2cd368u, 0x2e98a0u, 0x2cee88u, 0x2f7950u, 0x2ea950u};
    constexpr uint32_t files[]{0x2e2268u, 0x2ff7d8u, 0x2e3f08u, 0x30dd38u, 0x300c08u};
    insertWord(kAddr_C06465, labels[GA2_DISC], files[GA2_DISC], self, position, value);
}

GA2_END_DISC_NS
