// Small Axl functions of wave t79 (gap/axl files axl_clump_to_axl_anim, axl_axo_to_plg_default, axl_anim_to_axl_axo,
// axl_mempool_to_axl_clump, axl_fbuf_to_axl_clutmgr): a ring unlink, a pool-style node move with a tag counter, a row copy
// with Vu0_CopyVector, the frame counter that signals the AXL semaphore, and a buffer size from the state block. Per-disc
// data addresses come from data_addr_wave_t79.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0023a980, mugen-1 0x00254400, mugen-2 0x0023c430, eigou-1 0x00261100, eigou-2 0x00255470; cluster C04880
// Descriptive name: unlinks the link record `link` (next at +0x10, previous at +0x14) from a doubly linked ring: the next
// word of the previous record (word +0) takes the next pointer, the previous word of the next record (+4) takes the previous
// pointer, and the count at +0x58 of `owner` is decremented. The pointers are read again before each store, as the original
// does (the records may alias).
void Axl_UnlinkRingRecord_C04880(gptr<void> owner, gptr<void> link)
{
    {
        const uint32_t prev = field<uint32_t>(link, 0x14);
        const uint32_t next = field<uint32_t>(link, 0x10);
        field<uint32_t>(gptr<void>(prev), 0x0) = next;
    }
    {
        const uint32_t prev = field<uint32_t>(link, 0x14);
        const uint32_t next = field<uint32_t>(link, 0x10);
        field<uint32_t>(gptr<void>(next), 0x4) = prev;
    }
    const int32_t count = field<int32_t>(owner, 0x58);
    field<uint32_t>(owner, 0x58) = static_cast<uint32_t>(count) - 1u;
}

// orig zettai 0x0023d320, mugen-1 0x00256da0, mugen-2 0x0023edd0, eigou-1 0x00263aa0, eigou-2 0x00257e10; cluster C04920
// Descriptive name: takes the first record of the ring headed at pool + 0x1c (empty when its first word points at the head
// itself: returns 0), moves it to the tail of the ring headed at pool + 0x24 (tail pointer at +0x28), increments the count at
// +4 and advances the tag in the record's word +8: with sh = word +0x18 of the pool the tag field is bits sh.., the new tag
// is the field + 1 (1 when the field equals (1 << (-sh)) - 1), the low sh bits are kept; the new word is stored in the
// record and at `tagOut`. Returns record + word +0x10 of the pool. Shift counts use the low five bits (SLLV/SRLV).
gptr<void> Axl_TakeRingRecordRetag_C04920(gptr<void> pool, gptr<uint32_t> tagOut)
{
    const uint32_t head = pool.addr + 0x1cu;
    const uint32_t rec = field<uint32_t>(pool, 0x1c);
    if (rec == head)
        return gptr<void>(0u);
    const gptr<void> r(rec);
    // unlink: the previous record's next takes our next, then the next record's previous takes our previous
    {
        const uint32_t next = field<uint32_t>(r, 0x0);
        const uint32_t prev = field<uint32_t>(r, 0x4);
        field<uint32_t>(gptr<void>(prev), 0x0) = next;
    }
    {
        const uint32_t next = field<uint32_t>(r, 0x0);
        const uint32_t prev = field<uint32_t>(r, 0x4);
        field<uint32_t>(gptr<void>(next), 0x4) = prev;
    }
    // append at the tail of the ring headed at pool + 0x24
    const uint32_t tailHead = pool.addr + 0x24u;
    field<uint32_t>(r, 0x4) = field<uint32_t>(pool, 0x28);
    field<uint32_t>(r, 0x0) = tailHead;
    {
        const uint32_t tail = field<uint32_t>(pool, 0x28);
        field<uint32_t>(gptr<void>(tail), 0x0) = rec;
    }
    field<uint32_t>(pool, 0x28) = rec;
    const uint32_t count = field<uint32_t>(pool, 0x4) + 1u;
    const uint32_t sh = field<uint32_t>(pool, 0x18);
    field<uint32_t>(pool, 0x4) = count;
    const uint32_t lowMask = (1u << (sh & 31u)) - 1u;
    const uint32_t topValue = (1u << ((0u - sh) & 31u)) - 1u;
    const uint32_t word = field<uint32_t>(r, 0x8);
    const uint32_t tag = word >> (sh & 31u);
    const uint32_t kept = word & lowMask;
    const uint32_t next = (tag ^ topValue) != 0u ? tag + 1u : 1u;
    const uint32_t result = (next << (sh & 31u)) | kept;
    field<uint32_t>(r, 0x8) = result;
    *tagOut = result;
    return gptr<void>(rec + field<uint32_t>(pool, 0x10));
}

