#include "ga2gen.h"
#include "plain_record_copy.h"
#include "ga2/native_entry.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    gptr<void> copyRange(uint32_t entry, bool repeat, uint64_t first, uint64_t limit, uint64_t destination)
    {
        constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t labels[]{0x2ccb04u, 0x2e9054u, 0x2ce624u, 0x2f7104u, 0x2ea104u};
        constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
        constexpr uint32_t heap = heaps[GA2_DISC], labelSlot = labels[GA2_DISC], file = files[GA2_DISC];
        constexpr bool extended = GA2_DISC_IS(EIGOU_1);
        constexpr uint32_t stride = extended ? 0x24u : 0x20u;
        constexpr uint32_t outerSite = extended ? 0x15cu : 0x144u;
        constexpr uint32_t outerResume = extended ? 0x50u : 0x48u;
        constexpr uint32_t innerSite = extended ? 0x14cu : 0x134u;
        constexpr uint32_t innerResume = extended ? 0xf0u : 0xe0u;
        constexpr uint32_t allocationSite = extended ? 0xa8u : 0x9cu;
        constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
        constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u;
        constexpr unsigned s6 = 22u, s7 = 23u, sp = 29u, fp = 30u, ra = 31u;
        constexpr unsigned outerSaved[]{s0, s1, s2, s3, s4, s5, s6, s7, fp, ra};
        const unsigned sourceCursor = extended && !repeat ? v1 : v0;
        const unsigned destinationCursor = extended && !repeat ? a0 : v1;
        const unsigned sourceEnd = extended && !repeat ? v0 : a0;
        const unsigned descriptor = extended ? s0 : s1;
        const unsigned allocationSize = extended ? s1 : s0;
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        std::array<uint64_t, 32> local{};
        const auto get = [&](unsigned reg) {
            return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
        };
        const auto put = [&](unsigned reg, uint64_t value) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
            else
                local[reg] = value;
        };
        const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
        const auto advance = [&](unsigned reg, uint32_t amount) { put(reg, word(addr(reg) + amount)); };
        const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
        const auto store = [](uint32_t address, uint64_t value) {
            ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
        };
        const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
            if (ctx)
            {
                ctx->branch_pc = entry + site;
                ctx->pc = target;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(cycles);
                ctx = ::ga2::g_env.ctx;
            }
        };
        const auto needsRecord = [&] { return repeat ? get(s4) != 0u : get(s4) != get(s5); };

        if (ctx)
        {
            const uint32_t frame = addr(sp) - 0x70u;
            put(sp, word(frame));
            for (unsigned i = 0; i < std::size(outerSaved); ++i)
                ::ga2::store<uint64_t>(frame + 0x20u + 8u * i, get(outerSaved[i]));
            first = get(a0);
            limit = get(a1);
            destination = get(a2);
        }
        put(s3, repeat ? first : destination);
        put(s4, repeat ? limit : first);
        put(s5, repeat ? destination : limit);

        if (needsRecord())
        {
            put(fp, extended ? (labelSlot + 0x8000u) & 0xffff0000u : heap & 0xffff0000u);
            put(s7, ((extended ? file : labelSlot) + 0x8000u) & 0xffff0000u);
            put(s6, extended ? 0x38e38e39u : (file + 0x8000u) & 0xffff0000u);
            do
            {
                put(s2, word(addr(repeat ? s5 : s4) + 8u));
                if (get(s3))
                {
                    put(a1, load(addr(s2) - 8u));
                    put(v0, load(addr(s2) + 8u));
                    put(descriptor, word(addr(s3) + 8u));
                    put(v1, load(addr(s2) + 4u));
                    put(a0, load(addr(s2) - 4u));
                    const int32_t span = static_cast<int32_t>(addr(v0) - addr(v1));
                    store(addr(s3), get(a1));
                    const int32_t amount = span >> (extended ? 2 : 5);
                    put(v0, word(static_cast<uint32_t>(amount)));
                    store(addr(s3) + 4u, get(a0));
                    if (extended)
                    {
                        const int64_t product = static_cast<int64_t>(amount) * 0x38e38e39;
                        const uint64_t low = word(static_cast<uint32_t>(product));
                        put(allocationSize, low);
                        if (ctx)
                        {
                            ctx->lo = low;
                            ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
                        }
                    }
                    store(addr(descriptor) + 4u, 0u);
                    store(addr(descriptor) + 8u, 0u);
                    store(addr(descriptor) + 12u, 0u);
                    uint32_t buffer{};
                    if (extended ? get(allocationSize) != 0u : amount != 0)
                    {
                        if (!extended)
                            put(allocationSize, word(static_cast<uint32_t>(amount) << 5u));
                        const uint64_t bytes = extended ? word(static_cast<uint32_t>(amount) << 2u) : get(allocationSize);
                        const uint64_t label = load(labelSlot);
                        put(a0, heap);
                        put(a1, bytes);
                        put(a2, 16u);
                        put(a3, label);
                        put(t0, file);
                        put(t1, 0x7bu);
                        if (extended)
                            put(v0, heap & 0xffff0000u);
                        put(ra, entry + allocationSite + 8u);
                        checkpoint(allocationSite, kAddr_C00022, 8u);
                        buffer = C00022(gptr<void>(heap), bytes, 16u, gptr<const char>(static_cast<uint32_t>(label)),
                                        gptr<const char>(file), 0x7bu).addr;
                        if (ctx)
                            ctx = ::ga2::g_env.ctx;
                    }
                    else if (!extended)
                        put(allocationSize, 0u);

                    const uint32_t desc = addr(descriptor);
                    const uint32_t capacity = extended ? addr(allocationSize) * 0x24u : addr(allocationSize);
                    store(desc + 4u, buffer);
                    if (!extended)
                        store(desc + 12u, buffer + capacity);
                    store(desc + 8u, buffer);
                    if (extended && repeat)
                        store(desc + 12u, buffer + capacity);
                    if (ctx)
                        store(addr(sp) + 0x10u, buffer);
                    if (extended && !repeat)
                        store(desc + 12u, buffer + capacity);
                    put(destinationCursor, word(buffer));
                    if (!extended || repeat)
                        put(a0, word(buffer));
                    put(sourceCursor, load(addr(s2) + 4u));
                    put(sourceEnd, load(addr(s2) + 8u));
                    if (get(sourceCursor) != get(sourceEnd))
                    {
                        do
                        {
                            if (get(destinationCursor))
                            {
                                for (unsigned i = 0; i < 4u; ++i)
                                    put(a1 + i, ::ga2::loadHeapWord(addr(sourceCursor) + 8u * i));
                                for (unsigned i = 0; i < 4u; ++i)
                                    ::ga2::storeHeapWord(addr(destinationCursor) + 8u * i, get(a1 + i));
                                if (extended)
                                {
                                    put(a1, load(addr(sourceCursor) + 0x20u));
                                    store(addr(destinationCursor) + 0x20u, get(a1));
                                }
                            }
                            advance(sourceCursor, stride);
                            advance(destinationCursor, stride);
                            if (get(sourceCursor) != get(sourceEnd))
                                checkpoint(innerSite, entry + innerResume, 32u);
                        } while (get(sourceCursor) != get(sourceEnd));
                    }
                    store(addr(descriptor) + 8u, get(destinationCursor));
                }
                advance(s4, repeat ? -1u : 0x18u);
                advance(s3, 0x18u);
                if (needsRecord())
                    checkpoint(outerSite, entry + outerResume, 32u);
            } while (needsRecord());
        }

        const uint32_t result = addr(s3);
        put(v0, get(s3));
        if (ctx)
        {
            const uint32_t frame = addr(sp);
            for (unsigned i = 0; i < std::size(outerSaved); ++i)
                put(outerSaved[i], ::ga2::load<uint64_t>(frame + 0x20u + 8u * i));
            put(sp, word(frame + 0x70u));
            ctx->pc = addr(ra);
            ctx->branch_pc = entry + (extended ? 0x190u : 0x178u);
            ctx->in_delay_slot = false;
        }
        return gptr<void>(result);
    }

    gptr<void> copyNestedRange(uint32_t entry, bool repeat, uint64_t first, uint64_t limit, uint64_t destination)
    {
        constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
        constexpr uint32_t labels[]{0x2ccb08u, 0x2e9058u, 0x2ce628u, 0x2f7108u, 0x2ea108u};
        constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
        constexpr uint32_t heap = heaps[GA2_DISC], labelSlot = labels[GA2_DISC], file = files[GA2_DISC];
        constexpr uint64_t inverse = 0xffffffffaaaaaaabull;
        constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
        constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u;
        constexpr unsigned s6 = 22u, s7 = 23u, sp = 29u, fp = 30u, ra = 31u;
        constexpr unsigned saved[]{s0, s1, s2, s3, s4, s5, s6, s7, fp, ra};
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        std::array<uint64_t, 32> local{};
        const auto get = [&](unsigned reg) {
            return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
        };
        const auto put = [&](unsigned reg, uint64_t value) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
            else
                local[reg] = value;
        };
        const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
        const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
        const auto store = [](uint32_t address, uint64_t value) {
            ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
        };
        const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
            if (ctx)
            {
                ctx->branch_pc = entry + site;
                ctx->pc = target;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(cycles);
                ctx = ::ga2::g_env.ctx;
            }
        };
        const auto dispatch = [&](uint32_t site, uint32_t target) {
            put(ra, entry + site + 8u);
            checkpoint(site, target, 8u);
        };
        const auto reload = [&] {
            if (ctx)
                ctx = ::ga2::g_env.ctx;
        };
        const auto needsRecord = [&] { return repeat ? get(s4) != 0u : get(s4) != get(s5); };

        if (ctx)
        {
            const uint32_t frame = addr(sp) - 0x70u;
            put(sp, word(frame));
            for (unsigned i = 0; i < std::size(saved); ++i)
                ::ga2::store<uint64_t>(frame + 0x20u + 8u * i, get(saved[i]));
            first = get(a0);
            limit = get(a1);
            destination = get(a2);
        }
        put(s3, repeat ? first : destination);
        put(s4, repeat ? limit : first);
        put(s5, repeat ? destination : limit);

        if (needsRecord())
        {
            put(s6, inverse);
            put(fp, (labelSlot + 0x8000u) & 0xffff0000u);
            put(s7, (file + 0x8000u) & 0xffff0000u);
            do
            {
                put(s0, word(addr(s3) + 4u));
                if (get(s3))
                {
                    const uint32_t source = addr(repeat ? s5 : s4);
                    put(s2, word(source + 4u));
                    put(v1, load(source));
                    put(a1, load(addr(s2) + 8u));
                    put(v0, load(addr(s2) + 4u));
                    store(addr(s3), get(v1));
                    const auto units = static_cast<int32_t>(addr(a1) - addr(v0)) >> 3;
                    store(addr(s0) + 4u, 0u);
                    store(addr(s0) + 8u, 0u);
                    const int64_t product = static_cast<int64_t>(units) * static_cast<int32_t>(inverse);
                    put(s1, word(static_cast<uint32_t>(product)));
                    if (ctx)
                    {
                        ctx->lo = get(s1);
                        ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
                    }
                    const uint64_t bytes = word(static_cast<uint32_t>(units) << 3u);
                    put(a1, bytes);
                    store(addr(s0) + 12u, 0u);
                    uint32_t buffer{};
                    if (get(s1))
                    {
                        const auto label = load(labelSlot);
                        put(v0, heap & 0xffff0000u);
                        put(a0, heap);
                        put(a2, 16u);
                        put(a3, label);
                        put(t0, file);
                        put(t1, 0x7bu);
                        dispatch(0xa0u, kAddr_C00022);
                        buffer = C00022(gptr<void>(heap), bytes, 16u, gptr<const char>(static_cast<uint32_t>(label)),
                                         gptr<const char>(file), 0x7bu).addr;
                        reload();
                    }
                    put(v1, word(buffer));
                    store(addr(s0) + 4u, buffer);
                    store(addr(s0) + 8u, buffer);
                    if (ctx && !repeat)
                        store(addr(sp) + 0x10u, buffer);
                    put(v0, word(buffer + addr(s1) * 0x18u));
                    put(a2, get(v1));
                    store(addr(s0) + 12u, get(v0));
                    put(a3, 0u);
                    if (ctx && repeat)
                        store(addr(sp) + 0x10u, buffer);
                    put(a1, load(addr(s2) + 8u));
                    put(a0, load(addr(s2) + 4u));
                    dispatch(0xe0u, kAddr_C06414);
                    const auto copied = C06414(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(buffer));
                    reload();
                    store(addr(s0) + 8u, copied.addr);
                }
                put(s4, word(addr(s4) + (repeat ? -1u : 0x14u)));
                put(s3, word(addr(s3) + 0x14u));
                if (needsRecord())
                    checkpoint(0xf0u, entry + 0x50u, 32u);
            } while (needsRecord());
        }
        const uint32_t result = addr(s3);
        put(v0, get(s3));
        if (ctx)
        {
            const uint32_t frame = addr(sp);
            for (unsigned i = 0; i < std::size(saved); ++i)
                put(saved[i], ::ga2::load<uint64_t>(frame + 0x20u + 8u * i));
            put(sp, word(frame + 0x70u));
            ctx->pc = addr(ra);
            ctx->branch_pc = entry + 0x124u;
            ctx->in_delay_slot = false;
        }
        return gptr<void>(result);
    }
}

