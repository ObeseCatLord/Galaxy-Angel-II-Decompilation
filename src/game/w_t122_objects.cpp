// Wave t122, game: C01004 (releases the tree entries held by an object) and C03900 (finds the hit shape record of a group).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include "ga2/data_addr_wave_t122.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t fpr(unsigned reg)
    {
        const float value = ::ga2::g_env.ctx->f[reg];
        uint32_t bits;
        __builtin_memcpy(&bits, &value, 4);
        return bits;
    }
}

// orig zettai 0x0013aa88, mugen-1 0x0013b668, mugen-2 0x0013b2d0, eigou-1 0x0013b7c8, eigou-2 0x0013c380; cluster C01004
// Descriptive name: for the two words at self + 0x24 and self + 0x28 (a one-iteration outer loop over 8-byte groups from
// self + 4 whose inner loop covers two words at group + 0x20): a non-zero word (a1, sign-extended by lw) is removed from the tree
// of the owner [[kData_Ptr_2b6640_t122] + 4] by Common_RemoveTreeEntryByObjectWrapper_C00431 and the word is cleared (also after
// the call, never before). Then Common_ReplaceSlotObject_C00464([[kData_Ptr_2b6640_t122] + 0xc], 0, 0). Frame 0x30: s0..s4 at
// +0..+0x20, ra at +0x28.
void Game_ReleaseTreeEntriesAndSlot_C01004(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, gpr(31));
    uint32_t group = self.addr + 4u;
    for (int32_t outer = 0; outer < 1; ++outer)
    {
        uint32_t word = group + 0x20u;
        for (int32_t inner = 1; inner >= 0; --inner)
        {
            const int32_t object = field<int32_t>(gptr<void>(word), 0);
            if (object != 0)
            {
                const uint32_t holder = field<uint32_t>(gptr<void>(kData_Ptr_2b6640_t122), 0);
                Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(field<uint32_t>(gptr<void>(holder), 4)),
                                                             static_cast<uint64_t>(static_cast<int64_t>(object)));
                field<uint32_t>(gptr<void>(word), 0) = 0u;
            }
            word += 4u;
        }
        group += 8u;
    }
    const uint32_t holder = field<uint32_t>(gptr<void>(kData_Ptr_2b6640_t122), 0);
    Common_ReplaceSlotObject_C00464(gptr<void>(field<uint32_t>(gptr<void>(holder), 0xC)), 0, gptr<void>(0u));
}

// orig zettai 0x001f2f48, mugen-1 0x0020c370, mugen-2 0x001f4a00, eigou-1 0x00218998, eigou-2 0x0020d0d0; cluster C03900
// Descriptive name: self + index * 4 holds a signed count of 0x58 byte records starting at self + index * 0x580 + 0x10 (32-bit
// address arithmetic); the first record for which Game_PointInShapes_C03885(record, x, y) answers non-zero gives its word at +4
// (lw, sign-extended); no record (count <= 0 included) gives -1. Frame 0x30: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20, f21 +0x28.
int32_t Game_FindHitRecordIndex_C03900(gptr<void> self, int32_t index, float x, float y)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(31));
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, fpr(21));
    ::ga2::store<uint32_t>(frame.addr() + 0x20u, fpr(20));
    const uint32_t i = static_cast<uint32_t>(index);
    const int32_t count = field<int32_t>(gptr<void>(self.addr + (i << 2)), 0);
    if (count <= 0)
        return -1;
    uint32_t record = self.addr + (((((i << 1) + i) << 2) - i) << 7) + 0x10u;
    int32_t done = 0;
    do
    {
        const uint32_t hit = Game_PointInShapes_C03885(gptr<void>(record), x, y);
        ++done;
        if (hit != 0u)
            return field<int32_t>(gptr<void>(record), 4);
        record += 0x58u;
    } while (done < count);
    return -1;
}
GA2_END_DISC_NS
