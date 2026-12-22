// Wave t162, axl: clump walkers of axl_clump.c and the multitexture plug-in's clump destructor.
#include "ga2gen.h"

#include "axl/w_t162_assert.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // Source line of the two atomic walkers' first assertion (the second is on the next line).
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAtomicLine = 0x498u;
    constexpr uint32_t kByUserIdLine = 0x4f0u;
#else
    constexpr uint32_t kAtomicLine = 0x49bu;
    constexpr uint32_t kByUserIdLine = 0x4f3u;
#endif

    // The walk of C04857 / C04858: `visit` gets the address of every atomic (record size a global word) of the clump.
    template <class Visit>
    void forEachAtomic(uint64_t self, uint32_t break1, uint32_t break2, Visit visit)
    {
        const uint32_t clump = static_cast<uint32_t>(self);
        uint32_t count = at<uint32_t>(clump + 0x1cu);
        if (count == 0u)
            return;
        uint32_t i = 0u;
        do
        {
            if (self == 0u)
            {
                w162::assertion(kData_Str_AssertFmtClump_t162, kData_Str_ClumpFile_t162, kAtomicLine, kData_Str_GetAtomic_t162,
                                kData_Str_ClumpNotNull_t162, break1);
                count = at<uint32_t>(clump + 0x1cu);
            }
            if (!(i < count))
                w162::assertion(kData_Str_AssertFmtClump_t162, kData_Str_ClumpFile_t162, kAtomicLine + 1u,
                                kData_Str_GetAtomic_t162, kData_Str_AtomicIdx_t162, break2);
            const uint32_t stride = at<uint32_t>(kData_AtomicStride_t162);
            const uint32_t atomic = at<uint32_t>(clump + 0x18u) + stride * i;
            ++i;
            visit(atomic);
            count = at<uint32_t>(clump + 0x1cu);
        } while (i < count);
    }
}

// orig zettai 0x239a08, mugen-1 0x253488, mugen-2 0x23b4b8, eigou-1 0x260188, eigou-2 0x2544f8; cluster C04857
// descriptive name (the inlined AxlClumpGetAtomic): calls C04865 with every atomic of the clump and 0.
void Axl_ClumpCallAtomics_C04857(uint64_t self)
{
    ::ga2::GuestFrame frame(0x50u);
    forEachAtomic(self, kAddr_Axl_ClumpCallAtomics_C04857 + 0x70u, kAddr_Axl_ClumpCallAtomics_C04857 + 0xa0u,
                  [](uint32_t atomic) { Axl_CallSlot38OfWord0C_C04865(w162::sx(atomic), 0u); });
}

// orig zettai 0x239b08, mugen-1 0x253588, mugen-2 0x23b5b8, eigou-1 0x260288, eigou-2 0x2545f8; cluster C04858
// descriptive name: as C04857 with C04866.
void Axl_ClumpCallAtomics_C04858(uint64_t self)
{
    ::ga2::GuestFrame frame(0x50u);
    forEachAtomic(self, kAddr_Axl_ClumpCallAtomics_C04858 + 0x70u, kAddr_Axl_ClumpCallAtomics_C04858 + 0xa0u,
                  [](uint32_t atomic) { Unknown_C04866(gptr<void>(atomic)); });
}

// orig zettai 0x2392c8, mugen-1 0x252d48, mugen-2 0x23ad78, eigou-1 0x25fa48, eigou-2 0x253db8; cluster C04848
// AxlClumpGetMatTexByUserId (assertion string): the first 0x80 byte material texture record of the clump (+0x10, count
// +0x14) whose word +4 equals the whole 64 bit id, else 0. Includes the inlined AxlClumpGetMatTex of axl_clump.h.
gptr<void> AxlClumpGetMatTexByUserId(uint64_t self, uint64_t userId)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t clump = static_cast<uint32_t>(self);
    const uint32_t entry = kAddr_AxlClumpGetMatTexByUserId;
    if (self == 0u)
        w162::assertion(kData_Str_AssertFmtClump_t162, kData_Str_ClumpFile_t162, kByUserIdLine, kData_Str_ByUserId_t162,
                        kData_Str_ClumpNotNull_t162, entry + 0x60u);
    if (at<uint32_t>(clump + 0x14u) == 0u)
        return gptr<void>(0u);
    uint32_t i = 0u;
    do
    {
        if (self == 0u)
            w162::assertion(kData_Str_AssertFmtClump_t162, kData_Str_ClumpHeader_t162, 0x1d4u, kData_Str_GetMatTex_t162,
                            kData_Str_ClumpNotNull_t162, entry + 0xacu);
        if (at<uint32_t>(clump + 0x10u) == 0u)
            w162::assertion(kData_Str_AssertFmtClump_t162, kData_Str_ClumpHeader_t162, 0x1d5u, kData_Str_GetMatTex_t162,
                            kData_Str_MatTexTop_t162, entry + 0xdcu);
        if (!(i < at<uint32_t>(clump + 0x14u)))
        {
            w162::print(kData_Str_AssertFmtTail_t162, w162::sx(kData_Str_ClumpHeader_t162), 0x1d6u,
                        w162::sx(kData_Str_GetMatTex_t162), w162::sx(kData_Str_MatTexIdx_t162));
            const uint32_t count = at<uint32_t>(clump + 0x14u);
            w162::print(kData_Str_MatTexDetail_t162, w162::sx(i), w162::sx(count));
            w162::print(kData_Str_Newline_t162);
            w162::breakAt(entry + 0x128u);
        }
        const uint32_t record = at<uint32_t>(clump + 0x10u) + (i << 7);
        const uint32_t id = at<uint32_t>(record + 4u);
        ++i;
        if (w162::sx(id) == userId)
            return gptr<void>(record);
    } while (i < at<uint32_t>(clump + 0x14u));
    return gptr<void>(0u);
}

