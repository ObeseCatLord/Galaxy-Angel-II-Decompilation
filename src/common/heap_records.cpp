#include "ga2gen.h"

#include <initializer_list>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t defaultHeap = heaps[GA2_DISC];

    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint32_t read(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void write(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }

    struct Caller
    {
        uint32_t entry;
        R5900Context *ctx;

        explicit Caller(uint32_t address) : entry(address), ctx(::ga2::g_env.ctx)
        {
            if (ctx && ctx->pc != entry)
                ctx = nullptr;
        }

        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }

        void put(unsigned reg, uint64_t value) const
        {
            if (ctx)
                ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        }

        uint32_t stack() const { return static_cast<uint32_t>(get(29u)); }

        void dispatch(uint32_t site, uint32_t target, uint32_t branch = 0u)
        {
            if (ctx)
            {
                put(31u, entry + site + 8u);
                ctx->branch_pc = entry + (branch ? branch : site);
                ctx->pc = target;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(8u);
                ctx = ::ga2::g_env.ctx;
            }
        }

        void reload()
        {
            if (ctx)
                ctx = ::ga2::g_env.ctx;
        }

        void finish(uint32_t stackSize, uint32_t site) const
        {
            if (ctx)
            {
                put(29u, word(stack() + stackSize));
                ctx->branch_pc = entry + site;
                ctx->pc = static_cast<uint32_t>(get(31u));
                ctx->in_delay_slot = false;
            }
        }
    };
}

// orig zettai 0x117ab0, mugen-1 0x117b88, mugen-2 0x117b30, eigou-1 0x117b88, eigou-2 0x117b88; cluster C00422
// Allocates a list node and links it after the sentinel.
void C00422(gptr<void> self, uint32_t value)
{
    constexpr uint32_t labels[]{0x2b6668u, 0x2d2b68u, 0x2b8168u, 0x2e0be8u, 0x2d3be8u};
    constexpr uint32_t files[]{0x2d9ed0u, 0x2f66e0u, 0x2dba50u, 0x304960u, 0x2f77e0u};
    constexpr uint32_t label = labels[GA2_DISC], file = files[GA2_DISC];
    Caller call(kAddr_C00422);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x40u));
        call.put(2u, (label + 0x8000u) & 0xffff0000u);
        ::ga2::store<uint64_t>(call.stack() + 0x30u, call.get(31u));
    }
    const uint32_t name = read(label);
    uint32_t sentinel = read(self.addr + 0x2cu);
    if (call.ctx)
    {
        call.put(7u, word(name));
        call.put(8u, file);
        call.put(3u, word(sentinel));
        write(call.stack() + 0x20u, value);
        call.put(5u, 12u);
        call.put(4u, defaultHeap);
        call.put(6u, 16u);
        call.put(9u, 0x7bu);
        write(call.stack() + 0x10u, sentinel);
    }
    call.dispatch(0x34u, kAddr_C00022);
    const auto node = C00022(gptr<void>(defaultHeap), 12u, 16u, gptr<const char>(name), gptr<const char>(file), 0x7bu);
    call.reload();
    if (call.ctx)
        value = read(call.stack() + 0x20u);
    call.put(5u, word(node.addr));
    if (node.addr + 8u)
        write(node.addr + 8u, value);
    if (call.ctx)
    {
        sentinel = read(call.stack() + 0x10u);
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 0x30u));
    }
    call.put(2u, word(sentinel));
    write(node.addr, sentinel);
    const uint32_t next = read(sentinel + 4u);
    call.put(3u, word(next));
    write(node.addr + 4u, next);
    const uint32_t successor = read(sentinel + 4u);
    call.put(4u, word(successor));
    write(successor, node.addr);
    write(sentinel + 4u, node.addr);
    call.finish(0x40u, 0x70u);
}

