#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    uint64_t load64(uint32_t addr)
    {
        uint64_t value;
        std::memcpy(&value, &::ga2::at<uint8_t>(addr), sizeof(value));
        return value;
    }
    void store64(uint32_t addr, uint64_t value)
    {
        std::memcpy(&::ga2::at<uint8_t>(addr), &value, sizeof(value));
    }
    uint64_t advance32(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }
    struct CopyLoop
    {
        R5900Context *ctx;
        uint32_t entry;
        explicit CopyLoop(uint32_t pc) : ctx(::ga2::g_env.ctx), entry(pc)
        {
            if (ctx && ctx->pc != entry)
                ctx = nullptr;
        }
        void put(unsigned r, uint64_t v) const
        {
            if (ctx)
                ::ga2::abi::setScalarReg(ctx->r[r], v);
        }
        uint64_t read(unsigned r) const
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[r]));
        }
        void branch(uint32_t offset) const
        {
            if (ctx)
            {
                ctx->branch_pc = entry + offset;
                ctx->in_delay_slot = false;
            }
        }
        void resume(uint32_t offset)
        {
            ctx->pc = entry + offset;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }
        void block(uint32_t src, uint32_t dst) const
        {
            // Keep all four loads ahead of the first store for overlapping records.
            const uint64_t a = load64(src), b = load64(src + 8u);
            const uint64_t c = load64(src + 16u), d = load64(src + 24u);
            put(8, a); put(9, b); put(10, c); put(11, d);
            store64(dst, a); store64(dst + 8u, b);
            store64(dst + 16u, c); store64(dst + 24u, d);
        }
    };

    void repeatRecord(uint32_t entry, uint32_t size, uint64_t cursor, uint64_t count, uint64_t source)
    {
        CopyLoop loop(entry);
        loop.branch(0);
        loop.put(2, cursor);
        if (!count)
            return;
        for (;;)
        {
            if (cursor)
            {
                uint64_t src = source, dst = cursor, end = advance32(src, size);
                loop.put(4, end);
                for (;;)
                {
                    loop.block(static_cast<uint32_t>(src), static_cast<uint32_t>(dst));
                    src = advance32(src, 32);
                    dst = advance32(dst, 32);
                    loop.put(3, src);
                    loop.put(7, dst);
                    loop.branch(0x48);
                    if (src == end)
                        break;
                    if (loop.ctx)
                    {
                        loop.resume(0x1c);
                        src = loop.read(3);
                        end = loop.read(4);
                        dst = loop.read(7);
                        cursor = loop.read(2);
                        count = loop.read(5);
                    }
                }
            }
            count = advance32(count, -1u);
            cursor = advance32(cursor, size);
            loop.put(2, cursor);
            loop.put(5, count);
            loop.branch(0x54);
            if (!count)
                break;
            if (loop.ctx)
            {
                loop.resume(8);
                cursor = loop.read(2);
                count = loop.read(5);
                source = loop.read(6);
            }
        }
    }
}

// orig zettai 0x0027dbc0, mugen-1 0x00299720, mugen-2 0x0027f680, eigou-1 0x002a64a0, eigou-2 0x0029a7a0; cluster C06078
// Advance both cursors even when the destination is null.
uint64_t Common_Copy8Until_C06078(uint64_t first, uint64_t last, uint64_t dest)
{
    CopyLoop loop(kAddr_Common_Copy8Until_C06078);
    loop.branch(0);
    if (first == last)
        return dest;
    for (;;)
    {
        if (dest)
        {
            const auto value = load64(static_cast<uint32_t>(first));
            loop.put(3, value);
            store64(static_cast<uint32_t>(dest), value);
        }
        first = advance32(first, 8);
        dest = advance32(dest, 8);
        loop.put(4, first);
        loop.put(2, dest);
        loop.branch(0x2c);
        if (first == last)
            return dest;
        if (loop.ctx)
        {
            loop.resume(8);
            first = loop.read(4);
            last = loop.read(5);
            dest = loop.read(2);
        }
    }
}

