// t171: the texture manager (axl_tex.c / axl_clutmgr.c): initialisation, loading a set of rasters into the slot table and
// destroying a raster.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The call of C04686, which reads its two arguments from the guest registers and leaves ctx->pc inside itself after a
    // loop turn.
    void t171ReleaseBlockRange(int64_t start, int32_t count)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        const uint32_t pc = ctx->pc;
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<uint64_t>(start));
        ::ga2::abi::setScalarReg(ctx->r[5], static_cast<uint64_t>(static_cast<int64_t>(count)));
        ctx->pc = kAddr_Axl_ReleaseBlockRange;
        Axl_ReleaseBlockRange(static_cast<int32_t>(start), count);
        ctx->pc = pc;
        ctx->in_delay_slot = false;
    }

    // printf as these functions call it: no format here takes more than five integer arguments.
    void t171Print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t t0 = 0u, uint64_t t1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, t0, t1, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    inline uint64_t t171Word(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
} // namespace

// orig zettai 0x00229bb8, mugen-1 0x00243610, mugen-2 0x0022b668, eigou-1 0x00250310, eigou-2 0x00244680; cluster C04668
// Descriptive name: marks the `count` rasters of the list (bit 16), gives each one without flags 0x1c a run of slots
// (size: its halfword +0x12) from the cursor of the slot table, records it there and queues its image upload; a raster that
// finds no run gets first slot word (+0x10) 0. Clears the marks. Result: the rasters that are resident.
int32_t Axl_LoadRasters_C04668(gptr<uint32_t> rasters, int64_t count)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x48u, w114::kRa);
    const uint32_t list = rasters.addr;
    int32_t resident = 0;
    if (count > 0)
    {
        uint32_t p = list;
        uint32_t left = static_cast<uint32_t>(count);
        do
        {
            const uint32_t raster = at<uint32_t>(p);
            p += 4u;
            --left;
            at<uint32_t>(raster) = at<uint32_t>(raster) | 0x10000u;
        } while (left != 0u);

        p = list;
        left = static_cast<uint32_t>(count);
        do
        {
            const uint32_t raster = at<uint32_t>(p);
            if ((at<uint32_t>(raster) & 0x1cu) != 0u)
                ++resident;
            else
            {
                const int32_t slots = at<uint16_t>(raster + 0x12u);
                const uint32_t table = kData_SlotTable_t171;
                const int64_t found = Axl_FindFreeSlotRun_C04667(at<int16_t>(table + 0x200cu), slots);
                if (found >= 0)
                {
                    t171ReleaseBlockRange(found, slots);
                    R5900Context *const ctx = ::ga2::g_env.ctx;
                    const uint32_t pc = ctx->pc;
                    const int32_t next = Axl_SetBlockRangeFields(found, gptr<void>(raster));
                    ctx->pc = pc;
                    const uint32_t flags = at<uint32_t>(raster);
                    at<uint16_t>(table + 0x200cu) = static_cast<uint16_t>(next);
                    at<uint16_t>(raster + 0x10u) = static_cast<uint16_t>(static_cast<uint32_t>(found) << 5);
                    at<uint32_t>(raster) = flags | 4u;
                    Axl_AddImageUploadPacket(gptr<void>(at<uint32_t>(p)));
                    ++resident;
                }
                else
                    at<uint16_t>(at<uint32_t>(p) + 0x10u) = 0u;
            }
            --left;
            p += 4u;
        } while (left != 0u);

        p = list;
        left = static_cast<uint32_t>(count);
        do
        {
            const uint32_t raster = at<uint32_t>(p);
            p += 4u;
            --left;
            at<uint32_t>(raster) = at<uint32_t>(raster) & 0xfffeffffu;
        } while (left != 0u);
    }
    return resident;
}

