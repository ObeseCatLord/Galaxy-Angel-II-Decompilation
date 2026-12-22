// t197: creation of a display list entry (a point list of one of six kinds, with its double buffered packet).
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The mode word of each kind (not an object of the data table).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kModes197 = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kModes197 = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kModes197 = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModes197 = 0x304e58u;
#else
    constexpr uint32_t kModes197 = 0x2f7cd8u;
#endif
}

// orig zettai 0x0011d8b8, mugen-1 0x0011dad0, mugen-2 0x0011d938, eigou-1 0x0011dad0, eigou-2 0x0011dad0; cluster C00532
// Takes an entry from the pool (0 if none is free) and gives it a buffer for `count` points of a kind (1..6, else an
// assertion): the point list (12 bytes each, +0x1c) followed by two DMA buffers of the size C04763 reports. `points` is
// copied if not 0, else the points are cleared to (0, 0, 0x80ffffff). A kind whose entry word +8 is 2 is drawn at once.
// Frame 0x60: kind +0, s0..s7 +0x10..+0x48, ra +0x50.
gptr<void> CalcDisplayListBufferSize(int64_t kind, int64_t count, gptr<const void> points, uint32_t value)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x50, w114::kRa);

    const uint32_t entry = AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_DisplayListPool_t197)).addr;
    if (entry == 0u)
        return gptr<void>(0u);
    const uint32_t count32 = static_cast<uint32_t>(count);
    at<uint32_t>(sp) = static_cast<uint32_t>(kind);
    const uint32_t twice = count32 << 1u;
    const uint32_t pointBytes = (((twice + count32) << 2u) + 0x2bu >> 4u) << 4u;
    if (kind <= 0 || !(kind < 7))
        trap::assertionFailed({kData_Str_DisplayListFmt_t197, kData_Str_DisplayListFile_t197, 0x2aau,
                               kData_Str_DisplayListFunc_t197, kData_Str_DisplayListExpr_t197},
                              kAddr_CalcDisplayListBufferSize + 0xb0u);
    const uint32_t mode = at<uint32_t>(kModes197 + (at<uint32_t>(sp) << 2u));
    const int32_t size = Axl_SubmitChunks_C04763(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(mode))),
                                                 static_cast<uint64_t>(count));
    const uint32_t quadwords = (static_cast<uint32_t>(size) + 0xfu) >> 4u;
    const uint32_t allocator = at<uint32_t>(kData_Ptr_DisplayListAlloc_t197);
    const uint32_t block = ::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        at<uint32_t>(allocator + 0x4u), at<uint32_t>(allocator), pointBytes + (quadwords << 5u), 0x10u,
        kData_Str_DisplayListAllocFile_t197, kData_Str_DisplayListAllocName_t197, 0x31fu);
    const uint32_t first = block + pointBytes;
    at<uint32_t>(block + 0x14u) = first + (quadwords << 4u);
    at<uint32_t>(block + 0x10u) = first;
    at<uint32_t>(entry + 0xcu) = value;
    at<uint32_t>(entry + 0x10u) = 0x40000000u;
    at<uint32_t>(entry + 0x8u) = 2u;
    at<uint32_t>(entry + 0x14u) = 0u;
    const uint32_t tag = at<uint32_t>(kData_Word_DisplayListTag_t197);
    const int8_t tagByte = at<int8_t>(kData_Word_DisplayListTag_t197 + 4u);
    at<uint32_t>(entry + 0x18u) = tag;
    at<int8_t>(entry + 0x1cu) = tagByte;
    at<uint32_t>(entry + 0x64u) = 0x3f800000u;
    at<uint32_t>(entry + 0x28u) = block;
    at<uint32_t>(entry + 0x34u) = 0xffffffffu;
    at<uint32_t>(entry + 0x38u) = 0xffffffffu;
    for (const uint32_t offset : {0x3cu, 0x40u, 0x4cu, 0x50u, 0x44u, 0x48u, 0x54u, 0x58u, 0x5cu})
        at<uint32_t>(entry + offset) = 0u;
    at<uint32_t>(entry + 0x60u) = 0x3f800000u;
    for (const uint32_t offset : {0x68u, 0x6cu, 0x78u, 0x7cu})
        at<uint32_t>(entry + offset) = 0u;
    at<uint32_t>(block + 0x4u) = at<uint32_t>(sp);
    at<uint8_t>(block + 0x18u) = 0xffu;
    at<uint8_t>(block + 0x19u) = 1u;
    at<uint32_t>(block) = 1u;
    at<uint32_t>(block + 0x8u) = count32;
    at<uint32_t>(block + 0xcu) = count32;
    if (points.addr != 0u)
    {
        (void)Libc_memcpy(gptr<void>(block + 0x1cu), points, (twice + count32) << 2u);
    }
    else if (count > 0)
    {
        uint32_t remaining = count32;
        uint32_t offset = 0u;
        do
        {
            at<uint32_t>(block + 0x1cu + offset) = 0u;
            at<uint32_t>(block + 0x20u + offset) = 0u;
            at<uint32_t>(block + 0x24u + offset) = 0x80ffffffu;
            offset += 0xcu;
            --remaining;
        } while (remaining != 0u);
    }
    if (at<uint32_t>(entry + 0x8u) == 2u)
    {
        const uint32_t list = at<uint32_t>(entry + 0x28u);
        const uint32_t index = static_cast<uint32_t>(at<int8_t>(list + 0x19u) + 1) & 1u;
        const int32_t drawCount = at<int32_t>(list + 0x8u);
        const uint32_t drawKind = at<uint32_t>(list + 0x4u);
        at<uint8_t>(list + 0x18u) = static_cast<uint8_t>(index);
        (void)Common_DrawColorPoints_C00523(gptr<void>(at<uint32_t>(list + 0x10u + (index << 2u))),
                                            static_cast<int32_t>(drawKind), gptr<void>(list + 0x1cu), drawCount);
    }
    return gptr<void>(entry);
}
GA2_END_DISC_NS