// orig zettai 0x1da1c0, mugen-1 0x1f2860, mugen-2 0x1dbc68, eigou-1 0x1fcb98, eigou-2 0x1f3440; cluster C03500
// Allocates a counted record and initializes its header.
gptr<void> C03500(uint32_t count)
{
    constexpr uint32_t labels[]{0x2e4e08u, 0x3024d8u, 0x2e6aa8u, 0x310c50u, 0x303908u};
    constexpr uint32_t label = labels[GA2_DISC];
    Caller call(kAddr_C03500);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x10u));
        ::ga2::store<uint64_t>(call.stack(), call.get(16u));
        call.put(16u, call.get(4u));
        call.put(4u, defaultHeap);
        call.put(5u, word(count * 12u + 20u));
        call.put(6u, 16u);
        call.put(7u, label);
        call.put(8u, label + 8u);
        ::ga2::store<uint64_t>(call.stack() + 8u, call.get(31u));
        call.put(9u, 0x1du);
    }
    call.dispatch(0x3cu, kAddr_C00022);
    const auto block = C00022(gptr<void>(defaultHeap), word(count * 12u + 20u), 16u,
                               gptr<const char>(label), gptr<const char>(label + 8u), 0x1du);
    call.reload();
    call.put(4u, UINT64_MAX);
    call.put(3u, word(block.addr));
    if (call.ctx)
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 8u));
    write(block.addr + 8u, count);
    if (call.ctx)
        call.put(16u, ::ga2::load<uint64_t>(call.stack()));
    write(block.addr + 12u, UINT32_MAX);
    write(block.addr + 16u, 0u);
    write(block.addr, 0u);
    call.finish(0x10u, 0x64u);
    return block;
}

// orig zettai 0x12d9b0, mugen-1 0x12e228, mugen-2 0x12e070, eigou-1 0x12e388, eigou-2 0x12e228; cluster C00797
// Releases the allocation held at self +8 and clears the field.
void C00797(gptr<void> self)
{
    constexpr uint32_t files[]{0x2dbdd0u, 0x2f85e0u, 0x2dd950u, 0x306860u, 0x2f96e0u};
    constexpr uint32_t file = files[GA2_DISC], line = GA2_DISC_IS(ZETTAI) ? 0x1b7u : 0x1b9u;
    Caller call(kAddr_C00797);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x10u));
        ::ga2::store<uint64_t>(call.stack(), call.get(16u));
        call.put(16u, call.get(4u));
        ::ga2::store<uint64_t>(call.stack() + 8u, call.get(31u));
    }
    const uint32_t pointer = read(self.addr + 8u);
    call.put(2u, word(pointer));
    call.put(5u, word(pointer));
    if (pointer)
    {
        call.put(4u, defaultHeap);
        call.put(6u, file);
        call.put(7u, line);
        call.dispatch(0x2cu, kAddr_C00024);
        C00024(gptr<void>(defaultHeap), gptr<void>(pointer), file, line);
        call.reload();
        write(self.addr + 8u, 0u);
    }
    if (call.ctx)
    {
        call.put(16u, ::ga2::load<uint64_t>(call.stack()));
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 8u));
    }
    call.finish(0x10u, 0x40u);
}

// orig zettai 0x10d8b8, mugen-1 0x10d920, mugen-2 0x10d938, eigou-1 0x10d920, eigou-2 0x10d920; cluster C00219
// Drops an indexed record's reference and releases the final allocation.
int32_t C00219(uint64_t index)
{
    constexpr uint32_t tables[]{0x4e90f8u, 0x506c78u, 0x4ead78u, 0x5154f8u, 0x5080f8u};
    constexpr uint32_t files[]{0x2d9618u, 0x2f5e28u, 0x2db198u, 0x3040a8u, 0x2f6f28u};
    constexpr uint32_t table = tables[GA2_DISC], file = files[GA2_DISC];
    Caller call(kAddr_C00219);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x10u));
        ::ga2::store<uint64_t>(call.stack(), call.get(16u));
        ::ga2::store<uint64_t>(call.stack() + 8u, call.get(31u));
    }
    call.put(3u, index < 8u);
    uint32_t record = 0u;
    if (index < 8u)
    {
        call.put(1u, table);
        const uint32_t address = table + static_cast<uint32_t>(index) * 0x28u;
        const uint32_t active = read(address);
        call.put(3u, word(active));
        record = active ? address : 0u;
    }
    call.put(16u, word(record));
    int32_t result = -1;
    if (record)
    {
        result = 0;
        call.put(2u, 0u);
        const uint32_t count = read(record + 0x10u) - 1u;
        call.put(3u, word(count));
        write(record + 0x10u, count);
        if (static_cast<int32_t>(count) <= 0)
        {
            const uint32_t heap = read(record + 0x14u);
            const uint32_t pointer = read(record + 0x0cu);
            call.put(4u, word(heap));
            call.put(5u, word(pointer));
            call.put(6u, file);
            call.put(7u, 0x219u);
            call.dispatch(0x64u, kAddr_C00024);
            C00024(gptr<void>(heap), gptr<void>(pointer), file, 0x219u);
            call.reload();
            write(record, 0u);
            write(record + 0x24u, 0u);
            write(record + 0x18u, UINT32_MAX);
            for (uint32_t offset : {4u, 8u, 0xcu, 0x14u, 0x10u, 0x1cu})
                write(record + offset, 0u);
        }
    }
    call.put(2u, word(result));
    if (call.ctx)
    {
        call.put(16u, ::ga2::load<uint64_t>(call.stack()));
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 8u));
    }
    call.finish(0x10u, 0xacu);
    return result;
}

