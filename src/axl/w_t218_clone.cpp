// t218: copies an animation object onto a new block sized from its clump.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t218.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::at;
    using ::ga2::load;
    using ::ga2::store;

    constexpr unsigned kS6_218c = 22u, kS7_218c = 23u, kFp_218c = 30u;

    uint64_t sx218c(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void assertClone218(uint32_t file, uint32_t line, uint32_t function, uint32_t expression, uint32_t breakOffset)
    {
        trap::assertionFailed(trap::Assertion{kData_Str_CloneAssertFormat_t218, file, line, function, expression},
                              kAddr_AxlAnimClone_C04884 + breakOffset);
    }

    void print218c(uint32_t format, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x0023aed8, mugen-1 0x00254958, mugen-2 0x0023c988, eigou-1 0x00261658, eigou-2 0x002559c8; cluster C04884
// Named from its assertion strings (AxlAnimClone). `source` is {+8/+0xa u16, +0xc clump}; `allocator` is {+0 handle,
// +4 allocate(handle, size, alignment, tag, file, line)}. The block is a 0x20 byte header, then clump[+8] frame records
// of 0x50 bytes, then clump[+0x14] material/texture records of 0x20 bytes, then for each of those the 0x80 byte entries
// its count asks for. Each material record is filled from the clump's 0x80 byte table at +0x10.
gptr<void> AxlAnimClone_C04884(gptr<const void> source, gptr<const void> allocator)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x30u, kS6_218c);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, kS7_218c);
    w114::save(frame, 0x40u, kFp_218c);
    w114::save(frame, 0x48u, w114::kRa);
    const uint32_t from = source.addr;
    const uint32_t memory = allocator.addr;
    if (memory == 0u)
        assertClone218(kData_Str_CloneAnimFile_t218, 0x144u, kData_Str_CloneCloneFunction_t218,
                       kData_Str_CloneAllocatorExpr_t218, 0x60u);

    const uint32_t size = Axl_CalcClumpSize(gptr<void>(at<uint32_t>(from + 0xcu)));
    const uint32_t handle = at<uint32_t>(memory);
    const uint32_t allocate = at<uint32_t>(memory + 4u);
    const uint64_t block = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        allocate, sx218c(handle), sx218c(size), 0x10u, sx218c(kData_Str_CloneAnimTag_t218),
        sx218c(kData_Str_CloneAnimFile_t218), 0x148u);
    if (block == 0u)
        return gptr<void>(0u);

    const uint32_t object = static_cast<uint32_t>(block);
    const uint32_t frames = object + 0x20u;
    const uint32_t clump = at<uint32_t>(from + 0xcu);
    const int32_t frameCount = at<int32_t>(clump + 8u);
    const uint32_t materialCount = at<uint32_t>(clump + 0x14u);
    const uint32_t materials = frames + static_cast<uint32_t>(frameCount) * 0x50u;
    uint32_t tail = materials + (materialCount << 5);
    Axl_ClearRecordFields(gptr<void>(object));
    {
        const uint16_t first = at<uint16_t>(from + 8u);
        const uint32_t held = at<uint32_t>(from + 0xcu);
        at<uint16_t>(object + 8u) = first;
        at<uint32_t>(object + 0x10u) = memory;
        const uint16_t second = at<uint16_t>(from + 0xau);
        at<uint32_t>(object + 0xcu) = held;
        at<uint16_t>(object + 0xau) = second;
    }
    if (frameCount > 0)
    {
        uint32_t record = frames;
        for (int32_t left = frameCount; left != 0; --left, record += 0x50u)
            Axl_InitVecRecord_23c940(gptr<void>(record));
    }
    Axl_SetRecordWord14(gptr<void>(object), frames);
    if (static_cast<int32_t>(materialCount) > 0)
    {
        uint32_t record = materials;
        for (uint32_t left = materialCount; left != 0u; --left, record += 0x20u)
            Axl_InitVecRecord_23c9d0(gptr<void>(record));
    }
    Axl_SetRecordWord18(gptr<void>(object), materials);

    if (at<uint16_t>(object + 0xau) != 0u)
    {
        int32_t index = 0;
        uint32_t record = materials;
        do
        {
            const uint32_t held = at<uint32_t>(object + 0xcu);
            if (held == 0u)
                assertClone218(kData_Str_CloneClumpHeader_t218, 0x1d4u, kData_Str_CloneMatTexFunction_t218,
                               kData_Str_CloneClumpExpr_t218, 0x1a8u);
            if (at<uint32_t>(held + 0x10u) == 0u)
                assertClone218(kData_Str_CloneClumpHeader_t218, 0x1d5u, kData_Str_CloneMatTexFunction_t218,
                               kData_Str_CloneMatTexExpr_t218, 0x1d4u);
            if (!(static_cast<uint32_t>(index) < at<uint32_t>(held + 0x14u)))
            {
                print218c(kData_Str_CloneAssertMoreFormat_t218, sx218c(kData_Str_CloneClumpHeader_t218), 0x1d6u,
                          sx218c(kData_Str_CloneMatTexFunction_t218), sx218c(kData_Str_CloneIndexExpr_t218));
                // here the original leaves a3 and t0 as the previous print left them: unknown, and not read by the format
                print218c(kData_Str_CloneIndexDetail_t218, sx218c(static_cast<uint32_t>(index)),
                          sx218c(at<uint32_t>(held + 0x14u)), 0u, 0u);
                print218c(kData_Str_CloneNewline_t218, 0u, 0u, 0u, 0u);
                trap::breakAt(kAddr_AxlAnimClone_C04884 + 0x228u);
            }
            const uint32_t entry = at<uint32_t>(held + 0x10u) + (static_cast<uint32_t>(index) << 7);
            ::ga2::vu0::sqc2(record, ::ga2::vu0::lqc2(entry + 0x10u));
            const uint32_t count = at<uint32_t>(entry + 0x58u);
            at<uint32_t>(record + 0x10u) = count;
            if (count != 0u)
            {
                at<uint32_t>(record + 0x14u) = tail;
                uint32_t item = 0u;
                uint32_t total;
                do
                {
                    const uint32_t items = at<uint32_t>(record + 0x14u);
                    Axl_InitVecRecord_23ca18(gptr<void>(items + (item << 7)));
                    ++item;
                    total = at<uint32_t>(record + 0x10u);
                } while (item < total);
                tail += total << 7;
            }
            ++index;
            record += 0x20u;
        } while (index < static_cast<int32_t>(at<uint16_t>(object + 0xau)));
    }
    return gptr<void>(object);
}
GA2_END_DISC_NS
