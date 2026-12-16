// t40: routines built around counting loops and list walks: tree visit with a delay loop, list width, table reset,
// object teardown, ARZ stream setup and reads.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

// orig zettai 0x103050, mugen-1 0x1030b0, mugen-2 0x1030d8, eigou-1 0x1030b0, eigou-2 0x1030b0; cluster C00046
// Visits a tree (first child at +4, next sibling at +8) depth first, passing depth + 1 to the children. Every visit first
// spins a delay loop of (depth - 1) iterations (taken back-edges, counted in 32 bits) when depth is positive (the whole
// register is tested); it has no other effect.
void Common_VisitTree_C00046(gptr<void> node, int64_t depth)
{
    Entry g(kAddr_Common_VisitTree_C00046, 0x20);
    if (depth > 0)
    {
        uint32_t remaining = static_cast<uint32_t>(depth) - 1u;
        while (remaining != 0u)
        {
            g.backedge(0x34u, 0x20u);
            --remaining;
        }
    }
    uint32_t child = field<uint32_t>(node, 4);
    const int64_t next = static_cast<int32_t>(static_cast<uint32_t>(depth) + 1u);
    g.put(A1, static_cast<uint64_t>(depth));
    if (child != 0u)
    {
        bool first = true;
        do
        {
            if (!first)
                g.backedge(0x5cu, 0x50u);
            first = false;
            g.put32(A0, child);
            g.put(A1, static_cast<uint64_t>(next));
            const uint64_t ep = g.call(0x50u, kAddr_Common_VisitTree_C00046, 0x58u);
            Common_VisitTree_C00046(gptr<void>(child), next);
            if (!g.resume(ep))
                return;
            child = field<uint32_t>(gptr<void>(child), 8);
        } while (child != 0u);
    }
    g.leave(0x70u);
}

// orig zettai 0x116148, mugen-1 0x116210, mugen-2 0x1161c8, eigou-1 0x116210, eigou-2 0x116210; cluster C00388
// Over the pointer vector at +4 .. +8 (count = (end - begin) >> 2): a zero count sets the cursor at +0x10 to -1, a negative
// cursor becomes 0; then +0x20 gets the longest name length (strlen of the string at +4 of every entry), at least 8.
void Common_UpdateNameWidth_C00388(gptr<void> self)
{
    Entry g(kAddr_Common_UpdateNameWidth_C00388, 0x20);
    const uint32_t begin = field<uint32_t>(self, 4);
    const uint32_t end = field<uint32_t>(self, 8);
    if ((static_cast<int32_t>(end - begin) >> 2) == 0)
        field<int32_t>(self, 0x10) = -1;
    else if (field<int32_t>(self, 0x10) < 0)
        field<int32_t>(self, 0x10) = 0;
    int64_t width = 8;
    uint32_t cursor = begin;
    if (cursor != end)
    {
        bool first = true;
        do
        {
            if (!first)
                g.backedge(0x70u, 0x58u);
            first = false;
            const uint32_t entry = field<uint32_t>(gptr<void>(cursor), 0);
            cursor += 4u;
            const uint32_t text = field<uint32_t>(gptr<void>(entry), 4);
            g.put32(A0, text);
            const uint64_t ep = g.call(0x60u, kAddr_Libc_strlen, 0x68u);
            const int64_t length = static_cast<int32_t>(Libc_strlen(gptr<const char>(text)));
            if (!g.resume(ep))
                return;
            if (width < length)
                width = length;
        } while (cursor != field<uint32_t>(self, 8));
    }
    field<int32_t>(self, 0x20) = static_cast<int32_t>(width);
    g.leave(0x8cu);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the function exists on mugen-1, eigou-1 and eigou-2 only
// orig zettai -, mugen-1 0x123920, mugen-2 -, eigou-1 0x123920, eigou-2 0x123920; cluster C00629
// Resets two controller slots: the six word tables get -1 at index i, the 0x20-byte block i of the slot array gets 0xff in
// its first four bytes, 0x80 in the next four and zeros in the remaining 0x18, then C00628 resets slot i.
void Common_ResetControllerSlots_C00629()
{
    Entry g(kAddr_Common_ResetControllerSlots_C00629, 0x50);
    for (int32_t slot = 0; slot < 2; ++slot)
    {
        const uint32_t index = static_cast<uint32_t>(slot) * 4u;
        const uint32_t block = kData_Obj_C00629_block + static_cast<uint32_t>(slot) * 0x20u;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableA1 + index), 0) = -1;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableA0 + index), 0) = -1;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableB0 + index), 0) = -1;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableB1 + index), 0) = -1;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableB2 + index), 0) = -1;
        field<int32_t>(gptr<void>(kData_Word_C00629_tableB3 + index), 0) = -1;
        for (uint32_t i = 0; i != 4u; ++i)
            field<uint8_t>(gptr<void>(block), i) = 0xffu;

        g.put32(A0, block + 4u);
        g.put32(A1, 0x80u);
        g.put32(A2, 4u);
        uint64_t ep = g.call(0xd0u, kAddr_Libc_memset, 0xd8u);
        (void)Libc_memset(gptr<void>(block + 4u), 0x80, 4u);
        if (!g.resume(ep))
            return;
        g.put32(A0, block + 8u);
        g.put(A1, 0u);
        g.put32(A2, 0x18u);
        ep = g.call(0xe0u, kAddr_Libc_memset, 0xe8u);
        (void)Libc_memset(gptr<void>(block + 8u), 0, 0x18u);
        if (!g.resume(ep))
            return;
        g.put32(A0, static_cast<uint32_t>(slot));
        ep = g.call(0xecu, kAddr_Common_ResetControllerSlot, 0xf4u);
        Common_ResetControllerSlot(slot);
        if (!g.resume(ep))
            return;
        if (slot + 1 < 2)
            g.backedge(0xf8u, 0x68u);
    }
    g.leave(0x128u);
}
#endif

