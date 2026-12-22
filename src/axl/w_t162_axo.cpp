// Wave t162, axl: the two parameter readers of axl_axo.c.
#include "ga2gen.h"

#include "axl/w_t162_assert.h"
#include "ga2/data_addr_wave_t162.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // lw/sw (or lwc1/swc1) of `words` consecutive words, one at a time.
    void copyWords(uint32_t to, uint32_t from, uint32_t words)
    {
        for (uint32_t i = 0u; i < words; ++i)
            at<uint32_t>(to + 4u * i) = at<uint32_t>(from + 4u * i);
    }

    // The record of `index` in the chunk `tag` of the model (header count +8, records from +0x10), or 0.
    uint32_t findRecord(uint64_t self, uint64_t index, uint32_t tag, uint32_t recordBytes)
    {
        const uint32_t chunk = Axl_FindChunk(gptr<void>(static_cast<uint32_t>(self)), tag).addr;
        if (chunk == 0u)
            return 0u;
        if (!(index < w162::sx(at<uint32_t>(chunk + 8u))))
            return 0u;
        return chunk + 0x10u + static_cast<uint32_t>(index) * recordBytes;
    }
}

// orig zettai 0x23cc30, mugen-1 0x2566b0, mugen-2 0x23e6e0, eigou-1 0x2633b0, eigou-2 0x257720; cluster C04912
// AxlAxoGetFrameParam (assertion string): copies the fields of the 60 byte record `index` of the model's 'MARF' chunk to every
// output that is not null. Returns 1, or 0 without the chunk or for an index past its count.
int32_t AxlAxoGetFrameParam(uint64_t self, uint64_t index, uint64_t out00, uint64_t out04, uint64_t out08, uint64_t out30,
                            uint64_t out34, gptr<uint32_t> out38, gptr<float> vector24, gptr<float> vector18,
                            gptr<float> vector0c)
{
    ::ga2::GuestFrame frame(0x60u);
    at<uint32_t>(frame.addr()) = out38.addr;
    if (self == 0u)
        w162::assertion(kData_Str_AxoFmt_t162, kData_Str_AxoFile_t162, 0x8au, kData_Str_FrameParam_t162,
                        kData_Str_ModelNotNull_t162, kAddr_AxlAxoGetFrameParam + 0x80u);
    const uint32_t record = findRecord(self, index, 0x4d415246u, 0x3cu);
    if (record == 0u)
        return 0;
    if (out00 != 0u)
        copyWords(static_cast<uint32_t>(out00), record, 1u);
    if (out04 != 0u)
        copyWords(static_cast<uint32_t>(out04), record + 4u, 1u);
    if (out08 != 0u)
        copyWords(static_cast<uint32_t>(out08), record + 8u, 1u);
    if (out30 != 0u)
        copyWords(static_cast<uint32_t>(out30), record + 0x30u, 1u);
    if (out34 != 0u)
        copyWords(static_cast<uint32_t>(out34), record + 0x34u, 1u);
    const uint32_t last = at<uint32_t>(frame.addr());
    if (last != 0u)
        copyWords(last, record + 0x38u, 1u);
    if (vector24.addr != 0u)
        copyWords(vector24.addr, record + 0x24u, 3u);
    if (vector18.addr != 0u)
        copyWords(vector18.addr, record + 0x18u, 3u);
    if (vector0c.addr != 0u)
        copyWords(vector0c.addr, record + 0xcu, 3u);
    return 1;
}

// orig zettai 0x23ce60, mugen-1 0x2568e0, mugen-2 0x23e910, eigou-1 0x2635e0, eigou-2 0x257950; cluster C04914
// AxlAxoGetMaterialParam (assertion string): as above with the 68 byte record `index` of the 'MTRL' chunk.
int32_t AxlAxoGetMaterialParam(uint64_t self, uint64_t index, uint64_t out00, uint64_t out04, uint64_t color08,
                               uint64_t color18, uint64_t color28, uint64_t out38, gptr<uint32_t> out3c, gptr<uint32_t> out40)
{
    ::ga2::GuestFrame frame(0x50u);
    if (self == 0u)
        w162::assertion(kData_Str_AxoFmt_t162, kData_Str_AxoFile_t162, 0xffu, kData_Str_MaterialParam_t162,
                        kData_Str_ModelNotNull_t162, kAddr_AxlAxoGetMaterialParam + 0x7cu);
    const uint32_t record = findRecord(self, index, 0x4c52544du, 0x44u);
    if (record == 0u)
        return 0;
    if (out00 != 0u)
        copyWords(static_cast<uint32_t>(out00), record, 1u);
    if (out04 != 0u)
        copyWords(static_cast<uint32_t>(out04), record + 4u, 1u);
    if (color08 != 0u)
        copyWords(static_cast<uint32_t>(color08), record + 8u, 4u);
    if (color18 != 0u)
        copyWords(static_cast<uint32_t>(color18), record + 0x18u, 4u);
    if (color28 != 0u)
        copyWords(static_cast<uint32_t>(color28), record + 0x28u, 4u);
    if (out38 != 0u)
        copyWords(static_cast<uint32_t>(out38), record + 0x38u, 1u);
    if (out3c.addr != 0u)
        copyWords(out3c.addr, record + 0x3cu, 1u);
    if (out40.addr != 0u)
        copyWords(out40.addr, record + 0x40u, 1u);
    return 1;
}
GA2_END_DISC_NS
