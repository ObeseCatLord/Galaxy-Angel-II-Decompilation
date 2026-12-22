// t178: handle-table group update, ring-buffer feeding and a SIF DMA to the IOP. Descriptive names unless noted.
#include "ga2gen.h"

#include <cstdint>

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext178(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
}

// orig zettai 0x00105e40, mugen-1 0x00105ea0, mugen-2 0x00105ec8, eigou-1 0x00105ea0, eigou-2 0x00105ea0; cluster C00094
// The handle table is created on first use (0x144c bytes). The key is self +0x30; when the table holds an object for it,
// the object's group membership in the list at table +0x143c is updated from object +0x40 to *source and the two words at
// source are copied into the object.
void Common_UpdateKeyedObjectGroups_C00094(gptr<void> self, gptr<const uint32_t> source)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t sp = frame.addr();
    uint32_t table = at<uint32_t>(kData_Ptr_Handles_C00094);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        at<uint32_t>(kData_Ptr_Handles_C00094) = table;
    }
    const uint32_t key = field<uint32_t>(self, 0x30);
    ::ga2::store<uint32_t>(sp, key);
    ::ga2::store<uint32_t>(sp + 4u, key);
    const uint32_t slot = HandleTable_Get(gptr<void>(table), key).addr;
    const uint32_t object = slot != 0u ? at<uint32_t>(slot) : 0u;
    if (object == 0u)
        return;
    Common_UpdateTaskGroupMembership_C00133(gptr<void>(table + 0x143cu), ::ga2::load<uint32_t>(sp),
                                            gptr<const uint32_t>(object + 0x40u), source);
    Common_CopyTwoWords_C00124(gptr<void>(object), source);
}

// orig zettai 0x00244798, mugen-1 0x0025e398, mugen-2 0x00246248, eigou-1 0x0026b0a0, eigou-2 0x0025f408; cluster C05035
// A size above 0x20fe740 (signed, whole register) is refused with 0. Else the start and size are recorded in the feed block
// (the written count cleared; the words sit 4 bytes higher on eigou-1) and the size is published as the IPU feed's end.
// v0 = 1.
int32_t Common_StartIpuFeed_C05035(uint32_t start, int64_t size)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 4u;
#else
    constexpr uint32_t kOff = 0u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    if (size > 0x20fe740)
        return 0;
    at<uint32_t>(kData_Obj_Feed_C05035 + 0x68u + kOff) = start;
    at<uint32_t>(kData_Obj_Feed_C05035 + 0x74u + kOff) = 0u;
    at<uint32_t>(kData_Obj_Feed_C05035 + 0x6cu + kOff) = static_cast<uint32_t>(size);
    (void)Game_SetIpuFeedEnd_C05036(static_cast<uint32_t>(size));
    return 1;
}

// orig zettai 0x00244c38, mugen-1 0x0025e838, mugen-2 0x002466e8, eigou-1 0x0026b550, eigou-2 0x0025f8a8; cluster C05050
// Copies the next part of a wrapping source (segment: +0 base, +0xc size) from the read position (self +8) + 4 into the free
// space of the fixed ring, at most self +0xc - 4 bytes split over the source's two parts, and advances the ring by the count
// copied. v0 = count > 0.
int32_t Common_FeedRingFromSegment_C05050(uint64_t unused, gptr<void> self, gptr<const void> segment)
{
    (void)unused; // a0 is overwritten by a1 at entry
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x38, w114::kRa);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x30, w114::kS4);
    const uint32_t sp = frame.addr();
    const uint32_t base = at<uint32_t>(segment.addr);
    const uint32_t size = at<uint32_t>(segment.addr + 0xcu);
    uint32_t from = field<uint32_t>(self, 8);
    const uint32_t end = base + size;
    uint32_t limit = field<uint32_t>(self, 0xc);
    from += 4u;
    if (!(from < end))
        from -= size;
    limit -= 4u;
    uint32_t first = end - from;
    if (static_cast<int32_t>(limit) < static_cast<int32_t>(first))
        first = limit;
    Axl_GetRingBufferSegments(gptr<void>(kData_Obj_Ring_C05050), gptr<uint32_t>(sp), gptr<int32_t>(sp + 4u),
                              gptr<uint32_t>(sp + 8u), gptr<int32_t>(sp + 0xcu));
    const uint32_t dst1 = ::ga2::load<uint32_t>(sp);
    limit -= first;
    const int32_t count = Common_CopyTwoPartsToSplitBuffer(
        gptr<void>(dst1), static_cast<int64_t>(::ga2::load<int32_t>(sp + 4u)), gptr<void>(::ga2::load<uint32_t>(sp + 8u)),
        ::ga2::load<int32_t>(sp + 0xcu), gptr<const void>(from), static_cast<int64_t>(static_cast<int32_t>(first)),
        gptr<const void>(base), static_cast<int64_t>(static_cast<int32_t>(limit)));
    Common_AdvanceFillWrap(gptr<void>(kData_Obj_Ring_C05050), static_cast<uint32_t>(count));
    return count > 0 ? 1 : 0;
}