// orig zettai 0x0023c600, mugen-1 0x00256080, mugen-2 0x0023e0b0, eigou-1 0x00262d80, eigou-2 0x002570f0; cluster C04896
// Descriptive name: copies the rows of a table: the count is the halfword at +8 of `src` (read again at the end of every row),
// the row data pointers are the words at +0x14 of both records, each row is 0x50 bytes and its four vectors at +0x10, +0x20,
// +0x30 and +0x40 are copied with Vu0_CopyVector. Nothing is copied when the count is 0.
void Axl_CopyRowVectors_C04896(gptr<void> dst, gptr<void> src)
{
    int32_t row = 0;
    uint32_t to = field<uint32_t>(dst, 0x14);
    uint32_t from = field<uint32_t>(src, 0x14);
    if (field<uint16_t>(src, 0x8) == 0u)
        return;
    do
    {
        Vu0_CopyVector(gptr<float>(to + 0x10u), gptr<float>(from + 0x10u));
        ++row;
        Vu0_CopyVector(gptr<float>(to + 0x20u), gptr<float>(from + 0x20u));
        Vu0_CopyVector(gptr<float>(to + 0x30u), gptr<float>(from + 0x30u));
        Vu0_CopyVector(gptr<float>(to + 0x40u), gptr<float>(from + 0x40u));
        from += 0x50u;
        to += 0x50u;
    } while (row < static_cast<int32_t>(field<uint16_t>(src, 0x8)));
}

// orig zettai 0x002377f8, mugen-1 0x00251258, mugen-2 0x002392a8, eigou-1 0x0025df58, eigou-2 0x002522c8; cluster C04839
// Descriptive name: the per-frame counter step that releases the wait of Game_C04835: increments the 64 bit counter, and when
// the semaphore id (word 0x2cf77c, signed) is not negative, the wait flag (0x2cf770) is 1 and the counter has reached the
// snapshot (0x7fe0c0) plus the zero extended threshold (0x2cf774): clears the flag, stores the counter in the snapshot and
// signals the semaphore with iSignalSema. Ends with SYNC and EI on every path. Returns 0.
int32_t Axl_FrameCountSignal_C04839()
{
    const uint64_t counter = at<uint64_t>(kData_Counter_7fe0b8);
    const int32_t sema = at<int32_t>(kData_Word_2cf77c);
    at<uint64_t>(kData_Counter_7fe0b8) = counter + 1u;
    if (sema >= 0)
    {
        if (at<int32_t>(kData_Word_2cf770) == 1)
        {
            const uint64_t threshold = at<uint32_t>(kData_Word_2cf774);
            const uint64_t snapshot = at<uint64_t>(kData_Word_7fe0c0);
            const uint64_t now = at<uint64_t>(kData_Counter_7fe0b8);
            if (!(now < snapshot + threshold))
            {
                at<uint32_t>(kData_Word_2cf770) = 0u;
                at<uint64_t>(kData_Word_7fe0c0) = at<uint64_t>(kData_Counter_7fe0b8);
                // The kernel call sees the argument registers the listing leaves (the 50% L1 batch compares them all):
                // a1 = the counter address, a2 = the semaphore id (its copy), a3 = the snapshot address, t0 = the flag
                // address; a0 is the id. Natives otherwise leave stale values there.
                if (auto *ctx = ::ga2::g_env.ctx)
                {
                    ::ga2::abi::setScalarReg(ctx->r[5], kData_Counter_7fe0b8);
                    ::ga2::abi::setScalarReg(ctx->r[6], static_cast<uint64_t>(static_cast<int64_t>(sema)));
                    ::ga2::abi::setScalarReg(ctx->r[7], kData_Word_7fe0c0);
                    ::ga2::abi::setScalarReg(ctx->r[8], kData_Word_2cf770);
                }
                (void)iSignalSema(static_cast<uint64_t>(static_cast<int64_t>(sema)));
            }
        }
    }
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();
    return 0;
}

// orig zettai 0x00228da0, mugen-1 0x002427f8, mugen-2 0x0022a850, eigou-1 0x0024f4f8, eigou-2 0x00243868; cluster C04657
// Descriptive name: the size in bytes (a multiple of 0x40) of a buffer described by a record of the Axl state block
// (Axl_GetStateMember): the record at +4 (+8 width, +0xc height) when `second` is 0, at +0x14 (+0x18, +0x1c) otherwise. The
// first word, a pixel format code (GS PSM numbering is the likely meaning, unconfirmed), selects 2 bytes per pixel for 2 and
// 10, 3 bytes for 0 and 1 and returns 0 for any other (unsigned) value. With w, h and bpp the result is
// ((w*h*bpp + 0x3f) >> 6) + ((((w*3 + 3) >> 2) * h * 4 + 0x75) >> 6), times 0x40, all in 32 bit wrapping arithmetic with
// logical shifts. `second` is tested as the whole 64 bit register.
int32_t Axl_GetStateBufferBytes_C04657(uint64_t second)
{
    const uint32_t state = Axl_GetStateMember().addr;
    const uint32_t base = second == 0u ? 0x4u : 0x14u;
    const uint32_t format = at<uint32_t>(state + base);
    const uint32_t w = at<uint32_t>(state + base + 4u);
    const uint32_t h = at<uint32_t>(state + base + 8u);
    uint32_t pixels;
    if (format == 2u || format == 10u)
        pixels = (w * h) << 1;
    else if (format < 2u)
    {
        const uint32_t area = w * h;
        pixels = (area << 1) + area;
    }
    else
        return 0;
    const uint32_t a = (pixels + 0x3fu) >> 6;
    const uint32_t b = (((((w << 1) + w + 3u) >> 2) * h) << 2) + 0x75u;
    return static_cast<int32_t>((a + (b >> 6)) << 6);
}
GA2_END_DISC_NS