// orig zettai 0x1282c8, mugen-1 0x128808, mugen-2 0x128698, eigou-1 0x128968, eigou-2 0x128808; cluster C00693
// Tears down a table object: C04450 clears the word at +0x9c of every 0xa0-byte record twice (at +0xc from self and at the
// per-disc second table offset), then the buffer at +4 is released to the default heap through C00024 (line 0x7a) and the
// pointer cleared.
void Common_TeardownBgmTable_C00693(gptr<void> self)
{
    Entry g(kAddr_Common_TeardownBgmTable_C00693, 0x20);
    // per disc: the loop's start count (0x5f, 0x88, 0x68, 0xac, 0x88; the loop runs count + 1 times) and the offset of the
    // second table from a record (ADDIU in the second JAL's delay slot)
    constexpr uint32_t counts[]{0x5fu + 1u, 0x88u + 1u, 0x68u + 1u, 0xacu + 1u, 0x88u + 1u};
    constexpr uint32_t seconds[]{0x3c0cu, 0x55acu, 0x41acu, 0x6c2cu, 0x55acu};
    const uint32_t kTeardownCount = counts[GA2_DISC];
    const uint32_t kTeardownSecond = seconds[GA2_DISC];
    uint32_t record = self.addr;
    for (uint32_t n = 0; n != kTeardownCount; ++n, record += 0xa0u)
    {
        g.put32(A0, record + 0xcu);
        uint64_t ep = g.call(0x24u, kAddr_Common_ClearWord9C, 0x2cu);
        Common_ClearWord9C(gptr<void>(record + 0xcu));
        if (!g.resume(ep))
            return;
        g.put32(A0, record + kTeardownSecond);
        ep = g.call(0x2cu, kAddr_Common_ClearWord9C, 0x34u);
        Common_ClearWord9C(gptr<void>(record + kTeardownSecond));
        if (!g.resume(ep))
            return;
        if (n + 1u != kTeardownCount)
            g.backedge(0x34u, 0x20u);
    }
    const uint32_t buffer = field<uint32_t>(self, 4);
    if (buffer != 0u)
    {
        g.put32(A0, kData_Obj_DefaultHeap);
        g.put32(A1, buffer);
        g.put32(A2, kData_Str_C00693_file);
        g.put32(A3, 0x7au);
        const uint64_t ep = g.call(0x54u, kAddr_C00024, 0x5cu);
        (void)C00024(gptr<void>(kData_Obj_DefaultHeap), gptr<void>(buffer), kData_Str_C00693_file, 0x7au);
        if (!g.resume(ep))
            return;
        field<uint32_t>(self, 4) = 0u;
    }
    g.leave(0x70u);
}

