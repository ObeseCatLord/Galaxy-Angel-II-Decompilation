// Functions of the game proper whose cluster the clustering could not place (wave t18). The area is the one the callers
// belong to (db/clusters.tsv: C04531, C06405, C06541, C06549 are called by game functions only; C06360 is a slot of the
// CSLGCGManTask vtable (RTTI), a class that reads the game-object global like the other game natives; the rest sit in the gap/game or the scream-to-end template instantiations next to
// them): an accessor, a vtable slot, two lookups in red-black trees (int keys, string key) and the element copy/fill loops of
// the 0x20 or 0x24 byte record arrays (std uninitialized_copy / uninitialized_fill shapes, with the null check of placement
// new). Names are descriptive; the per-disc differences are taken from each disc's listing.
#include "ga2gen.h"
#include "common/plain_record_copy.h"

#include "ga2/data_addr_wave_t18.h"
#include "ga2/field.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs: an unaligned 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }

    // The registers hold 32-bit values sign-extended after addiu/addu: the cursor after one step.
    uint64_t stepped(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }

    // One record of the element arrays: 0x20 bytes (the four 8-byte pairs), plus the word at +0x20 where the record is 0x24
    // bytes (every function of the 0x24 group, and eigou-1's C06419 and C06420). All four loads come before the four stores;
    // the word is loaded after the stores, as the listing does.
    void copyRecord(uint32_t dst, uint32_t src, bool withWord)
    {
        const uint64_t w0 = load64(src + 0x00u);
        const uint64_t w1 = load64(src + 0x08u);
        const uint64_t w2 = load64(src + 0x10u);
        const uint64_t w3 = load64(src + 0x18u);
        store64(dst + 0x00u, w0);
        store64(dst + 0x08u, w1);
        store64(dst + 0x10u, w2);
        store64(dst + 0x18u, w3);
        if (withWord)
            field<uint32_t>(gptr<void>(dst), 0x20) = field<uint32_t>(gptr<void>(src), 0x20);
    }

    // uninitialized_copy: records [first, last) to dest, skipping a record whose destination is 0 (both cursors still
    // advance); returns the destination cursor. first/last/dest are whole registers: first != last is a 64-bit compare, a
    // cursor becomes the sign-extended 32-bit sum after the first step.
    gptr<void> copyRange(uint64_t first, uint64_t last, uint64_t dest, uint32_t stride, bool withWord)
    {
        uint64_t src = first;
        uint64_t dst = dest;
        if (src == last)
            return gptr<void>(static_cast<uint32_t>(dst));
        do
        {
            if (dst != 0u)
                copyRecord(static_cast<uint32_t>(dst), static_cast<uint32_t>(src), withWord);
            src = stepped(src, stride);
            dst = stepped(dst, stride);
        } while (src != last);
        return gptr<void>(static_cast<uint32_t>(dst));
    }

    // uninitialized_fill_n: `count` copies of the record at src to dest, skipping a destination of 0; returns the cursor.
    // count is the whole register in the first test; the loop counts the narrowed (32-bit) value down.
    gptr<void> fillN(uint64_t dest, int64_t count, gptr<const void> src, uint32_t stride, bool withWord)
    {
        uint64_t dst = dest;
        if (count == 0)
            return gptr<void>(static_cast<uint32_t>(dst));
        int32_t n = static_cast<int32_t>(count);
        do
        {
            n = static_cast<int32_t>(static_cast<uint32_t>(n) - 1u);
            if (dst != 0u)
                copyRecord(static_cast<uint32_t>(dst), src.addr, withWord);
            dst = stepped(dst, stride);
        } while (n != 0);
        return gptr<void>(static_cast<uint32_t>(dst));
    }

    // The descent of std::map::lower_bound for int keys (signed compare; the key word at +0x10 of a node), then the
    // equality check of find: `out` receives the node whose key equals *key, else the header (word at +4 of the tree).
    gptr<void> intFind(gptr<void> out, gptr<void> tree, gptr<const int32_t> key)
    {
        const uint32_t header = field<uint32_t>(tree, 4);
        uint32_t candidate = header;
        uint32_t node = field<uint32_t>(gptr<void>(header), 4);
        if (node != 0u)
        {
            const int32_t wanted = field<int32_t>(key, 0);
            while (node != 0u)
            {
                if (field<int32_t>(gptr<void>(node), 0x10) < wanted)
                {
                    node = field<uint32_t>(gptr<void>(node), 0xC);
                }
                else
                {
                    candidate = node;
                    node = field<uint32_t>(gptr<void>(node), 8);
                }
            }
        }
        if (candidate == header)
        {
            field<uint32_t>(out, 0) = header;
        }
        else
        {
            const int32_t k = field<int32_t>(key, 0);
            const int32_t c = field<int32_t>(gptr<void>(candidate), 0x10);
            field<uint32_t>(out, 0) = (k < c) ? header : candidate;
        }
        return out;
    }
}