// orig zettai 0x0020d0c0, mugen-1 0x002268f0, mugen-2 0x0020eb70, eigou-1 0x002335f0, eigou-2 0x00227960; cluster C04256
// Sends size bytes (under 1 MiB) from src to the IOP address dest over SIF DMA; wait is 0 or 1 (the program's messages name
// them SOUND_DMA_NO_WAIT / SOUND_DMA_WAIT; the function is their SOUND_TransferDataToIOP). Under the sound lock it waits for
// the previous transfer, starts the new one and, with wait 1, waits for it. Returns 0, or -1 with messages for a bad wait
// flag, a size over the limit or a failed sceSifSetDma. Both arguments after dest are compared as whole registers.
int32_t Common_SoundTransferDataToIOP_C04256(uint32_t src, uint32_t dest, uint64_t size, uint64_t wait)
{
    const auto message = [](uint32_t format, uint64_t a1, uint64_t a2, uint64_t a3) {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, a3, 0u, 0u, 0u, 0u);
    };
    const auto release = [] {
        // C04409 leaves ctx->pc at its return address; keep this function's own.
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    };

    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x38, w114::kS5);
    w114::save(frame, 0x40, 22u);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x48, 23u);
    w114::save(frame, 0x50, w114::kRa);
    const uint32_t sp = frame.addr();

    if (wait >= 2u)
    {
        message(kData_Str_Prefix_C04256, sext178(dest), size, wait);
        message(kData_Str_Mode1_C04256, 0u, 0u, 0u);
        message(kData_Str_Mode2_C04256, 0u, 0u, 0u);
        return -1;
    }
    if (size > 0xfffffu)
    {
        message(kData_Str_Prefix_C04256, sext178(dest), size, wait);
        message(kData_Str_Size_C04256, size, 0u, 0u);
        return -1;
    }
    (void)C04410();
    (void)FlushCache(0u);
    const auto pending = [] {
        return sceSifDmaStat(sext178(at<uint32_t>(kData_Word_DmaId_C04256))) >= 0;
    };
    if (at<uint32_t>(kData_Word_DmaBusy_C04256) != 0u)
    {
        // UNVERIFIED: the repeat arm; the port's sceSifDmaStat completes at once, so the tests take the loop's exit only.
        while (pending())
            ::ga2::abi::spin();
    }
    at<uint32_t>(kData_Word_DmaBusy_C04256) = 1u;
    (void)FlushCache(0u);
    ::ga2::store<uint32_t>(sp, src);
    ::ga2::store<uint32_t>(sp + 4u, dest);
    ::ga2::store<uint32_t>(sp + 8u, static_cast<uint32_t>(size));
    ::ga2::store<uint32_t>(sp + 0xcu, 0u);
    const int32_t id = sceSifSetDma(sext178(sp), 1u);
    at<uint32_t>(kData_Word_DmaId_C04256) = static_cast<uint32_t>(id);
    if (id == 0)
    {
        message(kData_Str_Prefix_C04256, 0u, 0u, 0u);
        message(kData_Str_Fail_C04256, 0u, 0u, 0u);
        at<uint32_t>(kData_Word_DmaBusy_C04256) = 0u;
        release();
        return -1;
    }
    if (wait == 1u)
        while (pending())
            ::ga2::abi::spin();
    release();
    return 0;
}
GA2_END_DISC_NS