// orig zettai 0x28c8b8, mugen-1 0x2a8b48, mugen-2 0x28e3c8, eigou-1 0x2b6aa0, eigou-2 0x2a9bc8; cluster C06411
// Copies a range of descriptors with owned element buffers.
gptr<void> C06411(gptr<const void> first, gptr<const void> end, gptr<void> destination)
{
    return copyRange(kAddr_C06411, false, word(first.addr), word(end.addr), word(destination.addr));
}

// orig zettai 0x28ca38, mugen-1 0x2a8cc8, mugen-2 0x28e548, eigou-1 0x2b6c38, eigou-2 0x2a9d48; cluster C06412
// Constructs a counted range of copies of the same source descriptor.
gptr<void> C06412(gptr<void> destination, uint64_t count, gptr<const void> source)
{
    return copyRange(kAddr_C06412, true, word(destination.addr), count, word(source.addr));
}

// orig zettai 0x28cf38, mugen-1 0x2a91c8, mugen-2 0x28ea48, eigou-1 0x2b7150, eigou-2 0x2aa248; cluster C06414
// Copies a range of descriptors with owned element buffers.
gptr<void> C06414(gptr<const void> first, gptr<const void> end, gptr<void> destination)
{
    return copyRange(kAddr_C06414, false, word(first.addr), word(end.addr), word(destination.addr));
}

// orig zettai 0x28d0b8, mugen-1 0x2a9348, mugen-2 0x28ebc8, eigou-1 0x2b72e8, eigou-2 0x2aa3c8; cluster C06415
// Copies a range of descriptors that own nested record ranges.
gptr<void> C06415(gptr<const void> first, gptr<const void> end, gptr<void> destination)
{
    return copyNestedRange(kAddr_C06415, false, word(first.addr), word(end.addr), word(destination.addr));
}

// orig zettai 0x28d1e8, mugen-1 0x2a9478, mugen-2 0x28ecf8, eigou-1 0x2b7418, eigou-2 0x2aa4f8; cluster C06416
// Constructs a counted range of copies of a descriptor and its nested range.
gptr<void> C06416(gptr<void> destination, uint64_t count, gptr<const void> source)
{
    return copyNestedRange(kAddr_C06416, true, word(destination.addr), count, word(source.addr));
}

// orig zettai 0x28d548, mugen-1 0x2a97d8, mugen-2 0x28f058, eigou-1 0x2b7790, eigou-2 0x2aa858; cluster C06422
// Copies a range of unaligned elements and returns the advanced destination.
gptr<void> C06422(gptr<const void> first, gptr<const void> end, gptr<void> destination)
{
    return ::ga2::copyPlainRecordRange(kAddr_C06422, word(first.addr), word(end.addr), word(destination.addr),
                                       GA2_DISC_IS(EIGOU_1) ? 0x24u : 0x20u);
}

// orig zettai 0x28d390, mugen-1 0x2a9620, mugen-2 0x28eea0, eigou-1 0x2b75c0, eigou-2 0x2aa6a0; cluster C06418
// Assigns the same plain record to each element of an existing range.
void C06418(gptr<void> first, gptr<void> end, gptr<const void> value)
{
    constexpr uint32_t entry = kAddr_C06418;
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t stride = extended ? 0x24u : 0x20u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t data) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
    };
    uint64_t cursor = ctx ? get(4u) : word(first.addr);
    while (cursor != (ctx ? get(5u) : word(end.addr)))
    {
        const auto from = ctx ? static_cast<uint32_t>(get(6u)) : value.addr;
        const auto to = static_cast<uint32_t>(cursor);
        constexpr unsigned lanes[]{2, 3, 7, 8};
        std::array<uint64_t, 4> fragment{};
        for (unsigned i = 0; i < fragment.size(); ++i)
        {
            fragment[i] = ::ga2::loadHeapWord(from + 8u * i);
            put(lanes[i], fragment[i]);
        }
        for (unsigned i = 0; i < fragment.size(); ++i)
            ::ga2::storeHeapWord(to + 8u * i, fragment[i]);
        if (extended)
        {
            const uint32_t tail = ::ga2::load<uint32_t>(from + 32u);
            put(2u, word(tail));
            ::ga2::store<uint32_t>(to + 32u, tail);
        }
        cursor = word(to + stride);
        put(4u, cursor);
        if (ctx && cursor != get(5u))
        {
            ctx->pc = entry + 8u;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            cursor = get(4u);
        }
    }
    if (ctx)
        ctx->pc = static_cast<uint32_t>(get(31u));
}

