// Wave t183, axl: the full-screen rectangle and the per-atomic texture node table of a clump plugin.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

namespace
{
    void report(uint32_t format, uint64_t a1, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x002295a0, mugen-1 0x00242ff8, mugen-2 0x0022b050, eigou-1 0x0024fcf8, eigou-2 0x00244068; cluster C04662
// Descriptive name: C04660 over the whole screen (size from the state member) with the colour bytes of a0..a3.
void Axl_DrawFullScreenRect_C04662(uint32_t r, uint32_t g, uint32_t b, uint32_t a, uint32_t unk_s8, uint32_t flagA,
                                   uint32_t flagB)
{
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned reg = 16u; reg <= 22u; ++reg)
        t115::spill(frame, 0x20u + 8u * (reg - 16u), reg);
    t115::spill(frame, 0x58u, 31);
    const uint32_t state = Axl_GetStateMember().addr;
    const uint32_t height = at<uint32_t>(state + 0xcu);
    const uint32_t width = at<uint32_t>(state + 8u);
    ::ga2::store<uint32_t>(frame.addr(), unk_s8);
    ::ga2::store<uint32_t>(frame.addr() + 8u, flagA);
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, flagB);
    Axl_DrawRectSprite_C04660(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height), r & 0xffu, g & 0xffu,
                              b & 0xffu, a & 0xffu, unk_s8, flagA, flagB);
}

// orig zettai 0x00240860, mugen-1 0x0025a470, mugen-2 0x00242310, eigou-1 0x00267170, eigou-2 0x0025b4e0; cluster C04968
// Descriptive name: builds the clump's plugin record table from the model's texture chunk (one record per chunk entry:
// entry word, the node found by the texture's name, flags, a value) and appends each record to the list of its atomic.
// `allocator` is {heap, function}. Returns 0 when the chunk is missing (the plugin words are cleared), else 1.
int32_t Axl_BuildClumpTextureRecords_C04968(uint64_t clump, gptr<void> model, gptr<void> allocator)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t name = frame.addr();
    for (unsigned reg = 16u; reg <= 23u; ++reg)
        t115::spill(frame, 0x20u + 8u * (reg - 16u), reg);
    t115::spill(frame, 0x60u, 30);
    t115::spill(frame, 0x68u, 31);
    const uint32_t plugin = kData_Plugin_C04968_t183;
    const uint32_t slot = static_cast<uint32_t>(clump) + at<uint32_t>(plugin + 0x4cu);
    const uint32_t chunk = Axl_FindChunk(model, at<uint32_t>(plugin + 0x44u)).addr;
    if (chunk == 0u)
    {
        at<uint32_t>(slot) = 0u;
        at<uint32_t>(slot + 4u) = 0u;
        return 0;
    }
    const uint32_t entries = at<uint32_t>(chunk + 8u);
    const uint32_t heap = at<uint32_t>(allocator.addr);
    at<uint32_t>(slot + 4u) = entries;
    const uint32_t function = at<uint32_t>(allocator.addr + 4u);
    const uint32_t bytes = static_cast<uint32_t>(static_cast<int64_t>(static_cast<int32_t>(entries)) *
                                                 static_cast<int32_t>(at<uint32_t>(plugin + 0x48u)));
    const uint32_t records = static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, sx(heap), sx(bytes), 0x10u, sx(kData_Str_AllocName_t183), sx(kData_Str_AllocFile_t183), 0xb9u));
    const uint32_t count = at<uint32_t>(slot + 4u);
    at<uint32_t>(slot) = records;
    if (count == 0u)
        return 1;

    uint32_t entry = chunk + 0x10u;
    uint32_t record = records;
    uint32_t i = 0u;
    do
    {
        const uint32_t word = at<uint32_t>(entry);
        at<uint32_t>(record + 4u) = 0u;
        at<uint32_t>(record) = word;
        const uint32_t textureName = AxlAxoGetTextureNameByTextureId(model, static_cast<int32_t>(at<uint32_t>(entry + 4u)));
        if (textureName != 0u)
        {
            uint64_t copy[4];
            for (uint32_t k = 0; k < 4u; ++k)
            {
                copy[k] = 0u;
                for (uint32_t byte = 0; byte < 8u; ++byte)
                    copy[k] |= static_cast<uint64_t>(at<uint8_t>(textureName + 8u * k + byte)) << (8u * byte);
            }
            for (uint32_t k = 0; k < 4u; ++k)
                ::ga2::store<uint64_t>(name + 8u * k, copy[k]);
            at<uint8_t>(name + 0x1fu) = 0u;
            const uint32_t node = Axl_FindNodeByName(gptr<const char>(name)).addr;
            at<uint32_t>(record + 4u) = node;
            if (node == 0u)
            {
                report(kData_Str_Report_t183, sx(kData_Str_Report_t183 + 0x10u));
                report(kData_Str_NoNode_t183, sx(name));
            }
        }
        else
        {
            report(kData_Str_Report_t183, sx(kData_Str_Report_t183 + 0x10u));
            report(kData_Str_NoName_t183, sx(at<uint32_t>(entry + 4u)));
        }
        const uint32_t flags = at<uint32_t>(entry + 8u);
        const uint32_t value = at<uint32_t>(entry + 0xcu);
        const uint32_t atomic = at<uint32_t>(record);
        at<uint32_t>(record + 8u) = flags | 0x10u;
        at<uint32_t>(record + 0xcu) = value;
        at<uint32_t>(record + 0x10u) = 0u;
        const uint32_t self = static_cast<uint32_t>(clump);
        if (clump == 0u)
            trap::assertionFailed({kData_Str_AssertFormat_t183, kData_Str_AssertFile_t183, 0x1d4u,
                                   kData_Str_AssertFunction_t183, kData_Str_AssertClump_t183},
                                  kAddr_Axl_BuildClumpTextureRecords_C04968 + 0x1ccu);
        if (at<uint32_t>(self + 0x10u) == 0u)
            trap::assertionFailed({kData_Str_AssertFormat_t183, kData_Str_AssertFile_t183, 0x1d5u,
                                   kData_Str_AssertFunction_t183, kData_Str_AssertAtomics_t183},
                                  kAddr_Axl_BuildClumpTextureRecords_C04968 + 0x1fcu);
        if (!(atomic < at<uint32_t>(self + 0x14u)))
        {
            report(kData_Str_AssertIndexFormat_t183, sx(kData_Str_AssertFile_t183), 0x1d6u, sx(kData_Str_AssertFunction_t183),
                   sx(kData_Str_AssertIndex_t183));
            report(kData_Str_IndexReport_t183, sx(atomic), sx(at<uint32_t>(self + 0x14u)));
            report(kData_Str_IndexTail_t183, 0u);
            trap::breakAt(kAddr_Axl_BuildClumpTextureRecords_C04968 + 0x254u);
        }
        const uint32_t lists = at<uint32_t>(self + 0x10u);
        Axl_ListAppend(gptr<void>(lists + (atomic << 7)), gptr<void>(record + 4u));
        ++i;
        entry += 0x10u;
        record += at<uint32_t>(plugin + 0x48u); // delay slot of the loop branch
    } while (i < at<uint32_t>(slot + 4u));
    return 1;
}
GA2_END_DISC_NS