// orig zettai 0x002217d0, mugen-1 0x0023b228, mugen-2 0x00223280, eigou-1 0x00247f28, eigou-2 0x0023c298; cluster C04531
// The word at +0x18.
uint32_t Game_GetWord18(gptr<void> self)
{
    return field<uint32_t>(self, 0x18);
}

// orig zettai 0x0028a160, mugen-1 0x002a6408, mugen-2 0x0028bc70, eigou-1 0x002b41a8, eigou-2 0x002a7488; cluster C06360
// Vtable slot 2 of CSLGCGManTask (RTTI, db/vtables.tsv): Cg_UpdateAll(dt, the list word at +0x458 of the global game object
// (+0x460 on mugen-1 and eigou-2, +0x500 on eigou-1)); dt (f12) passes through; self is not used.
void CSLGCGManTask_vfn_2(float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kListOff = 0x500u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kListOff = 0x460u;
#else
    constexpr uint32_t kListOff = 0x458u;
#endif
    const gptr<void> game(at<uint32_t>(kData_GameObjPtr_2cca6c_t18));
    Cg_UpdateAll(dt, gptr<void>(field<uint32_t>(game, kListOff)));
}

// orig zettai 0x0028a990, mugen-1 0x002a6c20, mugen-2 0x0028c4a0, eigou-1 0x002b4ad0, eigou-2 0x002a7ca0; cluster C06373
// find in a tree keyed by C strings (see Common_StrMapFind_C06166, the same code): stores the node whose key equals the
// string (the header node when there is none) in the word out points to; returns out.
gptr<void> Game_StrMapFind_C06373(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    const uint32_t header = field<uint32_t>(tree, 4);
    uint32_t candidate = header;
    uint32_t node = field<uint32_t>(gptr<void>(header), 4);
    while (node != 0u)
    {
        if (Libc_strcmp(gptr<const char>(node + 0x10u), key) < 0)
        {
            node = field<uint32_t>(gptr<void>(node), 0xC);
        }
        else
        {
            candidate = node;
            node = field<uint32_t>(gptr<void>(node), 8);
        }
    }
    uint32_t result = field<uint32_t>(tree, 4);
    if (candidate != result)
    {
        if (Libc_strcmp(key, gptr<const char>(candidate + 0x10u)) >= 0)
            result = candidate;
        else
            result = field<uint32_t>(tree, 4);
    }
    field<uint32_t>(out, 0) = result;
    return out;
}

// orig zettai 0x0028b960, mugen-1 0x002a7bf0, mugen-2 0x0028d470, eigou-1 0x002b5b00, eigou-2 0x002a8c70; cluster C06405
// find in a tree keyed by signed ints (key word at +0x10 of a node): stores the node whose key equals *key (the header node
// when there is none) in the word out points to; returns out.
gptr<void> Game_IntMapFind_C06405(gptr<void> out, gptr<void> tree, gptr<const int32_t> key)
{
    return intFind(out, tree, key);
}

// orig zettai 0x00291e38, mugen-1 0x002ae2e8, mugen-2 0x00293948, eigou-1 0x002bc330, eigou-2 0x002af368; cluster C06541
// Byte-identical to Game_IntMapFind_C06405 (another instantiation, another caller).
gptr<void> Game_IntMapFind_C06541(gptr<void> out, gptr<void> tree, gptr<const int32_t> key)
{
    return intFind(out, tree, key);
}