// orig zettai 0x28bd98, mugen-1 0x2a8028, mugen-2 0x28d8a8, eigou-1 0x2b5f48, eigou-2 0x2a90a8; cluster C06407
// Assigns an element range, reusing destination capacity when possible.
gptr<void> C06407(gptr<void> self, gptr<const void> source)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2ccb04u, 0x2e9054u, 0x2ce624u, 0x2f7104u, 0x2ea104u};
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t heap = heaps[GA2_DISC], labelSlot = labels[GA2_DISC], file = files[GA2_DISC];
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t stride = extended ? 36u : 32u, entry = kAddr_C06407;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u, t2 = 10u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, sp = 29u, ra = 31u;
    constexpr unsigned countReg = extended ? s2 : s1;
    constexpr unsigned baseReg = extended ? a3 : a2;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    local[a0] = word(self.addr);
    local[a1] = word(source.addr);
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        else
            local[reg] = value;
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto spin = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        if (ctx)
        {
            ctx->branch_pc = entry + site;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        spin(site, target, 8u);
    };
    const auto reload = [&] {
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    const auto elementCount = [&](uint32_t span) {
        const int32_t units = static_cast<int32_t>(span) >> (extended ? 2 : 5);
        if (!extended)
            return word(static_cast<uint32_t>(units));
        const int64_t product = static_cast<int64_t>(units) * 0x38e38e39;
        const uint64_t low = word(static_cast<uint32_t>(product));
        if (ctx)
        {
            ctx->lo = low;
            ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
        }
        return low;
    };
    const auto spill = [&](unsigned reg) {
        if (ctx)
            store(addr(sp), get(reg));
    };
    const auto copyRemaining = [&](uint32_t site) {
        dispatch(site, kAddr_C06422);
        C06422(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
        reload();
    };
    const auto walkTail = [&](unsigned endReg, uint32_t site, uint32_t resume) {
        if (get(v0) != get(endReg))
        {
            put(v0, word(addr(v0) + stride));
            while (get(v0) != get(endReg))
            {
                put(v0, word(addr(v0) + stride));
                spin(site, entry + resume, 32u);
            }
        }
    };
    const auto assignPrefix = [&](unsigned remaining, unsigned out, unsigned firstWord,
                                   uint32_t backEdge, uint32_t resume) {
        while (static_cast<int32_t>(addr(remaining)) > 0)
        {
            const std::array<unsigned, 4> lanes{firstWord, a2, a3, t0};
            for (unsigned i = 0; i < lanes.size(); ++i)
                put(lanes[i], ::ga2::loadHeapWord(addr(a0) + 8u * i));
            for (unsigned i = 0; i < lanes.size(); ++i)
                ::ga2::storeHeapWord(addr(out) + 8u * i, get(lanes[i]));
            if (extended)
            {
                put(firstWord, load(addr(a0) + 0x20u));
                store(addr(out) + 0x20u, get(firstWord));
            }
            put(remaining, word(addr(remaining) - 1u));
            put(a0, word(addr(a0) + stride));
            put(out, word(addr(out) + stride));
            if (static_cast<int32_t>(addr(remaining)) > 0)
                spin(backEdge, entry + resume, 32u);
        }
    };

    if (ctx)
    {
        const uint32_t frame = addr(sp) - 0x40u;
        put(sp, word(frame));
        for (unsigned i = 0; i < 5u; ++i)
            ::ga2::store<uint64_t>(frame + 0x10u + 8u * i, get(s0 + i));
        ::ga2::store<uint64_t>(frame + 0x38u, get(ra));
    }
    put(s0, get(a0));
    if (get(s0) != get(a1))
    {
        const uint32_t sourceRange = addr(a1);
        put(s4, load(sourceRange + 8u));
        put(t1, load(sourceRange + 4u));
        put(baseReg, load(addr(s0) + 4u));
        put(s3, get(t1));
        if (extended)
        {
            put(a2, get(s4));
            put(a0, 0x38e38e39u);
            put(v1, word(static_cast<uint32_t>(static_cast<int32_t>(addr(s4) - addr(s3)) >> 2)));
        }
        else
        {
            put(a3, get(s4));
            put(v1, word(addr(s4) - addr(s3)));
        }
        const uint32_t sourceBytes = addr(s4) - addr(s3);
        const uint64_t count = elementCount(sourceBytes);
        put(countReg, count);
        const uint64_t capacity = elementCount(static_cast<uint32_t>(load(addr(s0) + 12u)) - addr(baseReg));
        put(v0, capacity < count);
        put(t2, get(baseReg));
        if (get(v0))
        {
            put(v0, (labelSlot + 0x8000u) & 0xffff0000u);
            if (count)
            {
                const uint64_t bytes = word(extended ? sourceBytes & ~3u : static_cast<uint32_t>(count) * stride);
                if (!extended)
                    put(s2, bytes);
                const uint64_t label = load(labelSlot);
                put(a0, heap);
                put(a1, bytes);
                put(a2, 16u);
                put(a3, label);
                put(t0, file);
                put(t1, 0x7bu);
                dispatch(extended ? 0x8cu : 0x80u, kAddr_C00022);
                const auto allocation = C00022(gptr<void>(heap), bytes, 16u, gptr<const char>(static_cast<uint32_t>(label)),
                                                gptr<const char>(file), 0x7bu);
                reload();
                put(s1, word(allocation.addr));
            }
            else
            {
                put(s1, 0u);
                if (!extended)
                    put(s2, 0u);
            }
            put(a1, get(s4));
            put(a2, get(s1));
            put(a0, get(s3));
            put(a3, 0u);
            spill(s1);
            copyRemaining(extended ? 0xb4u : 0xa8u);
            put(baseReg, load(addr(s0) + 4u));
            put(v1, load(addr(s0) + 8u));
            put(a1, get(baseReg));
            put(v0, get(baseReg));
            spill(baseReg);
            walkTail(v1, extended ? 0xecu : 0xe4u, extended ? 0xd8u : 0xd0u);
            put(a0, heap & 0xffff0000u);
            if (get(a1))
            {
                put(a0, heap);
                put(a2, file);
                put(a3, 0x86u);
                dispatch(extended ? 0x108u : 0x100u, kAddr_C00024);
                C00024(gptr<void>(heap), gptr<void>(addr(a1)), file, 0x86u);
                reload();
            }
            store(addr(s0) + 4u, get(s1));
            store(addr(s0) + 12u, addr(s1) + static_cast<uint32_t>(count) * stride);
            put(baseReg, get(s1));
        }
        else
        {
            put(t0, load(addr(s0) + 8u));
            const uint32_t existingBytes = addr(t0) - addr(baseReg);
            const uint64_t existing = elementCount(existingBytes);
            put(v0, existing < count);
            put(v1, get(t0));
            if (get(v0))
            {
                const unsigned remaining = extended ? v1 : v0;
                const unsigned out = extended ? v0 : v1;
                if (!extended)
                    put(v1, get(t2));
                put(remaining, existing);
                put(out, get(t2));
                put(a0, get(s3));
                assignPrefix(remaining, out, t1, extended ? 0x274u : 0x244u, extended ? 0x220u : 0x1f8u);
                put(t1, load(addr(a1) + 4u));
                const auto end = load(addr(a1) + 8u);
                put(baseReg, load(addr(s0) + 4u));
                put(t0, load(addr(s0) + 8u));
                const uint32_t used = addr(t0) - addr(baseReg);
                put(a2, get(t0));
                put(a1, end);
                put(a3, 0u);
                put(a0, word(addr(t1) + (used & ~(extended ? 3u : 31u))));
                spill(t0);
                copyRemaining(extended ? 0x2a8u : 0x278u);
                put(baseReg, load(addr(s0) + 4u));
                if (!extended)
                    put(s2, word(addr(s1) << 5u));
            }
            else
            {
                put(a0, get(t1));
                put(v1, get(baseReg));
                put(v0, count);
                assignPrefix(v0, v1, a1, extended ? 0x1b4u : 0x194u, extended ? 0x160u : 0x148u);
                put(baseReg, load(addr(s0) + 4u));
                put(t0, load(addr(s0) + 8u));
                put(v0, get(v1));
                spill(v1);
                if (extended)
                    put(v1, word(addr(s2) << 3u));
                else
                    put(s2, word(addr(s1) << 5u));
                walkTail(t0, extended ? 0x1ecu : 0x1ccu, extended ? 0x1d8u : 0x1b8u);
            }
        }
        if (extended)
            put(v1, word(addr(s2) << 3u));
        store(addr(s0) + 8u, addr(baseReg) + static_cast<uint32_t>(count) * stride);
    }

    put(v0, get(s0));
    if (ctx)
    {
        const uint32_t frame = addr(sp);
        for (unsigned i = 0; i < 5u; ++i)
            put(s0 + i, ::ga2::load<uint64_t>(frame + 0x10u + 8u * i));
        put(ra, ::ga2::load<uint64_t>(frame + 0x38u));
        put(sp, word(frame + 0x40u));
        ctx->pc = addr(ra);
        ctx->branch_pc = entry + (extended ? 0x2e4u : 0x2acu);
        ctx->in_delay_slot = false;
    }
    return self;
}

// orig zettai 0x28c628, mugen-1 0x2a88b8, mugen-2 0x28e138, eigou-1 0x2b6810, eigou-2 0x2a9938; cluster C06410
// Assigns a range of descriptors with owned element buffers.
gptr<void> C06410(gptr<void> self, gptr<const void> source)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2ccb08u, 0x2e9058u, 0x2ce628u, 0x2f7108u, 0x2ea108u};
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t heap = heaps[GA2_DISC], label = labels[GA2_DISC], file = files[GA2_DISC];
    constexpr uint32_t entry = kAddr_C06410, stride = 0x18u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u;
    constexpr unsigned sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    local[a0] = word(self.addr);
    local[a1] = word(source.addr);
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        else
            local[reg] = value;
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto reload = [&] {
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        if (ctx)
        {
            ctx->branch_pc = entry + site;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
            reload();
        }
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        checkpoint(site, target, 8u);
    };
    const auto countFromUnits = [&](uint64_t units) {
        const int64_t product = static_cast<int64_t>(static_cast<int32_t>(units)) * -1431655765;
        const uint64_t low = word(static_cast<uint32_t>(product));
        if (ctx)
        {
            ctx->lo = low;
            ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
        }
        return low;
    };
    const auto units = [&](uint32_t bytes) {
        return word(static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 3));
    };
    const auto spill = [&](unsigned reg) {
        if (ctx)
            store(addr(sp), get(reg));
    };
    const auto copy = [&](uint32_t site) {
        dispatch(site, kAddr_C06414);
        C06414(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
        reload();
    };
    const auto destroy = [&](unsigned end, uint32_t site, uint32_t resume) {
        if (get(s0) != get(end))
        {
            put(a0, get(s0));
            do
            {
                put(s0, word(addr(s0) + stride));
                put(a1, 2u);
                dispatch(site, kAddr_C01802);
                C01802(gptr<void>(addr(a0)), 2u);
                reload();
                put(a0, get(s0));
                if (get(s0) != get(end))
                    checkpoint(site + 8u, entry + resume, 32u);
            } while (get(s0) != get(end));
        }
    };
    const auto assign = [&](unsigned from, unsigned to, uint32_t site, uint32_t resume) {
        if (static_cast<int32_t>(addr(s2)) > 0)
        {
            put(v0, load(addr(from)));
            do
            {
                put(a0, word(addr(to) + 8u));
                put(v1, load(addr(from) + 4u));
                put(a1, word(addr(from) + 8u));
                store(addr(to), get(v0));
                put(s2, word(addr(s2) - 1u));
                store(addr(to) + 4u, get(v1));
                put(to, word(addr(to) + stride));
                put(from, word(addr(from) + stride));
                dispatch(site, kAddr_C06407);
                C06407(gptr<void>(addr(a0)), gptr<const void>(addr(a1)));
                reload();
                if (static_cast<int32_t>(addr(s2)) > 0)
                {
                    put(v0, load(addr(from)));
                    checkpoint(site + 8u, entry + resume, 32u);
                }
            } while (static_cast<int32_t>(addr(s2)) > 0);
        }
    };
    if (ctx)
    {
        const uint32_t frame = addr(sp) - 0x50u;
        put(sp, word(frame));
        for (unsigned i = 0; i < 7u; ++i)
            ::ga2::store<uint64_t>(frame + 0x10u + 8u * i, get(s0 + i));
        ::ga2::store<uint64_t>(frame + 0x48u, get(ra));
    }
    put(s4, get(a0));
    put(s6, get(a1));
    if (get(s6) != get(s4))
    {
        put(t0, load(addr(s6) + 8u));
        put(a2, word(0xaaaaaaabu));
        put(a3, load(addr(s6) + 4u));
        put(a1, load(addr(s4) + 4u));
        put(s1, get(t0));
        put(v1, units(addr(t0) - addr(a3)));
        put(s0, get(a3));
        put(s5, countFromUnits(get(v1)));
        put(v0, countFromUnits(units(static_cast<uint32_t>(load(addr(s4) + 12u)) - addr(a1))));
        put(v0, get(v0) < get(s5));
        put(a0, get(a1));
        if (get(v0))
        {
            put(v0, (label + 0x8000u) & 0xffff0000u);
            if (get(s5))
            {
                put(a0, heap);
                put(a3, load(label));
                put(a1, word(addr(v1) << 3u));
                put(t0, file);
                put(a2, 16u);
                put(t1, 0x7bu);
                dispatch(0x98u, kAddr_C00022);
                const auto result = C00022(gptr<void>(heap), get(a1), 16u, gptr<const char>(addr(a3)),
                                           gptr<const char>(file), 0x7bu);
                reload();
                put(s2, word(result.addr));
            }
            else
                put(s2, 0u);
            put(a1, get(s1));
            put(a0, get(s0));
            put(a2, get(s2));
            put(a3, 0u);
            spill(s2);
            copy(0xbcu);
            put(a1, load(addr(s4) + 4u));
            put(s1, load(addr(s4) + 8u));
            put(s0, get(a1));
            spill(a1);
            destroy(s1, 0xe4u, 0xe0u);
            put(a1, load(addr(s4) + 4u));
            put(a0, heap & 0xffff0000u);
            if (get(a1))
            {
                put(a0, heap);
                put(a2, file);
                put(a3, 0x86u);
                dispatch(0x10cu, kAddr_C00024);
                C00024(gptr<void>(heap), gptr<void>(addr(a1)), file, 0x86u);
                reload();
            }
            store(addr(s4) + 4u, get(s2));
            store(addr(s4) + 12u, addr(s2) + addr(s5) * stride);
        }
        else
        {
            put(s3, load(addr(s4) + 8u));
            put(v0, countFromUnits(units(addr(s3) - addr(a1))));
            put(v0, get(v0) < get(s5));
            put(v1, get(s3));
            if (get(v0))
            {
                put(v1, units(addr(v1) - addr(a0)));
                put(v0, word(0xaaaaaaabu));
                put(s2, countFromUnits(get(v1)));
                put(s1, get(s0));
                put(s0, get(a0));
                assign(s1, s0, 0x204u, 0x1e8u);
                put(a3, load(addr(s6) + 4u));
                put(t0, load(addr(s6) + 8u));
                put(a1, load(addr(s4) + 4u));
                put(s3, load(addr(s4) + 8u));
                put(a0, word(addr(a3) + (addr(s3) - addr(a1)) / 8u * 8u));
                put(a1, get(t0));
                put(a2, get(s3));
                put(a3, 0u);
                spill(s3);
                copy(0x240u);
            }
            else
            {
                put(s0, get(a3));
                put(s1, get(a1));
                put(s2, get(s5));
                assign(s0, s1, 0x17cu, 0x160u);
                put(s3, load(addr(s4) + 8u));
                put(s0, get(s1));
                spill(s1);
                destroy(s3, 0x1a4u, 0x1a0u);
            }
        }
        put(v1, word(static_cast<uint32_t>(load(addr(s4) + 4u)) + addr(s5) * stride));
        store(addr(s4) + 8u, get(v1));
    }
    put(v0, get(s4));
    if (ctx)
    {
        const uint32_t frame = addr(sp);
        for (unsigned i = 0; i < 7u; ++i)
            put(s0 + i, ::ga2::load<uint64_t>(frame + 0x10u + 8u * i));
        put(ra, ::ga2::load<uint64_t>(frame + 0x48u));
        put(sp, word(frame + 0x50u));
        ctx->pc = addr(ra);
        ctx->branch_pc = entry + 0x284u;
        ctx->in_delay_slot = false;
    }
    return self;
}

