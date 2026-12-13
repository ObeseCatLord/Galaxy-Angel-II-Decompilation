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

    enum class Cleanup { None, ClearByteAndHalf, ClearBytes, RestoreWord };

    void deleteObject(uint32_t entry, gptr<void> object, uint32_t flags, Cleanup cleanup, uint32_t restore = 0u)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        };
        const bool release = (flags & 1u) != 0u;
        if (ctx)
        {
            if (cleanup == Cleanup::RestoreWord)
                put(2u, word(restore));
            else if (cleanup != Cleanup::None)
                put(2u, get(4u));
            const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
            put(29u, word(frame));
            put(5u, release);
            ::ga2::store<uint64_t>(frame, get(31u));
        }
        switch (cleanup)
        {
        case Cleanup::None:
            break;
        case Cleanup::ClearByteAndHalf:
            ::ga2::store<uint8_t>(object.addr, 0u);
            ::ga2::store<uint16_t>(object.addr + 0x20u, 0u);
            break;
        case Cleanup::ClearBytes:
            ::ga2::store<uint8_t>(object.addr, 0u);
            ::ga2::store<uint8_t>(object.addr + 0x41u, 0u);
            break;
        case Cleanup::RestoreWord:
            ::ga2::store<uint32_t>(object.addr + 0xc8u, restore);
            break;
        }
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(29u));
            put(31u, ::ga2::load<uint64_t>(frame));
            put(29u, word(frame + 0x10u));
            const uint32_t site = cleanup == Cleanup::None ? (release ? 0x14u : 0x24u)
                                                            : (release ? 0x20u : 0x2cu);
            ctx->branch_pc = entry + site;
            ctx->pc = release ? kAddr_C00060 : static_cast<uint32_t>(get(31u));
            ctx->in_delay_slot = false;
        }
        if (release)
            C00060(object);
    }
}

// orig zettai 0x291950, mugen-1 0x2ade00, mugen-2 0x293460, eigou-1 0x2bbe48, eigou-2 0x2aee80; cluster C06529
// Clears the first byte and a halfword, then conditionally releases the object.
void C06529(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06529, self, flags, Cleanup::ClearByteAndHalf);
}

// orig zettai 0x2839b0, mugen-1 0x29f510, mugen-2 0x285470, eigou-1 0x2ac290, eigou-2 0x2a0590; cluster C06179
// Clears two bytes and conditionally releases the object.
void C06179(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06179, self, flags, Cleanup::ClearBytes);
}

// orig zettai 0x1718d8, mugen-1 0x17c390, mugen-2 0x173378, eigou-1 0x1801a0, eigou-2 0x17ceb0; cluster C01950
// Tail-dispatches to the default release wrapper when bit zero is set.
void C01950(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C01950, self, flags, Cleanup::None);
}

// orig zettai 0x132758, mugen-1 0x1330f0, mugen-2 0x132e18, eigou-1 0x133250, eigou-2 0x1330f0; cluster C00910
// Tail-dispatches to the default release wrapper when bit zero is set.
void C00910(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C00910, self, flags, Cleanup::None);
}

// orig zettai 0x118d58, mugen-1 0x118eb0, mugen-2 0x118dd8, eigou-1 0x118eb0, eigou-2 0x118eb0; cluster C00446
// Restores the object word at +0xc8 and conditionally releases the object.
void C00446(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3f98u, 0x2f0598u, 0x2d5a98u, 0x2fe698u, 0x2f1658u};
    deleteObject(kAddr_C00446, self, flags, Cleanup::RestoreWord, original[GA2_DISC]);
}