// orig zettai 0x00284578, mugen-1 0x002a0310, mugen-2 0x00286038, eigou-1 0x002ad090, eigou-2 0x002a1390; cluster C06199
// Repeat a 284-byte record. The two alignment paths have different resume addresses.
uint64_t Common_UninitCopy11C_C06199(uint64_t dest, uint64_t count, uint64_t source)
{
    CopyLoop loop(kAddr_Common_UninitCopy11C_C06199);
    if (count)
    {
        for (;;)
        {
            loop.put(3, source);
            if (dest)
            {
                uint64_t src = source, dst = dest, end = advance32(source, 256);
                const bool aligned = ((dest | source) & 7u) == 0;
                loop.put(2, end);
                for (;;)
                {
                    loop.block(static_cast<uint32_t>(src), static_cast<uint32_t>(dst));
                    src = advance32(src, 32);
                    dst = advance32(dst, 32);
                    loop.put(3, src);
                    loop.put(7, dst);
                    loop.branch(aligned ? 0xb0 : 0x70);
                    if (src == end)
                        break;
                    if (loop.ctx)
                    {
                        loop.resume(aligned ? 0x84 : 0x24);
                        src = loop.read(3);
                        dst = loop.read(7);
                        end = loop.read(2);
                        dest = loop.read(4);
                        count = loop.read(5);
                    }
                }
                const auto s = static_cast<uint32_t>(src), d = static_cast<uint32_t>(dst);
                const uint64_t a = load64(s), b = load64(s + 8), c = load64(s + 16);
                const auto tail = field<uint32_t>(gptr<void>(s), 24);
                loop.put(8, b);
                loop.put(9, c);
                loop.put(10, advance32(tail, 0));
                store64(d, a);
                store64(d + 8, b);
                store64(d + 16, c);
                field<uint32_t>(gptr<void>(d), 24) = tail;
                loop.put(2, a);
            }
            count = advance32(count, -1u);
            dest = advance32(dest, 284);
            loop.put(5, count);
            loop.put(4, dest);
            loop.branch(0xf4);
            if (!count)
                break;
            if (loop.ctx)
            {
                loop.resume(8);
                dest = loop.read(4);
                count = loop.read(5);
                source = loop.read(6);
            }
        }
    }
    loop.branch(0xfc);
    return dest;
}

static uint64_t repeatEight(uint32_t entry, uint64_t dest, uint64_t count, uint64_t source)
{
    CopyLoop loop(entry);
    loop.branch(0);
    if (!count)
        return dest;
    for (;;)
    {
        count = advance32(count, -1u);
        loop.put(5, count);
        if (dest)
        {
            const auto value = load64(static_cast<uint32_t>(source));
            loop.put(3, value);
            store64(static_cast<uint32_t>(dest), value);
        }
        dest = advance32(dest, 8);
        loop.put(2, dest);
        loop.branch(0x2c);
        if (!count)
            return dest;
        if (loop.ctx)
        {
            loop.resume(8);
            dest = loop.read(2);
            count = loop.read(5);
            source = loop.read(6);
        }
    }
}

// orig zettai 0x00291a78, mugen-1 0x002adf28, mugen-2 0x00293588, eigou-1 0x002bbf70, eigou-2 0x002aefa8; cluster C06533
// Reload the same unaligned doubleword for each destination.
uint64_t Game_CopyRepeated8_C06533(uint64_t dest, uint64_t count, uint64_t source)
{
    return repeatEight(kAddr_Game_CopyRepeated8_C06533, dest, count, source);
}

// orig zettai 0x00285868, mugen-1 0x002a1678, mugen-2 0x00287328, eigou-1 0x002ae3f8, eigou-2 0x002a26f8; cluster C06232
// Same loop at a separate entry with its own backedge and resume addresses.
uint64_t Game_CopyRepeated8_C06232(uint64_t dest, uint64_t count, uint64_t source)
{
    return repeatEight(kAddr_Game_CopyRepeated8_C06232, dest, count, source);
}

// orig zettai 0x00293ff0, mugen-1 0x002b04a0, mugen-2 0x00295b00, eigou-1 0x002be4e8, eigou-2 0x002b1520; cluster C06566
// Repeat the current source word, including when writing to address zero.
uint64_t Game_CopyWords_C06566(uint64_t dest, uint64_t count, uint64_t source)
{
    CopyLoop loop(kAddr_Game_CopyWords_C06566);
    if (count)
    {
        for (;;)
        {
            const auto word = field<uint32_t>(gptr<void>(static_cast<uint32_t>(source)), 0);
            loop.put(2, advance32(word, 0));
            count = advance32(count, -1u);
            loop.put(5, count);
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(dest)), 0) = word;
            dest = advance32(dest, 4);
            loop.put(4, dest);
            loop.branch(0x1c);
            if (!count)
                break;
            if (loop.ctx)
            {
                loop.resume(8);
                dest = loop.read(4);
                count = loop.read(5);
                source = loop.read(6);
            }
        }
    }
    loop.branch(0x24);
    return dest;
}

// orig zettai 0x002940f0, mugen-1 0x002b05a0, mugen-2 0x00295c00, eigou-1 0x002be5e8, eigou-2 0x002b1620; cluster C06569
// Repeat a record in eight blocks.
void Game_UninitCopy100_C06569(uint64_t dest, uint64_t count, uint64_t source)
{
    repeatRecord(kAddr_Game_UninitCopy100_C06569, 0x100, dest, count, source);
}

// orig zettai 0x002956d0, mugen-1 0x002b1b80, mugen-2 0x002971e0, eigou-1 0x002bfbc8, eigou-2 0x002b2c00; cluster C06605
// Repeat a record in three blocks.
void Game_UninitCopy60_C06605(uint64_t dest, uint64_t count, uint64_t source)
{
    repeatRecord(kAddr_Game_UninitCopy60_C06605, 0x60, dest, count, source);
}

GA2_END_DISC_NS