namespace
{
    template<bool nested>
    void assignRepeated(gptr<void> first, gptr<void> end, gptr<const void> value)
    {
        constexpr uint32_t entry = nested ? kAddr_C06423 : kAddr_C06421;
        constexpr uint32_t targetEntry = nested ? kAddr_C06410 : kAddr_C06407;
        constexpr uint32_t offset = nested ? 4u : 8u, stride = nested ? 0x14u : 0x18u;
        constexpr uint32_t call = nested ? 0x3cu : 0x44u;
        constexpr unsigned firstWord = nested ? 2u : 3u;
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t data) {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
        };
        const auto checkpoint = [&](uint32_t site, uint32_t resume, uint32_t cycles) {
            if (ctx)
            {
                ctx->branch_pc = entry + site;
                ctx->pc = resume;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(cycles);
                ctx = ::ga2::g_env.ctx;
            }
        };
        uint64_t cursor = ctx ? get(4u) : word(first.addr);
        const uint64_t limit = ctx ? get(5u) : word(end.addr);
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x30u;
            put(29u, word(frame));
            for (unsigned reg = 0; reg < 4u; ++reg)
                ::ga2::store<uint64_t>(frame + reg * 8u, get(16u + reg));
            ::ga2::store<uint64_t>(frame + 0x20u, get(31u));
            put(16u, cursor);
            put(17u, get(6u));
            put(18u, limit);
        }
        if (cursor != limit)
        {
            put(19u, word(value.addr + offset));
            uint32_t left = ::ga2::load<uint32_t>(value.addr);
            put(firstWord, word(left));
            do
            {
                const uint32_t target = static_cast<uint32_t>(cursor);
                put(4u, word(target + offset));
                if constexpr (!nested)
                {
                    const uint32_t right = ::ga2::load<uint32_t>(value.addr + 4u);
                    put(2u, word(right));
                    put(5u, word(value.addr + offset));
                    ::ga2::store<uint32_t>(target, left);
                    ::ga2::store<uint32_t>(target + 4u, right);
                }
                else
                {
                    put(5u, word(value.addr + offset));
                    ::ga2::store<uint32_t>(target, left);
                }
                cursor = word(target + stride);
                put(16u, cursor);
                put(31u, entry + call + 8u);
                checkpoint(call, targetEntry, 8u);
                if constexpr (nested)
                    C06410(gptr<void>(target + offset), gptr<const void>(value.addr + offset));
                else
                    C06407(gptr<void>(target + offset), gptr<const void>(value.addr + offset));
                if (ctx)
                    ctx = ::ga2::g_env.ctx;
                if (cursor != limit)
                {
                    left = ::ga2::load<uint32_t>(value.addr);
                    put(firstWord, word(left));
                    checkpoint(call + 8u, entry + 0x30u, 32u);
                }
            } while (cursor != limit);
        }
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(29u));
            for (unsigned reg = 0; reg < 4u; ++reg)
                put(16u + reg, ::ga2::load<uint64_t>(frame + reg * 8u));
            put(31u, ::ga2::load<uint64_t>(frame + 0x20u));
            put(29u, word(frame + 0x30u));
            ctx->pc = static_cast<uint32_t>(get(31u));
            ctx->branch_pc = entry + call + 0x24u;
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x28d4d8, mugen-1 0x2a9768, mugen-2 0x28efe8, eigou-1 0x2b7720, eigou-2 0x2aa7e8; cluster C06421
// Assigns one owned descriptor to each destination in the range.
void C06421(gptr<void> first, gptr<void> end, gptr<const void> value)
{
    assignRepeated<false>(first, end, value);
}