// orig zettai 0x0028d3f8, mugen-1 0x002a9688, mugen-2 0x0028ef08, eigou-1 0x002b7630, eigou-2 0x002aa708; cluster C06419
// uninitialized_copy of 0x20-byte records (0x24 on eigou-1) [first, last) to dest; a record with destination 0 is skipped;
// returns the end of the destination.
gptr<void> Game_UninitCopyRecords_C06419(uint64_t first, uint64_t last, uint64_t dest)
{
    return ::ga2::copyPlainRecordRange(kAddr_Game_UninitCopyRecords_C06419, first, last, dest,
                                       GA2_DISC_IS(EIGOU_1) ? 0x24u : 0x20u);
}

// orig zettai 0x0028d468, mugen-1 0x002a96f8, mugen-2 0x0028ef78, eigou-1 0x002b76a8, eigou-2 0x002aa778; cluster C06420
// Constructs counted copies of a plain record, skipping placement at address zero.
gptr<void> Game_UninitFillRecords_C06420(uint64_t dest, int64_t count, gptr<const void> src)
{
    constexpr uint32_t entry = kAddr_Game_UninitFillRecords_C06420;
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t stride = extended ? 0x24u : 0x20u;
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
        return fillN(dest, count, src, stride, extended);

    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t data) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(data), _mm_srli_si128(ctx->r[reg], 8));
    };
    uint64_t lastBranch = entry;
    put(2, get(4));
    while (get(5))
    {
        const auto from = static_cast<uint32_t>(get(6));
        const auto to = static_cast<uint32_t>(get(2));
        put(5, ::ga2::recordWord(static_cast<uint32_t>(get(5)) - 1u));
        if (get(2))
        {
            constexpr unsigned lanes[]{3, 4, 7, 8};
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
                put(3, ::ga2::recordWord(tail));
                ::ga2::store<uint32_t>(to + 32u, tail);
            }
        }
        lastBranch = entry + (extended ? 0x64u : 0x5cu);
        put(2, ::ga2::recordWord(to + stride));
        if (get(5))
        {
            ctx->branch_pc = static_cast<uint32_t>(lastBranch);
            ctx->pc = entry + 8u;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }
    }
    ctx->branch_pc = static_cast<uint32_t>(lastBranch);
    ctx->pc = static_cast<uint32_t>(get(31));
    ctx->in_delay_slot = false;
    return gptr<void>(static_cast<uint32_t>(get(2)));
}

// orig zettai 0x00293450, mugen-1 0x002af900, mugen-2 0x00294f60, eigou-1 0x002bd948, eigou-2 0x002b0980; cluster C06549
// uninitialized_copy of 0x24-byte records [first, last) to dest; a record with destination 0 is skipped; returns the end of
// the destination.
gptr<void> Game_UninitCopyRecords24_C06549(uint64_t first, uint64_t last, uint64_t dest)
{
    return copyRange(first, last, dest, 0x24u, true);
}

// orig zettai 0x002934c8, mugen-1 0x002af978, mugen-2 0x00294fd8, eigou-1 0x002bd9c0, eigou-2 0x002b09f8; cluster C06550
// Byte-identical to Game_UninitCopyRecords24_C06549 (another caller).
gptr<void> Game_UninitCopyRecords24_C06550(uint64_t first, uint64_t last, uint64_t dest)
{
    return copyRange(first, last, dest, 0x24u, true);
}

// orig zettai 0x002935e0, mugen-1 0x002afa90, mugen-2 0x002950f0, eigou-1 0x002bdad8, eigou-2 0x002b0b10; cluster C06552
// Copies the 0x24-byte record at src to every record slot of [first, last) (no null check). v0 is not meaningful.
void Game_FillRecordRange24_C06552(uint64_t first, uint64_t last, gptr<const void> src)
{
    uint64_t cursor = first;
    if (cursor == last)
        return;
    do
    {
        copyRecord(static_cast<uint32_t>(cursor), src.addr, true);
        cursor = stepped(cursor, 0x24u);
    } while (cursor != last);
}

// orig zettai 0x00293650, mugen-1 0x002afb00, mugen-2 0x00295160, eigou-1 0x002bdb48, eigou-2 0x002b0b80; cluster C06553
// uninitialized_fill_n of 0x24-byte records: count copies of the record at src to dest; a destination of 0 is skipped;
// returns the end of the destination.
gptr<void> Game_UninitFillRecords24_C06553(uint64_t dest, int64_t count, gptr<const void> src)
{
    return fillN(dest, count, src, 0x24u, true);
}
GA2_END_DISC_NS