// orig zettai 0x126ed8, mugen-1 0x1270a8, mugen-2 0x126f58, eigou-1 0x127168, eigou-2 0x1270a8; cluster C00662
// Clears the embedded object's word and releases the allocation held at self +4.
uint32_t C00662(gptr<void> self)
{
    constexpr uint32_t files[]{0x2dbbf0u, 0x2f8400u, 0x2dd770u, 0x306680u, 0x2f9500u};
    constexpr uint32_t file = files[GA2_DISC], line = GA2_DISC_IS(EIGOU_1) ? 0xd1u : 0xc4u;
    Caller call(kAddr_C00662);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x10u));
        ::ga2::store<uint64_t>(call.stack(), call.get(16u));
        call.put(16u, call.get(4u));
        ::ga2::store<uint64_t>(call.stack() + 8u, call.get(31u));
        call.put(4u, word(self.addr + 8u));
    }
    call.dispatch(0x10u, kAddr_Common_ClearWord9C);
    Common_ClearWord9C(gptr<void>(self.addr + 8u));
    call.reload();

    const uint32_t pointer = read(self.addr + 4u);
    call.put(2u, word(pointer));
    call.put(4u, defaultHeap);
    call.put(5u, word(pointer));
    call.put(6u, file);
    call.put(7u, line);
    if (pointer)
    {
        call.dispatch(0x38u, kAddr_C00024, 0x30u);
        C00024(gptr<void>(defaultHeap), gptr<void>(pointer), file, line);
        call.reload();
        write(self.addr + 4u, 0u);
    }
    call.put(2u, 1u);
    if (call.ctx)
    {
        call.put(16u, ::ga2::load<uint64_t>(call.stack()));
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 8u));
    }
    call.finish(0x10u, 0x50u);
    return 1u;
}

// orig zettai 0x1ca858, mugen-1 0x1e2328, mugen-2 0x1cc2f8, eigou-1 0x1ec268, eigou-2 0x1e2f08; cluster C03209
// Walks the eight-byte range, releases its allocation and conditionally releases its owner.
void C03209(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t files[]{0x2e43d0u, 0x301aa0u, 0x2e6070u, 0x310110u, 0x302ed0u};
    constexpr uint32_t file = files[GA2_DISC], entry = kAddr_C03209;
    Caller call(entry);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x30u));
        ::ga2::store<uint64_t>(call.stack() + 0x10u, call.get(16u));
        call.put(16u, call.get(4u));
        ::ga2::store<uint64_t>(call.stack() + 0x18u, call.get(17u));
        call.put(17u, call.get(5u));
        ::ga2::store<uint64_t>(call.stack() + 0x20u, call.get(31u));
    }
    const uint32_t start = read(self.addr + 4u);
    const uint32_t end = read(self.addr + 8u);
    call.put(5u, word(start));
    call.put(3u, word(end));
    call.put(2u, word(start));
    if (call.ctx)
        write(call.stack(), start);
    if (start != end)
    {
        uint32_t cursor = start + 8u;
        call.put(2u, word(cursor));
        while (cursor != end)
        {
            cursor += 8u;
            call.put(2u, word(cursor));
            if (call.ctx)
            {
                call.ctx->branch_pc = entry + 0x44u;
                call.ctx->pc = entry + 0x30u;
                call.ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                call.reload();
            }
        }
    }
    call.put(4u, defaultHeap & 0xffff0000u);
    if (start)
    {
        call.put(4u, defaultHeap);
        call.put(6u, file);
        call.put(7u, 0x86u);
        call.dispatch(0x60u, kAddr_C00024);
        C00024(gptr<void>(defaultHeap), gptr<void>(start), file, 0x86u);
        call.reload();
    }
    const bool releaseOwner = (flags & 1u) != 0u;
    call.put(2u, releaseOwner);
    if (releaseOwner)
    {
        call.put(4u, word(self.addr));
        call.dispatch(0x74u, kAddr_C00060);
        C00060(self);
        call.reload();
    }
    if (call.ctx)
    {
        call.put(16u, ::ga2::load<uint64_t>(call.stack() + 0x10u));
        call.put(17u, ::ga2::load<uint64_t>(call.stack() + 0x18u));
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 0x20u));
    }
    call.finish(0x30u, 0x88u);
}