// orig zettai 0x28d5b8, mugen-1 0x2a9848, mugen-2 0x28f0c8, eigou-1 0x2b7808, eigou-2 0x2aa8c8; cluster C06423
// Assigns a value and its owned descriptor range to each destination.
void C06423(gptr<void> first, gptr<void> end, gptr<const void> value)
{
    assignRepeated<true>(first, end, value);
}

// orig zettai 0x28b9d8, mugen-1 0x2a7c68, mugen-2 0x28d4e8, eigou-1 0x2b5b78, eigou-2 0x2a8ce8; cluster C06406
// Inserts counted copies, protecting the input when it aliases the shifted range.
void C06406(gptr<void>, gptr<void>, uint64_t, gptr<const void>)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2ccb04u, 0x2e9054u, 0x2ce624u, 0x2f7104u, 0x2ea104u};
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t heap = heaps[GA2_DISC], label = labels[GA2_DISC], file = files[GA2_DISC];
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t stride = 0x18u, entry = kAddr_C06406, late = extended ? 0x10u : 0u;
    constexpr int32_t descriptorInverse = -1431655765; // 0xaaaaaaab
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, sp = 29u, ra = 31u;

    // The stock stack holds an owned source descriptor that is passed to guest callees.
    auto *ctx = ::ga2::g_env.ctx;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t data) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        checkpoint(site, target, 8u);
    };
    const auto shift = [](uint32_t value, unsigned by) { return static_cast<int32_t>(value) >> by; };
    const auto multiply = [&](int32_t left, int32_t right) {
        const int64_t product = static_cast<int64_t>(left) * right;
        ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
        ctx->lo = word(static_cast<uint32_t>(product));
        return static_cast<uint64_t>(ctx->lo);
    };
    const auto allocate = [&](uint32_t site, uint32_t labelSlot, uint64_t bytes) {
        put(a3, load(labelSlot));
        put(a0, heap);
        put(a1, bytes);
        put(a2, 16u);
        put(t0, file);
        put(t1, 0x7bu);
        dispatch(site, kAddr_C00022);
        const auto result = C00022(gptr<void>(addr(a0)), get(a1), addr(a2), gptr<const char>(addr(a3)),
                                   gptr<const char>(addr(t0)), addr(t1));
        ctx = ::ga2::g_env.ctx;
        return word(result.addr);
    };
    const auto copyRange = [&](uint32_t site) {
        dispatch(site, kAddr_C06411);
        C06411(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto construct = [&](uint32_t site) {
        dispatch(site, kAddr_C06412);
        C06412(gptr<void>(addr(a0)), get(a1), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto fill = [&](uint32_t site) {
        dispatch(site, kAddr_C06421);
        C06421(gptr<void>(addr(a0)), gptr<void>(addr(a1)), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto destroy = [&](uint32_t site) {
        put(a1, 2u);
        dispatch(site, kAddr_C01802);
        C01802(gptr<void>(addr(a0)), addr(a1));
        ctx = ::ga2::g_env.ctx;
    };

    put(sp, word(addr(sp) - 0x90u));
    const uint32_t frame = addr(sp);
    for (unsigned i = 0; i < 7u; ++i)
        ::ga2::store<uint64_t>(frame + 0x50u + 8u * i, get(s0 + i));
    ::ga2::store<uint64_t>(frame + 0x88u, get(ra));
    put(t0, get(a2));
    put(s0, get(a3));
    put(s3, get(a0));
    put(s5, get(a1));
    store(frame, get(a2));
    if (get(t0))
    {
        put(v1, word(static_cast<uint32_t>(descriptorInverse)));
        put(a0, load(addr(s3) + 8u));
        put(v0, multiply(shift(static_cast<uint32_t>(load(addr(s3) + 12u)) - addr(a0), 3), descriptorInverse));
        put(v0, get(v0) < get(t0));
        if (get(v0))
        {
            put(a3, load(addr(s3) + 4u));
            put(a1, word(frame + 0x48u));
            put(a0, multiply(shift(addr(a0) - addr(a3), 3), descriptorInverse));
            store(frame + 0x48u, get(a0));
            put(v0, get(a0) < get(a2));
            if (get(v0))
                put(a1, get(sp));
            put(v1, load(addr(a1)));
            put(s4, word(addr(a0) + addr(v1)));
            put(v0, ((label + 4u + 0x8000u) & 0xffff0000u));
            if (get(s4))
            {
                put(s6, word(addr(s4) << 1u));
                put(s2, allocate(0x2c4u + late, label + 4u, word(addr(s4) * stride)));
                put(a3, load(addr(s3) + 4u));
            }
            else
            {
                put(s2, 0u);
                put(s6, 0u);
            }
            put(a0, get(a3));
            put(a3, 0u);
            put(a1, get(s5));
            put(a2, get(s2));
            store(frame + 0x44u, get(s2));
            copyRange(0x2f0u + late);

            put(a1, load(frame));
            put(a0, get(v0));
            put(a2, get(s0));
            put(a3, 0u);
            store(frame + 0x44u, get(v0));
            construct(0x308u + late);

            put(a1, load(addr(s3) + 8u));
            put(a2, get(v0));
            put(a0, get(s5));
            put(a3, 0u);
            store(frame + 0x44u, get(v0));
            copyRange(0x320u + late);

            put(a3, load(addr(s3) + 4u));
            put(s5, get(v0));
            put(s1, load(addr(s3) + 8u));
            put(s0, get(a3));
            store(frame + 0x44u, get(a3));
            if (get(s0) != get(s1))
            {
                put(a0, get(s0));
                do
                {
                    put(s0, word(addr(s0) + stride));
                    destroy(0x34cu + late);
                    put(a0, get(s0));
                    if (get(s0) != get(s1))
                        checkpoint(0x354u + late, entry + 0x348u + late, 32u);
                } while (get(s0) != get(s1));
            }
            put(a3, load(addr(s3) + 4u));
            put(a0, heap & 0xffff0000u);
            if (get(a3))
            {
                put(a1, get(a3));
                put(a3, 0x86u);
                put(a0, heap);
                put(a2, file);
                dispatch(0x378u + late, kAddr_C00024);
                C00024(gptr<void>(addr(a0)), gptr<void>(addr(a1)), get(a2), get(a3));
                ctx = ::ga2::g_env.ctx;
            }
            store(addr(s3) + 8u, get(s5));
            store(addr(s3) + 4u, get(s2));
            put(v0, word(addr(s2) + (addr(s6) + addr(s4)) * 8u));
            store(addr(s3) + 12u, get(v0));
        }
        else
        {
            // Preserve the source fields and deep-copy its inner range before shifting references.
            put(s1, word(addr(s0) + 8u));
            put(s6, word(frame + 0x10u));
            put(s2, word(frame + 0x18u));
            const uint64_t first = load(addr(s0));
            const uint64_t second = load(addr(s0) + 4u);
            put(t0, load(addr(s1) + 4u));
            put(a1, load(addr(s1) + 8u));
            const uint32_t span = addr(a1) - addr(t0);
            const int32_t innerUnits = shift(span, extended ? 2u : 5u);
            if (extended)
                put(t1, word(static_cast<uint32_t>(innerUnits)));
            const uint64_t innerCount = extended ? multiply(innerUnits, 0x38e38e39) :
                                                   word(static_cast<uint32_t>(innerUnits));
            store(addr(s6), first);
            store(addr(s6) + 4u, second);
            for (uint32_t offset : {4u, 8u, 12u})
                store(addr(s2) + offset, 0u);
            const uint64_t innerBytes = word(static_cast<uint32_t>(innerCount) * (extended ? 36u : 32u));
            put(s0, extended ? innerCount : innerBytes);
            put(v1, 0u);
            if (innerCount)
            {
                put(v0, (label + 0x8000u) & 0xffff0000u);
                const uint64_t allocationBytes = extended ? word(static_cast<uint32_t>(innerUnits) << 2u) : innerBytes;
                put(v1, allocate(extended ? 0xccu : 0xc4u, label, allocationBytes));
                put(t0, load(addr(s1) + 4u));
                put(a1, load(addr(s1) + 8u));
            }
            put(v0, word(addr(v1) + static_cast<uint32_t>(innerBytes)));
            store(addr(s2) + 4u, get(v1));
            store(addr(s2) + 8u, get(v1));
            store(addr(s2) + 12u, get(v0));
            put(a0, get(t0));
            put(a2, get(v1));
            put(a3, 0u);
            store(frame + 0x40u, get(v1));
            dispatch(extended ? 0x118u : 0x104u, kAddr_C06422);
            C06422(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
            ctx = ::ga2::g_env.ctx;
            put(s0, load(addr(s3) + 8u));
            put(s4, word(static_cast<uint32_t>(descriptorInverse)));
            store(addr(s2) + 8u, get(v0));
            put(v1, word(addr(s0) - addr(s5)));
            put(s2, word(static_cast<uint32_t>(shift(addr(v1), 3))));
            put(a2, load(frame));
            put(s1, multiply(static_cast<int32_t>(get(s2)), descriptorInverse));
            put(v0, get(a2) < get(s1));
            put(a1, word(addr(a2) - addr(s1)));
            if (get(v0))
            {
                put(a0, word(addr(s0) - addr(a2) * stride));
                put(a1, get(s0));
                put(a2, get(s0));
                put(a3, 0u);
                store(frame + 0x44u, get(s0));
                copyRange(extended ? 0x168u : 0x154u);

                put(a0, load(addr(s3) + 8u));
                put(a2, load(frame));
                put(s2, get(s0));
                put(v0, word(addr(a2) * stride));
                put(s0, word(addr(s0) - addr(v0)));
                put(a0, word(addr(a0) + addr(v0)));
                put(v1, word(static_cast<uint32_t>(shift(addr(s0) - addr(s5), 3))));
                put(s1, multiply(static_cast<int32_t>(get(v1)), descriptorInverse));
                store(addr(s3) + 8u, get(a0));

                if (static_cast<int32_t>(get(s1)) > 0)
                {
                    put(s0, word(addr(s0) - stride));
                    do
                    {
                        put(s2, word(addr(s2) - stride));
                        put(v0, load(addr(s0)));
                        put(s1, word(addr(s1) - 1u));
                        put(v1, load(addr(s0) + 4u));
                        put(a0, word(addr(s2) + 8u));
                        store(addr(s2), get(v0));
                        put(a1, word(addr(s0) + 8u));
                        store(addr(s2) + 4u, get(v1));
                        dispatch(0x1b4u + late, kAddr_C06407);
                        C06407(gptr<void>(addr(a0)), gptr<const void>(addr(a1)));
                        ctx = ::ga2::g_env.ctx;
                        if (static_cast<int32_t>(get(s1)) > 0)
                        {
                            put(s0, word(addr(s0) - stride));
                            checkpoint(0x1bcu + late, entry + 0x198u + late, 32u);
                        }
                    } while (static_cast<int32_t>(get(s1)) > 0);
                }
                put(a2, load(frame));
                put(a0, get(s5));
                put(a1, word(addr(a0) + addr(a2) * stride));
                put(a2, get(s6));
                fill(0x1dcu + late);
            }
            else
            {
                put(a2, get(s6));
                put(a0, get(s0));
                put(a3, 0u);
                store(frame + 0x44u, get(s0));
                construct(0x1fcu + late);

                put(v1, load(frame));
                put(a0, get(s5));
                put(t0, load(addr(s3) + 8u));
                put(a1, get(s0));
                put(v1, word(addr(v1) - addr(s1)));
                put(a3, 0u);
                put(v0, word(addr(v1) * stride));
                put(t0, word(addr(t0) + addr(v0)));
                store(addr(s3) + 8u, get(t0));
                put(a2, get(t0));
                store(frame + 0x44u, get(t0));
                copyRange(0x234u + late);

                put(v1, word(addr(s2) << 3u));
                put(v0, load(addr(s3) + 8u));
                put(a0, get(s5));
                put(a1, get(s0));
                put(a2, get(s6));
                put(v0, word(addr(v0) + addr(v1)));
                store(addr(s3) + 8u, get(v0));
                fill(0x254u + late);
            }
            put(a0, get(s6));
            destroy(0x260u + late);
        }
    }
    for (unsigned i = 0; i < 7u; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + 0x50u + 8u * i));
    put(ra, ::ga2::load<uint64_t>(frame + 0x88u));
    put(sp, word(frame + 0x90u));
    ctx->pc = addr(ra);
    ctx->branch_pc = entry + 0x3b8u + late;
    ctx->in_delay_slot = false;
}

// orig zettai 0x28c1c8, mugen-1 0x2a8458, mugen-2 0x28dcd8, eigou-1 0x2b63b0, eigou-2 0x2a94d8; cluster C06409
// Inserts counted copies of a value with an owned range of descriptors.
void C06409(gptr<void>, gptr<void>, uint64_t, gptr<const void>)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2ccb08u, 0x2e9058u, 0x2ce628u, 0x2f7108u, 0x2ea108u};
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t heap = heaps[GA2_DISC], label = labels[GA2_DISC], file = files[GA2_DISC];
    constexpr uint32_t entry = kAddr_C06409, stride = 0x14u, childStride = 0x18u;
    constexpr int32_t outerInverse = -858993459; // 0xcccccccd
    constexpr int32_t childInverse = -1431655765; // 0xaaaaaaab
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
    constexpr unsigned sp = 29u, fp = 30u, ra = 31u;

    // The stock stack holds an owned source descriptor that is passed to guest callees.
    auto *ctx = ::ga2::g_env.ctx;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t data) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        checkpoint(site, target, 8u);
    };
    const auto shift = [](uint32_t value, unsigned by) { return static_cast<int32_t>(value) >> by; };
    const auto multiply = [&](int32_t left, int32_t right) {
        const int64_t product = static_cast<int64_t>(left) * right;
        ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
        ctx->lo = word(static_cast<uint32_t>(product));
        return static_cast<uint64_t>(ctx->lo);
    };
    const auto allocate = [&](uint32_t site, uint32_t labelSlot, uint64_t bytes) {
        put(a3, load(labelSlot));
        put(a0, heap);
        put(a1, bytes);
        put(a2, 16u);
        put(t0, file);
        put(t1, 0x7bu);
        dispatch(site, kAddr_C00022);
        const auto result = C00022(gptr<void>(addr(a0)), get(a1), addr(a2), gptr<const char>(addr(a3)),
                                   gptr<const char>(addr(t0)), addr(t1));
        ctx = ::ga2::g_env.ctx;
        return word(result.addr);
    };
    const auto copyRange = [&](uint32_t site) {
        dispatch(site, kAddr_C06415);
        C06415(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto construct = [&](uint32_t site) {
        dispatch(site, kAddr_C06416);
        C06416(gptr<void>(addr(a0)), get(a1), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto fill = [&](uint32_t site) {
        dispatch(site, kAddr_C06423);
        C06423(gptr<void>(addr(a0)), gptr<void>(addr(a1)), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto destroy = [&](uint32_t site) {
        put(a1, 2u);
        dispatch(site, kAddr_C01802);
        C01802(gptr<void>(addr(a0)), addr(a1));
        ctx = ::ga2::g_env.ctx;
    };

    const auto release = [&](uint32_t site) {
        put(a0, heap);
        put(a2, file);
        put(a3, 0x86u);
        dispatch(site, kAddr_C00024);
        C00024(gptr<void>(addr(a0)), gptr<void>(addr(a1)), get(a2), get(a3));
        ctx = ::ga2::g_env.ctx;
    };
    const auto destroyRange = [&](unsigned limit, uint32_t site, uint32_t resume) {
        if (get(s0) != get(limit))
        {
            put(a0, get(s0));
            do
            {
                put(s0, word(addr(s0) + childStride));
                destroy(site);
                put(a0, get(s0));
                if (get(s0) != get(limit))
                    checkpoint(site + 8u, entry + resume, 32u);
            } while (get(s0) != get(limit));
        }
    };

    put(sp, word(addr(sp) - 0xa0u));
    const uint32_t frame = addr(sp);
    for (unsigned i = 0; i < 8u; ++i)
        ::ga2::store<uint64_t>(frame + 0x50u + 8u * i, get(s0 + i));
    ::ga2::store<uint64_t>(frame + 0x90u, get(fp));
    ::ga2::store<uint64_t>(frame + 0x98u, get(ra));
    put(t0, get(a2));
    put(s0, get(a3));
    put(s4, get(a0));
    put(s3, get(a1));
    store(frame, get(a2));
    if (get(t0))
    {
        put(v1, word(static_cast<uint32_t>(outerInverse)));
        put(a0, load(addr(s4) + 8u));
        put(v0, multiply(shift(static_cast<uint32_t>(load(addr(s4) + 12u)) - addr(a0), 2), outerInverse));
        put(v0, get(v0) < get(t0));
        if (get(v0))
        {
            put(a3, load(addr(s4) + 4u));
            put(a1, word(frame + 0x48u));
            put(a0, multiply(shift(addr(a0) - addr(a3), 2), outerInverse));
            store(frame + 0x48u, get(a0));
            put(v0, get(a0) < get(a2));
            if (get(v0))
                put(a1, get(sp));
            put(v1, load(addr(a1)));
            put(s7, word(addr(a0) + addr(v1)));
            put(v0, (label + 4u + 0x8000u) & 0xffff0000u);
            if (get(s7))
            {
                put(fp, word(addr(s7) << 2u));
                put(s6, allocate(0x314u, label + 4u, word(addr(s7) * stride)));
                put(a3, load(addr(s4) + 4u));
            }
            else
            {
                put(s6, 0u);
                put(fp, 0u);
            }

            put(a0, get(a3));
            put(a3, 0u);
            put(a1, get(s3));
            put(a2, get(s6));
            store(frame + 0x44u, get(s6));
            copyRange(0x340u);

            put(a1, load(frame));
            put(a0, get(v0));
            put(a2, get(s0));
            put(a3, 0u);
            store(frame + 0x44u, get(v0));
            construct(0x358u);

            put(a1, load(addr(s4) + 8u));
            put(a2, get(v0));
            put(a0, get(s3));
            put(a3, 0u);
            store(frame + 0x44u, get(v0));
            copyRange(0x370u);
            store(frame + 0x4cu, get(v0));

            put(a3, load(addr(s4) + 4u));
            put(s5, load(addr(s4) + 8u));
            put(s3, get(a3));
            store(frame + 0x44u, get(a3));
            if (get(s3) != get(s5))
            {
                put(s1, word(addr(s3) + 4u));
                do
                {
                    put(v0, load(addr(s1) + 4u));
                    put(s2, load(addr(s1) + 8u));
                    put(s0, get(v0));
                    store(frame + 0x40u, get(v0));
                    destroyRange(s2, 0x3b4u, 0x3b0u);

                    put(a1, load(addr(s1) + 4u));
                    put(v0, heap & 0xffff0000u);
                    if (get(a1))
                    {
                        put(v1, (file + 0x8000u) & 0xffff0000u);
                        release(0x3dcu);
                    }
                    put(s3, word(addr(s3) + stride));
                    put(s1, word(addr(s3) + 4u));
                    if (get(s3) != get(s5))
                        checkpoint(0x3e8u, entry + 0x398u, 32u);
                } while (get(s3) != get(s5));
            }

            put(a3, load(addr(s4) + 4u));
            put(a0, heap & 0xffff0000u);
            if (get(a3))
            {
                put(a1, get(a3));
                release(0x40cu);
            }
            put(v1, load(frame + 0x4cu));
            store(addr(s4) + 4u, get(s6));
            put(v0, word(addr(s6) + (addr(fp) + addr(s7)) * 4u));
            store(addr(s4) + 8u, get(v1));
            store(addr(s4) + 12u, get(v0));
        }
        else
        {
            put(s1, word(addr(s0) + 4u));
            put(v1, word(static_cast<uint32_t>(childInverse)));
            put(s7, word(frame + 0x10u));
            put(s6, word(frame + 0x14u));
            put(a1, load(addr(s1) + 8u));
            put(t0, load(addr(s1) + 4u));
            put(a0, load(addr(s0)));
            put(a2, word(static_cast<uint32_t>(shift(addr(a1) - addr(t0), 3))));
            store(addr(s7), get(a0));
            for (uint32_t offset : {4u, 8u, 12u})
                store(addr(s6) + offset, 0u);
            put(s0, multiply(static_cast<int32_t>(get(a2)), childInverse));
            if (get(s0))
            {
                put(v0, (label + 0x8000u) & 0xffff0000u);
                put(v1, allocate(0xccu, label, word(addr(a2) << 3u)));
                put(a1, load(addr(s1) + 8u));
                put(t0, load(addr(s1) + 4u));
            }
            else
                put(v1, 0u);

            put(v0, word(addr(v1) + addr(s0) * childStride));
            store(addr(s6) + 4u, get(v1));
            store(addr(s6) + 8u, get(v1));
            put(a2, get(v1));
            put(a0, get(t0));
            store(addr(s6) + 12u, get(v0));
            put(a3, 0u);
            put(s5, word(0xcccc0000u));
            store(frame + 0x40u, get(v1));
            dispatch(0x118u, kAddr_C06414);
            C06414(gptr<const void>(addr(a0)), gptr<const void>(addr(a1)), gptr<void>(addr(a2)));
            ctx = ::ga2::g_env.ctx;

            put(s0, load(addr(s4) + 8u));
            put(s5, word(static_cast<uint32_t>(outerInverse)));
            put(a2, load(frame));
            put(v1, word(addr(s0) - addr(s3)));
            store(addr(s6) + 8u, get(v0));
            put(s2, word(static_cast<uint32_t>(shift(addr(v1), 2))));
            put(s1, multiply(static_cast<int32_t>(get(s2)), outerInverse));
            put(v0, get(a2) < get(s1));
            put(a1, word(addr(a2) - addr(s1)));
            if (get(v0))
            {
                put(a0, word(addr(s0) - addr(a2) * stride));
                put(a1, get(s0));
                put(a2, get(s0));
                put(a3, 0u);
                store(frame + 0x44u, get(s0));
                copyRange(0x164u);

                put(a0, load(addr(s4) + 8u));
                put(a2, load(frame));
                put(s2, get(s0));
                put(v0, word(addr(a2) * stride));
                put(s1, word(addr(s0) - addr(v0)));
                put(a0, word(addr(a0) + addr(v0)));
                put(v1, word(static_cast<uint32_t>(shift(addr(s1) - addr(s3), 2))));
                put(s0, multiply(static_cast<int32_t>(get(v1)), outerInverse));
                store(addr(s4) + 8u, get(a0));
                if (static_cast<int32_t>(get(s0)) > 0)
                {
                    put(s1, word(addr(s1) - stride));
                    do
                    {
                        put(s2, word(addr(s2) - stride));
                        put(v0, load(addr(s1)));
                        put(s0, word(addr(s0) - 1u));
                        put(a0, word(addr(s2) + 4u));
                        put(a1, word(addr(s1) + 4u));
                        store(addr(s2), get(v0));
                        dispatch(0x1bcu, kAddr_C06410);
                        C06410(gptr<void>(addr(a0)), gptr<const void>(addr(a1)));
                        ctx = ::ga2::g_env.ctx;
                        if (static_cast<int32_t>(get(s0)) > 0)
                        {
                            put(s1, word(addr(s1) - stride));
                            checkpoint(0x1c4u, entry + 0x1a8u, 32u);
                        }
                    } while (static_cast<int32_t>(get(s0)) > 0);
                }
                put(a2, load(frame));
                put(a0, get(s3));
                put(a1, word(addr(a0) + addr(a2) * stride));
                put(a2, get(s7));
                fill(0x1e4u);
            }
            else
            {
                put(a2, get(s7));
                put(a0, get(s0));
                put(a3, 0u);
                store(frame + 0x44u, get(s0));
                construct(0x204u);

                put(v1, load(frame));
                put(a0, get(s3));
                put(t0, load(addr(s4) + 8u));
                put(a1, get(s0));
                put(v1, word(addr(v1) - addr(s1)));
                put(a3, 0u);
                put(v0, word(addr(v1) * stride));
                put(t0, word(addr(t0) + addr(v0)));
                store(addr(s4) + 8u, get(t0));
                put(a2, get(t0));
                store(frame + 0x44u, get(t0));
                copyRange(0x23cu);

                put(v1, word(addr(s2) << 2u));
                put(v0, load(addr(s4) + 8u));
                put(a0, get(s3));
                put(a1, get(s0));
                put(a2, get(s7));
                put(v0, word(addr(v0) + addr(v1)));
                store(addr(s4) + 8u, get(v0));
                fill(0x25cu);
            }

            put(v0, load(frame + 0x18u));
            put(s1, load(frame + 0x1cu));
            put(s0, get(v0));
            store(frame + 0x40u, get(v0));
            destroyRange(s1, 0x284u, 0x280u);
            put(a1, load(addr(s6) + 4u));
            put(a0, heap & 0xffff0000u);
            if (get(a1))
                release(0x2acu);
        }
    }
    for (unsigned i = 0; i < 8u; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + 0x50u + 8u * i));
    put(fp, ::ga2::load<uint64_t>(frame + 0x90u));
    put(ra, ::ga2::load<uint64_t>(frame + 0x98u));
    put(sp, word(frame + 0xa0u));
    ctx->pc = addr(ra);
    ctx->branch_pc = entry + 0x458u;
    ctx->in_delay_slot = false;
}

namespace
{
void insertRecordsGuestEntry()
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t labels[]{0x2ccb04u, 0x2e9054u, 0x2ce624u, 0x2f7104u, 0x2ea104u};
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t heap = heaps[GA2_DISC], label = labels[GA2_DISC], file = files[GA2_DISC];
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t stride = extended ? 0x24u : 0x20u;
    constexpr uint32_t entry = kAddr_C06404, frameSize = extended ? 0xa0u : 0x80u;
    constexpr uint32_t spillOffset = extended ? 0x40u : 0x30u, savedOffset = spillOffset + 0x10u;
    constexpr uint32_t savedCount = extended ? 8u : 6u, savedReturn = savedOffset + 8u * savedCount;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u, t0 = 8u, t1 = 9u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
    constexpr unsigned sp = 29u, ra = 31u;
    constexpr unsigned self = extended ? s2 : s1, source = extended ? s7 : s5;
    constexpr unsigned temp = extended ? s6 : s4, suffixUnits = extended ? s5 : s2;
    constexpr unsigned suffixCount = extended ? s1 : s2, loopCount = extended ? v1 : a0;
    auto *ctx = ::ga2::g_env.ctx;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t data) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto checkpoint = [&](uint32_t site, uint32_t target, uint32_t cycles) {
        ctx->branch_pc = entry + site;
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(cycles);
        ctx = ::ga2::g_env.ctx;
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        put(ra, entry + site + 8u);
        checkpoint(site, target, 8u);
    };
    const auto units = [](uint32_t bytes) {
        return word(static_cast<uint32_t>(static_cast<int32_t>(bytes) >> (extended ? 2u : 5u)));
    };
    const auto count = [&](uint64_t narrowedUnits) {
        if (!extended)
            return narrowedUnits;
        const int64_t product = static_cast<int64_t>(static_cast<int32_t>(narrowedUnits)) * 0x38e38e39;
        ctx->hi = word(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u));
        ctx->lo = word(static_cast<uint32_t>(product));
        return static_cast<uint64_t>(ctx->lo);
    };
    const auto copyRange = [&](uint32_t site) {
        dispatch(site, kAddr_Game_UninitCopyRecords_C06419);
        Game_UninitCopyRecords_C06419(get(a0), get(a1), get(a2));
        ctx = ::ga2::g_env.ctx;
    };
    const auto construct = [&](uint32_t site) {
        dispatch(site, kAddr_Game_UninitFillRecords_C06420);
        Game_UninitFillRecords_C06420(get(a0), static_cast<int64_t>(get(a1)), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto assign = [&](uint32_t site) {
        dispatch(site, kAddr_C06418);
        C06418(gptr<void>(addr(a0)), gptr<void>(addr(a1)), gptr<const void>(addr(a2)));
        ctx = ::ga2::g_env.ctx;
    };
    const auto transferWords = [&](uint32_t to, uint32_t from, const std::array<unsigned, 4> &lanes) {
        for (unsigned i = 0; i < lanes.size(); ++i)
            put(lanes[i], ::ga2::loadHeapWord(from + i * 8u));
        for (unsigned i = 0; i < lanes.size(); ++i)
            ::ga2::storeHeapWord(to + i * 8u, get(lanes[i]));
    };

    put(sp, word(addr(sp) - frameSize));
    const uint32_t frame = addr(sp);
    for (unsigned i = 0; i < savedCount; ++i)
        ::ga2::store<uint64_t>(frame + savedOffset + 8u * i, get(s0 + i));
    ::ga2::store<uint64_t>(frame + savedReturn, get(ra));
    put(v1, get(a2));
    put(self, get(a0));
    put(s3, get(a1));
    put(source, get(a3));
    store(frame, get(a2));
    if (get(v1))
    {
        put(s0, load(addr(self) + 8u));
        if (extended)
            put(s4, 0x38e38e39u);
        put(v0, count(units(static_cast<uint32_t>(load(addr(self) + 12u)) - addr(s0))));
        put(v0, get(v0) < get(v1));
        if (get(v0))
        {
            put(a3, load(addr(self) + 4u));
            put(extended ? a1 : a0, word(frame + spillOffset + 4u));
            const unsigned oldCount = extended ? a0 : a1;
            put(oldCount, count(units(addr(s0) - addr(a3))));
            store(frame + spillOffset + 4u, get(oldCount));
            put(v0, get(oldCount) < get(a2));
            if (get(v0))
                put(extended ? a1 : a0, get(sp));
            put(v1, load(addr(extended ? a1 : a0)));
            const unsigned capacity = extended ? s1 : a0;
            put(capacity, word(addr(oldCount) + addr(v1)));
            put(v0, (label + 0x8000u) & 0xffff0000u);
            if (get(capacity))
            {
                put(extended ? s4 : s2, word(addr(capacity) << (extended ? 3u : 5u)));
                put(a3, load(label));
                put(a0, heap);
                put(a1, extended ? word(addr(capacity) * stride) : get(s2));
                put(a2, 16u);
                put(t0, file);
                put(t1, 0x7bu);
                dispatch(extended ? 0x27cu : 0x22cu, kAddr_C00022);
                const auto allocation = C00022(gptr<void>(addr(a0)), get(a1), addr(a2), gptr<const char>(addr(a3)),
                                               gptr<const char>(addr(t0)), addr(t1));
                ctx = ::ga2::g_env.ctx;
                put(s0, word(allocation.addr));
                put(a3, load(addr(self) + 4u));
            }
            else
            {
                put(s0, 0u);
                put(extended ? s4 : s2, 0u);
            }
            put(a0, get(a3));
            put(a3, 0u);
            put(a1, get(s3));
            put(a2, get(s0));
            store(frame + spillOffset, get(s0));
            copyRange(extended ? 0x2a8u : 0x258u);

            put(a1, load(frame));
            put(a0, get(v0));
            put(a2, get(source));
            put(a3, 0u);
            store(frame + spillOffset, get(v0));
            construct(extended ? 0x2c0u : 0x270u);

            put(a1, load(addr(self) + 8u));
            put(a2, get(v0));
            put(a0, get(s3));
            put(a3, 0u);
            store(frame + spillOffset, get(v0));
            copyRange(extended ? 0x2d8u : 0x288u);

            put(a1, load(addr(self) + 4u));
            put(s3, get(v0));
            put(v1, load(addr(self) + 8u));
            put(v0, get(a1));
            store(frame + spillOffset, get(a1));
            if (get(v0) != get(v1))
            {
                put(v0, word(addr(v0) + stride));
                while (get(v0) != get(v1))
                {
                    put(v0, word(addr(v0) + stride));
                    checkpoint(extended ? 0x314u : 0x2c4u, entry + (extended ? 0x300u : 0x2b0u), 32u);
                }
            }
            put(a0, heap & 0xffff0000u);
            if (get(a1))
            {
                put(a0, heap);
                put(a2, file);
                put(a3, 0x86u);
                dispatch(extended ? 0x330u : 0x2e0u, kAddr_C00024);
                C00024(gptr<void>(addr(a0)), gptr<void>(addr(a1)), get(a2), get(a3));
                ctx = ::ga2::g_env.ctx;
            }
            const uint32_t newBytes = extended ? (addr(s4) + addr(s1)) * 4u : addr(s2);
            put(v0, word(addr(s0) + newBytes));
            store(addr(self) + 8u, get(s3));
            store(addr(self) + 12u, get(v0));
            store(addr(self) + 4u, get(s0));
        }
        else
        {
            put(temp, word(frame + 0x10u));
            const uint64_t tailUnits = units(addr(s0) - addr(s3));
            transferWords(addr(temp), addr(source), extended ? std::array{v0, v1, a0, a1} :
                                                               std::array{v1, a0, a1, a2});
            if (extended)
            {
                put(v0, load(addr(source) + 32u));
                store(addr(temp) + 32u, get(v0));
            }
            put(suffixUnits, tailUnits);
            put(suffixCount, count(tailUnits));
            const unsigned insertCount = extended ? v1 : a0;
            put(insertCount, load(frame));
            put(v0, get(insertCount) < get(suffixCount));
            put(a1, word(addr(insertCount) - addr(suffixCount)));
            if (get(v0))
            {
                const uint32_t bytes = addr(insertCount) * stride;
                put(a0, word(addr(s0) - bytes));
                put(a1, get(s0));
                put(a2, get(s0));
                put(a3, 0u);
                store(frame + spillOffset, get(s0));
                copyRange(extended ? 0xecu : 0xc4u);

                const unsigned newEnd = extended ? a0 : v1;
                put(newEnd, load(addr(self) + 8u));
                put(a2, load(frame));
                put(a3, get(s0));
                put(v0, word(addr(a2) * stride));
                put(a1, word(addr(s0) - addr(v0)));
                put(newEnd, word(addr(newEnd) + addr(v0)));
                put(loopCount, count(units(addr(a1) - addr(s3))));
                store(addr(self) + 8u, get(newEnd));
                while (static_cast<int32_t>(get(loopCount)) > 0)
                {
                    put(a3, word(addr(a3) - stride));
                    put(a1, word(addr(a1) - stride));
                    transferWords(addr(a3), addr(a1), extended ? std::array{a2, t0, v0, a0} :
                                                               std::array{t0, v0, v1, a2});
                    if (extended)
                    {
                        put(a2, load(addr(a1) + 32u));
                        store(addr(a3) + 32u, get(a2));
                    }
                    put(loopCount, word(addr(loopCount) - 1u));
                    if (static_cast<int32_t>(get(loopCount)) > 0)
                        checkpoint(extended ? 0x17cu : 0x144u, entry + (extended ? 0x128u : 0xf8u), 32u);
                }
                put(a2, load(frame));
                put(a0, get(s3));
                put(a1, word(addr(a0) + addr(a2) * stride));
                put(a2, get(temp));
                assign(extended ? 0x19cu : 0x15cu);
            }
            else
            {
                put(a0, get(s0));
                put(a2, get(temp));
                put(a3, 0u);
                store(frame + spillOffset, get(s0));
                construct(extended ? 0x1bcu : 0x17cu);

                const unsigned newEnd = extended ? t0 : v0;
                put(v1, load(frame));
                put(a0, get(s3));
                put(newEnd, load(addr(self) + 8u));
                put(a1, get(s0));
                put(v1, word(addr(v1) - addr(suffixCount)));
                put(a3, 0u);
                if (extended)
                    put(v0, word(addr(v1) * stride));
                else
                    put(v1, word(addr(v1) * stride));
                put(newEnd, word(addr(newEnd) + addr(extended ? v0 : v1)));
                store(addr(self) + 8u, get(newEnd));
                put(a2, get(newEnd));
                store(frame + spillOffset, get(newEnd));
                copyRange(extended ? 0x1f4u : 0x1acu);

                put(v1, word(addr(suffixUnits) << (extended ? 2u : 5u)));
                put(v0, load(addr(self) + 8u));
                put(a0, get(s3));
                put(a1, get(s0));
                put(a2, get(temp));
                put(v0, word(addr(v0) + addr(v1)));
                store(addr(self) + 8u, get(v0));
                assign(extended ? 0x214u : 0x1ccu);
            }
        }
    }
    for (unsigned i = 0; i < savedCount; ++i)
        put(s0 + i, ::ga2::load<uint64_t>(frame + savedOffset + 8u * i));
    put(ra, ::ga2::load<uint64_t>(frame + savedReturn));
    put(sp, word(frame + frameSize));
    ctx->pc = addr(ra);
    ctx->branch_pc = entry + (extended ? 0x374u : 0x314u);
    ctx->in_delay_slot = false;
}

} // namespace

// orig zettai 0x28b640, mugen-1 0x2a78d0, mugen-2 0x28d150, eigou-1 0x2b5780, eigou-2 0x2a8950; cluster C06404
// Inserts counted copies of a plain record, including aliased input. Entered as the guest function (ctx->pc at its entry)
// it reads a0-a3 and finishes as the original; called from C++ it passes the typed arguments and leaves the caller's
// guest state as it was.
void C06404(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    namespace ne = ::ga2::native_entry;
    if (ne::atGuestEntry(kAddr_C06404))
    {
        insertRecordsGuestEntry();
        return;
    }
    const ne::Saved saved;
    saved.arg(4u, self.addr);
    saved.arg(5u, position.addr);
    saved.arg64(6u, count);
    saved.arg(7u, value.addr);
    saved.enter(kAddr_C06404);
    insertRecordsGuestEntry();
    saved.restore();
}

GA2_END_DISC_NS