// orig zettai 0x0022aa58, mugen-1 0x002444b0, mugen-2 0x0022c508, eigou-1 0x002511b0, eigou-2 0x00245520; cluster C04672
// AxlRasterDestroy (the assertion's function name): drops one reference (+4); at zero takes the raster out of the clut
// cache (flag 0x10) or the slot table (flags 0x1c), gives its memory (+0x18) back to the allocator (+0x1c, flag 2) and,
// for flag 1, returns the raster to its pool. Result: the references left.
int32_t AxlRasterDestroy(gptr<void> raster)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t self = raster.addr;
    const int32_t references = at<int32_t>(self + 4u);
    if (references <= 0)
    {
        trap::assertionFailed({kData_Str_RasterFmt_t171, kData_Str_TexFile_t171, 0x64fu, kData_Str_RasterDestroyFn_t171,
                               kData_Str_RasterRefExpr_t171}, kAddr_AxlRasterDestroy + 0x54u);
        return at<int32_t>(self + 4u);
    }
    const int32_t rest = references - 1;
    at<int32_t>(self + 4u) = rest;
    if (rest != 0)
        return rest;
    uint32_t flags = at<uint32_t>(self);
    if ((flags & 0x10u) != 0u)
    {
        const uint32_t cache = kData_ClutCache_t171;
        const uint32_t base = at<uint32_t>(cache + 0xcu);
        const uint32_t block = at<uint16_t>(self + 0x10u);
        const uint32_t entries = at<uint32_t>(cache + 8u);
        uint32_t offset = block - (base << 5);
        if (static_cast<int32_t>(offset) < 0)
            offset += 3u;
        const uint32_t entry = entries + (static_cast<uint32_t>(static_cast<int32_t>(offset) >> 2) << 4);
        const uint32_t cached = at<uint32_t>(entry + 0xcu);
        if (cached == self)
        {
            const uint32_t word = at<uint32_t>(cached);
            at<uint32_t>(entry + 0xcu) = 0u;
            at<uint32_t>(cached) = word & 0xffffffefu;
            at<uint32_t>(entry + 8u) = at<uint32_t>(entry + 8u) & 0xfffffffeu;
        }
        else
            trap::assertionFailed({kData_Str_RasterFmt_t171, kData_Str_ClutFile_t171, 0xfeu, kData_Str_ClutUnregFn_t171,
                                   kData_Str_ClutUnregExpr_t171}, kAddr_AxlRasterDestroy + 0xfcu);
        flags = at<uint32_t>(self);
    }
    else if ((flags & 0x1cu) != 0u)
    {
        t171ReleaseBlockRange(static_cast<int64_t>(at<uint16_t>(self + 0x10u) >> 5), 1);
        flags = at<uint32_t>(self);
    }
    if ((flags & 2u) != 0u)
    {
        const uint32_t owner = at<uint32_t>(self + 0x1cu);
        const uint32_t memory = at<uint32_t>(self + 0x18u);
        if (owner == kData_RasterOwner_t171)
            at<uint32_t>(owner + 0xcu) = at<uint32_t>(owner + 0xcu) - 1u; // +0x202c of the slot state before it
        const uint32_t context = at<uint32_t>(owner);
        const uint32_t release = at<uint32_t>(owner + 8u);
        ::ga2::call<void(uint32_t, uint32_t, uint32_t, int32_t)>(release, context, memory, kData_Str_TexFile_t171, 0x15c);
        flags = at<uint32_t>(self);
    }
    if ((flags & 1u) != 0u)
        AxlFixedMemPool_Free(gptr<void>(kData_RasterPool_t171), raster);
    return rest;
}