// orig zettai 0x168230, mugen-1 0x172c18, mugen-2 0x169cd0, eigou-1 0x176910, eigou-2 0x173738; cluster C01802
// Releases the separate allocation, the record range, and optionally the owner.
void C01802(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t files[]{0x2e0278u, 0x2fd568u, 0x2e1f18u, 0x30bb98u, 0x2fe998u};
    constexpr uint32_t file = files[GA2_DISC], entry = kAddr_C01802;
    constexpr uint32_t stride = GA2_DISC_IS(EIGOU_1) ? 0x24u : 0x20u;
    Caller call(entry);
    if (call.ctx)
    {
        call.put(29u, word(call.stack() - 0x30u));
        for (unsigned i = 0u; i < 3u; ++i)
            ::ga2::store<uint64_t>(call.stack() + 0x10u + 8u * i, call.get(16u + i));
        ::ga2::store<uint64_t>(call.stack() + 0x28u, call.get(31u));
        call.put(17u, call.get(4u));
        call.put(18u, call.get(5u));
    }
    call.put(16u, word(self.addr + 4u));
    const uint32_t separate = read(self.addr + 4u);
    call.put(4u, word(separate));
    if (separate)
    {
        call.dispatch(0x28u, kAddr_C00062, 0x20u);
        C00062(gptr<void>(separate));
        call.reload();
        write(self.addr + 4u, 0u);
    }

    const uint32_t end = read(self.addr + 0x10u);
    const uint32_t start = read(self.addr + 0x0cu);
    call.put(3u, word(end));
    call.put(5u, word(start));
    call.put(2u, word(start));
    if (call.ctx)
        write(call.stack(), start);
    if (start != end)
    {
        uint32_t cursor = start + stride;
        call.put(2u, word(cursor));
        while (cursor != end)
        {
            cursor += stride;
            call.put(2u, word(cursor));
            if (call.ctx)
            {
                call.ctx->branch_pc = entry + 0x64u;
                call.ctx->pc = entry + 0x50u;
                call.ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                call.reload();
            }
        }
    }
    call.put(4u, defaultHeap & 0xffff0000u);
    if (start)
    {
        call.put(4u, defaultHeap);
        call.put(6u, file);
        call.put(7u, 0x86u);
        call.dispatch(0x80u, kAddr_C00024);
        C00024(gptr<void>(defaultHeap), gptr<void>(start), file, 0x86u);
        call.reload();
    }
    const bool releaseOwner = (flags & 1u) != 0u;
    call.put(2u, releaseOwner);
    if (call.ctx)
        call.put(16u, ::ga2::load<uint64_t>(call.stack() + 0x10u));
    if (releaseOwner)
    {
        call.put(4u, word(self.addr));
        call.dispatch(0x94u, kAddr_C00060);
        C00060(self);
        call.reload();
        if (call.ctx)
            call.put(16u, ::ga2::load<uint64_t>(call.stack() + 0x10u));
    }
    if (call.ctx)
    {
        call.put(17u, ::ga2::load<uint64_t>(call.stack() + 0x18u));
        call.put(18u, ::ga2::load<uint64_t>(call.stack() + 0x20u));
        call.put(31u, ::ga2::load<uint64_t>(call.stack() + 0x28u));
    }
    call.finish(0x30u, 0xacu);
}

GA2_END_DISC_NS