// orig zettai 0x240b28, mugen-1 0x25a738, mugen-2 0x2425d8, eigou-1 0x267438, eigou-2 0x25b7a8; cluster C04969
// descriptive name (frees under the source name plg_multitex/plg_multitex_clump.c): the clump's plug-in data (at a global
// offset) holds a record array and its count. Unlinks each record from the material texture it names (C04880 with the 0x80
// byte record of index record word +0 and record + 4), then frees the array through the allocator's function (+8, context +0)
// with line 0x12c. Always returns 1.
int32_t Axl_MultiTexClumpRelease_C04969(uint64_t self, gptr<void> allocator)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t clump = static_cast<uint32_t>(self);
    const uint32_t entry = kAddr_Axl_MultiTexClumpRelease_C04969;
    at<uint32_t>(frame.addr()) = allocator.addr;
    const uint32_t data = clump + at<uint32_t>(kData_Word_MatTexOffset_t162);
    uint32_t array = at<uint32_t>(data);
    if (array == 0u)
        return 1;
    if (at<uint32_t>(data + 4u) != 0u)
    {
        uint32_t record = array;
        uint32_t i = 0u;
        for (;;)
        {
            const uint32_t index = at<uint32_t>(record); // delay slot: before the assertions
            if (self == 0u)
                w162::assertion(kData_Str_AssertFmtPlg_t162, kData_Str_PlgHeader_t162, 0x1d4u, kData_Str_PlgGetMatTex_t162,
                                kData_Str_PlgClumpNotNull_t162, entry + 0x8cu);
            if (at<uint32_t>(clump + 0x10u) == 0u)
                w162::assertion(kData_Str_AssertFmtPlg_t162, kData_Str_PlgHeader_t162, 0x1d5u, kData_Str_PlgGetMatTex_t162,
                                kData_Str_PlgMatTexTop_t162, entry + 0xb8u);
            if (!(index < at<uint32_t>(clump + 0x14u)))
            {
                w162::print(kData_Str_PlgFmtTail_t162, w162::sx(kData_Str_PlgHeader_t162), 0x1d6u,
                            w162::sx(kData_Str_PlgGetMatTex_t162), w162::sx(kData_Str_PlgMatTexIdx_t162));
                const uint32_t count = at<uint32_t>(clump + 0x14u);
                w162::print(kData_Str_PlgMatTexDetail_t162, w162::sx(index), w162::sx(count));
                w162::print(kData_Str_PlgNewline_t162);
                w162::breakAt(entry + 0x10cu);
            }
            const uint32_t texture = at<uint32_t>(clump + 0x10u) + (index << 7);
            Axl_UnlinkRingRecord_C04880(gptr<void>(texture), gptr<void>(record + 4u));
            ++i;
            const uint32_t count = at<uint32_t>(data + 4u);
            const uint32_t stride = at<uint32_t>(kData_Word_MatTexStride_t162);
            record += stride;
            if (!(i < count))
                break;
        }
        array = at<uint32_t>(data);
    }
    const uint32_t owner = at<uint32_t>(frame.addr());
    const uint32_t context = at<uint32_t>(owner);
    const uint32_t release = at<uint32_t>(owner + 8u);
    ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(release, w162::sx(context), w162::sx(array),
                                                              w162::sx(kData_Str_MultiTexClumpFile_t162), uint64_t{0x12cu});
    return 1;
}
GA2_END_DISC_NS