// orig zettai 0x103ad8, mugen-1 0x103b38, mugen-2 0x103b60, eigou-1 0x103b38, eigou-2 0x103b38; cluster C00063
// Selects the front or back default-heap allocation wrapper.
gptr<void> C00063(uint64_t size, uint64_t direction)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t heap = heaps[GA2_DISC], entry = kAddr_C00063;
    const bool back = direction == 1u;
    const auto allocate = [&] {
        if (back)
            return C00023(gptr<void>(heap), size, 16u, {}, {}, 0u);
        return C00022(gptr<void>(heap), size, 16u, {}, {}, 0u);
    };
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
        return allocate();

    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
    const uint32_t site = back ? 0x2cu : 0x58u;
    put(29u, word(frame));
    put(2u, 1u);
    ::ga2::store<uint64_t>(frame, get(31u));
    put(3u, get(4u));
    put(4u, heap);
    put(5u, get(3u));
    put(6u, 16u);
    put(7u, 0u);
    put(8u, 0u);
    put(31u, entry + site + 8u);
    put(9u, 0u);
    ctx->pc = back ? kAddr_C00023 : kAddr_C00022;
    ctx->branch_pc = entry + site;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    const auto result = allocate();
    ctx = ::ga2::g_env.ctx;
    const uint32_t stack = static_cast<uint32_t>(get(29u));
    put(31u, ::ga2::load<uint64_t>(stack));
    put(29u, word(stack + 0x10u));
    ctx->pc = static_cast<uint32_t>(get(31u));
    ctx->branch_pc = entry + 0x64u;
    ctx->in_delay_slot = false;
    return result;
}