// orig zettai 0x10c2a0, mugen-1 0x10c308, mugen-2 0x10c320, eigou-1 0x10c308, eigou-2 0x10c308; cluster C00200
// Opens an ARZ stream state at state over the buffer src of size bytes: a header of "ARZ" or " 3;" plus a hexadecimal digit
// (each at least 4 bytes in, 8 bytes needed) gives the unpacked size from bytes 4..7 (little endian), else 0xffffffff is
// stored at +0x28. Then the 0xfee bytes from +0x2c to +0x1019 are cleared and +0x18 = 8, +0xc = -1, +0x10 = 0xfee,
// +0x20 = src, +0x24 = size, +0x1c = +0x14 = 0. Returns 1. size is tested as a whole register (SLTI against 8 and 4).
uint32_t Arz_OpenStream_C00200(gptr<void> state, gptr<const uint8_t> src, int64_t size)
{
    Entry g(kAddr_Arz_OpenStream_C00200);
    uint32_t unpacked = 0xffffffffu;
    if (!(size < 8) && !(size < 4))
    {
        const uint32_t c0 = field<uint8_t>(src, 0), c1 = field<uint8_t>(src, 1), c2 = field<uint8_t>(src, 2);
        const bool arz = c0 == 0x41u && c1 == 0x52u && c2 == 0x5au;
        const bool alt = c0 == 0x20u && c1 == 0x33u && c2 == 0x3bu;
        if (arz || alt)
        {
            const uint32_t digit = field<uint8_t>(src, 3);
            int32_t value = -1;
            if (((digit + 0xd0u) & 0xffu) < 10u)
                value = static_cast<int32_t>(digit) - 0x30;
            else if (((digit + 0x9fu) & 0xffu) < 6u)
                value = static_cast<int32_t>(digit) - 0x57;
            if (value >= 0)
                unpacked = field<uint8_t>(src, 4) | (field<uint8_t>(src, 5) << 8) | (field<uint8_t>(src, 6) << 16) |
                           (static_cast<uint32_t>(field<uint8_t>(src, 7)) << 24);
        }
    }
    field<uint32_t>(state, 0x28) = unpacked;
    int32_t remaining = 0xfed;
    uint32_t at = state.addr + 0x1019u;
    do
    {
        --remaining;
        field<uint8_t>(gptr<void>(at), 0) = 0u;
        --at;
        if (remaining >= 0)
            g.backedge(0x10cu, 0xf8u);
    } while (remaining >= 0);
    field<uint32_t>(state, 0x18) = 8u;
    field<uint32_t>(state, 0xc) = 0xffffffffu;
    field<uint32_t>(state, 0x10) = 0xfeeu;
    field<uint32_t>(state, 0x20) = src.addr;
    field<uint32_t>(state, 0x24) = static_cast<uint32_t>(size);
    field<uint32_t>(state, 0x1c) = 0u;
    field<uint32_t>(state, 0x14) = 0u;
    g.put(V0, 1u);
    g.leave(0x13cu);
    return 1u;
}

// orig zettai 0x10ca38, mugen-1 0x10caa0, mugen-2 0x10cab8, eigou-1 0x10caa0, eigou-2 0x10caa0; cluster C00203
// Reads up to count bytes from an ARZ stream state into dst by the mode word at +0: 1 tail-jumps to C00201 (the LZSS
// decoder), 0 copies stored bytes xor 0x72 and 0x100 copies them plain, other modes give 0. The source is the buffer at +0x20
// with the position at +0x18 and the size at +0x24. A null dst only skips min(count, remaining) bytes. Returns the count
// done. dst and count are whole registers (BEQZ / BLEZ / SLT).
int64_t Arz_ReadStream_C00203(gptr<void> state, uint64_t dst, int64_t count)
{
    Entry g(kAddr_Arz_ReadStream_C00203, 0x10);
    const int32_t mode = field<int32_t>(state, 0);
    if (mode == 1)
    {
        const uint64_t ep = g.tail(0xb4u, kAddr_Arz_StreamDecode_C00201);
        const int32_t decoded = Arz_StreamDecode_C00201(state, dst, count);
        (void)g.resume(ep);
        return decoded;
    }
    if (mode != 0 && mode != 0x100)
    {
        g.put(V0, 0u);
        g.leave(0x138u);
        return 0;
    }
    const bool xored = mode == 0;
    int32_t position = field<int32_t>(state, 0x18);
    const int32_t end = field<int32_t>(state, 0x24);
    if (dst == 0u)
    {
        int64_t take = static_cast<int32_t>(static_cast<uint32_t>(end) - static_cast<uint32_t>(position));
        if (count < take)
            take = count;
        field<uint32_t>(state, 0x18) = static_cast<uint32_t>(position) + static_cast<uint32_t>(take);
        g.put(V0, static_cast<uint64_t>(take));
        g.leave(0x138u);
        return take;
    }
    int32_t done = 0;
    if (count > 0)
    {
        if (!(position < end))
        {
            field<int32_t>(state, 0x18) = position;
            g.put(V0, 0u);
            g.leave(0x138u);
            return 0;
        }
        bool first = true;
        for (;;)
        {
            if (!first)
                g.backedge(xored ? 0xa0u : 0x124u, xored ? 0x78u : 0x100u);
            first = false;
            const uint8_t byte = field<uint8_t>(gptr<void>(field<uint32_t>(state, 0x20) + static_cast<uint32_t>(position)), 0);
            field<uint8_t>(gptr<void>(static_cast<uint32_t>(dst) + static_cast<uint32_t>(done)), 0) =
                xored ? static_cast<uint8_t>(byte ^ 0x72u) : byte;
            ++done;
            ++position;
            if (!(static_cast<int64_t>(done) < count))
                break;
            if (!(position < end))
                break;
        }
    }
    field<int32_t>(state, 0x18) = position;
    g.put32(V0, static_cast<uint32_t>(done));
    g.leave(0x138u);
    return done;
}
GA2_END_DISC_NS