// orig zettai 0x0022b1c8, mugen-1 0x00244c20, mugen-2 0x0022cc78, eigou-1 0x00251920, eigou-2 0x00245c90; cluster C04676
// AxlTexMgrInit (the string it prints): slot pages `begin`..`end` with the last `clutPages` for cluts, pools for
// `textures` textures in `work` (or memory from `allocator`, line 0x779), the empty slot table, the default allocator copy
// and the clut entry ring. Result 1; 0 (with a message) for a bad page range, clut size or no memory source.
int32_t AxlTexMgrInit(int32_t textures, int64_t begin, int64_t end, int64_t clutPages, uint64_t work, uint64_t allocator)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x48u, w114::kS5);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x50u, 22u);
    w114::save(frame, 0x58u, 23u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x60u, 30u);
    w114::save(frame, 0x68u, w114::kRa);
    ::ga2::store<uint32_t>(sp + 8u, 0u); // the memory came from the allocator
    if (begin < 0 || !(begin < end) || !(end < 0x201))
    {
        t171Print(kData_Str_MgrError_t171);
        t171Print(kData_Str_MgrRange_t171, static_cast<uint64_t>(begin), static_cast<uint64_t>(end));
        return 0;
    }
    const uint32_t range = static_cast<uint32_t>(end) - static_cast<uint32_t>(begin);
    ::ga2::store<uint32_t>(sp, range);
    if (!(clutPages > 0 && clutPages < static_cast<int32_t>(range)))
    {
        t171Print(kData_Str_MgrError_t171);
        t171Print(kData_Str_MgrClutSize_t171, static_cast<uint64_t>(clutPages), t171Word(::ga2::load<uint32_t>(sp)));
        return 0;
    }
    const uint32_t count = static_cast<uint32_t>(textures);
    const uint32_t clut = static_cast<uint32_t>(clutPages);
    const uint32_t ringBytes = clut << 7;
    const uint32_t rasterBytes = count << 6;
    ::ga2::store<uint32_t>(sp + 0xcu, count << 1);
    ::ga2::store<uint32_t>(sp + 0x10u, ringBytes);
    uint32_t memory = static_cast<uint32_t>(work);
    if (work == 0u)
    {
        if (allocator == 0u)
        {
            t171Print(kData_Str_MgrError_t171);
            t171Print(kData_Str_MgrNoWork_t171);
            return 0;
        }
        const uint32_t three = (count << 1) + count;
        const uint32_t bytes = (three << 5) + rasterBytes + (three << 3) + ringBytes;
        const uint32_t record = static_cast<uint32_t>(allocator);
        const uint32_t context = at<uint32_t>(record);
        const uint32_t function = at<uint32_t>(record + 4u);
        ::ga2::store<uint32_t>(sp + 8u, 1u);
        memory = ::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
            function, context, bytes, 0x10u, kData_Str_MgrWorkName_t171, kData_Str_TexFile_t171, 0x779u);
    }
    const uint32_t three = ::ga2::load<uint32_t>(sp + 0xcu) + count;
    const uint32_t textureBytes = three << 5;
    const uint32_t clutEntryBytes = three << 3;
    ::ga2::store<uint32_t>(sp + 4u, memory);
    AxlFixedMemPool_Init(gptr<void>(kData_TexPool_t171), memory, static_cast<int32_t>(textureBytes), 0x60);
    uint32_t next = memory + textureBytes;
    AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171), next, static_cast<int32_t>(rasterBytes), 0x20);
    next += rasterBytes;
    AxlFixedMemPool_Init(gptr<void>(kData_ClutPool_t171), next, static_cast<int32_t>(clutEntryBytes), 0x18);
    next += clutEntryBytes; // the clut entries of the ring

    const uint32_t table = kData_SlotTable_t171;
    for (uint32_t i = 0; i < 0x200u; ++i)
    {
        const uint32_t e = table + 0x10u * i;
        at<uint32_t>(e + 4u) = 0u;
        at<uint16_t>(e + 8u) = 0xffffu;
        at<uint16_t>(e + 0xau) = 0u;
        at<uint32_t>(e + 0xcu) = 0u;
        at<uint32_t>(e + 0x10u) = 0u;
    }
    const uint32_t clutBegin = static_cast<uint32_t>(end) - clut;
    at<uint16_t>(table + 0x200eu) = static_cast<uint16_t>(clutBegin);
    at<uint16_t>(table + 0x2010u) = static_cast<uint16_t>(clut);
    const uint32_t base = ::ga2::load<uint32_t>(sp + 4u);
    at<uint32_t>(table) = 0u;
    at<uint32_t>(table + 0x2014u) = base;
    at<uint16_t>(table + 0x2004u) = static_cast<uint16_t>(begin);
    at<uint16_t>(table + 0x2006u) = static_cast<uint16_t>(end);
    at<uint16_t>(table + 0x2008u) = static_cast<uint16_t>(begin);
    at<uint16_t>(table + 0x200au) = static_cast<uint16_t>(clutBegin);
    at<uint16_t>(table + 0x200cu) = static_cast<uint16_t>(begin);
    if (::ga2::load<uint32_t>(sp + 8u) != 0u)
        at<uint32_t>(table) = 1u;
    const uint32_t copy = table + 0x2018u;
    at<uint32_t>(copy + 4u) = copy;
    at<uint32_t>(copy) = copy;
    if (allocator != 0u)
    {
        const uint32_t record = static_cast<uint32_t>(allocator);
        const uint64_t first = at<uint64_t>(record); // ldl/ldr: any alignment
        const uint32_t third = at<uint32_t>(record + 8u);
        at<uint64_t>(table + 0x2020u) = first;
        at<uint32_t>(table + 0x2028u) = third;
    }
    else
    {
        at<uint32_t>(table + 0x2028u) = 0u;
        at<uint32_t>(table + 0x2020u) = 0u;
        at<uint32_t>(table + 0x2024u) = 0u;
    }
    const int32_t clutSigned = at<int16_t>(table + 0x200eu);
    const uint32_t ring = table + 0x2030u;
    const int32_t pages = at<int16_t>(table + 0x2010u);
    at<int32_t>(ring + 0xcu) = clutSigned;
    const int32_t entries = static_cast<int32_t>(static_cast<uint32_t>(pages) << 3);
    at<int32_t>(ring + 0x10u) = clutSigned + pages;
    at<uint32_t>(ring + 8u) = next;
    at<uint32_t>(table + 0x202cu) = 0u;
    at<uint32_t>(ring) = ring;
    at<uint32_t>(ring + 4u) = ring;
    if (entries > 0)
    {
        uint32_t entry = next;
        uint32_t left = static_cast<uint32_t>(entries);
        do
        {
            at<uint32_t>(entry + 8u) = 0u;
            at<uint32_t>(entry + 0xcu) = 0u;
            at<uint32_t>(entry + 4u) = at<uint32_t>(ring + 4u);
            at<uint32_t>(entry) = ring;
            at<uint32_t>(at<uint32_t>(ring + 4u)) = entry;
            at<uint32_t>(ring + 4u) = entry;
            --left;
            entry += 0x10u;
        } while (left != 0u);
    }
    t171Print(kData_Str_MgrPrefix_t171, t171Word(kData_Str_MgrInitName_t171));
    const uint32_t threeAgain = ::ga2::load<uint32_t>(sp + 0xcu) + count;
    const uint32_t total = (threeAgain << 5) + rasterBytes + (threeAgain << 3) + ::ga2::load<uint32_t>(sp + 0x10u);
    t171Print(kData_Str_MgrInitDone_t171, static_cast<uint64_t>(begin), static_cast<uint64_t>(end),
              t171Word(::ga2::load<uint32_t>(sp)), t171Word(count), t171Word(total));
    return 1;
}

GA2_END_DISC_NS