// orig zettai 0x10e9e0, mugen-1 0x10ea48, mugen-2 0x10ea60, eigou-1 0x10ea48, eigou-2 0x10ea48; cluster C00235
// Detaches a reference and releases the record and its buffers when the count reaches zero.
void C00235(gptr<void> self)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t files[]{0x2d9658u, 0x2f5e68u, 0x2db1d8u, 0x3040e8u, 0x2f6f68u};
    constexpr uint32_t heap = heaps[GA2_DISC], file = files[GA2_DISC], entry = kAddr_C00235;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned record = 16u, owner = 17u, savedHeap = 18u, savedFile = 19u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    local[owner] = word(self.addr);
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
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        if (ctx)
        {
            put(ra, entry + site + 8u);
            ctx->branch_pc = entry + (site == 0xa4u ? 0x9cu : site);
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto release = [&](uint32_t site) {
        dispatch(site, kAddr_C00024);
        C00024(gptr<void>(addr(a0)), gptr<void>(addr(a1)), get(a2), get(a3));
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    if (ctx)
    {
        const uint32_t frame = addr(sp) - 0x30u;
        put(sp, word(frame));
        for (unsigned i = 0; i < 4u; ++i)
            ::ga2::store<uint64_t>(frame + 8u * i, get(record + i));
        ::ga2::store<uint64_t>(frame + 0x20u, get(ra));
        put(owner, get(a0));
    }
    put(a1, load(addr(owner) + 4u));
    put(v0, get(a1) & 1u);
    put(v1, word(-2u));
    if (get(v0))
    {
        put(a0, word(-5u));
        store(addr(owner), 0u);
        put(v1, get(a1) & word(-8u));
        put(record, load(addr(owner) + 0x0cu));
        store(addr(owner) + 4u, get(v1));
        put(v0, word(load(addr(record)) - 1u));
        store(addr(record), get(v0));
        if (static_cast<int32_t>(addr(v0)) <= 0)
        {
            put(v0, load(addr(record) + 4u));
            put(a1, get(v0));
            if (get(v0))
            {
                put(v0, heap & 0xffff0000u);
                put(v1, (file + 0x8000u) & 0xffff0000u);
                put(savedHeap, heap);
                put(savedFile, file);
                put(a0, get(savedHeap));
                put(a2, get(savedFile));
                put(a3, 0x11cu);
                release(0x80u);
                put(a0, get(savedHeap));
                put(v0, load(addr(record) + 8u));
                put(a2, get(savedFile));
                put(a3, 0x120u);
                store(addr(record) + 4u, 0u);
                put(a1, get(v0));
                if (get(v0))
                {
                    release(0xa4u);
                    store(addr(record) + 8u, 0u);
                }
                put(a1, load(addr(record) + 0x0cu));
                put(a0, get(savedHeap));
                if (get(a1))
                {
                    put(a2, get(savedFile));
                    put(a3, 0x125u);
                    release(0xc0u);
                    store(addr(record) + 0x0cu, 0u);
                }
            }
            put(a0, get(record));
            dispatch(0xccu, kAddr_C00060);
            C00060(gptr<void>(addr(a0)));
            if (ctx)
                ctx = ::ga2::g_env.ctx;
        }
        store(addr(owner) + 0x0cu, 0u);
    }
    if (ctx)
    {
        const uint32_t frame = addr(sp);
        for (unsigned i = 0; i < 4u; ++i)
            put(record + i, ::ga2::load<uint64_t>(frame + 8u * i));
        put(ra, ::ga2::load<uint64_t>(frame + 0x20u));
        put(sp, word(frame + 0x30u));
        ctx->pc = addr(ra);
        ctx->branch_pc = entry + 0xecu;
        ctx->in_delay_slot = false;
    }
}

// orig zettai 0x101ab0, mugen-1 0x101b10, mugen-2 0x101b38, eigou-1 0x101b10, eigou-2 0x101b10; cluster C00017
// Adds an allocation to the pool and splices its new entries onto the free list.
void C00017(gptr<void> self)
{
    constexpr uint32_t files[]{0x2d7438u, 0x2f3c48u, 0x2d8fc0u, 0x301ec8u, 0x2f4d48u};
    constexpr uint32_t file = files[GA2_DISC], entry = kAddr_C00017;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto load = [](uint32_t address) { return ::ga2::load<uint32_t>(address); };
    const auto store = [](uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); };
    const uint32_t heap = load(self.addr);
    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
        put(29u, word(frame));
        ::ga2::store<uint64_t>(frame, get(16u));
        put(16u, get(4u));
        ::ga2::store<uint64_t>(frame + 8u, get(31u));
        put(4u, word(heap));
        put(5u, 0x810u);
        put(6u, 0x10u);
        put(7u, file + 0x10u);
        put(8u, file);
        put(9u, 0xcbfu);
        put(10u, 0u);
        put(31u, entry + 0x3cu);
        put(11u, 0u);
        ctx->branch_pc = entry + 0x34u;
        ctx->pc = kAddr_C00013;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }
    const auto block = C00013(gptr<void>(heap), 0x810u, 0x10u, gptr<const char>(file + 0x10u),
                               gptr<const char>(file), 0xcbfu, 0u, 0u);
    if (ctx)
        ctx = ::ga2::g_env.ctx;
    const uint32_t first = block.addr + 4u;
    put(4u, word(block.addr));
    put(9u, word(first));
    if (block.addr)
    {
        const uint32_t count = load(self.addr + 0x18u) + 1u;
        const uint32_t previousBlock = load(self.addr + 4u);
        put(13u, word(block.addr + 8u));
        put(14u, word(block.addr + 0xcu));
        store(block.addr, previousBlock);
        put(15u, word(block.addr + 0x10u));
        store(self.addr + 0x18u, count);
        store(self.addr + 4u, block.addr);
        put(12u, word(block.addr + 8u));
        put(11u, word(block.addr + 0xcu));
        put(10u, word(block.addr + 0x10u));
        for (uint32_t i = 0u; i < 102u; ++i)
        {
            const uint32_t item = first + i * 0x14u;
            put(2u, word(item + 4u));
            put(3u, word(item + 8u));
            put(4u, word(item + 12u));
            put(6u, (i + 1u) * 0x14u);
            put(8u, word(100u - i));
            store(item, 0u);
            store(item + 16u, item + 0x14u);
            put(7u, word(item + 0x28u));
            store(item + 4u, 0u);
            put(5u, word(item + 0x14u));
            store(item + 8u, 0u);
            store(item + 12u, 0u);
            if (ctx && i < 101u)
            {
                ctx->branch_pc = entry + 0xb4u;
                ctx->pc = entry + 0x88u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }
        }
        const uint32_t last = first + 0x7f8u;
        store(last, 0u);
        store(last + 4u, 0u);
        const uint32_t previousHead = load(self.addr + 8u);
        put(2u, word(previousHead));
        store(last + 8u, 0u);
        store(last + 16u, previousHead);
        store(last + 12u, 0u);
        store(self.addr + 8u, first);
    }
    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(29u));
        put(16u, ::ga2::load<uint64_t>(frame));
        put(31u, ::ga2::load<uint64_t>(frame + 8u));
        put(29u, word(frame + 0x10u));
        ctx->pc = static_cast<uint32_t>(get(31u));
        ctx->branch_pc = entry + 0xe0u;
        ctx->in_delay_slot = false;
    }
}

GA2_END_DISC_NS
