// t111, common (b): the reset of the record table and the global state words of the sound/scream gap range (C00950).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    void saveReg(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg])));
    }
}

// orig zettai 0x00134e58, mugen-1 0x001358b0, mugen-2 0x001355f0, eigou-1 0x00135a10, eigou-2 0x00135988; cluster C00950
// descriptive name (gap range screambank_to_qcol, owner common): resets the global state around the object at
// kData_Obj_C00950_Base_t111. Clears two words, then for each of the N records (N = word +0x1dc, read again after every
// step; the 0x30-byte records are at the pointer in word +0x200, read again for each record) clears +0x2c and +0x28, sets
// +0x24 to -1 and calls the callback at +0x1f8 when it is not null (jalr: a0 = 0, a1 = the record index, a2 = the word at +0x1fc;
// typed void(int32_t, int32_t, int32_t), result ignored). Then stores 0x31, 7, -1, 1, 9, -1 and 0 into six global words, and
// clears the word +0x20 of each of the M entries (M = word +0x1f0, read again after every entry) of the 0x24-byte table at
// the pointer in +0x1f4 (read once, before the first entry); finally clears one more global word. v0 is not meaningful.
// The original saves s0 .. s5 at +0 .. +0x28 and ra at +0x30 of a 0x40-byte frame around the callbacks.
void Common_ResetRecordTables_C00950()
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        saveReg(frame, 8u * i, 16u + i);
    saveReg(frame, 0x30u, 31u);
    const gptr<void> base(kData_Obj_C00950_Base_t111);
    field<uint32_t>(gptr<void>(kData_Word_C00950_ClearA_t111), 0u) = 0u;
    field<uint32_t>(gptr<void>(kData_Word_C00950_ClearB_t111), 0u) = 0u;
    if (field<int32_t>(base, 0x1dcu) > 0)
    {
        int32_t index = 0;
        uint32_t offset = 0u;
        do
        {
            const uint32_t table = field<uint32_t>(base, 0x200u);
            const uint32_t callback = field<uint32_t>(base, 0x1f8u);
            const uint32_t record = offset + table;
            offset += 0x30u;
            field<uint32_t>(gptr<void>(record), 0x2cu) = 0u;
            field<uint32_t>(gptr<void>(record), 0x24u) = 0xffffffffu;
            field<uint32_t>(gptr<void>(record), 0x28u) = 0u;
            if (callback != 0u)
            {
                const int32_t argument = field<int32_t>(base, 0x1fcu);
                ::ga2::call<void(int32_t, int32_t, int32_t)>(callback, 0, index, argument);
            }
            ++index;
        } while (index < field<int32_t>(base, 0x1dcu));
    }
    const int32_t count2 = field<int32_t>(base, 0x1f0u);
    field<uint32_t>(gptr<void>(kData_Word_C00950_Set31_t111), 0u) = 0x31u;
    field<uint32_t>(gptr<void>(kData_Word_C00950_Set7_t111), 0u) = 7u;
    field<uint32_t>(gptr<void>(kData_Word_C00950_MinusOneA_t111), 0u) = 0xffffffffu;
    field<uint32_t>(gptr<void>(kData_Word_C00950_One_t111), 0u) = 1u;
    field<uint32_t>(gptr<void>(kData_Word_C00950_Nine_t111), 0u) = 9u;
    field<uint32_t>(gptr<void>(kData_Word_C00950_MinusOneB_t111), 0u) = 0xffffffffu;
    field<uint32_t>(gptr<void>(kData_Word_C00950_Zero7e_t111), 0u) = 0u;
    if (count2 > 0)
    {
        int32_t entry = 0;
        uint32_t cell = field<uint32_t>(base, 0x1f4u) + 0x20u;
        do
        {
            field<uint32_t>(gptr<void>(cell), 0u) = 0u;
            ++entry;
            cell += 0x24u;
        } while (entry < field<int32_t>(base, 0x1f0u));
    }
    field<uint32_t>(gptr<void>(kData_Word_C00950_ClearLast_t111), 0u) = 0u;
}

GA2_END_DISC_NS
